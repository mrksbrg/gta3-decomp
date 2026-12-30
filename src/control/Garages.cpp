#include "common.h"

#include "Garages.h"
#include "main.h"

#ifdef FIX_BUGS
#include "Boat.h"
#endif
#include "DMAudio.h"
#include "General.h"
#include "Font.h"
#include "HandlingMgr.h"
#include "Hud.h"
#include "Messages.h"
#include "ModelIndices.h"
#include "Pad.h"
#include "Particle.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "Stats.h"
#include "Streaming.h"
#include "Text.h"
#include "Timer.h"
#include "Vehicle.h"
#include "Wanted.h"
#include "World.h"
#include "SaveBuf.h"
#include "ValueTable.h"

// Distances
#define DISTANCE_FOR_MRWHOOP_HACK (4.0f)

// Respray stuff
#define RESPRAY_CENTERING_COEFFICIENT (0.75f)

int32 CGarages::BankVansCollected;
bool CGarages::BombsAreFree;
bool CGarages::RespraysAreFree;
int32 CGarages::CarsCollected;
int32 CGarages::CarTypesCollected[TOTAL_COLLECTCARS_GARAGES];
int32 CGarages::CrushedCarId;
uint32 CGarages::LastTimeHelpMessage;
int32 CGarages::MessageNumberInString;
char CGarages::MessageIDString[MESSAGE_LENGTH];
int32 CGarages::MessageNumberInString2;
uint32 CGarages::MessageStartTime;
uint32 CGarages::MessageEndTime;
uint32 CGarages::NumGarages;
bool CGarages::PlayerInGarage;
int32 CGarages::PoliceCarsCollected;
CStoredCar CGarages::aCarsInSafeHouse1[NUM_GARAGE_STORED_CARS];
CStoredCar CGarages::aCarsInSafeHouse2[NUM_GARAGE_STORED_CARS];
CStoredCar CGarages::aCarsInSafeHouse3[NUM_GARAGE_STORED_CARS];
int32 hGarages = AEHANDLE_NONE;
CGarage CGarages::aGarages[NUM_GARAGES];
bool CGarages::bCamShouldBeOutisde;

static void
UpdateGaragesInUse(void)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (CGarages::aGarages[i].IsUsed())
			CGarages::aGarages[i].Update();
	}
}

void CGarages::Update(void)
{
	static int GarageToBeTidied = 0;
	if (CReplay::IsPlayingBack())
		return;
	bCamShouldBeOutisde = false;
	TheCamera.pToGarageWeAreIn = nil;
	TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = nil;
	UpdateGaragesInUse();
	if ((CTimer::GetFrameCounter() & 0xF) != 0xC)
		return;
	if (++GarageToBeTidied >= NUM_GARAGES)
		GarageToBeTidied = 0;
	if (!aGarages[GarageToBeTidied].IsUsed())
		return;
	if (!aGarages[GarageToBeTidied].IsFar())
		aGarages[GarageToBeTidied].TidyUpGarageClose();
	else
		aGarages[GarageToBeTidied].TidyUpGarage();
}

static void
NoteIceCreamVan(CGarage *garage, CVehicle *pVehicle)
{
	if (pVehicle->GetModelIndex() == MI_MRWHOOP) {
		if (pVehicle->IsWithinArea(
			garage->m_fX1 - DISTANCE_FOR_MRWHOOP_HACK,
			garage->m_fY1 + DISTANCE_FOR_MRWHOOP_HACK,
			garage->m_fX2 - DISTANCE_FOR_MRWHOOP_HACK,
			garage->m_fY2 + DISTANCE_FOR_MRWHOOP_HACK)) {
			TheCamera.pToGarageWeAreIn = garage;
			CGarages::bCamShouldBeOutisde = true;
		}
	}
}

static void
NoteCarOfPlayer(CGarage *garage, CVehicle *pVehicle)
{
	if (!garage->IsEntityEntirelyOutside(pVehicle, 0.0f))
		TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = garage;
	NoteIceCreamVan(garage, pVehicle);
}

static void
NoteThatPlayerIsInside(CGarage *garage)
{
	if (FindPlayerPed() && !garage->m_bCameraFollowsPlayer) {
		CVehicle* pVehicle = FindPlayerVehicle();
		if (garage->IsEntityEntirelyInside3D(FindPlayerPed(), 0.25f)) {
			TheCamera.pToGarageWeAreIn = garage;
			CGarages::bCamShouldBeOutisde = true;
		}
		if (pVehicle) {
			NoteCarOfPlayer(garage, pVehicle);
		}
	}
}

static void
NoteIfPlayerCanBeInside(CGarage *self)
{
	switch (self->m_eGarageState) {
	case GS_FULLYCLOSED:
	case GS_OPENED:
	case GS_CLOSING:
	case GS_OPENING:
	case GS_OPENEDCONTAINSCAR:
	case GS_CLOSEDCONTAINSCAR:
		NoteThatPlayerIsInside(self);
		break;
	default:
		break;
	}
}

static void
NoteIfPlayerIsInside(CGarage *self)
{
	if (self->m_eGarageType != GARAGE_CRUSHER) {
		NoteIfPlayerCanBeInside(self);
	}
}

typedef void (CGarage::*UpdateFunction)();

struct tGarageUpdate
{
	uint8 type;
	UpdateFunction update;
};

static const tGarageUpdate aGarageUpdates[] = {
	{ GARAGE_RESPRAY, &CGarage::UpdatePaintShop },
	{ GARAGE_BOMBSHOP1, &CGarage::UpdateBombShop },
	{ GARAGE_BOMBSHOP2, &CGarage::UpdateBombShop },
	{ GARAGE_BOMBSHOP3, &CGarage::UpdateBombShop },
	{ GARAGE_MISSION, &CGarage::UpdateMissionGarage },
	{ GARAGE_COLLECTSPECIFICCARS, &CGarage::UpdateGarageForOneModel },
	{ GARAGE_COLLECTCARS_1, &CGarage::UpdateGarageForCarList },
	{ GARAGE_COLLECTCARS_2, &CGarage::UpdateGarageForCarList },
	{ GARAGE_COLLECTCARS_3, &CGarage::UpdateGarageForCarList },
	{ GARAGE_FORCARTOCOMEOUTOF, &CGarage::UpdateGarageToLeave },
	{ GARAGE_CRUSHER, &CGarage::UpdateCarCrusher },
	{ GARAGE_MISSION_KEEPCAR, &CGarage::UpdateGarageThatKeepsCar },
	{ GARAGE_MISSION_KEEPCAR_REMAINCLOSED, &CGarage::UpdateGarageThatKeepsCar },
	{ GARAGE_FOR_SCRIPT_TO_OPEN, &CGarage::UpdateGarageOpenedByScript },
	{ GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE, &CGarage::UpdateGarageMovedByScript },
	{ GARAGE_HIDEOUT_ONE, &CGarage::UpdateHideOutGarage },
	{ GARAGE_HIDEOUT_TWO, &CGarage::UpdateHideOutGarage },
	{ GARAGE_HIDEOUT_THREE, &CGarage::UpdateHideOutGarage },
	{ GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR, &CGarage::UpdateGarageForMissionCar },
	//case GARAGE_COLLECTORSITEMS:
	//case GARAGE_60SECONDS:
};

void CGarage::Update()
{
	NoteIfPlayerIsInside(this);
	if (m_bDeactivated && m_eGarageState == GS_FULLYCLOSED)
		return;
	for (const tGarageUpdate &row : aGarageUpdates)
		if (row.type == m_eGarageType) {
			(this->*row.update)();
			return;
		}
}

static bool
IsVehicleOutside(CGarage *garage, CVehicle *pVehicle)
{
	return pVehicle->GetPosition().x < garage->m_fX1 || pVehicle->GetPosition().x > garage->m_fX2 ||
		pVehicle->GetPosition().y < garage->m_fY1 || pVehicle->GetPosition().y > garage->m_fY2 ||
		pVehicle->GetPosition().z < garage->m_fZ1 || pVehicle->GetPosition().z > garage->m_fZ2;
}

static bool
IsBlockingDoorFromOutside(CGarage *garage, CVehicle *pVehicle)
{
	return garage->IsEntityTouching3D(pVehicle) && IsVehicleOutside(garage, pVehicle);
}

void CGarage::RemoveCarsBlockingDoorNotInside()
{
	uint32 i = CPools::GetVehiclePool()->GetSize();
	while (i--) {
		CVehicle* pVehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (!pVehicle)
			continue;
		if (!IsBlockingDoorFromOutside(this, pVehicle))
			continue;
		if (!pVehicle->bIsLocked && pVehicle->CanBeDeleted()) {
			CWorld::Remove(pVehicle);
			delete pVehicle;
#ifndef FIX_BUGS
			return; // makes no sense
#endif
		}
	}
}

static const ValueRow<int32, bool> CarsNotToSpray[] = {
	{ MI_FIRETRUCK, false },
	{ MI_AMBULAN, false },
	{ MI_POLICE, false },
	{ MI_ENFORCER, false },
	{ MI_BUS, false },
	{ MI_RHINO, false },
	{ MI_BARRACKS, false },
	{ MI_DODO, false },
	{ MI_COACH, false },
};

bool CGarages::IsCarSprayable(CVehicle * pVehicle)
{
	return FindValue<int32, bool>(CarsNotToSpray, pVehicle->GetModelIndex(), true);
}

void CGarages::GivePlayerDetonator()
{
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_DETONATOR, 1);
	FindPlayerPed()->GetWeapon(FindPlayerPed()->GetWeaponSlot(WEAPONTYPE_DETONATOR)).m_eWeaponState = WEAPONSTATE_READY;
}

void CGarage::CenterCarInGarage(CVehicle* pVehicle)
{
	if (IsAnyOtherCarTouchingGarage(FindPlayerVehicle()))
		return;
	if (IsAnyOtherPedTouchingGarage(FindPlayerPed()))
		return;
	CVector pos = pVehicle->GetPosition();
	float garageX = GetGarageCenterX();
	float garageY = GetGarageCenterY();
	float offsetX = garageX - pos.x;
	float offsetY = garageY - pos.y;
	float offsetZ = pos.z - pos.z;
	float distance = CVector(offsetX, offsetY, offsetZ).Magnitude();
	if (distance < RESPRAY_CENTERING_COEFFICIENT) {
		pVehicle->GetMatrix().GetPosition().x = GetGarageCenterX();
		pVehicle->GetMatrix().GetPosition().y = GetGarageCenterY();
	}
	else {
		pVehicle->GetMatrix().GetPosition().x += offsetX * RESPRAY_CENTERING_COEFFICIENT / distance;
		pVehicle->GetMatrix().GetPosition().y += offsetY * RESPRAY_CENTERING_COEFFICIENT / distance;
	}
	if (!IsEntityEntirelyInside3D(pVehicle, 0.1f))
		pVehicle->SetPosition(pos);
}

const CStoredCar &CStoredCar::operator=(const CStoredCar & other)
{
	m_nModelIndex = other.m_nModelIndex;
	m_vecPos = other.m_vecPos;
	m_vecAngle = other.m_vecAngle;
	m_nFlags = other.m_nFlags;
	m_nPrimaryColor = other.m_nPrimaryColor;
	m_nSecondaryColor = other.m_nSecondaryColor;
	m_nRadioStation = other.m_nRadioStation;
	m_nVariationA = other.m_nVariationA;
	m_nVariationB = other.m_nVariationB;
	m_nCarBombType = other.m_nCarBombType;
	return *this;
}

void CGarages::StopCarFromBlowingUp(CAutomobile* pCar)
{
	pCar->m_fFireBlowUpTimer = 0.0f;
	pCar->m_fHealth = Max(pCar->m_fHealth, 300.0f);
	pCar->Damage.SetEngineStatus(Max(pCar->Damage.GetEngineStatus(), 275));
}

bool CGarage::IsPlayerEntirelyInsideGarage()
{
	return IsEntityEntirelyInside3D(FindPlayerVehicle() ? (CEntity*)FindPlayerVehicle() : (CEntity*)FindPlayerPed(), 0.0f);
}
