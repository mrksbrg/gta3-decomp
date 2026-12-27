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

static bool
IsOffRoadSurface(const CColPoint &colPoint)
{
	return colPoint.surfaceB != SURFACE_TARMAC &&
		colPoint.surfaceB != SURFACE_GRASS &&
		colPoint.surfaceB != SURFACE_GRAVEL &&
		colPoint.surfaceB != SURFACE_MUD_DRY &&
		colPoint.surfaceB != SURFACE_STEEP_CLIFF;
}

static bool
ShouldCheckRoadHeight(CCam *cam, bool Inside, bool OnRoad, bool PreviouslyFailedRoadHeightCheck)
{
	return (cam->m_bCollisionChecksOn || PreviouslyFailedRoadHeightCheck || OnRoad) &&
		cam->m_fCloseInPedHeightOffset < 0.0001f && !Inside;
}

static bool
IsOnRoadSurface(CEntity *target)
{
	bool OnRoad = false;
	switch(((CPhysical*)target)->m_nSurfaceTouched)
	case SURFACE_GRASS:
	case SURFACE_GRAVEL:
	case SURFACE_MUD_DRY:
	case SURFACE_THICK_METAL_PLATE:
	case SURFACE_RUBBER:
	case SURFACE_STEEP_CLIFF:
		OnRoad = true;
	return OnRoad;
}

static void
RaiseCamForZoom(CCam *cam)
{
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1)
		cam->m_fRoadOffSet += 0.2f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_2)
		cam->m_fRoadOffSet += 0.5f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_3)
		cam->m_fRoadOffSet += 0.95f;
}

static float
FindHeightAbovePlayer(CPed *Ped, CPed *Player)
{
	float PedZDist = 0.0f;
	if(Ped->bIsStanding)
		PedZDist = Ped->GetPosition().z - Player->GetPosition().z;
	// Ignore if too distant
	if(PedZDist > 1.2f || PedZDist < -1.2f)
		PedZDist = 0.0f;
	return PedZDist;
}

static bool
IsPlayerOnBoat(void)
{
	return FindPlayerPed()->m_pCurSurface && FindPlayerPed()->m_pCurSurface->IsVehicle() &&
	       ((CVehicle*)FindPlayerPed()->m_pCurSurface)->IsBoat();
}

static bool
MovesUpForVehicles(CCam *cam)
{
	return cam->m_bCollisionChecksOn && (cam->Mode == CCam::MODE_FOLLOWPED || cam->Mode == CCam::MODE_FIGHT_CAM);
}

static bool
MovesUpForRoad(int mode)
{
	return mode == CCam::MODE_FOLLOWPED || mode == CCam::MODE_FIGHT_CAM ||
	       mode == CCam::MODE_SYPHON || mode == CCam::MODE_SYPHON_CRIM_IN_FRONT || mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
}

static void
GetOffsetOverClosePed(float PedZDist, float &Offset, float DistScale)
{
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1)
		Offset = 0.45f*DistScale + PedZDist;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_2)
		Offset = 0.35f*DistScale + PedZDist;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_3)
		Offset = 0.25f*DistScale + PedZDist;
}

static void
NoteHeightOfCar(float height, bool &FoundCar, float &HighestCar)
{
	if(FoundCar){
		HighestCar = Max(HighestCar, height);
	}else{
		FoundCar = true;
		HighestCar = height;
	}
}

static void
RaiseCamOverCars(CCam *cam, float DistOnGround, float BetaAngle, CColPoint &colPoint)
{
	bool FoundCar = false;
	CEntity *vehicle = nil;
	float TestDist = DistOnGround + 1.25f;
	float HighestCar = 0.0f;
	CVector TestBase = cam->CamTargetEntity->GetPosition();
	CVector TestPoint;
	TestBase.z -= 0.15f;

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle), Sin(BetaAngle), 0.0f);
	if(CWorld::ProcessLineOfSight(cam->CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true, false, false, false, false) &&
	   vehicle->IsVehicle()){
		float height = vehicle->GetColModel()->boundingBox.GetSize().z;
		FoundCar = true;
		HighestCar = height;
		if(((CVehicle*)vehicle)->IsTrain())
			cam->m_bTheHeightFixerVehicleIsATrain = true;
	}

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle+DEGTORAD(28.0f)), Sin(BetaAngle+DEGTORAD(28.0f)), 0.0f);
	if(CWorld::ProcessLineOfSight(cam->CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true, false, false, false, false) &&
	   vehicle->IsVehicle()){
		float height = vehicle->GetColModel()->boundingBox.GetSize().z;
		NoteHeightOfCar(height, FoundCar, HighestCar);
		if(((CVehicle*)vehicle)->IsTrain())
			cam->m_bTheHeightFixerVehicleIsATrain = true;
	}

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle-DEGTORAD(28.0f)), Sin(BetaAngle-DEGTORAD(28.0f)), 0.0f);
	if(CWorld::ProcessLineOfSight(cam->CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true, false, false, false, false) &&
	   vehicle->IsVehicle()){
		float height = vehicle->GetColModel()->boundingBox.GetSize().z;
		NoteHeightOfCar(height, FoundCar, HighestCar);
		if(((CVehicle*)vehicle)->IsTrain())
			cam->m_bTheHeightFixerVehicleIsATrain = true;
	}

	if(FoundCar){
		cam->m_fDimensionOfHighestNearCar = HighestCar + 0.1f;
		if(cam->Mode == CCam::MODE_FIGHT_CAM)
			cam->m_fDimensionOfHighestNearCar += 0.75f;
	}else
		cam->m_fDimensionOfHighestNearCar = 0.0f;
}

static void
LimitRoadOffset(CCam *cam, CColPoint &colPoint)
{
	if(IsOffRoadSurface(colPoint)){
		if(cam->m_fRoadOffSet > 1.4f)
			cam->m_fRoadOffSet = 1.4f;
	}else{
		if(cam->Mode == CCam::MODE_FOLLOWPED){
			RaiseCamForZoom(cam);
		}
	}
}

void
CCam::ProcessSpecialHeightRoutines(void)
{
	int i = 0;
	bool StandingOnBoat = false;
	static bool PreviouslyFailedRoadHeightCheck = false;
	CVector CamToTarget, CamToPed;
	float DistOnGround, BetaAngle;
	CPed *Player;
	int ClosestPed = 0;
	bool FoundPed = false;
	float ClosestPedDist, PedZDist;
	CColPoint colPoint;

	CamToTarget = TheCamera.pTargetEntity->GetPosition() - TheCamera.GetGameCamPosition();
	DistOnGround = CamToTarget.Magnitude2D();
	BetaAngle = CGeneral::GetATanOfXY(CamToTarget.x, CamToTarget.y);
	m_bTheHeightFixerVehicleIsATrain = false;
	ClosestPedDist = 0.0f;
	// CGeneral::GetATanOfXY(TheCamera.GetForward().x, TheCamera.GetForward().y);
	Player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;

	if(DistOnGround > 10.0f)
		DistOnGround = 10.0f;

	if(CamTargetEntity && CamTargetEntity->IsPed()){
		if(IsPlayerOnBoat())
			StandingOnBoat = true;

		// Move up the camera if there is a ped close to it
		if(Mode == MODE_FOLLOWPED || Mode == MODE_FIGHT_CAM){
			// Find ped closest to camera
			while(i < Player->m_numNearPeds){
				if(Player->m_nearPeds[i] && Player->m_nearPeds[i]->GetPedState() != PED_DEAD){
					CamToPed = Player->m_nearPeds[i]->GetPosition() - TheCamera.GetGameCamPosition();
					if(FoundPed){
						if(CamToPed.Magnitude2D() < ClosestPedDist){
							ClosestPed = i;
							ClosestPedDist = CamToPed.Magnitude2D();
						}
					}else{
						FoundPed = true;
						ClosestPed = i;
						ClosestPedDist = CamToPed.Magnitude2D();
					}
				}
				i++;
			}

			if(FoundPed){
				float Offset = 0.0f;
				CPed *Ped = Player->m_nearPeds[ClosestPed];
				CamToPed = Ped->GetPosition() - TheCamera.GetGameCamPosition();
				PedZDist = 0.0f;
				float dist = CamToPed.Magnitude2D();	// should be same as ClosestPedDist
				if(dist < 2.1f){
					// Ped is close to camera, move up

					// Z Distance between player and close ped
					PedZDist = FindHeightAbovePlayer(Ped, Player);

					float DistScale = (2.1f - dist)/2.1f;
					if(Mode == MODE_FOLLOWPED){
						GetOffsetOverClosePed(PedZDist, Offset, DistScale);
						if(Abs(CGeneral::GetRadianAngleBetweenPoints(CamToPed.x, CamToPed.y, CamToTarget.x, CamToTarget.y)) > HALFPI)
							Offset += 0.3f;
						m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
						PedZDist = 0.0f;
					}else if(Mode == MODE_FIGHT_CAM)
						m_fPedBetweenCameraHeightOffset = PedZDist + 1.3f + 0.5f;
				}else
					m_fPedBetweenCameraHeightOffset = 0.0f;
			}else{
				PedZDist = 0.0f;
				m_fPedBetweenCameraHeightOffset = 0.0f;
			}
		}else
			PedZDist = 0.0f;


		// Move camera up for vehicles in the way
		if(MovesUpForVehicles(this)){
			RaiseCamOverCars(this, DistOnGround, BetaAngle, colPoint);
		}

		// Move up for road
		if(MovesUpForRoad(Mode)){
			bool Inside = false;
			bool OnRoad = IsOnRoadSurface(CamTargetEntity);

			if(CCullZones::PlayerNoRain())
				Inside = true;

			if(ShouldCheckRoadHeight(this, Inside, OnRoad, PreviouslyFailedRoadHeightCheck)){
				CVector TestPoint;
				CEntity *road;
				float GroundZ = 0.0f;
				bool FoundGround = false;
				float RoofZ = 0.0f;
				bool FoundRoof = false;
				static float MinHeightAboveRoad = 0.9f;

				TestPoint = CamTargetEntity->GetPosition() - DistOnGround * CVector(Cos(BetaAngle), Sin(BetaAngle), 0.0f);
				m_fRoadOffSet = 0.0f;

				if(CWorld::ProcessVerticalLine(TestPoint, -1000.0f, colPoint, road, true, false, false, false, false, false, nil)){
					FoundGround = true;
					GroundZ = colPoint.point.z;
				}
				// Move up if too close to ground
				if(FoundGround){
					if(TestPoint.z - GroundZ < MinHeightAboveRoad){
						m_fRoadOffSet = GroundZ + MinHeightAboveRoad - TestPoint.z;
						PreviouslyFailedRoadHeightCheck = true;
					}else{
						if(m_bCollisionChecksOn)
							PreviouslyFailedRoadHeightCheck = false;
						else
							m_fRoadOffSet = 0.0f;
					}
				}else{
					if(CWorld::ProcessVerticalLine(TestPoint, 1000.0f, colPoint, road, true, false, false, false, false, false, nil)){
						FoundRoof = true;
						RoofZ = colPoint.point.z;
					}
					if(FoundRoof){
						if(TestPoint.z - RoofZ < MinHeightAboveRoad){
							m_fRoadOffSet = RoofZ + MinHeightAboveRoad - TestPoint.z;
							PreviouslyFailedRoadHeightCheck = true;
						}else{
							if(m_bCollisionChecksOn)
								PreviouslyFailedRoadHeightCheck = false;
							else
								m_fRoadOffSet = 0.0f;
						}
					}
				}
			}
		}

		if(PreviouslyFailedRoadHeightCheck && m_fCloseInPedHeightOffset < 0.0001f){
			LimitRoadOffset(this, colPoint);
		}
	}

	if(StandingOnBoat){
		m_fRoadOffSet = 0.0f;
		m_fDimensionOfHighestNearCar = 1.0f;
		m_fPedBetweenCameraHeightOffset = 0.0f;
	}
}
