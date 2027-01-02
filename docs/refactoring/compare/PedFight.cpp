// The old and the new way in which a ped chooses its next move in a fight side by side: fights with up to ten peds around it and fights with one particular ped; every move, turn, look and random number compared, and their order
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint16_t uint16; typedef uint32_t uint32; typedef int32_t int32;
#define nil NULL
#define PI 3.14159265358979323846f
#define TWOPI (2*PI)
#define DEGTORAD(x) ((x) * PI / 180.0f)
std::vector<uint32>*lg; void L(uint32 v){if(lg->size()>100000)exit(3);lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
uint32 drawn; // the random numbers of a fight are the same for both
struct CVector{float x,y,z;CVector operator-(const CVector&o)const{CVector r={x-o.x,y-o.y,z-o.z};return r;}float Magnitude()const{return sqrtf(x*x+y*y+z*z);}};
float Abs(float f){return fabsf(f);}
struct CGeneral{static int GetRandomNumber(){drawn=drawn*1664525+1013904223;L(77);return drawn>>9;}
static float GetRadianAngleBetweenPoints(float a,float b,float c,float d){return atan2f(-(a-c),b-d);}
static float LimitRadianAngle(float a){while(a>=PI)a-=TWOPI;while(a<-PI)a+=TWOPI;return a;}};
struct CGame{static bool nastyGame;}; bool CGame::nastyGame;
enum{FIGHTMOVE_NULL,FIGHTMOVE_STDPUNCH,FIGHTMOVE_IDLE,FIGHTMOVE_SHUFFLE_F,FIGHTMOVE_KNEE,FIGHTMOVE_HEADBUTT,FIGHTMOVE_PUNCHJAB,FIGHTMOVE_PUNCHHOOK,FIGHTMOVE_KICK,FIGHTMOVE_LONGKICK,FIGHTMOVE_ROUNDHOUSE,FIGHTMOVE_BODYBLOW,FIGHTMOVE_GROUNDKICK,NUM_FIGHTMOVES=24};
enum{FIGHTSTATE_MOVE_FINISHED=0,FIGHTSTATE_NO_MOVE=5,ASSOCGRP_STD=0,PED_DEAD=49,SOUND_PED_ATTACK=3};
enum{STAT_PUNCH_ONLY=1,STAT_CAN_KNEE_HEAD=2,STAT_CAN_KICK=4,STAT_CAN_ROUNDHOUSE=8,STAT_SHOPPING_BAGS=32};
struct{int animId;}tFightMoves[64]; uint16 nPlayerInComboMove;
struct CPed;
struct CAnimBlendAssociation{float currentTime;void SetCurrentTime(float t){L(11);F(t);}void SetRun(){L(12);}void SetFinishCallback(void(*)(CAnimBlendAssociation*,void*),void*){L(13);}}assoc;
struct CAnimManager{static CAnimBlendAssociation*BlendAnimation(int,int g,int id,float d){L(14);L(g);L(id);F(d);return &assoc;}};
struct Stats{uint16 m_flags;};
struct CPed{int id;CVector pos;bool player,ground,above;int m_nPedState,m_fightState,m_curFightMove;float m_fRotationCur,m_fRotationDest;uint32 m_lookTimer;uint8 m_fightButtonPressure;uint16 m_numNearPeds;CPed*m_nearPeds[10];CPed*m_pedInObjective;Stats*m_pedStats;
const CVector&GetPosition(){return pos;}bool IsPlayer(){return player;}bool OnGroundOrGettingUp(){L(21);L(id);return ground;}bool IsPedHeadAbovePos(float z){L(22);L(id);F(z);return above;}
void SetLookFlag(CPed*p,bool b){L(23);L(p?p->id:99);L(b);}void SetLookTimer(int t){L(24);L(t);}int GetClump(){return 0;}void Say(int s){L(25);L(s);}static void FinishFightMoveCB(CAnimBlendAssociation*,void*){}};
// What the step does not change
static void
RestartFinishedMove(CPed *ped, CAnimBlendAssociation *animAssoc)
{
	if (ped->m_fightState == FIGHTSTATE_MOVE_FINISHED && animAssoc->currentTime != 0.0f) {
		animAssoc->SetCurrentTime(0.0f);
		animAssoc->SetRun();
	}
}

static void
StartFightMove(CPed *ped, int nextFightMove)
{
	CAnimBlendAssociation *animAssoc;

	ped->m_curFightMove = nextFightMove;
	animAssoc = CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, tFightMoves[ped->m_curFightMove].animId, 4.0f);

	animAssoc->SetFinishCallback(CPed::FinishFightMoveCB, ped);
	RestartFinishedMove(ped, animAssoc);
	ped->m_fightButtonPressure = 0;
}

static void
FaceVictim(CPed *ped, CPed *nearPed, float nextAngle)
{
	ped->m_fRotationDest = nextAngle;
	if (ped->IsPlayer()) {
		ped->m_fRotationCur = ped->m_fRotationDest;
		ped->m_lookTimer = 0;
		ped->SetLookFlag(nearPed, true);
		ped->SetLookTimer(1500);
	}
}

static void
KickOnGround(CPed *ped, CPed *pedOnGround, float angleForGroundKick)
{
	ped->m_fRotationCur = ped->m_fRotationDest;
	ped->m_lookTimer = 0;
	ped->SetLookFlag(pedOnGround, true);
	ped->SetLookTimer(1500);
}

static float
GetNeededTurn(CPed *ped, float nextAngle)
{
	float neededTurn = Abs(nextAngle - ped->m_fRotationCur);
	if (neededTurn > PI)
		neededTurn = TWOPI - neededTurn;
	return neededTurn;
}

static float
GetAngleTo(CPed *ped, CPed *victim)
{
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		victim->GetPosition().x, victim->GetPosition().y,
		ped->GetPosition().x, ped->GetPosition().y);

	return CGeneral::LimitRadianAngle(angleToFace);
}

static bool
IsSafeOnGround(CPed *ped, float distance)
{
	return !CGame::nastyGame
		|| distance >= 1.3f
		|| ped->m_pedInObjective->IsPlayer()
		|| ped->m_pedInObjective->m_nPedState != PED_DEAD && ped->m_pedInObjective->IsPedHeadAbovePos(-0.3f);
}

static bool
IsFewStepsAway(float distance)
{
	return distance > 0.8f && distance < 3.0f;
}

static bool
FindsOwnVictim(CPed *ped)
{
	return ped->IsPlayer() || !ped->m_pedInObjective;
}

static void
StartChosenMove(CPed *ped, int nextFightMove)
{
	if (nextFightMove != FIGHTMOVE_IDLE) {
		StartFightMove(ped, nextFightMove);
	}
	ped->m_fightState = FIGHTSTATE_NO_MOVE;
}

static void
TurnAtOnce(CPed *ped, float nextAngle)
{
	ped->m_fRotationDest = nextAngle;
	ped->m_fRotationCur = ped->m_fRotationDest;
}
namespace Old {
static void
ChooseKick(bool hasShoppingBags, bool canRoundhouse, int &nextFightMove)
{
	nextFightMove = FIGHTMOVE_KICK;
	if (hasShoppingBags) {
		nextFightMove = FIGHTMOVE_ROUNDHOUSE;
	} else if (canRoundhouse && CGeneral::GetRandomNumber() & 1) {
		nextFightMove = FIGHTMOVE_ROUNDHOUSE;
	}
}

static void
FightWithShoppingBags(float fightingPedDist, int &nextFightMove)
{
	if (fightingPedDist >= 1.7f)
		nextFightMove = FIGHTMOVE_SHUFFLE_F;
	else
		nextFightMove = FIGHTMOVE_ROUNDHOUSE;
}

static void
FightWithFistsOnly(float fightingPedDist, int &nextFightMove)
{
	if (fightingPedDist >= 1.3f)
		nextFightMove = FIGHTMOVE_SHUFFLE_F;
	else
		nextFightMove = FIGHTMOVE_PUNCHJAB;
}

static void
ChooseKickOrStep(float fightingPedDist, bool canKick, bool canRoundhouse, int &nextFightMove)
{
	if (fightingPedDist < 1.7f && canKick) {
		nextFightMove = FIGHTMOVE_KICK;
		if (canRoundhouse && CGeneral::GetRandomNumber() & 1)
			nextFightMove = FIGHTMOVE_ROUNDHOUSE;

	} else if (fightingPedDist < 2.0f && canKick) {
		nextFightMove += 5; // Makes it 9 or 10

	} else {
		nextFightMove = FIGHTMOVE_SHUFFLE_F;

	}
}

static bool
IsInReach(float distance, float neededTurn, float maxDistance, float maxTurn)
{
	return distance < maxDistance && neededTurn < maxTurn;
}

static void
ChooseMoveByDistance(float fightingPedDist, bool canKick, bool canRoundhouse, int &nextFightMove)
{
	if (fightingPedDist >= 1.3f) {

		ChooseKickOrStep(fightingPedDist, canKick, canRoundhouse, nextFightMove);
	} else {
		nextFightMove += 2; // Makes it 6 or 7
	}
}

static void
GoForwardToPed(float nearPedDist, float neededTurn, bool &goForward)
{
	if (IsFewStepsAway(nearPedDist)
		&& neededTurn < DEGTORAD(30.0f)) {
		goForward = true;
	}
}

static void
HurtPedOnGround(CPed *nearPed, bool &canAffectMultiplePeople, int &nextFightMove)
{
	if (!nearPed->IsPedHeadAbovePos(-0.3f)) {
		canAffectMultiplePeople = false;
		nextFightMove = FIGHTMOVE_GROUNDKICK;
	}
}

static void
ChooseMoveNextToPed(bool punchOnly, int &nextFightMove)
{
	nextFightMove += 2; // Makes it 6 or 7
	if (punchOnly)
		nextFightMove = FIGHTMOVE_PUNCHJAB;
}

static bool
IsReachableByKick(float nearPedDist, float neededTurn, bool canKick, bool hasShoppingBags)
{
	return IsInReach(nearPedDist, neededTurn, 1.7f, DEGTORAD(35.0f))
		&& (canKick || hasShoppingBags);
}

static void
FightPedOnGround(CPed *ped, float fightingPedDist, int &nextFightMove)
{
	if (IsSafeOnGround(ped, fightingPedDist)) {
		nextFightMove = FIGHTMOVE_IDLE;
	} else {
		nextFightMove = FIGHTMOVE_GROUNDKICK;
	}
}

static void
StepOrPunch(bool goForward, int &nextFightMove)
{
	if (goForward) {
		nextFightMove = FIGHTMOVE_SHUFFLE_F;
	} else {
		nextFightMove = FIGHTMOVE_STDPUNCH;
	}
}

static bool
CannotFightNextToPed(float nearPedDist, float neededTurn, bool hasShoppingBags)
{
	return nearPedDist >= 1.3f || neededTurn >= DEGTORAD(55.0f) || hasShoppingBags;
}

static bool
CannotHurtPedOnGround(float nearPedDist, float neededTurn, bool punchOnly)
{
	return !CGame::nastyGame
		|| nearPedDist >= 1.3f
		|| neededTurn >= DEGTORAD(55.0f)
		|| punchOnly;
}

struct FightSkills {
	bool hasShoppingBags;
	bool punchOnly;
	bool canKick;
	bool canKneeHead;
	bool canRoundhouse;
};

static void
ChooseMoveAgainstTarget(CPed *ped, const FightSkills &skills, int &nextFightMove)
{
	float nextAngle;

	float fightingPedDist = (ped->m_pedInObjective->GetPosition() - ped->GetPosition()).Magnitude();
	if (skills.hasShoppingBags) {
		FightWithShoppingBags(fightingPedDist, nextFightMove);

	} else if (skills.punchOnly) {
		FightWithFistsOnly(fightingPedDist, nextFightMove);

	} else if (fightingPedDist >= 3.0f) {
		nextFightMove = FIGHTMOVE_STDPUNCH;

	} else {
		nextAngle = GetAngleTo(ped, ped->m_pedInObjective);
		TurnAtOnce(ped, nextAngle);
		if (!ped->m_pedInObjective->OnGroundOrGettingUp()) {

			if (fightingPedDist >= 0.8f || !skills.canKneeHead) {

				ChooseMoveByDistance(fightingPedDist, skills.canKick, skills.canRoundhouse, nextFightMove);
			}
		} else {
			FightPedOnGround(ped, fightingPedDist, nextFightMove);
		}
	}
}

// Whether, where to and at whom a ped kicks on the ground
struct GroundKick
{
	bool kickGround;
	float angle;
	CPed *pedOnGround;
};

static void
AttackSeveralPeds(CPed *ped, const GroundKick &kick, bool goForward, int &nextFightMove)
{
	if (kick.kickGround && ped->IsPlayer()) {
		ped->m_fRotationDest = kick.angle;
		nextFightMove = FIGHTMOVE_GROUNDKICK;
		KickOnGround(ped, kick.pedOnGround, kick.angle);
	} else {
		StepOrPunch(goForward, nextFightMove);
	}
}

// How a ped goes on in a fight, and the ped on the ground that it may kick
struct NextAttack
{
	bool goForward;
	bool canAffectMultiplePeople;
	float nextAngle;
	bool kickGround;
	float angleForGroundKick;
	CPed *pedOnGround;
};

// A ped nearby, how far away it is, and how far one has to turn to face it
struct NearVictim
{
	CPed *ped;
	float dist;
	float neededTurn;
};

static void
AttackStandingPed(const NearVictim &victim, const FightSkills &skills, NextAttack &attack, int &nextFightMove)
{
	if (IsInReach(victim.dist, victim.neededTurn, 0.8f, DEGTORAD(75.0f)) && skills.canKneeHead) {
		attack.canAffectMultiplePeople = false;
	} else if (CannotFightNextToPed(victim.dist, victim.neededTurn, skills.hasShoppingBags)) {

		if (IsReachableByKick(victim.dist, victim.neededTurn, skills.canKick, skills.hasShoppingBags)) {

			ChooseKick(skills.hasShoppingBags, skills.canRoundhouse, nextFightMove);
			attack.canAffectMultiplePeople = false;
		} else if (IsInReach(victim.dist, victim.neededTurn, 2.0f, DEGTORAD(30.0f)) && skills.canKick) {
			attack.canAffectMultiplePeople = false;
			nextFightMove = FIGHTMOVE_LONGKICK;
		} else if (victim.neededTurn < DEGTORAD(30.0f)) {
			attack.goForward = true;
		}
	} else {
		ChooseMoveNextToPed(skills.punchOnly, nextFightMove);

		attack.canAffectMultiplePeople = false;
	}
}

static void
AttackNearPed(const NearVictim &victim, const FightSkills &skills, NextAttack &attack, int &nextFightMove)
{
	if (!victim.ped->OnGroundOrGettingUp()) {

		AttackStandingPed(victim, skills, attack, nextFightMove);
	} else if (CannotHurtPedOnGround(victim.dist, victim.neededTurn, skills.punchOnly)) {

		GoForwardToPed(victim.dist, victim.neededTurn, attack.goForward);

	} else if (victim.ped->m_nPedState != PED_DEAD || attack.pedOnGround) {
		HurtPedOnGround(victim.ped, attack.canAffectMultiplePeople, nextFightMove);

	} else {
		attack.pedOnGround = victim.ped;
		attack.kickGround = true;
		attack.angleForGroundKick = attack.nextAngle;
	}
}

static void
AttackNearPeds(CPed *ped, const FightSkills &skills, NextAttack &attack, int &nextFightMove)
{
	for (int i = 0; i < ped->m_numNearPeds; i++) {

		CPed *nearPed = ped->m_nearPeds[i];
		float nearPedDist = (nearPed->GetPosition() - ped->GetPosition()).Magnitude();
		if (nearPedDist < 3.0f) {
			attack.nextAngle = GetAngleTo(ped, nearPed);
			ped->m_fRotationCur = CGeneral::LimitRadianAngle(ped->m_fRotationCur);

			float neededTurn = GetNeededTurn(ped, attack.nextAngle);

			AttackNearPed({ nearPed, nearPedDist, neededTurn }, skills, attack, nextFightMove);
		}

		if (!attack.canAffectMultiplePeople) {
			FaceVictim(ped, nearPed, attack.nextAngle);
			break;
		}
	}
}

static void
AttackWithNextMove(CPed *ped)
{
	bool hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse;
	int nextFightMove;
	NextAttack attack = { false, true, ped->m_fRotationCur, false, 0.0f, nil };

	ped->Say(SOUND_PED_ATTACK);

	if (ped->IsPlayer()) {
		canRoundhouse = false;
		punchOnly = false;
		canKick = true;
		nextFightMove = (ped->m_fightButtonPressure > 190 ? FIGHTMOVE_HEADBUTT : FIGHTMOVE_KNEE);
		hasShoppingBags = false;
		canKneeHead = true;
		nPlayerInComboMove = 0;
	} else {
		nextFightMove = (ped->m_fightButtonPressure > 120 ? FIGHTMOVE_HEADBUTT : FIGHTMOVE_KNEE);
		uint16 pedFeatures = ped->m_pedStats->m_flags;
		punchOnly = pedFeatures & STAT_PUNCH_ONLY;
		canRoundhouse = pedFeatures & STAT_CAN_ROUNDHOUSE;
		canKneeHead = pedFeatures & STAT_CAN_KNEE_HEAD;
		canKick = pedFeatures & STAT_CAN_KICK;
		hasShoppingBags = pedFeatures & STAT_SHOPPING_BAGS;
	}

	// Attack isn't scripted, find the victim
	if (FindsOwnVictim(ped)) {

		AttackNearPeds(ped, { hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse }, attack, nextFightMove);
	} else {
		// Because we're in a scripted fight with some particular ped.
		attack.canAffectMultiplePeople = false;

		ChooseMoveAgainstTarget(ped, { hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse }, nextFightMove);
	}

	if (attack.canAffectMultiplePeople) {
		AttackSeveralPeds(ped, { attack.kickGround, attack.angleForGroundKick, attack.pedOnGround }, attack.goForward, nextFightMove);
	}

	StartChosenMove(ped, nextFightMove);
}
}
// END OF OLD
namespace New {
struct FightSkills {
	bool hasShoppingBags;
	bool punchOnly;
	bool canKick;
	bool canKneeHead;
	bool canRoundhouse;
};

// How a ped goes on in a fight, and the ped on the ground that it may kick
struct NextAttack
{
	int move;
	bool goForward;
	bool canAffectMultiplePeople;
	float nextAngle;
	bool kickGround;
	float angleForGroundKick;
	CPed *pedOnGround;
};

// A ped nearby, how far away it is, and how far one has to turn to face it
struct NearVictim
{
	CPed *ped;
	float dist;
	float neededTurn;
};

static void
ChooseKick(const FightSkills &skills, NextAttack &attack)
{
	attack.move = FIGHTMOVE_KICK;
	if (skills.hasShoppingBags) {
		attack.move = FIGHTMOVE_ROUNDHOUSE;
	} else if (skills.canRoundhouse && CGeneral::GetRandomNumber() & 1) {
		attack.move = FIGHTMOVE_ROUNDHOUSE;
	}
}

static void
FightWithShoppingBags(float fightingPedDist, NextAttack &attack)
{
	if (fightingPedDist >= 1.7f)
		attack.move = FIGHTMOVE_SHUFFLE_F;
	else
		attack.move = FIGHTMOVE_ROUNDHOUSE;
}

static void
FightWithFistsOnly(float fightingPedDist, NextAttack &attack)
{
	if (fightingPedDist >= 1.3f)
		attack.move = FIGHTMOVE_SHUFFLE_F;
	else
		attack.move = FIGHTMOVE_PUNCHJAB;
}

static void
ChooseKickOrStep(float fightingPedDist, const FightSkills &skills, NextAttack &attack)
{
	if (fightingPedDist < 1.7f && skills.canKick) {
		attack.move = FIGHTMOVE_KICK;
		if (skills.canRoundhouse && CGeneral::GetRandomNumber() & 1)
			attack.move = FIGHTMOVE_ROUNDHOUSE;

	} else if (fightingPedDist < 2.0f && skills.canKick) {
		attack.move += 5; // Makes it 9 or 10

	} else {
		attack.move = FIGHTMOVE_SHUFFLE_F;

	}
}

static bool
IsInReach(const NearVictim &victim, float maxDistance, float maxTurn)
{
	return victim.dist < maxDistance && victim.neededTurn < maxTurn;
}

static void
ChooseMoveByDistance(float fightingPedDist, const FightSkills &skills, NextAttack &attack)
{
	if (fightingPedDist >= 1.3f) {

		ChooseKickOrStep(fightingPedDist, skills, attack);
	} else {
		attack.move += 2; // Makes it 6 or 7
	}
}

static void
GoForwardToPed(const NearVictim &victim, NextAttack &attack)
{
	if (IsFewStepsAway(victim.dist)
		&& victim.neededTurn < DEGTORAD(30.0f)) {
		attack.goForward = true;
	}
}

static void
HurtPedOnGround(CPed *nearPed, NextAttack &attack)
{
	if (!nearPed->IsPedHeadAbovePos(-0.3f)) {
		attack.canAffectMultiplePeople = false;
		attack.move = FIGHTMOVE_GROUNDKICK;
	}
}

static void
ChooseMoveNextToPed(const FightSkills &skills, NextAttack &attack)
{
	attack.move += 2; // Makes it 6 or 7
	if (skills.punchOnly)
		attack.move = FIGHTMOVE_PUNCHJAB;
}

static bool
IsReachableByKick(const NearVictim &victim, const FightSkills &skills)
{
	return IsInReach(victim, 1.7f, DEGTORAD(35.0f))
		&& (skills.canKick || skills.hasShoppingBags);
}

static void
FightPedOnGround(CPed *ped, float fightingPedDist, NextAttack &attack)
{
	if (IsSafeOnGround(ped, fightingPedDist)) {
		attack.move = FIGHTMOVE_IDLE;
	} else {
		attack.move = FIGHTMOVE_GROUNDKICK;
	}
}

static void
StepOrPunch(NextAttack &attack)
{
	if (attack.goForward) {
		attack.move = FIGHTMOVE_SHUFFLE_F;
	} else {
		attack.move = FIGHTMOVE_STDPUNCH;
	}
}

static bool
CannotFightNextToPed(const NearVictim &victim, const FightSkills &skills)
{
	return victim.dist >= 1.3f || victim.neededTurn >= DEGTORAD(55.0f) || skills.hasShoppingBags;
}

static bool
CannotHurtPedOnGround(const NearVictim &victim, const FightSkills &skills)
{
	return !CGame::nastyGame
		|| victim.dist >= 1.3f
		|| victim.neededTurn >= DEGTORAD(55.0f)
		|| skills.punchOnly;
}

static void
ChooseMoveAgainstTarget(CPed *ped, const FightSkills &skills, NextAttack &attack)
{
	float nextAngle;

	float fightingPedDist = (ped->m_pedInObjective->GetPosition() - ped->GetPosition()).Magnitude();
	if (skills.hasShoppingBags) {
		FightWithShoppingBags(fightingPedDist, attack);

	} else if (skills.punchOnly) {
		FightWithFistsOnly(fightingPedDist, attack);

	} else if (fightingPedDist >= 3.0f) {
		attack.move = FIGHTMOVE_STDPUNCH;

	} else {
		nextAngle = GetAngleTo(ped, ped->m_pedInObjective);
		TurnAtOnce(ped, nextAngle);
		if (!ped->m_pedInObjective->OnGroundOrGettingUp()) {

			if (fightingPedDist >= 0.8f || !skills.canKneeHead) {

				ChooseMoveByDistance(fightingPedDist, skills, attack);
			}
		} else {
			FightPedOnGround(ped, fightingPedDist, attack);
		}
	}
}

static void
AttackSeveralPeds(CPed *ped, NextAttack &attack)
{
	if (attack.kickGround && ped->IsPlayer()) {
		ped->m_fRotationDest = attack.angleForGroundKick;
		attack.move = FIGHTMOVE_GROUNDKICK;
		KickOnGround(ped, attack.pedOnGround, attack.angleForGroundKick);
	} else {
		StepOrPunch(attack);
	}
}

static void
AttackStandingPed(const NearVictim &victim, const FightSkills &skills, NextAttack &attack)
{
	if (IsInReach(victim, 0.8f, DEGTORAD(75.0f)) && skills.canKneeHead) {
		attack.canAffectMultiplePeople = false;
	} else if (CannotFightNextToPed(victim, skills)) {

		if (IsReachableByKick(victim, skills)) {

			ChooseKick(skills, attack);
			attack.canAffectMultiplePeople = false;
		} else if (IsInReach(victim, 2.0f, DEGTORAD(30.0f)) && skills.canKick) {
			attack.canAffectMultiplePeople = false;
			attack.move = FIGHTMOVE_LONGKICK;
		} else if (victim.neededTurn < DEGTORAD(30.0f)) {
			attack.goForward = true;
		}
	} else {
		ChooseMoveNextToPed(skills, attack);

		attack.canAffectMultiplePeople = false;
	}
}

static void
AttackNearPed(const NearVictim &victim, const FightSkills &skills, NextAttack &attack)
{
	if (!victim.ped->OnGroundOrGettingUp()) {

		AttackStandingPed(victim, skills, attack);
	} else if (CannotHurtPedOnGround(victim, skills)) {

		GoForwardToPed(victim, attack);

	} else if (victim.ped->m_nPedState != PED_DEAD || attack.pedOnGround) {
		HurtPedOnGround(victim.ped, attack);

	} else {
		attack.pedOnGround = victim.ped;
		attack.kickGround = true;
		attack.angleForGroundKick = attack.nextAngle;
	}
}

static void
AttackNearPeds(CPed *ped, const FightSkills &skills, NextAttack &attack)
{
	for (int i = 0; i < ped->m_numNearPeds; i++) {

		CPed *nearPed = ped->m_nearPeds[i];
		float nearPedDist = (nearPed->GetPosition() - ped->GetPosition()).Magnitude();
		if (nearPedDist < 3.0f) {
			attack.nextAngle = GetAngleTo(ped, nearPed);
			ped->m_fRotationCur = CGeneral::LimitRadianAngle(ped->m_fRotationCur);

			float neededTurn = GetNeededTurn(ped, attack.nextAngle);

			AttackNearPed({ nearPed, nearPedDist, neededTurn }, skills, attack);
		}

		if (!attack.canAffectMultiplePeople) {
			FaceVictim(ped, nearPed, attack.nextAngle);
			break;
		}
	}
}

static void
AttackWithNextMove(CPed *ped)
{
	bool hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse;
	NextAttack attack = { FIGHTMOVE_IDLE, false, true, ped->m_fRotationCur, false, 0.0f, nil };

	ped->Say(SOUND_PED_ATTACK);

	if (ped->IsPlayer()) {
		canRoundhouse = false;
		punchOnly = false;
		canKick = true;
		attack.move = (ped->m_fightButtonPressure > 190 ? FIGHTMOVE_HEADBUTT : FIGHTMOVE_KNEE);
		hasShoppingBags = false;
		canKneeHead = true;
		nPlayerInComboMove = 0;
	} else {
		attack.move = (ped->m_fightButtonPressure > 120 ? FIGHTMOVE_HEADBUTT : FIGHTMOVE_KNEE);
		uint16 pedFeatures = ped->m_pedStats->m_flags;
		punchOnly = pedFeatures & STAT_PUNCH_ONLY;
		canRoundhouse = pedFeatures & STAT_CAN_ROUNDHOUSE;
		canKneeHead = pedFeatures & STAT_CAN_KNEE_HEAD;
		canKick = pedFeatures & STAT_CAN_KICK;
		hasShoppingBags = pedFeatures & STAT_SHOPPING_BAGS;
	}

	// Attack isn't scripted, find the victim
	if (FindsOwnVictim(ped)) {

		AttackNearPeds(ped, { hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse }, attack);
	} else {
		// Because we're in a scripted fight with some particular ped.
		attack.canAffectMultiplePeople = false;

		ChooseMoveAgainstTarget(ped, { hasShoppingBags, punchOnly, canKick, canKneeHead, canRoundhouse }, attack);
	}

	if (attack.canAffectMultiplePeople) {
		AttackSeveralPeds(ped, attack);
	}

	StartChosenMove(ped, attack.move);
}
}
// END OF NEW

void state(CPed&p){L(p.m_curFightMove);L(p.m_fightState);F(p.m_fRotationCur);F(p.m_fRotationDest);L(p.m_lookTimer);L(p.m_fightButtonPressure);L(nPlayerInComboMove);L(drawn);}
int main(){const int n=200000,m=100000;std::vector<uint32>a,b;for(int i=0;i<64;i++)tFightMoves[i].animId=100+i;
for(int k=1;k<=n;k++){CPed ped,near_[10];Stats st;st.m_flags=R(64);memset((void*)&ped,0,sizeof ped);memset((void*)near_,0,sizeof near_);CGame::nastyGame=R(4)!=0;assoc.currentTime=(float)R(2);
ped.id=50;ped.player=R(3)==0;ped.m_pedStats=&st;ped.m_fightButtonPressure=R(256);ped.m_fRotationCur=((int)R(6284)-3142)/1000.0f*(k%7?1:2);ped.m_fRotationDest=1.5f;ped.m_lookTimer=7;ped.m_curFightMove=2;ped.m_fightState=R(3);ped.m_numNearPeds=R(11);nPlayerInComboMove=9;
for(int i=0;i<10;i++){CPed&v=near_[i];v.id=i;static const float at[8]={0.8f,1.3f,1.7f,2.0f,3.0f,0.0f,0.5f,1.0f};float d=R(9)?R(3400)/1000.0f:at[R(8)],w=(R(3)?ped.m_fRotationCur+((int)R(2600)-1300)/1000.0f:R(6283)/1000.0f);v.pos.x=-sinf(w)*d;v.pos.y=cosf(w)*d;
v.player=R(4)==0;v.ground=R(3)==0;v.above=R(2);v.m_nPedState=R(2)?PED_DEAD:1;ped.m_nearPeds[i]=&v;}
if(R(2))ped.m_pedInObjective=&near_[0];uint32 dr=R(1u<<24);CPed p=ped,q=ped;
a.clear();lg=&a;drawn=dr;Old::AttackWithNextMove(&p);state(p);nPlayerInComboMove=9;b.clear();lg=&b;drawn=dr;New::AttackWithNextMove(&q);state(q);if(a!=b){printf("differs: fight %d\n",k);return 1;}}// one ped nearby, exactly at the limits of distance and turn
for(int k=1;k<=m;k++){CPed v;memset((void*)&v,0,sizeof v);v.id=1;v.ground=R(2);v.above=R(2);v.m_nPedState=R(2)?PED_DEAD:1;CGame::nastyGame=R(4)!=0;static const float at[6]={0.8f,1.3f,1.7f,2.0f,3.0f,1.0f},turn[6]={DEGTORAD(30.0f),DEGTORAD(35.0f),DEGTORAD(55.0f),DEGTORAD(75.0f),0.1f,2.0f};
float d=at[R(6)],w=turn[R(6)];bool s[5];for(int i=0;i<5;i++)s[i]=R(2);bool f=R(2),c=R(2);CPed*g=R(2)?&v:nil;int mv=R(2)?FIGHTMOVE_KNEE:FIGHTMOVE_HEADBUTT;uint32 dr=R(1u<<24);
a.clear();lg=&a;drawn=dr;{Old::NearVictim x={&v,d,w};Old::FightSkills y={s[0],s[1],s[2],s[3],s[4]};Old::NextAttack z={f,c,1.0f,false,0.0f,g};int move=mv;Old::AttackNearPed(x,y,z,move);L(move);L(z.goForward);L(z.canAffectMultiplePeople);L(z.kickGround);F(z.angleForGroundKick);L(z.pedOnGround!=nil);}
b.clear();lg=&b;drawn=dr;{New::NearVictim x={&v,d,w};New::FightSkills y={s[0],s[1],s[2],s[3],s[4]};New::NextAttack z={mv,f,c,1.0f,false,0.0f,g};New::AttackNearPed(x,y,z);L(z.move);L(z.goForward);L(z.canAffectMultiplePeople);L(z.kickGround);F(z.angleForGroundKick);L(z.pedOnGround!=nil);}
if(a!=b){printf("differs: limit %d\n",k);return 1;}}printf("same: %d fights and %d peds at the limits\n",n,m);}
