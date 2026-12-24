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

#define PAD_MOVE_TO_GAME_WORLD_MOVE 60.0f

static bool
CanJumpNow(CPlayerPed *player, CPad *padUsed)
{
	return !player->bIsInTheAir && !(CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY))
		&& padUsed->JumpJustDown() && player->m_nPedState != PED_JUMP;
}

static void
UpdateScope(CPlayerPed *player, CPad *padUsed)
{
	player->ProcessWeaponSwitch(padUsed);
	TheCamera.PlayerExhaustion = (1.0f - (player->m_fCurrentStamina - -150.0f) / 300.0f) * 0.9f + 0.1f;

	if (!padUsed->GetTarget()) {
		player->RestorePreviousState();
		TheCamera.ClearPlayerWeaponMode();
	}
}

static void
UpdateScopedWeapon(CPlayerPed *player, bool fires)
{
	if (fires) {
		CVector firePos(0.0f, 0.0f, 0.6f);
		firePos = player->GetMatrix() * firePos;
		player->GetWeapon()->Fire(player, &firePos);
	}
	player->GetWeapon()->Update(player->m_audioEntityId);
}

void
CPlayerPed::PlayerControlSniper(CPad *padUsed)
{
	UpdateScope(this, padUsed);

	UpdateScopedWeapon(this, padUsed->WeaponJustDown());
}

void
CPlayerPed::PlayerControlM16(CPad *padUsed)
{
	UpdateScope(this, padUsed);

	UpdateScopedWeapon(this, padUsed->GetWeapon());
}

static bool
IsStuckInTheAir(CPlayerPed *player)
{
	return player->bUsesCollision && !player->bHitSteepSlope && (!player->bHitSomethingLastFrame || player->m_vecDamageNormal.z > 0.6f) && player->m_fDistanceTravelled < CTimer::GetTimeStepInSeconds() && player->m_vecMoveSpeed.MagnitudeSqr() < 0.01f;
}

static void
MoveInTheAir(CPlayerPed *player)
{
	if (player->bIsInTheAir) {
		if (IsStuckInTheAir(player)) {

			float angleSin = Sin(player->m_fRotationCur); // originally sin(DEGTORAD(RADTODEG(player->m_fRotationCur))) o_O
			float angleCos = Cos(player->m_fRotationCur);
			player->ApplyMoveForce(-angleSin * 3.0f, 3.0f * angleCos, 0.05f);
		}
	} else if (player->bIsLanding) {
		player->m_fMoveSpeed = 0.0f;
	}
}

static void
JumpOrDiveWhenAsked(CPlayerPed *player, CPad *padUsed)
{
	if (CanJumpNow(player, padUsed)) {
		player->ClearAttack();
		player->ClearWeaponTarget();
		if (player->m_nEvadeAmount != 0 && player->m_pEvadingFrom) {
			player->SetEvasiveDive((CPhysical*)player->m_pEvadingFrom, 1);
			player->m_nEvadeAmount = 0;
			player->m_pEvadingFrom = nil;
		} else {
			player->SetJump();
		}
	}
}

void
CPlayerPed::PlayerControl1stPersonRunAround(CPad *padUsed)
{
	float leftRight = padUsed->GetPedWalkLeftRight();
	float upDown = padUsed->GetPedWalkUpDown();
	float padMove = CVector2D(leftRight, upDown).Magnitude();
	float padMoveInGameUnit = padMove / PAD_MOVE_TO_GAME_WORLD_MOVE;
	if (padMoveInGameUnit > 0.0f) {
		m_fRotationDest = CGeneral::LimitRadianAngle(TheCamera.Orientation);
		m_fMoveSpeed = Min(padMoveInGameUnit, 0.07f * CTimer::GetTimeStep() + m_fMoveSpeed);
	} else {
		m_fMoveSpeed = 0.0f;
	}

	if (m_nPedState == PED_JUMP) {
		MoveInTheAir(this);
	}
	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY) && padUsed->GetSprint()) {
		m_nMoveState = PEDMOVE_SPRINT;
	}
	if (m_nPedState != PED_FIGHT)
		SetRealMoveAnim();

	JumpOrDiveWhenAsked(this, padUsed);
}
