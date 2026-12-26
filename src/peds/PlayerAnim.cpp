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
HasNoSmallGun(CPlayerPed *player)
{
	return player->GetWeapon()->m_eWeaponType != WEAPONTYPE_COLT45 && player->GetWeapon()->m_eWeaponType != WEAPONTYPE_UZI;
}

static void
ChooseAnimGroupOfWeapon(CPlayerPed *player, AssocGroupId &groupToSet)
{
	if (player->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT) {
		groupToSet = ASSOCGRP_PLAYERBBBAT;
	} else if (HasNoSmallGun(player)) {
		if (!player->GetWeapon()->IsType2Handed()) {
			groupToSet = ASSOCGRP_PLAYER;
		} else {
			groupToSet = ASSOCGRP_PLAYER2ARMED;
		}
	} else {
		groupToSet = ASSOCGRP_PLAYER1ARMED;
	}
}

static bool
HoldsRocketLauncher(CPlayerPed *player)
{
	return player->GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER;
}

#ifdef PC_PLAYER_CONTROLS
static bool
IsWalkingSideways(CPlayerPed *player)
{
	return player->m_fWalkAngle <= -DEGTORAD(50.0f) || player->m_fWalkAngle >= DEGTORAD(50.0f);
}

static void
ChooseStrafeLeftGroup(CPlayerPed *player, AssocGroupId &groupToSet)
{
	if (HoldsRocketLauncher(player))
		groupToSet = ASSOCGRP_ROCKETLEFT;
	else
		groupToSet = ASSOCGRP_PLAYERLEFT;
}

static void
ChooseStrafeRightGroup(CPlayerPed *player, AssocGroupId &groupToSet)
{
	if (HoldsRocketLauncher(player))
		groupToSet = ASSOCGRP_ROCKETRIGHT;
	else
		groupToSet = ASSOCGRP_PLAYERRIGHT;
}

static void
ChooseStrafeBackGroup(CPlayerPed *player, AssocGroupId &groupToSet)
{
	if (HoldsRocketLauncher(player))
		groupToSet = ASSOCGRP_ROCKETBACK;
	else
		groupToSet = ASSOCGRP_PLAYERBACK;
}

static void
ChooseStrafeAnimGroup(CPlayerPed *player, AssocGroupId &groupToSet)
{
	if (player->m_fWalkAngle >= -DEGTORAD(130.0f) && player->m_fWalkAngle <= DEGTORAD(130.0f)) {
		if (player->m_fWalkAngle > 0.0f) {
			ChooseStrafeLeftGroup(player, groupToSet);
		} else {
			ChooseStrafeRightGroup(player, groupToSet);
		}
	} else {
		ChooseStrafeBackGroup(player, groupToSet);
	}
}
#endif

#ifdef PC_PLAYER_CONTROLS
static bool
IsStrafing(CPlayerPed *player)
{
	return IsWalkingSideways(player)
		&& TheCamera.Cams[TheCamera.ActiveCam].Using3rdPersonMouseCam()
		&& player->CanStrafeOrMouseControl();
}
#endif

void
CPlayerPed::ProcessAnimGroups(void)
{
	AssocGroupId groupToSet;

#ifdef PC_PLAYER_CONTROLS
	if (IsStrafing(this)) {

		ChooseStrafeAnimGroup(this, groupToSet);
	} else
#endif
	{
		if (HoldsRocketLauncher(this)) {
			groupToSet = ASSOCGRP_PLAYERROCKET;
		} else {
			ChooseAnimGroupOfWeapon(this, groupToSet);
		}
	}

	if (m_animGroup != groupToSet) {
		m_animGroup = groupToSet;
		ReApplyMoveAnims();
	}
}
