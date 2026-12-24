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

void
CPlayerPed::ProcessAnimGroups(void)
{
	AssocGroupId groupToSet;

#ifdef PC_PLAYER_CONTROLS
	if ((m_fWalkAngle <= -DEGTORAD(50.0f) || m_fWalkAngle >= DEGTORAD(50.0f))
		&& TheCamera.Cams[TheCamera.ActiveCam].Using3rdPersonMouseCam()
		&& CanStrafeOrMouseControl()) {

		if (m_fWalkAngle >= -DEGTORAD(130.0f) && m_fWalkAngle <= DEGTORAD(130.0f)) {
			if (m_fWalkAngle > 0.0f) {
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER)
					groupToSet = ASSOCGRP_ROCKETLEFT;
				else
					groupToSet = ASSOCGRP_PLAYERLEFT;
			} else {
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER)
					groupToSet = ASSOCGRP_ROCKETRIGHT;
				else
					groupToSet = ASSOCGRP_PLAYERRIGHT;
			}
		} else {
			if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER)
				groupToSet = ASSOCGRP_ROCKETBACK;
			else
				groupToSet = ASSOCGRP_PLAYERBACK;
		}
	} else
#endif
	{
		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER) {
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
