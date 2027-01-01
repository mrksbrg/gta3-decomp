#include "common.h"
#include "main.h"
#include "RpAnimBlend.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendAssociation.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "Darkel.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "General.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Stats.h"
#include "TempColModels.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "WaterLevel.h"
#include "World.h"
#include "PedFightStrikeHelpers.h"

extern FightMove tFightMoves[NUM_FIGHTMOVES];

static void
PushHitPed(CPed *ped, int damageMult, CVector &attackDistance, CPed *nearPed)
{
	attackDistance = nearPed->GetPosition() - ped->GetPosition();
	attackDistance.Normalise();
	attackDistance.z = 1.0f;
	nearPed->bIsStanding = false;

	float moveMult;
	if (ped->m_curFightMove == FIGHTMOVE_GROUNDKICK) {
		moveMult = Min(damageMult * 0.6f, 4.0f);
	} else {
		if (nearPed->m_nPedState != PED_DIE || damageMult >= 20) {
			moveMult = damageMult;
		} else {
			moveMult = Min(damageMult * 2.0f, 14.0f);
		}
	}

	nearPed->ApplyMoveForce(moveMult * 0.6f * attackDistance);
}

void
TurnDirection(int &direction)
{
	if (CGeneral::GetRandomNumber() & 1) {
		direction++;
		if (direction > 3)
			direction -= 4;
	}
}

float
FindReach(CPed *ped, CPed *nearPed)
{
	float maxDistanceToBeBeaten;
	if (ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		maxDistanceToBeBeaten = nearPed->GetBoundRadius() + tFightMoves[ped->m_curFightMove].strikeRadius + 0.1f;
	else
		maxDistanceToBeBeaten = nearPed->GetBoundRadius() + tFightMoves[ped->m_curFightMove].strikeRadius;
	return maxDistanceToBeBeaten;
}

void
StrengthenHit(CPed *ped, int &damageMult)
{
	if (ped->IsPlayer()) {
		if (((CPlayerPed*)ped)->m_bAdrenalineActive)
			damageMult = 20;
	} else {
		damageMult *= ped->m_pedStats->m_attackStrength;
	}
}

void
DefendAgainstHit(CPed *ped, CPed *nearPed, int direction, int damageMult)
{
	// Mostly unused. if > 5, ANIM_HIT_WALK will be run, that's it.
	int unk2;
	if (ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED && !nearPed->IsPlayer())
		unk2 = 101;
	else
		unk2 = damageMult;

	nearPed->StartFightDefend(direction, tFightMoves[ped->m_curFightMove].hitLevel, unk2);
}

void
EndHit(CPed *ped, CPed *nearPed, int damageMult, CVector &attackDistance)
{
	if (nearPed->m_nPedState == PED_DIE || !nearPed->bIsStanding) {
		PushHitPed(ped, damageMult, attackDistance, nearPed);
	}
	CEventList::RegisterEvent(nearPed->m_nPedType == PEDTYPE_COP ? EVENT_ASSAULT_POLICE : EVENT_ASSAULT, { EVENT_ENTITY_PED, nearPed }, ped, 2000);
}
