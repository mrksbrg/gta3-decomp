#include "common.h"
#include "Game.h"
#include "General.h"
#include "World.h"
#include "Population.h"
#include "CopPed.h"
#include "Wanted.h"
#include "FileMgr.h"
#include "Gangs.h"
#include "ModelIndices.h"
#include "Zones.h"
#include "CivilianPed.h"
#include "EmergencyPed.h"
#include "Replay.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "CarCtrl.h"
#include "IniFile.h"
#include "VisibilityPlugins.h"
#include "PedPlacement.h"
#include "DummyObject.h"
#include "Script.h"
#include "Shadows.h"
#include "Bike.h"

#define MIN_CREATION_DIST		40.0f // not for start of the game (look at the GeneratePedsAtStartOfGame)
#define CREATION_RANGE			10.0f // added over the MIN_CREATION_DIST.
#define OFFSCREEN_CREATION_MULT	0.5f
#define PED_REMOVE_DIST			(MIN_CREATION_DIST + CREATION_RANGE + 1.0f)
#define PED_REMOVE_DIST_SPECIAL	(MIN_CREATION_DIST + CREATION_RANGE + 15.0f) // for peds with bCullExtraFarAway flag

static bool
HasExpired(CObject *obj)
{
	return obj->ObjectCreatedBy == TEMP_OBJECT && CTimer::GetTimeInMilliseconds() > obj->m_nEndOfLifeTime;
}

static void
DeleteObject(CObject *obj)
{
	CWorld::Remove(obj);
	delete obj;
}

static void
RemoveOldTempObject(CObject *obj)
{
	if (HasExpired(obj)) {
		DeleteObject(obj);
	}
}

static bool
IsNearPlayer(CObject *obj, const CVector &playerPos)
{
	return (obj->GetPosition() - playerPos).Magnitude() <= 80.0f ||
		(obj->m_objectMatrix.GetPosition() - playerPos).Magnitude() <= 80.0f;
}

static void
ManageObject(CObject *obj, const CVector &playerPos)
{
	if (IsNearPlayer(obj, playerPos)) {
		RemoveOldTempObject(obj);
	} else {
		if (obj->ObjectCreatedBy == TEMP_OBJECT) {
			DeleteObject(obj);
		} else if (obj->ObjectCreatedBy != CUTSCENE_OBJECT && CPopulation::TestRoomForDummyObject(obj)) {
			CPopulation::ConvertToDummyObject(obj);
		}
	}
}

static bool
IsPedToManage(CPed *ped)
{
	return ped && !ped->IsPlayer() && ped->CanBeDeleted() && !ped->bInVehicle;
}

static bool
IsTooFarAway(float dist, CPed *ped)
{
	return !ped->bCullExtraFarAway && CPopulation::PedCreationDistMultiplier() * PED_REMOVE_DIST * TheCamera.GenerationDistMultiplier < dist;
}

static bool
IsObjectToManage(CObject *obj)
{
	return obj && obj->CanBeDeleted();
}

static bool
IsLongDead(CPed *ped)
{
	return ped->m_nPedState == PED_DEAD && CTimer::GetTimeInMilliseconds() - ped->m_bloodyFootprintCountOrDeathTime > 60000;
}

static bool
HasFadedOut(CPed *ped)
{
	return ped->bFadeOut && CVisibilityPlugins::GetClumpAlpha(ped->GetClump()) == 0;
}

static bool
IsBodyLeft(CPed *ped)
{
	return ped->m_nPedState == PED_DEAD && !ped->bFadeOut;
}

static void
RemoveOrFadeOut(CPed *ped)
{
	if (ped->GetIsOnScreen())
		ped->bFadeOut = true;
	else
		CPopulation::RemovePed(ped);
}

static void
ManageDummy(CDummy *dummy, const CVector &playerPos)
{
	if ((dummy->GetPosition() - playerPos).Magnitude() < 80.0f)
		CPopulation::ConvertToRealObject((CDummyObject*)dummy);
}

static void
ManageDummies(int frameMod32, const CVector &playerPos)
{
	int dummyPoolSize = CPools::GetDummyPool()->GetSize();
	for (int i = dummyPoolSize * frameMod32 / 32; i < dummyPoolSize * (frameMod32 + 1) / 32; i++) {
		CDummy *dummy = CPools::GetDummyPool()->GetSlot(i);
		if (dummy) {
			ManageDummy(dummy, playerPos);
		}
	}
}

static void
FadeOutOldBody(CPed *ped)
{
	if (IsLongDead(ped))
		ped->bFadeOut = true;
}

#ifndef EXTENDED_OFFSCREEN_DESPAWN_RANGE
static bool
IsFarAndOutOfSight(float dist, CPed *ped)
{
	return CPopulation::PedCreationDistMultiplier() * (MIN_CREATION_DIST + CREATION_RANGE) * OFFSCREEN_CREATION_MULT < dist
		&& !ped->GetIsOnScreen()
		&& TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_SNIPER
		&& TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_SNIPER_RUNABOUT
		&& !TheCamera.Cams[TheCamera.ActiveCam].LookingLeft
		&& !TheCamera.Cams[TheCamera.ActiveCam].LookingRight
		&& !TheCamera.Cams[TheCamera.ActiveCam].LookingBehind;
}
#endif

static bool
IsPedFarAway(float dist, CPed *ped)
{
	return CPopulation::PedCreationDistMultiplier() * (PED_REMOVE_DIST_SPECIAL * TheCamera.GenerationDistMultiplier) < dist
		|| IsTooFarAway(dist, ped)
#ifndef EXTENDED_OFFSCREEN_DESPAWN_RANGE
		|| IsFarAndOutOfSight(dist, ped)
#endif
		;
}

static void
LeaveBloodOutline(CPed *ped)
{
	CVector pedPos = ped->GetPosition();

	float randAngle = (uint8) CGeneral::GetRandomNumber() * (3.14f / 128.0f); // Not PI, 3.14
	switch (CGeneral::GetRandomNumber() % 3) {
		case 0:
			CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline1Tex, &pedPos,
				0.9f * Cos(randAngle), 0.9f * Sin(randAngle), 0.9f * Sin(randAngle), -0.9f * Cos(randAngle),
				255, 255, 255, 255, 4.0f, 40000, 1.0f);
			break;
		case 1:
			CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline2Tex, &pedPos,
				0.9f * Cos(randAngle), 0.9f * Sin(randAngle), 0.9f * Sin(randAngle), -0.9f * Cos(randAngle),
				255, 255, 255, 255, 4.0f, 40000, 1.0f);
			break;
		case 2:
			CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline3Tex, &pedPos,
				0.9f * Cos(randAngle), 0.9f * Sin(randAngle), 0.9f * Sin(randAngle), -0.9f * Cos(randAngle),
				255, 255, 255, 255, 4.0f, 40000, 1.0f);
			break;
		default:
			break;
	}
}

static void
ManageObjects(int frameMod32, const CVector &playerPos)
{
	int objectPoolSize = CPools::GetObjectPool()->GetSize();
	for (int i = objectPoolSize * frameMod32 / 32; i < objectPoolSize * (frameMod32 + 1) / 32; i++) {
		CObject *obj = CPools::GetObjectPool()->GetSlot(i);
		if (IsObjectToManage(obj)) {
			ManageObject(obj, playerPos);
		}
	}
}

static void
ManagePed(CPed *ped, const CVector &playerPos)
{
	if (!IsPedToManage(ped))
		return;

	FadeOutOldBody(ped);

	if (HasFadedOut(ped)) {
		CPopulation::RemovePed(ped);
		return;
	}

	float dist = (ped->GetPosition() - playerPos).Magnitude2D();

	bool pedIsFarAway = false;
	if (IsPedFarAway(dist, ped))
		pedIsFarAway = true;

	if (!pedIsFarAway)
		return;

	if (IsBodyLeft(ped)) {
		LeaveBloodOutline(ped);
	}
	RemoveOrFadeOut(ped);
}

void
CPopulation::ManagePopulation(void)
{
	int frameMod32 = CTimer::GetFrameCounter() & 31;
	CVector playerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);

	// Why this code is here?! Delete temporary objects when they got too far, and convert others to "dummy" objects. (like lamp posts)
	ManageObjects(frameMod32, playerPos);

	// Convert them back to real objects. Dummy objects don't have collisions, so they need to be converted.
	ManageDummies(frameMod32, playerPos);

	int pedPoolSize = CPools::GetPedPool()->GetSize();
#ifndef SQUEEZE_PERFORMANCE
	for (int poolIndex = pedPoolSize-1; poolIndex >= 0; poolIndex--) {
#else
	for (int poolIndex = (pedPoolSize * (frameMod32 + 1) / 32) - 1; poolIndex >= pedPoolSize * frameMod32 / 32; poolIndex--) {
#endif
		CPed *ped = CPools::GetPedPool()->GetSlot(poolIndex);

		ManagePed(ped, playerPos);
	}
}
