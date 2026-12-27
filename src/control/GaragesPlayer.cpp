#include "common.h"
#include "Garages.h"
#include "DMAudio.h"
#include "General.h"
#include "Hud.h"
#include "Pad.h"
#include "Particle.h"
#include "Replay.h"
#include "Stats.h"
#include "Text.h"
#include "Wanted.h"

extern int32 hGarages;

#define ROTATED_DOOR_OPEN_SPEED (0.015f)
#define ROTATED_DOOR_CLOSE_SPEED (0.02f)
#define DEFAULT_DOOR_OPEN_SPEED (0.035f)
#define DEFAULT_DOOR_CLOSE_SPEED (0.04f)

// Prices
#define BOMB_PRICE (1000)
#define RESPRAY_PRICE (1000)

// Distances
#define DISTANCE_TO_CALL_OFF_CHASE (10.0f)
#define DISTANCE_TO_ACTIVATE_GARAGE (8.0f)
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT (2.2f)
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR (15.0f)
#define DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE (70.0f)
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT (1.7f)
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR (10.0f)
#define DISTANCE_TO_SHOW_HIDEOUT_MESSAGE (5.0f)

// Time
#define TIME_TO_RESPRAY (2000)
#define TIME_TO_SETUP_BOMB (2000)

// Respray stuff
#define FREE_RESPRAY_HEALTH_THRESHOLD (970.0f)
#define NUM_PARTICLES_IN_RESPRAY (200)

// Bomb stuff
#define KGS_OF_EXPLOSIVES_IN_BOMB (10)

// Hideout stuff
#define MAX_STORED_CARS_IN_INDUSTRIAL (1)
#define MAX_STORED_CARS_IN_COMMERCIAL (NUM_GARAGE_STORED_CARS)
#define MAX_STORED_CARS_IN_SUBURBAN (NUM_GARAGE_STORED_CARS)
#define HIDEOUT_DOOR_SPEED_COEFFICIENT (1.7f)
#define TIME_BETWEEN_HIDEOUT_MESSAGES (18000)

static void
SprayPaint(CGarage *garage, uint8 colour1)
{
	for (int i = 0; i < NUM_PARTICLES_IN_RESPRAY; i++) {
		CVector pos;
#ifdef FIX_BUGS
		pos.x = CGeneral::GetRandomNumberInRange(garage->m_fX1 + 0.5f, garage->m_fX2 - 0.5f);
		pos.y = CGeneral::GetRandomNumberInRange(garage->m_fY1 + 0.5f, garage->m_fY2 - 0.5f);
		pos.z = CGeneral::GetRandomNumberInRange(garage->m_fDoor1Z - 3.0f, garage->m_fDoor1Z + 1.0f);
#else
		// wtf is this
		pos.x = garage->m_fX1 + 0.5f + (uint8)(CGeneral::GetRandomNumber()) / 256.0f * (garage->m_fX2 - garage->m_fX1 - 1.0f);
		pos.y = garage->m_fY1 + 0.5f + (uint8)(CGeneral::GetRandomNumber()) / 256.0f * (garage->m_fY2 - garage->m_fY1 - 1.0f);
		pos.z = garage->m_fDoor1Z - 3.0f + (uint8)(CGeneral::GetRandomNumber()) / 256.0f * 4.0f;
#endif
		CParticle::AddParticle(PARTICLE_GARAGEPAINT_SPRAY, pos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, CVehicleModelInfo::ms_vehicleColourTable[colour1]);
	}
}

static bool
ChangeColourOfPlayersCar(CGarage *garage)
{
	uint8 colour1, colour2;
	uint16 attempt;
	FindPlayerVehicle()->GetModelInfo()->ChooseVehicleColour(colour1, colour2);
	for (attempt = 0; attempt < 10; attempt++) {
		if (colour1 != FindPlayerVehicle()->m_currentColour1 || colour2 != FindPlayerVehicle()->m_currentColour2)
			break;
		FindPlayerVehicle()->GetModelInfo()->ChooseVehicleColour(colour1, colour2);
	}
	bool bChangedColour = (attempt < 10);
	FindPlayerVehicle()->m_currentColour1 = colour1;
	FindPlayerVehicle()->m_currentColour2 = colour2;
	if (bChangedColour) {
		SprayPaint(garage, colour1);
	}
	return bChangedColour;
}

static void
TakeCarForRespray(CGarage *garage)
{
	if (CGarages::IsCarSprayable(FindPlayerVehicle())) {
		if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= RESPRAY_PRICE || CGarages::RespraysAreFree) {
			garage->m_eGarageState = GS_CLOSING;
			CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
			FindPlayerPed()->m_pWanted->m_bIgnoredByCops = true;
		}
		else {
			CGarages::TriggerMessage("GA_3", -1, 4000, -1); // No more freebies. $1000 to respray!
			garage->m_eGarageState = GS_OPENEDCONTAINSCAR;
			DMAudio.PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 1);
		}
	}
	else {
		CGarages::TriggerMessage("GA_1", -1, 4000, -1); // Whoa! I don't touch nothing THAT hot!
		garage->m_eGarageState = GS_OPENEDCONTAINSCAR;
		DMAudio.PlayFrontEndSound(SOUND_GARAGE_BAD_VEHICLE, 1);
	}
}

static void
CallOffChaseAround(CGarage *garage)
{
	CWorld::CallOffChaseForArea(
		garage->m_fX1 - DISTANCE_TO_CALL_OFF_CHASE,
		garage->m_fY1 - DISTANCE_TO_CALL_OFF_CHASE,
		garage->m_fX2 + DISTANCE_TO_CALL_OFF_CHASE,
		garage->m_fY2 + DISTANCE_TO_CALL_OFF_CHASE);
}

static void
OpenDoorOfShop(CGarage *garage)
{
	garage->m_fDoorPos = Min(garage->m_fDoorHeight, garage->m_fDoorPos + (garage->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
	if (garage->m_fDoorPos == garage->m_fDoorHeight) {
		garage->m_eGarageState = GS_OPENEDCONTAINSCAR;
		DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
	}
	garage->UpdateDoorsHeight();
}

static void
RepairPlayersCar(void)
{
	FindPlayerVehicle()->m_fHealth = 1000.0f;
	((CAutomobile*)(FindPlayerVehicle()))->m_fFireBlowUpTimer = 0.0f;
	((CAutomobile*)(FindPlayerVehicle()))->Fix();
	if (FindPlayerVehicle()->GetUp().z < 0.0f) {
		FindPlayerVehicle()->GetUp() = -FindPlayerVehicle()->GetUp();
		FindPlayerVehicle()->GetRight() = -FindPlayerVehicle()->GetRight();
	}
}

static void
SayThatRepaintIsFree(void)
{
	if (CGeneral::GetRandomTrueFalse())
		CGarages::TriggerMessage("GA_15", -1, 4000, -1); // Hope you like the new color.
	else
		CGarages::TriggerMessage("GA_16", -1, 4000, -1); // Respray is complementary.
}

static void
FinishRespray(CGarage *garage)
{
	garage->m_eGarageState = GS_OPENING;
	DMAudio.PlayFrontEndSound(SOUND_GARAGE_OPENING, 1);
	bool bTakeMoney = false;
	if (FindPlayerPed()->m_pWanted->GetWantedLevel() != 0)
		bTakeMoney = true;
	FindPlayerPed()->m_pWanted->Reset();
	CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
	FindPlayerPed()->m_pWanted->m_bIgnoredByCops = false;
#ifdef FIX_BUGS
	bool bChangedColour = false;
#else
	bool bChangedColour;
#endif
	if (FindPlayerVehicle() && FindPlayerVehicle()->IsCar()) {
		if (FindPlayerVehicle()->m_fHealth < FREE_RESPRAY_HEALTH_THRESHOLD)
			bTakeMoney = true;
		RepairPlayersCar();
		bChangedColour = false;
		if (!((CAutomobile*)(FindPlayerVehicle()))->bFixedColour) {
			bChangedColour = ChangeColourOfPlayersCar(garage);
		}
		garage->CenterCarInGarage(FindPlayerVehicle());
	}
	if (bTakeMoney) {
		if (!CGarages::RespraysAreFree)
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney = Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - RESPRAY_PRICE);
		CGarages::TriggerMessage("GA_2", -1, 4000, -1); // New engine and paint job. The cops won't recognize you!
	}
	else if (bChangedColour) {
		SayThatRepaintIsFree();
	}
	garage->m_bResprayHappened = true;
}

static void
LowerShopDoor(CGarage *garage)
{
	garage->m_fDoorPos = Max(0.0f, garage->m_fDoorPos - (garage->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
}

static bool
IsOnlyPlayersCarInside(CGarage *garage)
{
	return garage->IsStaticPlayerCarEntirelyInside() && !garage->IsAnyOtherCarTouchingGarage(FindPlayerVehicle());
}

static void
KeepChaseAway(CGarage *garage)
{
	if (FindPlayerVehicle()) {
		if (garage->CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x, FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
			CallOffChaseAround(garage);
	}
}

static void
StartRespray(CGarage *garage)
{
	garage->m_eGarageState = GS_FULLYCLOSED;
	garage->m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + TIME_TO_RESPRAY;
	DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
	CStats::CheckPointReachedSuccessfully();
}

void CGarage::UpdatePaintShop()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (IsOnlyPlayersCarInside(this)) {
			TakeCarForRespray(this);
		}
		KeepChaseAway(this);
		break;
	case GS_CLOSING:
		LowerShopDoor(this);
		if (m_fDoorPos == 0.0f) {
			StartRespray(this);
		}
		UpdateDoorsHeight();
#ifdef FIX_BUGS
		if (FindPlayerVehicle() && FindPlayerVehicle()->IsCar())
#else
		if (FindPlayerVehicle())
#endif
			((CAutomobile*)(FindPlayerVehicle()))->m_fFireBlowUpTimer = 0.0f;
		CallOffChaseAround(this);
		break;
	case GS_FULLYCLOSED:
		if (CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction) {
			FinishRespray(this);
		}
		CallOffChaseAround(this);
		break;
	case GS_OPENING:
		OpenDoorOfShop(this);
		break;
	case GS_OPENEDCONTAINSCAR:
		if (IsPlayerOutsideGarage())
			m_eGarageState = GS_OPENED;
		break;
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

static void
FitBomb(CGarage *garage)
{
	if (FindPlayerVehicle() && FindPlayerVehicle()->IsCar()) {
		((CAutomobile*)(FindPlayerVehicle()))->m_bombType = CGarages::GetBombTypeForGarageType(garage->m_eGarageType);
		((CAutomobile*)(FindPlayerVehicle()))->m_pBombRigger = FindPlayerPed();
		if (garage->m_eGarageType == GARAGE_BOMBSHOP3)
			CGarages::GivePlayerDetonator();
		CStats::KgsOfExplosivesUsed += KGS_OF_EXPLOSIVES_IN_BOMB;
	}
}

static void
TellHowToArm(int16 Mode, const char *text, const char *textForMode3)
{
	switch (Mode) {
	case 0:
	case 1:
	case 2:
		CHud::SetHelpMessage(TheText.Get(text), false);
		break;
	case 3:
		CHud::SetHelpMessage(TheText.Get(textForMode3), false);
		break;
	}
}

static void
ExplainBomb(CGarage *garage)
{
#ifdef DETECT_PAD_INPUT_SWITCH
	int16 Mode = CPad::IsAffectedByController ? CPad::GetPad(0)->Mode : 0;
#else
	int16 Mode = CPad::GetPad(0)->Mode;
#endif
	switch (garage->m_eGarageType) {
	case GARAGE_BOMBSHOP1:
		TellHowToArm(Mode, "GA_6", "GA_6B"); // Arm with ~h~~k~~PED_FIREWEAPON~ button~w~. Bomb will go off when engine is started.
		break;
	case GARAGE_BOMBSHOP2:
		TellHowToArm(Mode, "GA_7", "GA_7B"); // Park it, prime it by pressing the ~h~~k~~PED_FIREWEAPON~ button~w~ and LEG IT!
		break;
	case GARAGE_BOMBSHOP3:
		CHud::SetHelpMessage(TheText.Get("GA_8"), false); // Use the detonator to activate the bomb.
		break;
	default: break;
	}
}

static void
TakeCarForBomb(CGarage *garage)
{
	if (IsOnlyPlayersCarInside(garage)) {
#ifdef FIX_BUGS // FindPlayerVehicle() can never be NULL here because IsStaticPlayerCarEntirelyInside() is true, and there is no IsCar() check
		if (FindPlayerVehicle()->IsCar() && ((CAutomobile*)FindPlayerVehicle())->m_bombType) {
#else
		if (!FindPlayerVehicle() || ((CAutomobile*)FindPlayerVehicle())->m_bombType) {
#endif
			CGarages::TriggerMessage("GA_5", -1, 4000, -1); //"Your car is already fitted with a bomb"
			garage->m_eGarageState = GS_OPENEDCONTAINSCAR;
			DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB_ALREADY_SET, 1);
			return;
		}
		if (!CGarages::BombsAreFree && CWorld::Players[CWorld::PlayerInFocus].m_nMoney < BOMB_PRICE) {
			CGarages::TriggerMessage("GA_4", -1, 4000, -1); // "Car bombs are $1000 each" - weird that the price is hardcoded in message
			garage->m_eGarageState = GS_OPENEDCONTAINSCAR;
			DMAudio.PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 1);
			return;
		}
		garage->m_eGarageState = GS_CLOSING;
		CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
		FindPlayerPed()->m_pWanted->m_bIgnoredByCops = true;
	}
}

static void
FinishBomb(CGarage *garage)
{
	switch (garage->m_eGarageType) {
	case GARAGE_BOMBSHOP1: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB1_SET, 1); break;
	case GARAGE_BOMBSHOP2: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB2_SET, 1); break;
	case GARAGE_BOMBSHOP3: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB3_SET, 1); break;
	default: break;
	}
	garage->m_eGarageState = GS_OPENING;
	if (!CGarages::BombsAreFree)
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney = Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - BOMB_PRICE);
	FitBomb(garage);
	ExplainBomb(garage);
	CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
	FindPlayerPed()->m_pWanted->m_bIgnoredByCops = false;
}

void CGarage::UpdateBombShop()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		TakeCarForBomb(this);
		break;
	case GS_CLOSING:
		LowerShopDoor(this);
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + TIME_TO_SETUP_BOMB;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
		if (CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction) {
			FinishBomb(this);
		}
		break;
	case GS_OPENING:
		OpenDoorOfShop(this);
		break;
	case GS_OPENEDCONTAINSCAR:
		if (IsPlayerOutsideGarage())
			m_eGarageState = GS_OPENED;
		break;
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
		}
}

static void
StoreCarsOfHideOut(CGarage *garage)
{
	switch (garage->m_eGarageType) {
	case GARAGE_HIDEOUT_ONE:   garage->StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse1, MAX_STORED_CARS_IN_INDUSTRIAL); break;
	case GARAGE_HIDEOUT_TWO:   garage->StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse2, MAX_STORED_CARS_IN_COMMERCIAL); break;
	case GARAGE_HIDEOUT_THREE: garage->StoreAndRemoveCarsForThisHideout(CGarages::aCarsInSafeHouse3, MAX_STORED_CARS_IN_SUBURBAN);   break;
	default: break;
	}
}

static bool
RestoreCarsOfHideOut(CGarage *garage)
{
#ifdef FIX_BUGS
	bool bCreatedAllCars = false;
#else
	bool bCreatedAllCars;
#endif
	switch (garage->m_eGarageType) {
	case GARAGE_HIDEOUT_ONE:   bCreatedAllCars = garage->RestoreCarsForThisHideout(CGarages::aCarsInSafeHouse1); break;
	case GARAGE_HIDEOUT_TWO:   bCreatedAllCars = garage->RestoreCarsForThisHideout(CGarages::aCarsInSafeHouse2); break;
	case GARAGE_HIDEOUT_THREE: bCreatedAllCars = garage->RestoreCarsForThisHideout(CGarages::aCarsInSafeHouse3); break;
	default: break;
	}
	return bCreatedAllCars;
}

static void
SayThatGarageIsFull(CGarage *garage)
{
	if (garage->m_pDoor1) {
		if (((CVector2D)FindPlayerVehicle()->GetPosition() - (CVector2D)garage->m_pDoor1->GetPosition()).MagnitudeSqr() < SQR(DISTANCE_TO_SHOW_HIDEOUT_MESSAGE) &&
			CTimer::GetTimeInMilliseconds() - CGarages::LastTimeHelpMessage > TIME_BETWEEN_HIDEOUT_MESSAGES) {
			CHud::SetHelpMessage(TheText.Get("GA_21"), false); // You cannot store any more cars in this garage.
			CGarages::LastTimeHelpMessage = CTimer::GetTimeInMilliseconds();
		}
	}
}

static bool
IsFarEnoughToClose(float distance)
{
	return distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR) ||
		!FindPlayerVehicle() && distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT);
}

static bool
IsOneCarTooMany(CGarage *garage)
{
	return FindPlayerVehicle() &&
		garage->CountCarsWithCenterPointWithinGarage(FindPlayerVehicle()) >=
		CGarages::FindMaxNumStoredCarsForGarage(garage->m_eGarageType);
}

static void
CloseHideOutWithoutPlayer(CGarage *garage)
{
	float distance = garage->CalcDistToGarageRectangleSquared(FindPlayerCoors().x, FindPlayerCoors().y);
	// Close car doors either if player is far, or if he is in vehicle and garage is full,
	// or if player is very very far so that we can remove whatever is blocking garage door without him noticing
	if (IsFarEnoughToClose(distance) &&
		!garage->IsAnyCarBlockingDoor())
		garage->m_eGarageState = GS_CLOSING;
	else if (IsOneCarTooMany(garage)) {
		garage->m_eGarageState = GS_CLOSING;
	}
	else if (distance > SQR(DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE)) {
		garage->m_eGarageState = GS_CLOSING;
		garage->RemoveCarsBlockingDoorNotInside();
	}
}

static bool
IsNearEnoughToOpen(float distance)
{
	return distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT) ||
		distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR) && FindPlayerVehicle();
}

static bool
IsNoRoomForPlayersCar(CGarage *garage)
{
	return FindPlayerVehicle() && CGarages::CountCarsInHideoutGarage(garage->m_eGarageType) >= CGarages::FindMaxNumStoredCarsForGarage(garage->m_eGarageType);
}

static void
OpenHideOutForPlayer(CGarage *garage)
{
	float distance = garage->CalcDistToGarageRectangleSquared(FindPlayerCoors().x, FindPlayerCoors().y);
	if (IsNearEnoughToOpen(distance)) {
		if (IsNoRoomForPlayersCar(garage)) {
			SayThatGarageIsFull(garage);
		}
		else {
			bool bCreatedAllCars = RestoreCarsOfHideOut(garage);
			if (bCreatedAllCars)
				garage->m_eGarageState = GS_OPENING;
		}
	}
}

static void
OpenDoorOfHideOut(CGarage *garage)
{
	garage->m_fDoorPos = Min(garage->m_fDoorHeight, garage->m_fDoorPos + HIDEOUT_DOOR_SPEED_COEFFICIENT * (garage->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
	if (garage->m_fDoorPos == garage->m_fDoorHeight) {
		garage->m_eGarageState = GS_OPENED;
		DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
	}
	garage->UpdateDoorsHeight();
}

static void
FinishClosingHideOut(CGarage *garage)
{
	if (!garage->IsPlayerOutsideGarage())
		garage->m_eGarageState = GS_OPENING;
	else if (garage->m_fDoorPos == 0.0f) {
		DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		garage->m_eGarageState = GS_FULLYCLOSED;
		StoreCarsOfHideOut(garage);
	}
}

void CGarage::UpdateHideOutGarage()
{
	switch (m_eGarageState) {
	case GS_OPENED:
	{
		CloseHideOutWithoutPlayer(this);
		break;
	}
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - HIDEOUT_DOOR_SPEED_COEFFICIENT * (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		FinishClosingHideOut(this);
		UpdateDoorsHeight();
		break;
	case GS_FULLYCLOSED:
	{
		OpenHideOutForPlayer(this);
		break;
	}
	case GS_OPENING:
		OpenDoorOfHideOut(this);
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}
