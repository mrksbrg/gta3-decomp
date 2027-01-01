#include "common.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Train.h"
#include "Automobile.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "General.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "World.h"
#include "Garages.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "Renderer.h"
#include "MBlur.h"
#include "Text.h"
#include "Hud.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Frontend.h"
#include "SceneEdit.h"
#include "Pools.h"
#include "Debug.h"
#include "GenericGameStorage.h"
#include "MemoryCard.h"
#include "Camera.h"
#include "CameraShared.h"

// abbreviate a few things
#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)

bool bDidWeProcessAnyCinemaCam;

static bool
IsPlayerTakingCar(void)
{
	return PLAYER->GetPedState() == PED_ENTER_CAR ||
		PLAYER->GetPedState() == PED_CARJACK;
}

void
CCamera::SetCamPositionForFixedMode(const CVector &Source, const CVector &UpOffSet)
{
	m_vecFixedModeSource = Source;
	m_vecFixedModeUpOffSet = UpOffSet;
}

static bool
IsDrivingAway(const CVector &fwd, float maxDist)
{
	return fwd.Magnitude() > maxDist && DotProduct(FindPlayerSpeed(), fwd) > 0.0f;
}

static bool
HasNoWheelCam(CVehicle *veh)
{
	return veh->IsBoat() || veh->GetModelIndex() == MI_RHINO;
}

static bool
IsPlayerInBoat(void)
{
	return FindPlayerVehicle() && FindPlayerVehicle()->IsBoat();
}

static void
FindCamPosAheadOfPlayer(CVector &camPos, CVector &playerSpeed, float ahead, float aside)
{
	camPos = FindPlayerCoors();
	playerSpeed = FindPlayerSpeed();
	playerSpeed.z = 0.0f;
	playerSpeed.Normalise();
	camPos += ahead*playerSpeed;
	camPos += aside*CVector(playerSpeed.y, -playerSpeed.x, 0.0f);
}

static bool
IsOtherPoliceCar(CVehicle *veh)
{
	return veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer;
}

static void
WatchPlayerFrom(CCamera *camera, const CVector &camPos)
{
	camera->SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
	camera->TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
}

static bool
IsBehindPlayerSameWay(CVehicle *veh, float dx, float dy)
{
	return dx*FindPlayerVehicle()->GetForward().x + dy*FindPlayerVehicle()->GetForward().y < 0.0f &&
		veh->GetForward().x*FindPlayerVehicle()->GetForward().x + veh->GetForward().y*FindPlayerVehicle()->GetForward().y > 0.8f;
}

static void
PutCamAboveGround(CVector &camPos, float height)
{
	bool foundGround;
	float ground;

	ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
	if(foundGround)
		camPos.z = ground + height;
	else{
		ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + height;
	}
}

static void
FindCamPosAheadOfWalker(CVector &camPos, float ahead, float up)
{
	CVector playerSpeed;

	camPos = FindPlayerCoors();
	playerSpeed = FindPlayerSpeed();
	playerSpeed.z = 0.0f;
	playerSpeed.Normalise();
	camPos += ahead*playerSpeed;
	camPos += CVector(2.0f, 1.0f, up);
}

static bool
WatchPlayerIfInSight(CCamera *camera, const CVector &camPos)
{
	if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, { true, false, false, false, false, false, false }))
		return false;

	WatchPlayerFrom(camera, camPos);
	return true;
}

static bool
IsFollowingPlayerClosely(CVehicle *veh)
{
	float dx = veh->GetPosition().x - FindPlayerCoors().x;
	float dy = veh->GetPosition().y - FindPlayerCoors().y;
	float dist = (veh->GetPosition() - FindPlayerCoors()).Magnitude();
	if(dist < 30.0f){
		if(IsBehindPlayerSameWay(veh, dx, dy))
			return true;
	}
	return false;
}

static bool
WatchChaseBehindPoliceCar(CCamera *camera)
{
	CVehicle *veh;
	int i;

	i = CPools::GetVehiclePool()->GetSize();
	while(--i >= 0){
		veh = CPools::GetVehiclePool()->GetSlot(i);
		if(veh && IsOtherPoliceCar(veh)){
			if(IsFollowingPlayerClosely(veh)){
				camera->TakeControl(veh, CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
				return true;
			}
		}
	}
	return false;
}

static bool
WatchFromWheelOfPoliceCar(CCamera *camera, CVehicle *veh)
{
	CVector target;

	target = Multiply3x3(veh->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
	target += veh->GetPosition();
	if(!CWorld::GetIsLineOfSightClear(veh->GetPosition(), target, { true, false, false, false, false, false, false }))
		return false;
	camera->TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
	return true;
}

static bool
WatchChaseFromPoliceWheel(CCamera *camera)
{
	CVehicle *veh;
	int i;

	i = CPools::GetVehiclePool()->GetSize();
	while(--i >= 0){
		veh = CPools::GetVehiclePool()->GetSlot(i);
		if(!(veh && IsOtherPoliceCar(veh)))
			continue;
		if(IsFollowingPlayerClosely(veh)){
			return WatchFromWheelOfPoliceCar(camera, veh);
		}
	}
	return false;
}

static bool
WatchPlayerPassing(CCamera *camera, CVector &camPos, float height, float maxDist)
{
	CVector fwd;

	PutCamAboveGround(camPos, height);
	if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, { true, false, false, false, false, false, false }))
		return false;

	fwd = FindPlayerCoors() - camPos;
	fwd.z = 0.0f;
	// too far and driving away from cam
	if(IsDrivingAway(fwd, maxDist))
		return false;
	// too close
	if(fwd.Magnitude() < 1.6f)
		return true;

	WatchPlayerFrom(camera, camPos);
	return true;
}

static bool
IsNoChaseToWatch(void)
{
#ifdef FIX_BUGS
	if (CReplay::IsPlayingBack())
		return true;
#endif
	if(FindPlayerPed()->m_pWanted->GetWantedLevel() < 1)
		return true;
	if(FindPlayerVehicle() == nil)
		return true;
	if(IsPlayerInBoat())
		return true;
	return false;
}

static bool
WatchFromWheel(CCamera *camera)
{
	CVehicle *veh;
	CVector target;

	veh = FindPlayerVehicle();
	if(veh == nil || HasNoWheelCam(veh))
		return false;
	target = Multiply3x3(FindPlayerVehicle()->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
	target += FindPlayerVehicle()->GetPosition();
	if(!CWorld::GetIsLineOfSightClear(veh->GetPosition(), target, { true, false, false, false, false, false, false }))
		return false;
	camera->TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
	return true;
}

static bool
TryModeForWalker(CCamera *camera, int obbeMode, CVector &camPos)
{
	switch(obbeMode){
	case OBBE_9:
		FindCamPosAheadOfWalker(camPos, 15.0f, 0.0f);

		PutCamAboveGround(camPos, 0.5f);
		return WatchPlayerIfInSight(camera, camPos);
	case OBBE_10:
		FindCamPosAheadOfWalker(camPos, 5.0f, 0.5f);

		return WatchPlayerIfInSight(camera, camPos);
	case OBBE_11:
		FindCamPosAheadOfWalker(camPos, 20.0f, 20.0f);

		return WatchPlayerIfInSight(camera, camPos);
	case OBBE_12:
		FindCamPosAheadOfWalker(camPos, 5.0f, 10.5f);

		return WatchPlayerIfInSight(camera, camPos);
	case OBBE_13:
#ifdef FIX_BUGS
		camera->TakeControl(FindPlayerEntity(), CCam::MODE_TOP_DOWN_PED, JUMP_CUT, CAMCONTROL_OBBE);
#else
		camera->TakeControl(FindPlayerEntity(), CCam::MODE_TOPDOWN, JUMP_CUT, CAMCONTROL_OBBE);
#endif
		return true;
	default:
		return false;
	}
}

static bool
TryModeForChase(CCamera *camera, int obbeMode, CVector &camPos)
{
	switch(obbeMode){
	case OBBE_COPCAR:
		if(IsNoChaseToWatch())
			return false;
		return WatchChaseBehindPoliceCar(camera);
	case OBBE_COPCAR_WHEEL:
		if(IsNoChaseToWatch())
			return false;
		return WatchChaseFromPoliceWheel(camera);

	default:
		return TryModeForWalker(camera, obbeMode, camPos);
	}
}

static bool
TryModeAheadOfPlayer(CCamera *camera, int obbeMode, CVector &camPos, CVector &playerSpeed)
{
	switch(obbeMode){
	case OBBE_1:
		FindCamPosAheadOfPlayer(camPos, playerSpeed, 20.0f, 3.0f);
		if(IsPlayerInBoat())
			return false;

		return WatchPlayerPassing(camera, camPos, 1.5f, 20.0f);
	case OBBE_2:
		if(IsPlayerInBoat())
			return false;
		FindCamPosAheadOfPlayer(camPos, playerSpeed, 16.0f, 2.5f);

		return WatchPlayerPassing(camera, camPos, 0.5f, 19.0f);
	case OBBE_3:
		FindCamPosAheadOfPlayer(camPos, playerSpeed, 30.0f, 8.0f);

		return WatchPlayerIfInSight(camera, camPos);
	case OBBE_5:
		FindCamPosAheadOfPlayer(camPos, playerSpeed, 30.0f, 6.0f);

		PutCamAboveGround(camPos, 3.5f);
		return WatchPlayerIfInSight(camera, camPos);
	default:
		return TryModeForChase(camera, obbeMode, camPos);
	}
}

bool
CCamera::TryToStartNewCamMode(int obbeMode)
{
	CVector target, camPos, playerSpeed, fwd;

	if(obbeMode < 0)
		return true;
	switch(obbeMode){
	case OBBE_WHEEL:
		return WatchFromWheel(this);
	case OBBE_1STPERSON:
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_ONSTRING:
		TakeControl(FindPlayerEntity(), CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	default:
		return TryModeAheadOfPlayer(this, obbeMode, camPos, playerSpeed);
	}
}

int32 SequenceOfCams[16] = {
	OBBE_WHEEL, OBBE_COPCAR, OBBE_3, OBBE_1, OBBE_3, OBBE_COPCAR_WHEEL,
	OBBE_2, OBBE_3, OBBE_COPCAR_WHEEL, OBBE_COPCAR, OBBE_2, OBBE_3,
	OBBE_5, OBBE_3,
	OBBE_ONSTRING	// actually unused...
};

void
CCamera::ProcessObbeCinemaCameraCar(void)
{
	static int OldMode = -1;
	static int32 TimeForNext = 0;
	int i = 0;

	if(!bDidWeProcessAnyCinemaCam){
		OldMode = -1;
		CHud::SetHelpMessage(TheText.Get("CINCAM"), true);
	}

	if(!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfCams[OldMode], TimeForNext)){
		// This is very strange code...
		for(OldMode = (OldMode+1) % 14;
		    !TryToStartNewCamMode(SequenceOfCams[OldMode]) && i <= 14;
		    OldMode = (OldMode+1) % 14)
			i++;
		TimeForNext = CTimer::GetTimeInMilliseconds();
		if(i >= 14){
			OldMode = 14;
			TryToStartNewCamMode(SequenceOfCams[14]);
		}
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

int32 SequenceOfPedCams[5] = { OBBE_9, OBBE_10, OBBE_11, OBBE_12, OBBE_13 };

void
CCamera::ProcessObbeCinemaCameraPed(void)
{
	// static bool bObbePedProcessed = false;	// unused
	static int PedOldMode = -1;
	static int32 PedTimeForNext = 0;

	if(!bDidWeProcessAnyCinemaCam)
		PedOldMode = -1;

	if(!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfPedCams[PedOldMode], PedTimeForNext)){
		for(PedOldMode = (PedOldMode+1) % 5;
		    !TryToStartNewCamMode(SequenceOfPedCams[PedOldMode]);
		    PedOldMode = (PedOldMode+1) % 5);
		PedTimeForNext = CTimer::GetTimeInMilliseconds();
	}
	bDidWeProcessAnyCinemaCam = true;
}

void
CCamera::DontProcessObbeCinemaCamera(void)
{
	bDidWeProcessAnyCinemaCam = false;
}
