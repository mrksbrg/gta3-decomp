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

extern FightMove tFightMoves[NUM_FIGHTMOVES];

static bool
IsLyingOnGround(CPed *hitTo)
{
	return hitTo->m_nPedState == PED_DEAD || hitTo->UseGroundColModel();
}

static bool
IsReactingToHit(CPed *hitTo)
{
	return hitTo->m_curFightMove > FIGHTMOVE_GROUNDKICK && hitTo->m_curFightMove < FIGHTMOVE_IDLE2NORM;
}

static bool
IsNotStriking(CPed *ped)
{
	return ped->m_curFightMove == FIGHTMOVE_NULL || ped->m_curFightMove >= FIGHTMOVE_HITFRONT;
}

void
CPed::PlayHitSound(CPed *hitTo)
{
	// That was very complicated to reverse for me...
	// First index is our fight move ID (from 1 to 12, total 12), second is the one of we fight with (from 13 to 22, total 10).
	enum {
		S33 = SOUND_FIGHT_PUNCH_33,
		S34 = SOUND_FIGHT_KICK_34,
		S35 = SOUND_FIGHT_HEADBUTT_35,
		S36 = SOUND_FIGHT_PUNCH_36,
		S37 = SOUND_FIGHT_PUNCH_37,
		S38 = SOUND_FIGHT_CLOSE_PUNCH_38,
		S39 = SOUND_FIGHT_PUNCH_39,
		S40 = SOUND_FIGHT_PUNCH_OR_KICK_BELOW_40 ,
		S41 = SOUND_FIGHT_PUNCH_41,
		S42 = SOUND_FIGHT_PUNCH_FROM_BEHIND_42,
		S43 = SOUND_FIGHT_KNEE_OR_KICK_43,
		S44 = SOUND_FIGHT_KICK_44,
		NO_SND = SOUND_NO_SOUND
	};
	uint16 hitSoundsByFightMoves[12][10] = {
		{S39,S42,S43,S43,S39,S39,S39,S39,S39,S42},
		{NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND},
		{NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND,NO_SND},
		{S39,S39,S39,S39,S33,S43,S39,S39,S39,S39},
		{S39,S39,S39,S39,S35,S39,S38,S38,S39,S39},
		{S39,S39,S39,S39,S33,S39,S41,S36,S39,S39},
		{S39,S39,S39,S39,S37,S40,S38,S38,S39,S39},
		{S39,S39,S39,S39,S34,S43,S44,S37,S39,S39},
		{S39,S39,S39,S39,S34,S43,S44,S37,S39,S39},
		{S39,S39,S39,S39,S34,S43,S44,S37,S39,S40},
		{S39,S39,S39,S39,S33,S39,S41,S37,S39,S40},
		{S39,S39,S39,S39,S39,S39,S39,S39,S33,S33}
	};

	// This is why first dimension is between FightMove 1 and 12.
	if (IsNotStriking(this))
		return;

	uint16 soundId;

	// And this is why second dimension is between 13 and 22.
	if (IsReactingToHit(hitTo)) {
		soundId = hitSoundsByFightMoves[m_curFightMove - FIGHTMOVE_STDPUNCH][hitTo->m_curFightMove - FIGHTMOVE_HITFRONT];

	} else {
		if (IsLyingOnGround(hitTo)) {	
			soundId = hitSoundsByFightMoves[m_curFightMove - FIGHTMOVE_STDPUNCH][FIGHTMOVE_HITONFLOOR - FIGHTMOVE_HITFRONT];
		} else {
			soundId = hitSoundsByFightMoves[m_curFightMove - FIGHTMOVE_STDPUNCH][FIGHTMOVE_HITFRONT - FIGHTMOVE_HITFRONT];
		}
	}

	if (soundId != NO_SND)
		DMAudio.PlayOneShot(m_audioEntityId, soundId, 0.0f);
}

static float
FindMoveMult(CPed *ped, int damageMult, CPed *nearPed)
{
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
	return moveMult;
}

static void
PushHitPed(CPed *ped, int damageMult, CVector &attackDistance, CPed *nearPed)
{
	attackDistance = nearPed->GetPosition() - ped->GetPosition();
	attackDistance.Normalise();
	attackDistance.z = 1.0f;
	nearPed->bIsStanding = false;

	float moveMult = FindMoveMult(ped, damageMult, nearPed);
	nearPed->ApplyMoveForce(moveMult * 0.6f * attackDistance);
}

static bool
IsWeakEnoughToFall(CPed *ped, CPed *nearPed, float curVictimHealth, float oldVictimHealth)
{
	return curVictimHealth < 40.0f && oldVictimHealth > 40.0f && !nearPed->IsPlayer() || nearPed->m_fHealth < 20.0f && oldVictimHealth > 20.0f || ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED && ped->IsPlayer() || nearPed->m_pedStats->m_flags & STAT_ONE_HIT_KNOCKDOWN;
}

static void
KnockDownWeakPed(CPed *ped, float oldVictimHealth, int direction, CPed *nearPed)
{
	if (!nearPed->OnGround()) {
		float curVictimHealth = nearPed->m_fHealth;
		if (curVictimHealth > 0.0f
			&& (IsWeakEnoughToFall(ped, nearPed, curVictimHealth, oldVictimHealth))) {

			nearPed->SetFall(0, (AnimationId)(direction + ANIM_STD_HIGHIMPACT_FRONT), 0);
			if (nearPed->m_nPedState == PED_FALL)
				nearPed->bIsStanding = false;
		}
	}
}

static void
TurnDirection(int &direction)
{
	if (CGeneral::GetRandomNumber() & 1) {
		direction++;
		if (direction > 3)
			direction -= 4;
	}
}

static float
FindReach(CPed *ped, CPed *nearPed)
{
	float maxDistanceToBeBeaten;
	if (ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		maxDistanceToBeBeaten = nearPed->GetBoundRadius() + tFightMoves[ped->m_curFightMove].strikeRadius + 0.1f;
	else
		maxDistanceToBeBeaten = nearPed->GetBoundRadius() + tFightMoves[ped->m_curFightMove].strikeRadius;
	return maxDistanceToBeBeaten;
}

static void
StrengthenHit(CPed *ped, int &damageMult)
{
	if (ped->IsPlayer()) {
		if (((CPlayerPed*)ped)->m_bAdrenalineActive)
			damageMult = 20;
	} else {
		damageMult *= ped->m_pedStats->m_attackStrength;
	}
}

static void
SpillBlood(const CVector &bloodPos, CVector &attackDistance)
{
	// Just for blood particle. We will restore it below.
	attackDistance /= (10.0f * attackDistance.Magnitude());
	for(int i=0; i<4; i++) {
		CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, attackDistance, nil, 0.0f, 0, 0, 0, 0);
	}
}

static void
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

static void
EndHit(CPed *ped, CPed *nearPed, int damageMult, CVector &attackDistance)
{
	if (nearPed->m_nPedState == PED_DIE || !nearPed->bIsStanding) {
		PushHitPed(ped, damageMult, attackDistance, nearPed);
	}
	CEventList::RegisterEvent(nearPed->m_nPedType == PEDTYPE_COP ? EVENT_ASSAULT_POLICE : EVENT_ASSAULT, EVENT_ENTITY_PED, nearPed, ped, 2000);
}

bool
CPed::FightStrike(CVector &touchedNodePos)
{
	CColModel *ourCol;
	CVector attackDistance;
	ePedPieceTypes closestPedPiece = PEDPIECE_TORSO;
	float maxDistanceToBeBeaten;
	CPed *nearPed;
	int state = m_fightState;
	bool pedFound = false;

	if (state == FIGHTSTATE_JUST_ATTACKED)
		return false;

	// Pointless code
	if (state > FIGHTSTATE_NO_MOVE)
		attackDistance = touchedNodePos - m_vecHitLastPos;

	for (int i = 0; i < m_numNearPeds; i++) {
		nearPed = m_nearPeds[i];
		maxDistanceToBeBeaten = FindReach(this, nearPed);

		if (nearPed->bUsesCollision || nearPed->m_nPedState == PED_DEAD) {
			CVector nearPedCentre = nearPed->GetBoundCentre();
			CVector potentialAttackDistance = nearPedCentre - touchedNodePos;

			// He can beat us
			if (sq(maxDistanceToBeBeaten) > potentialAttackDistance.MagnitudeSqr()) {

#ifdef PED_SKIN
				// Have to animate a skinned clump because the initial col model is useless
				if(IsClumpSkinned(GetClump()))
					ourCol = ((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->AnimatePedColModelSkinned(GetClump());
				else
#endif
				if (nearPed->OnGround() || !nearPed->IsPedHeadAbovePos(-0.3f)) {
					ourCol = &CTempColModels::ms_colModelPedGroundHit;
				} else {
#ifdef ANIMATE_PED_COL_MODEL
					ourCol = CPedModelInfo::AnimatePedColModel(((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->GetHitColModel(),
					                                           RpClumpGetFrame(GetClump()));
#else
					ourCol = ((CPedModelInfo*)CModelInfo::GetModelInfo(m_modelIndex))->GetHitColModel();
#endif
				}

				for (int j = 0; j < ourCol->numSpheres; j++) {
					attackDistance = nearPed->GetPosition() + ourCol->spheres[j].center;
					attackDistance -= touchedNodePos;
					CColSphere *ourPieces = ourCol->spheres;
					float maxDistanceToBeat = ourPieces[j].radius + tFightMoves[m_curFightMove].strikeRadius;

					// We can beat him too
					if (sq(maxDistanceToBeat) > attackDistance.MagnitudeSqr()) {
						pedFound = true;
						closestPedPiece = (ePedPieceTypes) ourPieces[j].piece;
						break;
					}
				}
			}
		}
		if (pedFound)
			break;
	}

	if (pedFound) {
		if (nearPed->IsPlayer() && nearPed->m_nPedState == PED_GETUP)
			return false;

		float oldVictimHealth = nearPed->m_fHealth;
		CVector bloodPos = 0.5f * attackDistance + touchedNodePos;
		int damageMult = tFightMoves[m_curFightMove].damage * ((CGeneral::GetRandomNumber() & 1) + 2) + 1;

		CVector2D diff (GetPosition() - nearPed->GetPosition());
		int direction = nearPed->GetLocalDirection(diff);
		StrengthenHit(this, damageMult);

		// Change direction if we used kick.
		if (m_curFightMove == FIGHTMOVE_KICK) {
			TurnDirection(direction);
		}
		nearPed->ReactToAttack(this);

		DefendAgainstHit(this, nearPed, direction, damageMult);
		PlayHitSound(nearPed);
		m_fightState = FIGHTSTATE_JUST_ATTACKED;
		RpAnimBlendClumpGetAssociation(GetClump(), tFightMoves[m_curFightMove].animId)->speed = 0.6f;
		if (!nearPed->DyingOrDead()) {
			nearPed->InflictDamage(this, WEAPONTYPE_UNARMED, damageMult * 3.0f, closestPedPiece, direction);
		}

		if (CGame::nastyGame
			&& tFightMoves[m_curFightMove].hitLevel > HITLEVEL_MEDIUM
			&& nearPed->m_nPedState == PED_DIE
			&& nearPed->GetIsOnScreen()) {

			SpillBlood(bloodPos, attackDistance);
		}
		KnockDownWeakPed(this, oldVictimHealth, direction, nearPed);
		EndHit(this, nearPed, damageMult, attackDistance);
	}

	if (m_fightState == FIGHTSTATE_NO_MOVE)
		m_fightState = FIGHTSTATE_1;

	m_vecHitLastPos = touchedNodePos;
	return false;
}
