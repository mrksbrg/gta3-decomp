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

static bool
HitsWheelsInSector(CAutomobile *car, CSector *s)
{
	return car->RcbanditCheck1CarWheels(s->m_lists[ENTITYLIST_VEHICLES]) ||
		car->RcbanditCheck1CarWheels(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
}

static bool
HitsWheelsInRow(CAutomobile *car, int y, int xmin, int xmax)
{
	int x;

	for(x = xmin; x <= xmax; x++){
		CSector *s = CWorld::GetSector(x, y);
		if(HitsWheelsInSector(car, s))
			return true;
	}
	return false;
}

int32
CAutomobile::RcbanditCheckHitWheels(void)
{
	int xmin, xmax;
	int y, ymin, ymax;

	xmin = CWorld::GetSectorIndexX(GetPosition().x - 2.0f);
	if(xmin < 0) xmin = 0;
	xmax = CWorld::GetSectorIndexX(GetPosition().x + 2.0f);
	if(xmax > NUMSECTORS_X-1) xmax = NUMSECTORS_X-1;
	ymin = CWorld::GetSectorIndexY(GetPosition().y - 2.0f);
	if(ymin < 0) ymin = 0;
	ymax = CWorld::GetSectorIndexY(GetPosition().y + 2.0f);
	if(ymax > NUMSECTORS_Y-1) ymax = NUMSECTORS_X-1;

	CWorld::AdvanceCurrentScanCode();

	for(y = ymin; y <= ymax; y++)
		if(HitsWheelsInRow(this, y, xmin, xmax))
			return 1;
	return 0;
}

static bool
IsOtherCarToScan(CAutomobile *rcBandit, CAutomobile *car)
{
	return rcBandit != car && car->IsCar() && car->m_scanCode != CWorld::GetCurrentScanCode();
}

static bool
IsCarNearby(CAutomobile *rcBandit, CAutomobile *car)
{
	return Abs(rcBandit->GetPosition().x - car->GetPosition().x) < 10.0f &&
		Abs(rcBandit->GetPosition().y - car->GetPosition().y) < 10.0f;
}

static bool
HasWheelOnGround(CAutomobile *car, int i)
{
	return car->m_aSuspensionSpringRatioPrev[i] < 1.0f || car->GetStatus() == STATUS_SIMPLE;
}

static bool
HitsWheelOf(CAutomobile *rcBandit, CAutomobile *car, CColModel *colModel, CMatrix &matW2B)
{
	int i;
	CVehicleModelInfo *mi;

	mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(car->GetModelIndex());

	for(i = 0; i < 4; i++){
		if(!HasWheelOnGround(car, i))
			continue;

		CVector wheelPos;
		CColSphere sph;
		mi->GetWheelPosn(i, wheelPos);
		matW2B = Invert(rcBandit->GetMatrix());
		sph.center = matW2B * (car->GetMatrix() * wheelPos);
		sph.radius = mi->m_wheelScale*0.25f;
		if(CCollision::TestSphereBox(sph, colModel->boundingBox))
			return true;
	}
	return false;
}

int32
CAutomobile::RcbanditCheck1CarWheels(CPtrList &list)
{
	static CMatrix matW2B;
	CPtrNode *node;
	CAutomobile *car;
	CColModel *colModel = GetColModel();

	for(node = list.first; node; node = node->next){
		car = (CAutomobile*)node->item;
		if(!IsOtherCarToScan(this, car))
			continue;

		car->m_scanCode = CWorld::GetCurrentScanCode();

		if(!IsCarNearby(this, car))
			continue;

		if(HitsWheelOf(this, car, colModel, matW2B))
			return 1;
	}
	return 0;
}
