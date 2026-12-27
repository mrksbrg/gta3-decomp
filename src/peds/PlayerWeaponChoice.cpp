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

bool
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

bool
IsAimingThroughScope()
{
	return TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON || TheCamera.PlayerWeaponMode.Mode == CCam::MODE_SNIPER || TheCamera.PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER;
}

bool
IsNotAimingThroughScope()
{
	return TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON && TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER && TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER;
}

bool
IsWeaponToFallBackTo(CPlayerPed *player)
{
	return player->m_nSelectedWepSlot == WEAPONTYPE_BASEBALLBAT && player->HasWeapon(WEAPONTYPE_BASEBALLBAT) || player->GetWeapon(player->m_nSelectedWepSlot).m_nAmmoTotal > 0 && player->m_nSelectedWepSlot != WEAPONTYPE_MOLOTOV && player->m_nSelectedWepSlot != WEAPONTYPE_GRENADE;
}

void
TakeSelectedWeapon(CPlayerPed *player)
{
	if (IsNotFighting(player->m_nPedState))
		player->MakeChangesForNewWeapon(player->m_nSelectedWepSlot);
}

void
SkipToLastWeapon(CPlayerPed *player)
{
	if (player->m_nSelectedWepSlot < WEAPONTYPE_UNARMED)
		player->m_nSelectedWepSlot = WEAPONTYPE_DETONATOR;
}

bool
SwitchesToNextWeapon(CPlayerPed *player, CPad *padUsed)
{
#ifdef VC_PED_PORTS
	return padUsed->CycleWeaponRightJustDown() && !player->m_pPointGunAt && !player->bDontAllowWeaponChange;
#else
	return padUsed->CycleWeaponRightJustDown() && !player->m_pPointGunAt;
#endif
}

bool
SwitchesToPreviousWeapon(CPlayerPed *player, CPad *padUsed)
{
#ifdef VC_PED_PORTS
	return padUsed->CycleWeaponLeftJustDown() && !player->m_pPointGunAt && !player->bDontAllowWeaponChange;
#else
	return padUsed->CycleWeaponLeftJustDown() && !player->m_pPointGunAt;
#endif
}
