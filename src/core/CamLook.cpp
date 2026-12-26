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
IsStringOrBoatCam(CCam *cam)
{
	return (cam->Mode == CCam::MODE_CAM_ON_A_STRING || cam->Mode == CCam::MODE_BEHINDBOAT) && cam->CamTargetEntity->IsVehicle();
}

static void
LookBehindPed(CCam *cam, const CVector &TargetCoors)
{
	float Angle;
	CVector TestCoors;
	CColPoint colPoint;
	CEntity *entity;

	Angle = CGeneral::GetATanOfXY(cam->Source.x - TargetCoors.x, cam->Source.y - TargetCoors.y) + PI;
	cam->Source.x = 4.5f*Cos(Angle) + TargetCoors.x;
	cam->Source.y = 4.5f*Sin(Angle) + TargetCoors.y;
	cam->Source.z = 1.15f + TargetCoors.z;
	TestCoors = TargetCoors;
	TestCoors.z = cam->Source.z;
	if(CWorld::ProcessLineOfSight(TestCoors, cam->Source, colPoint, entity, true, true, false, true, false, true, true)){
		cam->Source.x = colPoint.point.x;
		cam->Source.y = colPoint.point.y;
		if((TargetCoors - cam->Source).Magnitude2D() < 1.15f)
			RwCameraSetNearClipPlane(Scene.camera, 0.05f);
	}
	cam->Front = TargetCoors - cam->Source;
	cam->GetVectorsReadyForRW();
}

static void
LookBehindFromCar(CCam *cam)
{
	cam->LookingBehind = true;
	RwCameraSetNearClipPlane(Scene.camera, 0.25f);
	cam->Front = cam->CamTargetEntity->GetForward();
	cam->Front.Normalise();
	if(((CVehicle*)cam->CamTargetEntity)->IsBoat())
		cam->Source.z -= 0.5f;
	cam->Source += 0.25f*cam->Front;
	cam->Front = -cam->Front;
#ifdef FIX_BUGS
	// not sure if this is a bug...
	cam->GetVectorsReadyForRW();
#endif
}

static void
NoteIfCamWasInFront(CCam *cam, float DeltaBeta)
{
	while(DeltaBeta >= PI) DeltaBeta -= 2*PI;
	while(DeltaBeta < -PI) DeltaBeta += 2*PI;
	if(cam->DirectionWasLooking != LOOKING_BEHIND)
		cam->LookBehindCamWasInFront = DeltaBeta <= -HALFPI || DeltaBeta >= HALFPI;
}

void
CCam::LookBehind(void)
{
	float Dist, DeltaBeta, TargetOrientation;
	CVector TargetCoors, TargetFwd;
	CColPoint colPoint;
	CEntity *entity;

	TargetCoors = CamTargetEntity->GetPosition();
	Front = CamTargetEntity->GetPosition() - Source;

	if(IsStringOrBoatCam(this)){
		LookingBehind = true;
		Dist = Mode == MODE_CAM_ON_A_STRING ? CA_MAX_DISTANCE : 15.5f;
		TargetFwd = CamTargetEntity->GetForward();
		TargetFwd.Normalise();
		TargetOrientation = CGeneral::GetATanOfXY(TargetFwd.x, TargetFwd.y);
		DeltaBeta = TargetOrientation - Beta;
		NoteIfCamWasInFront(this, DeltaBeta);
		if(LookBehindCamWasInFront)
			TargetOrientation += PI;
		Source.x = Dist*Cos(TargetOrientation) + TargetCoors.x;
		Source.y = Dist*Sin(TargetOrientation) + TargetCoors.y;
		Source.z -= 1.0f;
		if(CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, true, false, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);
			Source = colPoint.point;
		}
		Source.z += 1.0f;
		Front = CamTargetEntity->GetPosition() - Source;
		GetVectorsReadyForRW();
	}
	if(Mode == MODE_1STPERSON && CamTargetEntity->IsVehicle())
		LookBehindFromCar(this);
	if(CamTargetEntity->IsPed())
		LookBehindPed(this, TargetCoors);
}

static void
LookAheadFromCar(CCam *cam)
{
	RwCameraSetNearClipPlane(Scene.camera, 0.25f);
	if(((CVehicle*)cam->CamTargetEntity)->IsBoat())
		cam->Source.z -= 0.5f;

	cam->Up = cam->CamTargetEntity->GetUp();
	cam->Up.Normalise();
	cam->Front = cam->CamTargetEntity->GetForward();
	cam->Front.Normalise();
}

static void
LookLeftFromCar(CCam *cam)
{
	cam->LookingLeft = true;
	LookAheadFromCar(cam);
	cam->Front = -CrossProduct(cam->Front, cam->Up);
	cam->Front.Normalise();
}

void
CCam::LookLeft(void)
{
	float Dist, TargetOrientation;
	CVector TargetCoors, TargetFwd;
	CColPoint colPoint;
	CEntity *entity;

	if(IsStringOrBoatCam(this)){
		LookingLeft = true;
		TargetCoors = CamTargetEntity->GetPosition();
		Front = CamTargetEntity->GetPosition() - Source;
		Dist = Mode == MODE_CAM_ON_A_STRING ? CA_MAX_DISTANCE : 9.0f;
		TargetFwd = CamTargetEntity->GetForward();
		TargetFwd.Normalise();
		TargetOrientation = CGeneral::GetATanOfXY(TargetFwd.x, TargetFwd.y);
		Source.x = Dist*Cos(TargetOrientation - HALFPI) + TargetCoors.x;
		Source.y = Dist*Sin(TargetOrientation - HALFPI) + TargetCoors.y;
		Source.z -= 1.0f;
		if(CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, true, false, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			Source = colPoint.point;
		}
		Source.z += 1.0f;
		Front = CamTargetEntity->GetPosition() - Source;
		Front.z += 1.1f;
		if(Mode == MODE_BEHINDBOAT)
			Front.z += 1.2f;
		GetVectorsReadyForRW();
	}
	if(Mode == MODE_1STPERSON && CamTargetEntity->IsVehicle()){
		LookLeftFromCar(this);
#ifdef FIX_BUGS
		// not sure if this is a bug...
		GetVectorsReadyForRW();
#endif
	}
}

static void
LookRightFromCar(CCam *cam)
{
	cam->LookingRight = true;
	LookAheadFromCar(cam);
	cam->Front = CrossProduct(cam->Front, cam->Up);
	cam->Front.Normalise();
#ifdef FIX_BUGS
	// not sure if this is a bug...
	cam->GetVectorsReadyForRW();
#endif
}

void
CCam::LookRight(void)
{
	float Dist, TargetOrientation;
	CVector TargetCoors, TargetFwd;
	CColPoint colPoint;
	CEntity *entity;

	if(IsStringOrBoatCam(this)){
		LookingRight = true;
		TargetCoors = CamTargetEntity->GetPosition();
		Front = CamTargetEntity->GetPosition() - Source;
		Dist = Mode == MODE_CAM_ON_A_STRING ? CA_MAX_DISTANCE : 9.0f;
		TargetFwd = CamTargetEntity->GetForward();
		TargetFwd.Normalise();
		TargetOrientation = CGeneral::GetATanOfXY(TargetFwd.x, TargetFwd.y);
		Source.x = Dist*Cos(TargetOrientation + HALFPI) + TargetCoors.x;
		Source.y = Dist*Sin(TargetOrientation + HALFPI) + TargetCoors.y;
		Source.z -= 1.0f;
		if(CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, true, false, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			Source = colPoint.point;
		}
		Source.z += 1.0f;
		Front = CamTargetEntity->GetPosition() - Source;
		Front.z += 1.1f;
		if(Mode == MODE_BEHINDBOAT)
			Front.z += 1.2f;
		GetVectorsReadyForRW();
	}
	if(Mode == MODE_1STPERSON && CamTargetEntity->IsVehicle()){
		LookRightFromCar(this);
	}
}

static bool
IsNearPedAlive(CPed *Player, int i)
{
	return Player->m_nearPeds[i] && Player->m_nearPeds[i]->GetPedState() != PED_DEAD;
}

static void
ClipClosePed(float fDist)
{
	float Near = DEFAULT_NEAR - (1.25f - fDist);
	if(Near < 0.05f)
		Near = 0.05f;
	RwCameraSetNearClipPlane(Scene.camera, Near);
}

static void
ClipIfPedInView(CPed *Player, int ped, float FwdAngle)
{
	float PedAngle, DeltaAngle, fDist;
	CVector vDist;

	vDist = Player->m_nearPeds[ped]->GetPosition() - TheCamera.GetGameCamPosition();
	PedAngle = CGeneral::GetATanOfXY(vDist.x, vDist.y);
	DeltaAngle = FwdAngle - PedAngle;
	while(DeltaAngle >= PI) DeltaAngle -= 2*PI;
	while(DeltaAngle < -PI) DeltaAngle += 2*PI;
	if(Abs(DeltaAngle) < HALFPI){
		fDist = vDist.Magnitude2D();
		if(fDist < 1.25f){
			ClipClosePed(fDist);
		}
	}
}

void
CCam::ClipIfPedInFrontOfPlayer(void)
{
	float FwdAngle;
	CPed *Player;
	bool found = false;
	int ped = 0;

	// unused: TheCamera.pTargetEntity->GetPosition() - TheCamera.GetGameCamPosition();

	FwdAngle = CGeneral::GetATanOfXY(TheCamera.GetForward().x, TheCamera.GetForward().y);
	Player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	while(ped < Player->m_numNearPeds && !found)
		if(IsNearPedAlive(Player, ped))
			found = true;
		else
			ped++;
	if(found){
		ClipIfPedInView(Player, ped, FwdAngle);
	}
}
