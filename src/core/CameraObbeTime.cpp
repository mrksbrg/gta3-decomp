#include "common.h"
#include "Replay.h"
#include "Camera.h"
#include "CameraShared.h"

static bool
IsDrivingAway(const CVector &fwd, float maxDist)
{
	return fwd.Magnitude() > maxDist && DotProduct(FindPlayerSpeed(), fwd) > 0.0f;
}

// On the ground, from the fixed place of the camera
static CVector
FindWayToPlayer(CCamera *camera)
{
	CVector fwd;

	fwd = FindPlayerCoors() - camera->m_vecFixedModeSource;
	fwd.z = 0.0f;
	return fwd;
}

static void
SetNearClipNearSource(CCamera *camera, CVector &fwd)
{
	fwd = FindWayToPlayer(camera);

	if(fwd.Magnitude() < 2.0f)
		// very close, fix near clip
		camera->SetNearClipScript(Max(fwd.Magnitude()*0.5f, 0.05f));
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

static bool
HasLostPlayer(CCamera *camera, float maxDist)
{
	CVector fwd;

	if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camera->m_vecFixedModeSource, { true, false, false, false, false, false, false }))
		return true;

	fwd = FindWayToPlayer(camera);

	// too far and driving away from cam
	if(IsDrivingAway(fwd, maxDist))
		return true;
	return false;
}

static bool
IsOutOfReach(const CVector &fwd, float maxDist)
{
	// too far and driving away from cam
	if(IsDrivingAway(fwd, maxDist))
		return true;
	// too close
	if(fwd.Magnitude() < 1.6f)
		return true;
	return false;
}

static bool
IsTargetHidden(CCamera *camera)
{
	return !CWorld::GetIsLineOfSightClear(camera->pTargetEntity->GetPosition(), camera->Cams[camera->ActiveCam].Source, { true, false, false, false, false, false, false });
}

static bool
IsWheelCamOver(CCamera *camera, uint32 t)
{
	CVehicle *veh;

	veh = FindPlayerVehicle();
	if(veh){
		if(HasNoWheelCam(veh))
			return true;
		if(IsTargetHidden(camera))
			return true;
	}
	if(CTimer::GetTimeInMilliseconds() > t+5000)
		return true;
	camera->SetNearClipScript(0.6f);
	return false;
}

static bool
IsFixedViewBlocked(CCamera *camera)
{
	if(IsPlayerInBoat())
		return true;
	if(!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camera->m_vecFixedModeSource, { true, false, false, false, false, false, false }))
		return true;
	return false;
}

static bool
IsPoliceWheelCamOver(CCamera *camera, uint32 t)
{
	if(IsPlayerInBoat())
		return true;
	if(IsTargetHidden(camera))
		return true;
	if(CTimer::GetTimeInMilliseconds() > t+1000)
		return true;
	camera->SetNearClipScript(0.6f);
	return false;
}

static bool
IsCopCarCamOver(uint32 t)
{
	return CTimer::GetTimeInMilliseconds() > t+2000 && !FindPlayerVehicle()->GetIsOnScreen();
}

static bool
IsTimeToLeaveWalker(CCamera *camera, int32 obbeMode, uint32 t)
{
	switch(obbeMode){
	// Ped modes
	case OBBE_9:
		return HasLostPlayer(camera, 20.0f);
	case OBBE_10:
		return HasLostPlayer(camera, 8.0f);
	case OBBE_11:
		return HasLostPlayer(camera, 25.0f);
	case OBBE_12:
		return HasLostPlayer(camera, 8.0f);
	case OBBE_13:
		return CTimer::GetTimeInMilliseconds() > t+5000;
	default:
		return false;
	}
}

static bool
IsTimeToLeaveChase(CCamera *camera, int32 obbeMode, uint32 t)
{
	switch(obbeMode){
	case OBBE_COPCAR:
		return IsCopCarCamOver(t);
	case OBBE_COPCAR_WHEEL:
		return IsPoliceWheelCamOver(camera, t);

	default:
		return IsTimeToLeaveWalker(camera, obbeMode, t);
	}
}

static bool
IsTimeToLeaveDriver(CCamera *camera, int32 obbeMode, uint32 t)
{
	switch(obbeMode){
	case OBBE_3:
		return HasLostPlayer(camera, 28.0f);
	case OBBE_1STPERSON:
		return CTimer::GetTimeInMilliseconds() > t+3000;
	case OBBE_5:
		if(IsPlayerInBoat())
			return true;
		return HasLostPlayer(camera, 28.0f);
	case OBBE_ONSTRING:
		return CTimer::GetTimeInMilliseconds() > t+3000;
	default:
		return IsTimeToLeaveChase(camera, obbeMode, t);
	}
}

bool
CCamera::IsItTimeForNewcam(int32 obbeMode, int32 time)
{
	uint32 t = time;	// no annoying compiler warnings
	CVector fwd;

	if(obbeMode < 0)
		return true;
	switch(obbeMode){
	case OBBE_WHEEL:
		return IsWheelCamOver(this, t);
	case OBBE_1:
		if(IsFixedViewBlocked(this))
			return true;

		fwd = FindWayToPlayer(this);

		return IsOutOfReach(fwd, 20.0f);
	case OBBE_2:
		if(IsFixedViewBlocked(this))
			return true;

		SetNearClipNearSource(this, fwd);
		return IsOutOfReach(fwd, 19.0f);
	default:
		return IsTimeToLeaveDriver(this, obbeMode, t);
	}
}
