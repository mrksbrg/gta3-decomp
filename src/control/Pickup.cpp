#include "common.h"
#include "main.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Garages.h"
#include "Pad.h"
#include "Pickups.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Pools.h"
#include "Script.h"
#include "SpecialFX.h"
#include "WaterLevel.h"
#include "World.h"

extern uint16 CostOfWeapon[20];

inline void
CPickup::Remove()
{
	CWorld::Remove(m_pObject);
	delete m_pObject;

	m_bRemoved = true;
	m_pObject = nil;
	m_eType = PICKUP_NONE;
}

static void
MarkObjectForSale(uint8 type, CObject *object)
{
	switch (type)
	{
	case PICKUP_IN_SHOP:
		object->bPickupObjWithMessage = true;
		object->bOutOfStock = false;
		break;
	case PICKUP_ON_STREET:
	case PICKUP_ONCE:
	case PICKUP_ONCE_TIMEOUT:
	case PICKUP_COLLECTABLE1:
	case PICKUP_MONEY:
	case PICKUP_MINE_INACTIVE:
	case PICKUP_MINE_ARMED:
	case PICKUP_NAUTICAL_MINE_INACTIVE:
	case PICKUP_NAUTICAL_MINE_ARMED:
	case PICKUP_FLOATINGPACKAGE:
	case PICKUP_ON_STREET_SLOW:
		object->bPickupObjWithMessage = false;
		object->bOutOfStock = false;
		break;
	case PICKUP_IN_SHOP_OUT_OF_STOCK:
		object->bPickupObjWithMessage = false;
		object->bOutOfStock = true;
		object->bRenderScorched = true;
		break;
	case PICKUP_FLOATINGPACKAGE_FLOATING:
	default:
		break;
	}
}

CObject *
CPickup::GiveUsAPickUpObject(int32 handle)
{
	CObject *object;

	if (handle >= 0) {
		CPools::MakeSureSlotInObjectPoolIsEmpty(handle);
		object = new (handle) CObject(m_eModelIndex, false);
	} else
		object = new CObject(m_eModelIndex, false);

	if (object == nil) return nil;
	object->ObjectCreatedBy = MISSION_OBJECT;
	object->SetPosition(m_vecPos);
	object->SetOrientation(0.0f, 0.0f, -HALFPI);
	object->GetMatrix().UpdateRW();
	object->UpdateRwFrame();

	object->bAffectedByGravity = false;
	object->bExplosionProof = true;
	object->bUsesCollision = false;
	object->bIsPickup = true;

	object->m_nBonusValue = m_eModelIndex == MI_PICKUP_BONUS ? m_nQuantity : 0;

	MarkObjectForSale(m_eType, object);
	return object;
}

static bool
IsNoTimeForRampage(void)
{
	return CTheScripts::IsPlayerOnAMission() || CDarkel::FrenzyOnGoing() || !CGame::nastyGame;
}

bool
CPickup::CanBePickedUp(CPlayerPed *player)
{
	bool cannotBePickedUp =
		(m_pObject->GetModelIndex() == MI_PICKUP_BODYARMOUR && player->m_fArmour > 99.5f)
		|| (m_pObject->GetModelIndex() == MI_PICKUP_HEALTH && player->m_fHealth > 99.5f)
		|| (m_pObject->GetModelIndex() == MI_PICKUP_BRIBE && player->m_pWanted->GetWantedLevel() == 0)
		|| (m_pObject->GetModelIndex() == MI_PICKUP_KILLFRENZY && (IsNoTimeForRampage()));
	return !cannotBePickedUp;
}

static bool
IsOutOfReach(CPickup *pickup, float dist)
{
	return dist > 100.0f || pickup->m_eType == PICKUP_IN_SHOP && dist > 2.4f;
}

static bool
HasTimedOut(CPickup *pickup)
{
	return !pickup->m_bRemoved && (pickup->m_eType == PICKUP_ONCE_TIMEOUT || pickup->m_eType == PICKUP_MONEY) && CTimer::GetTimeInMilliseconds() > pickup->m_nTimer;
}

static void
RespawnPickup(CPickup *pickup)
{
	float dist = (FindPlayerCoors().x - pickup->m_vecPos.x) * (FindPlayerCoors().x - pickup->m_vecPos.x) + (FindPlayerCoors().y - pickup->m_vecPos.y) * (FindPlayerCoors().y - pickup->m_vecPos.y);
	if (IsOutOfReach(pickup, dist)) {
		pickup->m_pObject = pickup->GiveUsAPickUpObject(-1);
		if (pickup->m_pObject) {
			CWorld::Add(pickup->m_pObject);
			pickup->m_bRemoved = false;
		}
	}
}

static void
SetRespawnTimer(CPickup *pickup)
{
	if (pickup->m_eType == PICKUP_ON_STREET) {
		pickup->m_nTimer = CTimer::GetTimeInMilliseconds() + 30000;
	} else if (pickup->m_eType == PICKUP_ON_STREET_SLOW) {
		if (MI_PICKUP_BRIBE == pickup->m_pObject->GetModelIndex())
			pickup->m_nTimer = CTimer::GetTimeInMilliseconds() + 300000;
		else
			pickup->m_nTimer = CTimer::GetTimeInMilliseconds() + 720000;
	}
}

static void
GiveFoundWeapon(CPickup *pickup, CPlayerPed *player)
{
	if (CPickups::WeaponForModel(pickup->m_pObject->GetModelIndex())) {
		player->GiveWeapon(CPickups::WeaponForModel(pickup->m_pObject->GetModelIndex()), pickup->m_nQuantity != 0 ? pickup->m_nQuantity : AmmoForWeapon[CPickups::WeaponForModel(pickup->m_pObject->GetModelIndex())]);
		if (player->m_nSelectedWepSlot == player->GetWeaponSlot(WEAPONTYPE_UNARMED))
			player->m_nSelectedWepSlot = player->GetWeaponSlot(CPickups::WeaponForModel(pickup->m_pObject->GetModelIndex()));
	}
	DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON, pickup->m_pObject->GetModelIndex() - MI_GRENADE);
}

static void
RemoveObject(CPickup *pickup)
{
	CWorld::Remove(pickup->m_pObject);
	delete pickup->m_pObject;
	pickup->m_pObject = nil;
}

void
CPickup::BuyInShop(CPlayerPed *player, int playerId, bool &result)
{
	if (CWorld::Players[playerId].m_nMoney < CostOfWeapon[CPickups::WeaponForModel(m_pObject->GetModelIndex())]) {
		CGarages::TriggerMessage("PU_MONY", -1, 6000, -1);
	} else {
		CWorld::Players[playerId].m_nMoney -= CostOfWeapon[CPickups::WeaponForModel(m_pObject->GetModelIndex())];
		if (!CPickups::GivePlayerGoodiesWithPickUpMI(m_pObject->GetModelIndex(), playerId)) {
			player->GiveWeapon(CPickups::WeaponForModel(m_pObject->GetModelIndex()), AmmoForWeapon[CPickups::WeaponForModel(m_pObject->GetModelIndex())]);
			player->m_nSelectedWepSlot = player->GetWeaponSlot(CPickups::WeaponForModel(m_pObject->GetModelIndex()));
			DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON_BOUGHT, m_pObject->GetModelIndex() - MI_GRENADE);
		}
		result = true;
		RemoveObject(this);
		m_nTimer = CTimer::GetTimeInMilliseconds() + 5000;
		m_bRemoved = true;
	}
}

void
CPickup::TakeFromStreet(CPlayerPed *player, CVehicle *vehicle, int playerId, bool &result)
{
	if (!CPickups::GivePlayerGoodiesWithPickUpMI(m_pObject->GetModelIndex(), playerId)) {
		if (CPickups::WeaponForModel(m_pObject->GetModelIndex())) {
			player->GiveWeapon(CPickups::WeaponForModel(m_pObject->GetModelIndex()), m_nQuantity != 0 ? m_nQuantity : AmmoForWeapon_OnStreet[CPickups::WeaponForModel(m_pObject->GetModelIndex())]);
			if (player->m_nSelectedWepSlot == player->GetWeaponSlot(WEAPONTYPE_UNARMED)) {
				player->m_nSelectedWepSlot = player->GetWeaponSlot(CPickups::WeaponForModel(m_pObject->GetModelIndex()));
			}
			DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON, m_pObject->GetModelIndex() - MI_GRENADE);
		} else if (m_pObject->GetModelIndex() == MI_PICKUP_CAMERA && vehicle != nil) {
			DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
			CPickups::bPickUpcamActivated = true;
			CPickups::pPlayerVehicle = FindPlayerVehicle();
			CPickups::StaticCamCoors = m_pObject->GetPosition();
			CPickups::StaticCamStartTime = CTimer::GetTimeInMilliseconds();
		}
	}
	SetRespawnTimer(this);

	result = true;
	RemoveObject(this);
	m_bRemoved = true;
}

static void
FindVehicleOnMine(CPickup *pickup, bool &touched)
{
	for (int32 i = CPools::GetVehiclePool()->GetSize()-1; i >= 0; i--) {
		CVehicle *vehicle = CPools::GetVehiclePool()->GetSlot(i);
		if (vehicle != nil && vehicle->IsSphereTouchingVehicle(pickup->m_pObject->GetPosition().x, pickup->m_pObject->GetPosition().y, pickup->m_pObject->GetPosition().z, 1.5f)) {
			touched = true;
#ifdef FIX_BUGS
			break;
#endif
		}
	}
}

void
CPickup::ArmNauticalMine(float &waterLevel)
{
	if (CWaterLevel::GetWaterLevel(m_pObject->GetPosition().x, m_pObject->GetPosition().y, m_pObject->GetPosition().z + 5.0f, &waterLevel, false))
		m_pObject->GetMatrix().GetPosition().z = waterLevel + 0.6f;

	m_pObject->GetMatrix().UpdateRW();
	m_pObject->UpdateRwFrame();

	bool touched = false;
	FindVehicleOnMine(this, touched);

	if (!touched) {
		m_eType = PICKUP_NAUTICAL_MINE_ARMED;
		m_nTimer = CTimer::GetTimeInMilliseconds() + 10000;
	}
}

static bool
IsVehicleTouching(CVehicle *vehicle, CObject *object)
{
	return vehicle->IsSphereTouchingVehicle(object->GetPosition().x, object->GetPosition().y, object->GetPosition().z, 2.0f);
}

void
CPickup::FloatPackage(CVehicle *vehicle, float &waterLevel, bool &result)
{
	if (CWaterLevel::GetWaterLevel(m_pObject->GetPosition().x, m_pObject->GetPosition().y, m_pObject->GetPosition().z + 5.0f, &waterLevel, false))
		m_pObject->GetMatrix().GetPosition().z = waterLevel;

	m_pObject->GetMatrix().UpdateRW();
	m_pObject->UpdateRwFrame();
	if (vehicle != nil && IsVehicleTouching(vehicle, m_pObject)) {
		Remove();
		result = true;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_FLOAT_PACKAGE, 0);
	}
}

void
CPickup::DropPackageInWater(float &waterLevel)
{
	m_pObject->m_vecMoveSpeed.z -= 0.01f * CTimer::GetTimeStep();
	m_pObject->GetMatrix().GetPosition() += m_pObject->GetMoveSpeed() * CTimer::GetTimeStep();

	m_pObject->GetMatrix().UpdateRW();
	m_pObject->UpdateRwFrame();
	if (CWaterLevel::GetWaterLevel(m_pObject->GetPosition().x, m_pObject->GetPosition().y, m_pObject->GetPosition().z + 5.0f, &waterLevel, false) && waterLevel >= m_pObject->GetPosition().z)
		m_eType = PICKUP_FLOATINGPACKAGE_FLOATING;
}

void
CPickup::TakeCollectable(int playerId, bool &result)
{
	CWorld::Players[playerId].m_nCollectedPackages++;
	CWorld::Players[playerId].m_nMoney += 1000;

	if (CWorld::Players[playerId].m_nCollectedPackages == CWorld::Players[playerId].m_nTotalPackages) {
		printf("All collectables have been picked up\n");
		CGarages::TriggerMessage("CO_ALL", -1, 5000, -1);
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 1000000;
	} else
		CGarages::TriggerMessage("CO_ONE", CWorld::Players[CWorld::PlayerInFocus].m_nCollectedPackages, 5000, CWorld::Players[CWorld::PlayerInFocus].m_nTotalPackages);

	result = true;
	Remove();
	DMAudio.PlayFrontEndSound(SOUND_PICKUP_HIDDEN_PACKAGE, 0);
}

static void
TouchOnFoot(CPickup *pickup, CPlayerPed *player, bool &isPickupTouched)
{
	if (Abs(player->GetPosition().z - pickup->m_pObject->GetPosition().z) < 2.0f) {
		if ((player->GetPosition().x - pickup->m_pObject->GetPosition().x) * (player->GetPosition().x - pickup->m_pObject->GetPosition().x) +
			(player->GetPosition().y - pickup->m_pObject->GetPosition().y) * (player->GetPosition().y - pickup->m_pObject->GetPosition().y) < 1.8f)
			isPickupTouched = true;
	}
}

static void
TouchBribe(CPickup *pickup, CPlayerPed *player, CVehicle *vehicle, bool &isPickupTouched)
{
	if (vehicle != nil) {
		if (IsVehicleTouching(vehicle, pickup->m_pObject))
			isPickupTouched = true;
	}
	else {
		TouchOnFoot(pickup, player, isPickupTouched);
	}
}

static bool
IsTouched(CPickup *pickup, CPlayerPed *player, CVehicle *vehicle)
{
	bool isPickupTouched = false;
	if (pickup->m_pObject->GetModelIndex() == MI_PICKUP_BRIBE) {
		TouchBribe(pickup, player, vehicle, isPickupTouched);
	} else if (pickup->m_pObject->GetModelIndex() == MI_PICKUP_CAMERA) {
		if (vehicle != nil && IsVehicleTouching(vehicle, pickup->m_pObject)) {
			isPickupTouched = true;
		}
	} else if (vehicle == nil) {
		TouchOnFoot(pickup, player, isPickupTouched);
	}
	return isPickupTouched;
}

void
CPickup::GiveToPlayer(CPlayerPed *player, CVehicle *vehicle, int playerId, bool &result)
{
	CPad::GetPad(0)->StartShake(120, 100);
	switch (m_eType)
	{
	case PICKUP_IN_SHOP:
		BuyInShop(player, playerId, result);
		break;
	case PICKUP_ON_STREET:
	case PICKUP_ON_STREET_SLOW:
		TakeFromStreet(player, vehicle, playerId, result);
		break;
	case PICKUP_ONCE:
	case PICKUP_ONCE_TIMEOUT:
		if (!CPickups::GivePlayerGoodiesWithPickUpMI(m_pObject->GetModelIndex(), playerId)) {
			GiveFoundWeapon(this, player);
		}
		result = true;
		Remove();
		break;
	case PICKUP_COLLECTABLE1:
		TakeCollectable(playerId, result);
		break;
	case PICKUP_MONEY:
		CWorld::Players[playerId].m_nMoney += m_nQuantity;
		sprintf(gString, "$%d", m_nQuantity);
#ifdef MONEY_MESSAGES
		CMoneyMessages::RegisterOne(m_vecPos + CVector(0.0f, 0.0f, 1.0f), gString, { 0, 255, 0, 0.5f, 0.5f });
#endif
		result = true;
		Remove();
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_MONEY, 0);
		break;
	default:
		break;
	}
}

void
CPickup::ExplodeMine(void)
{
	bool explode = false;
	if (CTimer::GetTimeInMilliseconds() > m_nTimer)
		explode = true;
#ifdef FIX_BUGS
	else// added else here since vehicle lookup is useless
#endif
	{
		FindVehicleOnMine(this, explode);
	}
	if (explode) {
		CExplosion::AddExplosion(nil, nil, EXPLOSION_MINE, m_pObject->GetPosition(), 0);
		Remove();
	}
}

static void
ArmMine(CPickup *pickup, CVehicle *vehicle)
{
	if (vehicle != nil && !IsVehicleTouching(vehicle, pickup->m_pObject)) {
		pickup->m_eType = PICKUP_MINE_ARMED;
		pickup->m_nTimer = CTimer::GetTimeInMilliseconds() + 10000;
	}
}

static void
FloatMine(CPickup *pickup, float &waterLevel)
{
	if (CWaterLevel::GetWaterLevel(pickup->m_pObject->GetPosition().x, pickup->m_pObject->GetPosition().y, pickup->m_pObject->GetPosition().z + 5.0f, &waterLevel, false))
		pickup->m_pObject->GetMatrix().GetPosition().z = waterLevel + 0.6f;

	pickup->m_pObject->GetMatrix().UpdateRW();
	pickup->m_pObject->UpdateRwFrame();
}

void
CPickup::UpdateMine(CVehicle *vehicle, bool &result)
{
	float waterLevel;

	switch (m_eType)
	{
	case PICKUP_MINE_INACTIVE:
		ArmMine(this, vehicle);
		break;
	case PICKUP_NAUTICAL_MINE_INACTIVE:
		ArmNauticalMine(waterLevel);
		break;
	case PICKUP_NAUTICAL_MINE_ARMED:
		FloatMine(this, waterLevel);
		// no break here
	case PICKUP_MINE_ARMED:
	{
		ExplodeMine();
		break;
	}
	case PICKUP_FLOATINGPACKAGE:
		DropPackageInWater(waterLevel);
		break;
	case PICKUP_FLOATINGPACKAGE_FLOATING:
		FloatPackage(vehicle, waterLevel, result);
		break;
	default: break;
	}
}

static void
RespawnInTime(CPickup *pickup)
{
	if (CTimer::GetTimeInMilliseconds() > pickup->m_nTimer) {
		// respawn pickup if we're far enough
		RespawnPickup(pickup);
	}
}

bool
CPickup::Update(CPlayerPed *player, CVehicle *vehicle, int playerId)
{
	bool result = false;

	if (m_bRemoved) {
		RespawnInTime(this);
		return false;
	}

	if (!m_pObject) return false;

	if (!IsMine()) {
		// let's check if we touched the pickup
		bool isPickupTouched = IsTouched(this, player, vehicle);

		// if we didn't then we've got nothing to do
		if (isPickupTouched && CanBePickedUp(player)) {
			GiveToPlayer(player, vehicle, playerId, result);
		}
	} else {
		UpdateMine(vehicle, result);
	}
	if (HasTimedOut(this))
		Remove();
	return result;
}
