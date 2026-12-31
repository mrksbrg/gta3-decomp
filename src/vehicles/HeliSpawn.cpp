#include "common.h"
#include "main.h"
#include "General.h"
#include "Darkel.h"
#include "Stats.h"
#include "SurfaceTable.h"
#include "ModelIndices.h"
#include "Streaming.h"
#include "Camera.h"
#include "VisibilityPlugins.h"
#include "ZoneCull.h"
#include "Particle.h"
#include "Shadows.h"
#include "Coronas.h"
#include "Explosion.h"
#include "Timecycle.h"
#include "TempColModels.h"
#include "World.h"
#include "WaterLevel.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Object.h"
#include "HandlingMgr.h"
#include "Heli.h"
#include "Replay.h"
#include "HeliShared.h"
#include "HeliSpawn.h"

void
CHeli::InitHelis(void)
{
	int i;

	NumRandomHelis = 0;
	TestForNewRandomHelisTimer = 0;
	NumScriptHelis = 0;
	CatalinaHeliOn = false;
	ScriptHeliOn = false;
	for(i = 0; i < NUM_HELIS; i++)
		pHelis[i] = nil;

#if GTA_VERSION >= GTA3_PS2_160
	((CVehicleModelInfo*)CModelInfo::GetModelInfo(MI_ESCAPE))->SetColModel(&CTempColModels::ms_colModelPed1);
	((CVehicleModelInfo*)CModelInfo::GetModelInfo(MI_CHOPPER))->SetColModel(&CTempColModels::ms_colModelPed1);
#endif
}

static bool
IsOutsideMap(const CVector &heliPos)
{
	return heliPos.x < -2000.0f || heliPos.x > 2000.0f || heliPos.y < -2000.0f || heliPos.y > 2000.0f;
}

static int
FindFreeHeliId()
{
	int i;
	int id = -1;
	bool found = false;
	while(!found){
		id++;
		found = true;
		for(i = 0; i < 4; i++)
			if(CHeli::pHelis[i] && CHeli::pHelis[i]->m_nHeliId == id)
				found = false;
	}

	return id;
}

CHeli*
CHeli::GenerateHeli(bool catalina)
{
	CHeli *heli;
	CVector heliPos;

#if GTA_VERSION < GTA3_PS2_160
	if(catalina)
		((CVehicleModelInfo*)CModelInfo::GetModelInfo(MI_ESCAPE))->SetColModel(&CTempColModels::ms_colModelPed1);
	else
		((CVehicleModelInfo*)CModelInfo::GetModelInfo(MI_CHOPPER))->SetColModel(&CTempColModels::ms_colModelPed1);
#endif

	if(catalina)
		heli = new CHeli(MI_ESCAPE, PERMANENT_VEHICLE);
	else
		heli = new CHeli(MI_CHOPPER, PERMANENT_VEHICLE);

	if(catalina)
		heliPos = CVector(-224.0f, 201.0f, 83.0f);
	else{
		heliPos = FindPlayerCoors();
		float angle = (float)(CGeneral::GetRandomNumber() & 0xFF)/0x100 * 6.28f;
		heliPos.x += 250.0f*Sin(angle);
		heliPos.y += 250.0f*Cos(angle);
		if(IsOutsideMap(heliPos)){
			heliPos = FindPlayerCoors();
			heliPos.x -= 250.0f*Sin(angle);
			heliPos.y -= 250.0f*Cos(angle);
		}
		heliPos.z += 50.0f;
	}
	heli->GetMatrix().SetTranslate(heliPos);
	if(catalina)
		heli->GetMatrix().SetRotateZOnly(DEGTORAD(270.0f));	// game actually uses 3.14 here

	heli->SetStatus(STATUS_ABANDONED);
	heli->bIsLocked = true;

	int id = FindFreeHeliId();
	heli->m_nHeliId = id;

	CWorld::Add(heli);

	return heli;
}

static void
LoadAndAddHeli(const MissionHeli &heli)
{
	if(CStreaming::HasModelLoaded(heli.model) && CHeli::pHelis[heli.i] == nil){
		CHeli::pHelis[heli.i] = CHeli::GenerateHeli(heli.catalina);
		CHeli::pHelis[heli.i]->m_heliType = heli.type;
	}else
		CStreaming::RequestModel(heli.model, heli.flags);
}

void
UpdateHeliOfMission(bool isOn, const MissionHeli &heli)
{
	if(isOn){
		LoadAndAddHeli(heli);
	}else{
		if(CHeli::pHelis[heli.i])
			CHeli::pHelis[heli.i]->m_heliStatus = HELI_STATUS_FLY_AWAY;
	}
}

static void
SpawnPoliceHeli(void)
{
	CHeli::NumRandomHelis++;
	CHeli *heli = CHeli::GenerateHeli(false);
	heli->m_heliType = HELI_TYPE_RANDOM;
	if(CHeli::pHelis[HELI_RANDOM0] == nil)
		CHeli::pHelis[HELI_RANDOM0] = heli;
	else if(CHeli::pHelis[HELI_RANDOM1] == nil)
		CHeli::pHelis[HELI_RANDOM1] = heli;
	else
		assert(0 && "too many helis");
}

void
SpawnRequiredHelis(int numHelisRequired)
{
	if(CStreaming::HasModelLoaded(MI_CHOPPER) && CTimer::GetTimeInMilliseconds() > CHeli::TestForNewRandomHelisTimer){
		// Spawn a police heli
		CHeli::TestForNewRandomHelisTimer = CTimer::GetTimeInMilliseconds() + 15000;
		if(CHeli::NumRandomHelis < numHelisRequired){
			SpawnPoliceHeli();
		}
	}
}
