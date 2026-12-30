#include "common.h"
#include "Pickups.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Pools.h"
#include "World.h"
#include "ValueTable.h"

static void
TakeAwayStar(CPlayerPed *player)
{
	int32 level = FindPlayerPed()->m_pWanted->GetWantedLevel() - 1;
	if (level < 0) level = 0;
	player->SetWantedLevel(level);
}

static bool
TakeBonusOrBribe(int16 modelIndex, CPlayerPed *player)
{
	if (modelIndex == MI_PICKUP_BONUS) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_BRIBE) {
		TakeAwayStar(player);
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_KILLFRENZY) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	}

	return false;
}

bool
CPickups::GivePlayerGoodiesWithPickUpMI(int16 modelIndex, int playerIndex)
{
	CPlayerPed *player;

	if (playerIndex <= 0) player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	else player = CWorld::Players[playerIndex].m_pPed;

	if (modelIndex == MI_PICKUP_ADRENALINE) {
		player->m_bAdrenalineActive = true;
		player->m_nAdrenalineTime = CTimer::GetTimeInMilliseconds() + 20000;
		player->m_fCurrentStamina = player->m_fMaxStamina;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_ADRENALINE, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_BODYARMOUR) {
		player->m_fArmour = 100.0f;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_ARMOUR, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_INFO) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_HEALTH) {
		player->m_fHealth = 100.0f;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_HEALTH, 0);
		return true;
	} else if (TakeBonusOrBribe(modelIndex, player)) {
		return true;
	}

	return false;
}

static const ValueRow<eWeaponType, int32> ModelsForWeapons[] = {
	{ WEAPONTYPE_BASEBALLBAT, MI_BASEBALL_BAT },
	{ WEAPONTYPE_COLT45, MI_COLT },
	{ WEAPONTYPE_UZI, MI_UZI },
	{ WEAPONTYPE_SHOTGUN, MI_SHOTGUN },
	{ WEAPONTYPE_AK47, MI_AK47 },
	{ WEAPONTYPE_M16, MI_M16 },
	{ WEAPONTYPE_SNIPERRIFLE, MI_SNIPER },
	{ WEAPONTYPE_ROCKETLAUNCHER, MI_ROCKETLAUNCHER },
	{ WEAPONTYPE_FLAMETHROWER, MI_FLAMETHROWER },
	{ WEAPONTYPE_MOLOTOV, MI_MOLOTOV },
	{ WEAPONTYPE_GRENADE, MI_GRENADE },
};

int32
CPickups::ModelForWeapon(eWeaponType weaponType)
{
	return FindValue<eWeaponType, int32>(ModelsForWeapons, weaponType, 0);
}

static const ValueRow<int32, eWeaponType> WeaponsForModels[] = {
	{ MI_GRENADE, WEAPONTYPE_GRENADE },
	{ MI_AK47, WEAPONTYPE_AK47 },
	{ MI_BASEBALL_BAT, WEAPONTYPE_BASEBALLBAT },
	{ MI_COLT, WEAPONTYPE_COLT45 },
	{ MI_MOLOTOV, WEAPONTYPE_MOLOTOV },
	{ MI_ROCKETLAUNCHER, WEAPONTYPE_ROCKETLAUNCHER },
	{ MI_SHOTGUN, WEAPONTYPE_SHOTGUN },
	{ MI_SNIPER, WEAPONTYPE_SNIPERRIFLE },
	{ MI_UZI, WEAPONTYPE_UZI },
	{ MI_MISSILE, WEAPONTYPE_UNARMED },
	{ MI_M16, WEAPONTYPE_M16 },
	{ MI_FLAMETHROWER, WEAPONTYPE_FLAMETHROWER },
};

eWeaponType
CPickups::WeaponForModel(int32 model)
{
	if (model == MI_PICKUP_BODYARMOUR) return WEAPONTYPE_ARMOUR;
	return FindValue<int32, eWeaponType>(WeaponsForModels, model, WEAPONTYPE_UNARMED);
}
