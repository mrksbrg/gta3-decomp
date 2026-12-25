#include "common.h"

#include "main.h"
#include "Ped.h"
#include "General.h"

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
