#include "common.h"
#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "DMAudio.h"
#include "Timecycle.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "World.h"
#include "SurfaceTable.h"
#include "Ped.h"
#include "Object.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "PlayerPed.h"

void
CPed::DeadPedMakesTyresBloody(void)
{
	int minX = CWorld::GetSectorIndexX(GetPosition().x - 2.0f);
	if (minX < 0) minX = 0;
	int minY = CWorld::GetSectorIndexY(GetPosition().y - 2.0f);
	if (minY < 0) minY = 0;
	int maxX = CWorld::GetSectorIndexX(GetPosition().x + 2.0f);
	if (maxX > NUMSECTORS_X-1) maxX = NUMSECTORS_X-1;
	int maxY = CWorld::GetSectorIndexY(GetPosition().y + 2.0f);
	if (maxY > NUMSECTORS_Y-1) maxY = NUMSECTORS_Y-1;

	CWorld::AdvanceCurrentScanCode();

	for (int curY = minY; curY <= maxY; curY++) {
		for (int curX = minX; curX <= maxX; curX++) {
			CSector *sector = CWorld::GetSector(curX, curY);
			MakeTyresMuddySectorList(sector->m_lists[ENTITYLIST_VEHICLES]);
			MakeTyresMuddySectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
		}
	}
}

static CVector
GetWheelOffset(CColModel *vehCol, int wheel)
{
	CVector approxWheelOffset;
	switch (wheel) {
		case 0:
			approxWheelOffset = CVector(-vehCol->boundingBox.max.x, vehCol->boundingBox.max.y, 0.0f);
			break;
		case 1:
			approxWheelOffset = CVector(-vehCol->boundingBox.max.x, vehCol->boundingBox.min.y, 0.0f);
			break;
		case 2:
			approxWheelOffset = CVector(vehCol->boundingBox.max.x, vehCol->boundingBox.max.y, 0.0f);
			break;
		case 3:
			approxWheelOffset = CVector(vehCol->boundingBox.max.x, vehCol->boundingBox.min.y, 0.0f);
			break;
		default:
			break;
	}
	return approxWheelOffset;
}

static void
MakeWheelBloody(CVehicle *veh, int wheel)
{
	if (CGame::nastyGame) {
		((CAutomobile*)veh)->m_aWheelSkidmarkBloody[wheel] = true;
		DMAudio.PlayOneShot(veh->m_audioEntityId, SOUND_SPLATTER, 0.0f);
	}
}

static void
ShakePadOfDriver(CVehicle *veh)
{
	if (veh == FindPlayerVehicle()) {
		CPad::GetPad(0)->StartShake(300, 70);
	}
}

static void
SplashWheel(CPed *ped, CVehicle *veh, int wheel, const CVector &wheelPos)
{
	if ((wheelPos - ped->GetPosition()).MagnitudeSqr2D() < 1.0f) {
		MakeWheelBloody(veh, wheel);
		veh->ApplyMoveForce(CVector(0.0f, 0.0f, 50.0f));
		
		CVector vehAndWheelDist = wheelPos - veh->GetPosition();
		veh->ApplyTurnForce(CVector(0.0f, 0.0f, 50.0f), vehAndWheelDist);

		ShakePadOfDriver(veh);
	}
}

static bool
CanWheelGetBloody(CVehicle *veh, int wheel)
{
	return !((CAutomobile*)veh)->m_aWheelSkidmarkBloody[wheel]
		&& ((CAutomobile*)veh)->m_aSuspensionSpringRatio[wheel] < 1.0f;
}

static void
MakeTyresOfCarMuddy(CPed *ped, CVehicle *veh)
{
	for(int wheel = 0; wheel < 4; wheel++) {

		if (CanWheelGetBloody(veh, wheel)) {

			CColModel *vehCol = veh->GetModelInfo()->GetColModel();
			CVector approxWheelOffset = GetWheelOffset(vehCol, wheel);

			// I hope so
			CVector wheelPos = veh->GetMatrix() * approxWheelOffset;
			if (Abs(wheelPos.z - ped->GetPosition().z) < 2.0f) {

				SplashWheel(ped, veh, wheel, wheelPos);
			}
		}
	}
}

static bool
PassesQuickly(CPed *ped, CVehicle *veh)
{
	return Abs(ped->GetPosition().y - veh->GetPosition().y) < 10.0f
		&& veh->m_vecMoveSpeed.MagnitudeSqr2D() > 0.05f;
}

static void
MakeTyresMuddyWhenNear(CPed *ped, CVehicle *veh)
{
	if (Abs(ped->GetPosition().x - veh->GetPosition().x) < 10.0f) {

		if (PassesQuickly(ped, veh)) {

			MakeTyresOfCarMuddy(ped, veh);
		}
	}
}

void
CPed::MakeTyresMuddySectorList(CPtrList &list)
{
	for (CPtrNode *node = list.first; node; node = node->next) {
		CVehicle *veh = (CVehicle*)node->item;
		if (!veh->IsCar() || veh->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		veh->m_scanCode = CWorld::GetCurrentScanCode();

		MakeTyresMuddyWhenNear(this, veh);
	}
}
