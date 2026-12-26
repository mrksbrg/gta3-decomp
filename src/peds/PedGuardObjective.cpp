#include "common.h"

#include "main.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "General.h"
#include "ZoneCull.h"
#include "Pad.h"
#include "Pickups.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Zones.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "DMAudio.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "World.h"

static bool
IsThreat(CPed *ped, uint32 threatType)
{
	return threatType == PED_FLAG_GUN || (threatType == PED_FLAG_EXPLOSION && ped->m_threatEntity) || ped->m_threatEntity;
}

static void
LookAtObjective(CPed *ped, CVector &distWithTarget)
{
	distWithTarget = ped->m_vecSeekPosEx - ped->GetPosition();
	if (ped->m_pedInObjective) {
		ped->SetLookFlag(ped->m_pedInObjective, true);
		ped->m_pLookTarget = ped->m_pedInObjective;
		ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
		ped->TurnBody();
	}
}

static void
AttackOrApproachIntruder(CPed *ped, float distWithTargetSc)
{
	if (ped->m_nPedState != PED_SEEK_ENTITY && distWithTargetSc >= 2.0f) {
		ped->SetSeek(ped->m_pedInObjective, 1.0f);
	} else {
		ped->SetAttack(ped->m_pedInObjective);
		ped->SetShootTimer(CGeneral::GetRandomNumberInRange(500.0f, 1500.0f));
	}
	ped->SetAttackTimer(1000);
}

void
CPed::GuardAgainstIntruder(const CVector &distWithTarget)
{
	if (m_pedInObjective) {
		SetLookFlag(m_pedInObjective, true);
		m_pLookTarget = m_pedInObjective;
		m_pLookTarget->RegisterReference((CEntity **) &m_pLookTarget);
		m_lookTimer = m_attackTimer;
		TurnBody();
		float distWithTargetSc = distWithTarget.Magnitude();
		if (distWithTargetSc >= 20.0f) {
			RestorePreviousObjective();
		} else if (m_attackTimer < CTimer::GetTimeInMilliseconds()) {
			AttackOrApproachIntruder(this, distWithTargetSc);
		}
	} else {
		RestorePreviousObjective();
	}
}

static void
LookOutForThreats(CPed *ped)
{
	int threatType = ped->ScanForThreats();
	ped->SetLookTimer(CGeneral::GetRandomNumberInRange(500, 1500));

	// Second condition is pointless and isn't there in Mobile.
	if (IsThreat(ped, threatType)) {
		if (ped->m_threatEntity->IsPed())
			ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped->m_threatEntity);
	}
}

void
CPed::StandGuardAtSpot(CVector &distWithTarget)
{
	LookAtObjective(this, distWithTarget);
	float distWithTargetSc = distWithTarget.Magnitude();
	if (2.0f * m_distanceToCountSeekDoneEx >= distWithTargetSc) {
		if (m_pedInObjective) {
			if (distWithTargetSc <= m_distanceToCountSeekDoneEx)
				SetIdle();
			else
				SetSeek(m_vecSeekPosEx, m_distanceToCountSeekDoneEx);
		} else if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
			LookOutForThreats(this);
		}
	} else {
		SetSeek(m_vecSeekPosEx, m_distanceToCountSeekDoneEx);
	}
}
