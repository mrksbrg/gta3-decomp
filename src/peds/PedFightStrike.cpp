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
	if (m_curFightMove == FIGHTMOVE_NULL || m_curFightMove >= FIGHTMOVE_HITFRONT)
		return;

	uint16 soundId;

	// And this is why second dimension is between 13 and 22.
	if (hitTo->m_curFightMove > FIGHTMOVE_GROUNDKICK && hitTo->m_curFightMove < FIGHTMOVE_IDLE2NORM) {
		soundId = hitSoundsByFightMoves[m_curFightMove - FIGHTMOVE_STDPUNCH][hitTo->m_curFightMove - FIGHTMOVE_HITFRONT];

	} else {
		if (hitTo->m_nPedState == PED_DEAD || hitTo->UseGroundColModel()) {	
			soundId = hitSoundsByFightMoves[m_curFightMove - FIGHTMOVE_STDPUNCH][FIGHTMOVE_HITONFLOOR - FIGHTMOVE_HITFRONT];
		} else {
			soundId = hitSoundsByFightMoves[m_curFightMove - FIGHTMOVE_STDPUNCH][FIGHTMOVE_HITFRONT - FIGHTMOVE_HITFRONT];
		}
	}

	if (soundId != NO_SND)
		DMAudio.PlayOneShot(m_audioEntityId, soundId, 0.0f);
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
SpillBlood(const CVector &bloodPos, CVector &attackDistance)
{
	// Just for blood particle. We will restore it below.
	attackDistance /= (10.0f * attackDistance.Magnitude());
	for(int i=0; i<4; i++) {
		CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, attackDistance, nil, 0.0f, 0, 0, 0, 0);
	}
}

static bool
MustSpillBlood(CPed *ped, CPed *nearPed)
{
	return CGame::nastyGame
		&& tFightMoves[ped->m_curFightMove].hitLevel > HITLEVEL_MEDIUM
		&& nearPed->m_nPedState == PED_DIE
		&& nearPed->GetIsOnScreen();
}

static void
SpillBloodOfDying(CPed *ped, CPed *nearPed, const CVector &bloodPos, CVector &attackDistance)
{
	if (MustSpillBlood(ped, nearPed)) {

		SpillBlood(bloodPos, attackDistance);
	}
}

static void
TurnDirectionIfKicked(CPed *ped, int &direction)
{
	// Change direction if we used kick.
	if (ped->m_curFightMove == FIGHTMOVE_KICK) {
		TurnDirection(direction);
	}
}

static void
RememberStrike(CPed *ped, const CVector &touchedNodePos)
{
	if (ped->m_fightState == FIGHTSTATE_NO_MOVE)
		ped->m_fightState = FIGHTSTATE_1;

	ped->m_vecHitLastPos = touchedNodePos;
}

static void
HurtIfAlive(CPed *ped, CPed *nearPed, int damageMult, const tHitPart &hit)
{
	if (!nearPed->DyingOrDead()) {
		nearPed->InflictDamage(ped, WEAPONTYPE_UNARMED, damageMult * 3.0f, hit);
	}
}

static CColModel *
FindColModelToHit(CPed *ped, CPed *nearPed)
{
#ifdef PED_SKIN
	// Have to animate a skinned clump because the initial col model is useless
	if(IsClumpSkinned(ped->GetClump()))
		return ((CPedModelInfo *)CModelInfo::GetModelInfo(ped->GetModelIndex()))->AnimatePedColModelSkinned(ped->GetClump());
	else
#endif
	if (nearPed->OnGround() || !nearPed->IsPedHeadAbovePos(-0.3f)) {
		return &CTempColModels::ms_colModelPedGroundHit;
	} else {
#ifdef ANIMATE_PED_COL_MODEL
		return CPedModelInfo::AnimatePedColModel(((CPedModelInfo *)CModelInfo::GetModelInfo(ped->GetModelIndex()))->GetHitColModel(),
		                                           RpClumpGetFrame(ped->GetClump()));
#else
		return ((CPedModelInfo*)CModelInfo::GetModelInfo(ped->m_modelIndex))->GetHitColModel();
#endif
	}
}

struct tStrikeAtPed
{
	CPed *ped;
	CPed *nearPed;
	CColModel *ourCol;
	const CVector *touchedNodePos;
};

static void
FindPieceToHit(const tStrikeAtPed &strike, CVector &attackDistance, bool &pedFound, ePedPieceTypes &closestPedPiece)
{
	for (int j = 0; j < strike.ourCol->numSpheres; j++) {
		attackDistance = strike.nearPed->GetPosition() + strike.ourCol->spheres[j].center;
		attackDistance -= *strike.touchedNodePos;
		CColSphere *ourPieces = strike.ourCol->spheres;
		float maxDistanceToBeat = ourPieces[j].radius + tFightMoves[strike.ped->m_curFightMove].strikeRadius;

		// We can beat him too
		if (sq(maxDistanceToBeat) > attackDistance.MagnitudeSqr()) {
			pedFound = true;
			closestPedPiece = (ePedPieceTypes) ourPieces[j].piece;
			break;
		}
	}
}

struct tPedInReach
{
	CPed *ped;
	CPed *nearPed;
	float maxDistanceToBeBeaten;
	const CVector *touchedNodePos;
};

static void
FindPieceOfPed(const tPedInReach &reach, CVector &attackDistance, bool &pedFound, ePedPieceTypes &closestPedPiece)
{
	if (reach.nearPed->bUsesCollision || reach.nearPed->m_nPedState == PED_DEAD) {
		CVector nearPedCentre = reach.nearPed->GetBoundCentre();
		CVector potentialAttackDistance = nearPedCentre - *reach.touchedNodePos;

		// He can beat us
		if (sq(reach.maxDistanceToBeBeaten) > potentialAttackDistance.MagnitudeSqr()) {

			CColModel *ourCol = FindColModelToHit(reach.ped, reach.nearPed);

			FindPieceToHit({ reach.ped, reach.nearPed, ourCol, &*reach.touchedNodePos }, attackDistance, pedFound, closestPedPiece);
		}
	}
}

struct tLandedStrike
{
	CPed *ped;
	CPed *nearPed;
	ePedPieceTypes closestPedPiece;
	const CVector *touchedNodePos;
};

static void
LandStrike(const tLandedStrike &strike, CVector &attackDistance)
{
	float oldVictimHealth = strike.nearPed->m_fHealth;
	CVector bloodPos = 0.5f * attackDistance + *strike.touchedNodePos;
	int damageMult = tFightMoves[strike.ped->m_curFightMove].damage * ((CGeneral::GetRandomNumber() & 1) + 2) + 1;

	CVector2D diff (strike.ped->GetPosition() - strike.nearPed->GetPosition());
	int direction = strike.nearPed->GetLocalDirection(diff);
	StrengthenHit(strike.ped, damageMult);

	TurnDirectionIfKicked(strike.ped, direction);
	strike.nearPed->ReactToAttack(strike.ped);

	DefendAgainstHit(strike.ped, strike.nearPed, direction, damageMult);
	strike.ped->PlayHitSound(strike.nearPed);
	strike.ped->m_fightState = FIGHTSTATE_JUST_ATTACKED;
	RpAnimBlendClumpGetAssociation(strike.ped->GetClump(), tFightMoves[strike.ped->m_curFightMove].animId)->speed = 0.6f;
	HurtIfAlive(strike.ped, strike.nearPed, damageMult, { strike.closestPedPiece, (uint8)direction });

	SpillBloodOfDying(strike.ped, strike.nearPed, bloodPos, attackDistance);
	KnockDownWeakPed(strike.ped, oldVictimHealth, direction, strike.nearPed);
	EndHit(strike.ped, strike.nearPed, damageMult, attackDistance);
}

bool
CPed::FightStrike(CVector &touchedNodePos)
{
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

		FindPieceOfPed({ this, nearPed, maxDistanceToBeBeaten, &touchedNodePos }, attackDistance, pedFound, closestPedPiece);
		if (pedFound)
			break;
	}

	if (!pedFound) {
		RememberStrike(this, touchedNodePos);
		return false;
	}
	if (nearPed->IsPlayer() && nearPed->m_nPedState == PED_GETUP)
		return false;

	LandStrike({ this, nearPed, closestPedPiece, &touchedNodePos }, attackDistance);
	RememberStrike(this, touchedNodePos);
	return false;
}
