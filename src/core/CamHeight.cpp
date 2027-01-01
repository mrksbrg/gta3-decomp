#include "common.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "Boat.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "RpAnimBlend.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "Frontend.h"
#include "General.h"
#include "Renderer.h"
#include "Shadows.h"
#include "Hud.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "MBlur.h"
#include "SceneEdit.h"
#include "Debug.h"
#include "Camera.h"
#include "DMAudio.h"
#include "CamHeightHelpers.h"

static bool
IsOffRoadSurface(const CColPoint &colPoint)
{
	return colPoint.surfaceB != SURFACE_TARMAC &&
		colPoint.surfaceB != SURFACE_GRASS &&
		colPoint.surfaceB != SURFACE_GRAVEL &&
		colPoint.surfaceB != SURFACE_MUD_DRY &&
		colPoint.surfaceB != SURFACE_STEEP_CLIFF;
}

static void
RaiseCamForClosePed(CCam *cam, CPed *Player, int ClosestPed, const CVector &CamToTarget)
{
	float Offset = 0.0f;
	CPed *Ped = Player->m_nearPeds[ClosestPed];
	CVector CamToPed = Ped->GetPosition() - TheCamera.GetGameCamPosition();
	float PedZDist = 0.0f;
	float dist = CamToPed.Magnitude2D();	// should be same as ClosestPedDist
	if(dist < 2.1f){
		// Ped is close to camera, move up

		// Z Distance between player and close ped
		PedZDist = FindHeightAbovePlayer(Ped, Player);

		float DistScale = (2.1f - dist)/2.1f;
		if(cam->Mode == CCam::MODE_FOLLOWPED){
			GetOffsetOverClosePed(PedZDist, Offset, DistScale);
			if(Abs(CGeneral::GetRadianAngleBetweenPoints(CamToPed.x, CamToPed.y, CamToTarget.x, CamToTarget.y)) > HALFPI)
				Offset += 0.3f;
			cam->m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
			PedZDist = 0.0f;
		}else if(cam->Mode == CCam::MODE_FIGHT_CAM)
			cam->m_fPedBetweenCameraHeightOffset = PedZDist + 1.3f + 0.5f;
	}else
		cam->m_fPedBetweenCameraHeightOffset = 0.0f;
}

static void
NoteTrain(CCam *cam, CEntity *vehicle)
{
	if(((CVehicle*)vehicle)->IsTrain())
		cam->m_bTheHeightFixerVehicleIsATrain = true;
}

static void
RememberHighestCar(CCam *cam, CEntity *vehicle, bool &FoundCar, float &HighestCar)
{
	float height = vehicle->GetColModel()->boundingBox.GetSize().z;
	if(FoundCar){
		HighestCar = Max(HighestCar, height);
	}else{
		FoundCar = true;
		HighestCar = height;
	}
	NoteTrain(cam, vehicle);
}

static bool
IsCarAt(CCam *cam, const CVector &TestPoint, CColPoint &colPoint, CEntity *&vehicle)
{
	return CWorld::ProcessLineOfSight(cam->CamTargetEntity->GetPosition(), TestPoint, { &colPoint, &vehicle, false, true, false, false, false, false }) &&
	   vehicle->IsVehicle();
}

static void
RaiseCamForVehicles(CCam *cam, float DistOnGround, float BetaAngle, CColPoint &colPoint)
{
	bool FoundCar = false;
	CEntity *vehicle = nil;
	float TestDist = DistOnGround + 1.25f;
	float HighestCar = 0.0f;
	CVector TestBase = cam->CamTargetEntity->GetPosition();
	CVector TestPoint;
	TestBase.z -= 0.15f;

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle), Sin(BetaAngle), 0.0f);
	if(IsCarAt(cam, TestPoint, colPoint, vehicle)){
		float height = vehicle->GetColModel()->boundingBox.GetSize().z;
		FoundCar = true;
		HighestCar = height;
		NoteTrain(cam, vehicle);
	}

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle+DEGTORAD(28.0f)), Sin(BetaAngle+DEGTORAD(28.0f)), 0.0f);
	if(IsCarAt(cam, TestPoint, colPoint, vehicle)){
		RememberHighestCar(cam, vehicle, FoundCar, HighestCar);
	}

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle-DEGTORAD(28.0f)), Sin(BetaAngle-DEGTORAD(28.0f)), 0.0f);
	if(IsCarAt(cam, TestPoint, colPoint, vehicle)){
		RememberHighestCar(cam, vehicle, FoundCar, HighestCar);
	}

	if(FoundCar){
		cam->m_fDimensionOfHighestNearCar = HighestCar + 0.1f;
		if(cam->Mode == CCam::MODE_FIGHT_CAM)
			cam->m_fDimensionOfHighestNearCar += 0.75f;
	}else
		cam->m_fDimensionOfHighestNearCar = 0.0f;
}

static void
LimitRoadOffset(CCam *cam, const CColPoint &colPoint)
{
	if(IsOffRoadSurface(colPoint)){
		if(cam->m_fRoadOffSet > 1.4f)
			cam->m_fRoadOffSet = 1.4f;
	}else if(cam->Mode == CCam::MODE_FOLLOWPED){
		RaiseCamForZoom(cam);
	}
}

// How high the camera would be, and the road below or above it
struct HeightAboveRoad
{
	float z;
	float RoadZ;
	float MinHeightAboveRoad;
};

static void
KeepCamAboveRoad(CCam *cam, const HeightAboveRoad &height, bool &PreviouslyFailedRoadHeightCheck)
{
	if(height.z - height.RoadZ < height.MinHeightAboveRoad){
		cam->m_fRoadOffSet = height.RoadZ + height.MinHeightAboveRoad - height.z;
		PreviouslyFailedRoadHeightCheck = true;
	}else{
		if(cam->m_bCollisionChecksOn)
			PreviouslyFailedRoadHeightCheck = false;
		else
			cam->m_fRoadOffSet = 0.0f;
	}
}

// Where the camera is, seen from its target
struct WayToCam
{
	float DistOnGround;
	float BetaAngle;
};

static void
RaiseCamForRoad(CCam *cam, const WayToCam &way, CColPoint &colPoint, bool &PreviouslyFailedRoadHeightCheck)
{
	CVector TestPoint;
	CEntity *road;
	float GroundZ = 0.0f;
	bool FoundGround = false;
	float RoofZ = 0.0f;
	bool FoundRoof = false;
	static float MinHeightAboveRoad = 0.9f;

	TestPoint = cam->CamTargetEntity->GetPosition() - way.DistOnGround * CVector(Cos(way.BetaAngle), Sin(way.BetaAngle), 0.0f);
	cam->m_fRoadOffSet = 0.0f;

	if(CWorld::ProcessVerticalLine(TestPoint, -1000.0f, { &colPoint, &road, true, false, false, false, false, false }, nil)){
		FoundGround = true;
		GroundZ = colPoint.point.z;
	}
	// Move up if too close to ground
	if(FoundGround){
		KeepCamAboveRoad(cam, { TestPoint.z, GroundZ, MinHeightAboveRoad }, PreviouslyFailedRoadHeightCheck);
	}else{
		if(CWorld::ProcessVerticalLine(TestPoint, 1000.0f, { &colPoint, &road, true, false, false, false, false, false }, nil)){
			FoundRoof = true;
			RoofZ = colPoint.point.z;
		}
		if(FoundRoof){
			KeepCamAboveRoad(cam, { TestPoint.z, RoofZ, MinHeightAboveRoad }, PreviouslyFailedRoadHeightCheck);
		}
	}
}

// Which of the peds near the player is closest to the camera
struct PedClosestToCam
{
	int Index;
	bool Found;
	float Dist;
};

static void
RememberClosestPed(int i, const CVector &CamToPed, PedClosestToCam &closest)
{
	if(closest.Found){
		if(CamToPed.Magnitude2D() < closest.Dist){
			closest.Index = i;
			closest.Dist = CamToPed.Magnitude2D();
		}
	}else{
		closest.Found = true;
		closest.Index = i;
		closest.Dist = CamToPed.Magnitude2D();
	}
}

static void
RaiseCamForNearPeds(CCam *cam, CPed *Player, const CVector &CamToTarget, float ClosestPedDist)
{
	int i = 0;
	CVector CamToPed;
	float PedZDist;
	PedClosestToCam closest = { 0, false, ClosestPedDist };

	// Find ped closest to camera
	while(i < Player->m_numNearPeds){
		if(Player->m_nearPeds[i] && Player->m_nearPeds[i]->GetPedState() != PED_DEAD){
			CamToPed = Player->m_nearPeds[i]->GetPosition() - TheCamera.GetGameCamPosition();
			RememberClosestPed(i, CamToPed, closest);
		}
		i++;
	}

	if(closest.Found){
		RaiseCamForClosePed(cam, Player, closest.Index, CamToTarget);
	}else{
		PedZDist = 0.0f;
		cam->m_fPedBetweenCameraHeightOffset = 0.0f;
	}
}

static void
MoveCamUpForRoad(CCam *cam, const WayToCam &way, CColPoint &colPoint, bool &PreviouslyFailedRoadHeightCheck)
{
	bool Inside = false;
	bool OnRoad = IsOnRoadSurface(cam->CamTargetEntity);

	if(CCullZones::PlayerNoRain())
		Inside = true;

	if(ShouldCheckRoadHeight(cam, Inside, OnRoad, PreviouslyFailedRoadHeightCheck)){
		RaiseCamForRoad(cam, way, colPoint, PreviouslyFailedRoadHeightCheck);
	}
}

static bool
MovesUpForPeds(int16 Mode)
{
	return Mode == CCam::MODE_FOLLOWPED || Mode == CCam::MODE_FIGHT_CAM;
}

static bool
IsRaisedForRoadOnly(CCam *cam, bool PreviouslyFailedRoadHeightCheck)
{
	return PreviouslyFailedRoadHeightCheck && cam->m_fCloseInPedHeightOffset < 0.0001f;
}

static void
SetHeightsForBoat(CCam *cam)
{
	cam->m_fRoadOffSet = 0.0f;
	cam->m_fDimensionOfHighestNearCar = 1.0f;
	cam->m_fPedBetweenCameraHeightOffset = 0.0f;
}

static bool
LooksAtPed(CCam *cam)
{
	return cam->CamTargetEntity && cam->CamTargetEntity->IsPed();
}

static void
KeepInReach(float &DistOnGround)
{
	if(DistOnGround > 10.0f)
		DistOnGround = 10.0f;
}

void
CCam::ProcessSpecialHeightRoutines(void)
{
	bool StandingOnBoat = false;
	static bool PreviouslyFailedRoadHeightCheck = false;
	CVector CamToTarget;
	float DistOnGround, BetaAngle;
	CPed *Player;
	float PedZDist;
	CColPoint colPoint;

	CamToTarget = TheCamera.pTargetEntity->GetPosition() - TheCamera.GetGameCamPosition();
	DistOnGround = CamToTarget.Magnitude2D();
	BetaAngle = CGeneral::GetATanOfXY(CamToTarget.x, CamToTarget.y);
	m_bTheHeightFixerVehicleIsATrain = false;
	// CGeneral::GetATanOfXY(TheCamera.GetForward().x, TheCamera.GetForward().y);
	Player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;

	KeepInReach(DistOnGround);

	if(LooksAtPed(this)){
		if(IsPlayerOnBoat())
			StandingOnBoat = true;

		// Move up the camera if there is a ped close to it
		if(MovesUpForPeds(Mode)){
			RaiseCamForNearPeds(this, Player, CamToTarget, 0.0f);
		}else
			PedZDist = 0.0f;


		// Move camera up for vehicles in the way
		if(MovesUpForVehicles(this)){
			RaiseCamForVehicles(this, DistOnGround, BetaAngle, colPoint);
		}

		// Move up for road
		if(MovesUpForRoad(Mode)){
			MoveCamUpForRoad(this, { DistOnGround, BetaAngle }, colPoint, PreviouslyFailedRoadHeightCheck);
		}

		if(IsRaisedForRoadOnly(this, PreviouslyFailedRoadHeightCheck)){
			LimitRoadOffset(this, colPoint);
		}
	}

	if(StandingOnBoat)
		SetHeightsForBoat(this);
}
