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

static bool
IsNotInFirstPersonWeaponMode(void)
{
	return TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON_RUNABOUT
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER_RUNABOUT
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER
		&& TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER_RUNABOUT;
}

static bool
IsNotFighting(PedState state)
{
	return state != PED_ATTACK && state != PED_AIM_GUN && state != PED_FIGHT;
}

static bool
IsAimingThroughScope()
{
	return TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON || TheCamera.PlayerWeaponMode.Mode == CCam::MODE_SNIPER || TheCamera.PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER;
}

static bool
IsNotAimingThroughScope()
{
	return TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON && TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER && TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER;
}

static bool
IsWeaponToFallBackTo(CPlayerPed *player)
{
	return player->m_nSelectedWepSlot == WEAPONTYPE_BASEBALLBAT && player->HasWeapon(WEAPONTYPE_BASEBALLBAT) || player->GetWeapon(player->m_nSelectedWepSlot).m_nAmmoTotal > 0 && player->m_nSelectedWepSlot != WEAPONTYPE_MOLOTOV && player->m_nSelectedWepSlot != WEAPONTYPE_GRENADE;
}

static void
TakeSelectedWeapon(CPlayerPed *player)
{
	if (IsNotFighting(player->m_nPedState))
		player->MakeChangesForNewWeapon(player->m_nSelectedWepSlot);
}

static void
SkipToLastWeapon(CPlayerPed *player)
{
	if (player->m_nSelectedWepSlot < WEAPONTYPE_UNARMED)
		player->m_nSelectedWepSlot = WEAPONTYPE_DETONATOR;
}

static bool
SwitchesToNextWeapon(CPlayerPed *player, CPad *padUsed)
{
#ifdef VC_PED_PORTS
	return padUsed->CycleWeaponRightJustDown() && !player->m_pPointGunAt && !player->bDontAllowWeaponChange;
#else
	return padUsed->CycleWeaponRightJustDown() && !player->m_pPointGunAt;
#endif
}

static bool
SwitchesToPreviousWeapon(CPlayerPed *player, CPad *padUsed)
{
#ifdef VC_PED_PORTS
	return padUsed->CycleWeaponLeftJustDown() && !player->m_pPointGunAt && !player->bDontAllowWeaponChange;
#else
	return padUsed->CycleWeaponLeftJustDown() && !player->m_pPointGunAt;
#endif
}

static bool
CanUseSelectedWeapon(CPlayerPed *player)
{
	return player->HasWeapon(player->m_nSelectedWepSlot) && player->GetWeapon(player->m_nSelectedWepSlot).HasWeaponAmmoToBeUsed();
}

// I think R* also used goto in here.
void
CPlayerPed::ProcessWeaponSwitch(CPad *padUsed)
{
	if (CDarkel::FrenzyOnGoing())
		goto switchDetectDone;

	if (SwitchesToNextWeapon(this, padUsed)) {

		if (IsNotInFirstPersonWeaponMode()) {

			for (m_nSelectedWepSlot = m_currentWeapon + 1; m_nSelectedWepSlot < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; ++m_nSelectedWepSlot) {
				if (CanUseSelectedWeapon(this)) {
					goto switchDetectDone;
				}
			}
			m_nSelectedWepSlot = WEAPONTYPE_UNARMED;
		}
	} else if (SwitchesToPreviousWeapon(this, padUsed)) {
		if (IsNotAimingThroughScope()) {

			for (m_nSelectedWepSlot = m_currentWeapon - 1; ; --m_nSelectedWepSlot) {
				SkipToLastWeapon(this);

				if (CanUseSelectedWeapon(this)) {
					goto switchDetectDone;
				}
			}
		}
	// Out of ammo, switch to another weapon
	} else if (CWeaponInfo::GetWeaponInfo((eWeaponType)m_currentWeapon)->m_eWeaponFire != WEAPON_FIRE_MELEE) {
		if (GetWeapon(m_currentWeapon).m_nAmmoTotal <= 0) {
			if (IsAimingThroughScope())
				return;

			for (m_nSelectedWepSlot = m_currentWeapon - 1; m_nSelectedWepSlot >= 0; --m_nSelectedWepSlot) {
				if (IsWeaponToFallBackTo(this)) {
					goto switchDetectDone;
				}
			}
			m_nSelectedWepSlot = WEAPONTYPE_UNARMED;
		}
	}

switchDetectDone:
	if (m_nSelectedWepSlot != m_currentWeapon) {
		TakeSelectedWeapon(this);
	}
}
