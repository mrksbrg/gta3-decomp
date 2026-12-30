#include "common.h"

#include "Garages.h"
#include "main.h"
#include "DMAudio.h"
#include "Vehicle.h"

extern int32 hGarages;

void CGarages::Init(void)
{
	CrushedCarId = -1;
	NumGarages = 0;
	MessageEndTime = 0;
	MessageStartTime = 0;
	PlayerInGarage = false;
	BombsAreFree = false;
#ifdef FIX_BUGS
	RespraysAreFree = false;
#endif
	CarsCollected = 0;
	BankVansCollected = 0;
	PoliceCarsCollected = 0;
	for (int i = 0; i < TOTAL_COLLECTCARS_GARAGES; i++)
		CarTypesCollected[i] = 0;
	LastTimeHelpMessage = 0;
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++)
		aCarsInSafeHouse1[i].Init();
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++)
		aCarsInSafeHouse2[i].Init();
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++)
		aCarsInSafeHouse3[i].Init();
	hGarages = DMAudio.CreateEntity(AUDIOTYPE_GARAGE, (void*)1);
	if (hGarages >= 0)
		DMAudio.SetEntityStatus(hGarages, TRUE);
	AddOne(
		CVector(CRUSHER_GARAGE_X1, CRUSHER_GARAGE_Y1, CRUSHER_GARAGE_Z1),
		CVector(CRUSHER_GARAGE_X2, CRUSHER_GARAGE_Y2, CRUSHER_GARAGE_Z2),
		GARAGE_CRUSHER, 0);
}

#ifndef PS2
void CGarages::Shutdown(void)
{
	NumGarages = 0;
	if (hGarages < 0)
		return;
	DMAudio.DestroyEntity(hGarages);
	hGarages = AEHANDLE_NONE;
}
#endif

static void
StoreDoorPositions(CGarage *pGarage)
{
	if (pGarage->m_pDoor1) {
		pGarage->m_fDoor1Z = pGarage->m_pDoor1->GetPosition().z;
		pGarage->m_fDoor1X = pGarage->m_pDoor1->GetPosition().x;
		pGarage->m_fDoor1Y = pGarage->m_pDoor1->GetPosition().y;
	}
	if (pGarage->m_pDoor2) {
		pGarage->m_fDoor2Z = pGarage->m_pDoor2->GetPosition().z;
		pGarage->m_fDoor2X = pGarage->m_pDoor2->GetPosition().x;
		pGarage->m_fDoor2Y = pGarage->m_pDoor2->GetPosition().y;
	}
}

static void
UpdateDoorsOfNewGarage(uint8 type, CGarage *pGarage)
{
	if (type == GARAGE_CRUSHER)
		pGarage->UpdateCrusherAngle();
	else
		pGarage->UpdateDoorsHeight();
}

struct tFirstState
{
	uint8 type;
	uint8 state;
	float doorPos;
};

static const tFirstState aFirstStates[] = {
	{ GARAGE_MISSION, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_COLLECTORSITEMS, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_COLLECTSPECIFICCARS, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_COLLECTCARS_1, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_COLLECTCARS_2, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_COLLECTCARS_3, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_FORCARTOCOMEOUTOF, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_60SECONDS, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_MISSION_KEEPCAR, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_FOR_SCRIPT_TO_OPEN, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_HIDEOUT_ONE, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_HIDEOUT_TWO, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_HIDEOUT_THREE, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_MISSION_KEEPCAR_REMAINCLOSED, GS_FULLYCLOSED, 0.0f },
	{ GARAGE_CRUSHER, GS_OPENED, HALFPI },
};

static void
SetFirstStateOfUsualGarage(CGarage *pGarage, uint8 type)
{
	for (const tFirstState &row : aFirstStates)
		if (row.type == type) {
			pGarage->m_eGarageState = row.state;
			pGarage->m_fDoorPos = row.doorPos;
			return;
		}

	assert(false);
}

static void
SetFirstState(CGarage *pGarage, uint8 type)
{
	switch (type) {
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
	case GARAGE_RESPRAY:
		pGarage->m_eGarageState = GS_OPENED;
		pGarage->m_fDoorPos = pGarage->m_fDoorHeight;
		break;
	default:
		SetFirstStateOfUsualGarage(pGarage, type);
		break;
	}
}

int16 CGarages::AddOne(CVector p1, CVector p2, uint8 type, int32 targetId)
{
	if (NumGarages >= NUM_GARAGES) {
		assert(0);
		return NumGarages++;
	}
	CGarage* pGarage = &aGarages[NumGarages];
	pGarage->m_fX1 = Min(p1.x, p2.x);
	pGarage->m_fX2 = Max(p1.x, p2.x);
	pGarage->m_fY1 = Min(p1.y, p2.y);
	pGarage->m_fY2 = Max(p1.y, p2.y);
	pGarage->m_fZ1 = Min(p1.z, p2.z);
	pGarage->m_fZ2 = Max(p1.z, p2.z);
	pGarage->m_pDoor1 = nil;
	pGarage->m_pDoor2 = nil;
	pGarage->m_fDoor1Z = p1.z;
	pGarage->m_fDoor2Z = p1.z;
	pGarage->m_eGarageType = type;
	pGarage->m_bRecreateDoorOnNextRefresh = false;
	pGarage->m_bRotatedDoor = false;
	pGarage->m_bCameraFollowsPlayer = false;
	pGarage->RefreshDoorPointers(true);
	StoreDoorPositions(pGarage);
	pGarage->m_fDoorHeight = pGarage->m_pDoor1 ? FindDoorHeightForMI(pGarage->m_pDoor1->GetModelIndex()) : 4.0f;
	pGarage->m_fDoorPos = 0.0f;
	pGarage->m_eGarageState = GS_FULLYCLOSED;
	pGarage->m_nTimeToStartAction = 0;
	pGarage->field_2 = false;
	pGarage->m_nTargetModelIndex = targetId;
	pGarage->field_96 = nil;
	pGarage->m_bCollectedCarsState = 0;
	pGarage->m_bDeactivated = false;
	pGarage->m_bResprayHappened = false;
	SetFirstState(pGarage, type);
	UpdateDoorsOfNewGarage(type, pGarage);
	return NumGarages++;
}

void CGarages::ChangeGarageType(int16 garage, uint8 type, int32 mi)
{
	CGarage* pGarage = &aGarages[garage];
	pGarage->m_eGarageType = type;
	pGarage->m_nTargetModelIndex = mi;
	pGarage->m_eGarageState = GS_FULLYCLOSED;
}
