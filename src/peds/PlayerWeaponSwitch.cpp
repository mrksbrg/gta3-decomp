#include "common.h"
#include "RwHelper.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Fire.h"
#include "DMAudio.h"
#include "Pad.h"
#include "Camera.h"
#include "WeaponEffects.h"
#include "ModelIndices.h"
#include "World.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "Pools.h"
#include "Darkel.h"
#include "CarCtrl.h"
#include "SaveBuf.h"
#include "PlayerWeaponChoice.h"

static bool
CanUseSelectedWeapon(CPlayerPed *player)
{
	return player->HasWeapon(player->m_nSelectedWepSlot) && player->GetWeapon(player->m_nSelectedWepSlot).HasWeaponAmmoToBeUsed();
}

static bool
FindNextUsableWeapon(CPlayerPed *player)
{
	for (player->m_nSelectedWepSlot = player->m_currentWeapon + 1; player->m_nSelectedWepSlot < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; ++player->m_nSelectedWepSlot) {
		if (CanUseSelectedWeapon(player)) {
			return true;
		}
	}
	return false;
}

static void
SelectNextWeapon(CPlayerPed *player)
{
	if (!FindNextUsableWeapon(player))
		player->m_nSelectedWepSlot = WEAPONTYPE_UNARMED;
}

static void
SelectPreviousWeapon(CPlayerPed *player)
{
	for (player->m_nSelectedWepSlot = player->m_currentWeapon - 1; ; --player->m_nSelectedWepSlot) {
		SkipToLastWeapon(player);

		if (CanUseSelectedWeapon(player)) {
			return;
		}
	}
}

static void
SelectWeaponToFallBackTo(CPlayerPed *player)
{
	for (player->m_nSelectedWepSlot = player->m_currentWeapon - 1; player->m_nSelectedWepSlot >= 0; --player->m_nSelectedWepSlot) {
		if (IsWeaponToFallBackTo(player)) {
			return;
		}
	}
	player->m_nSelectedWepSlot = WEAPONTYPE_UNARMED;
}

// I think R* also used goto in here.
static void
SelectNextWeaponIfAllowed(CPlayerPed *player)
{
	if (IsNotInFirstPersonWeaponMode()) {
		SelectNextWeapon(player);
	}
}

static void
SelectPreviousWeaponIfAllowed(CPlayerPed *player)
{
	if (IsNotAimingThroughScope()) {
		SelectPreviousWeapon(player);
	}
}

static bool
IsOutOfAmmo(CPlayerPed *player)
{
	return CWeaponInfo::GetWeaponInfo((eWeaponType)player->m_currentWeapon)->m_eWeaponFire != WEAPON_FIRE_MELEE &&
	       player->GetWeapon(player->m_currentWeapon).m_nAmmoTotal <= 0;
}

void
CPlayerPed::ProcessWeaponSwitch(CPad *padUsed)
{
	if (CDarkel::FrenzyOnGoing())
		goto switchDetectDone;

	if (SwitchesToNextWeapon(this, padUsed)) {

		SelectNextWeaponIfAllowed(this);
	} else if (SwitchesToPreviousWeapon(this, padUsed)) {
		SelectPreviousWeaponIfAllowed(this);
	// Out of ammo, switch to another weapon
	} else if (IsOutOfAmmo(this)) {
		if (IsAimingThroughScope())
			return;

		SelectWeaponToFallBackTo(this);
	}

switchDetectDone:
	if (m_nSelectedWepSlot != m_currentWeapon) {
		TakeSelectedWeapon(this);
	}
}
