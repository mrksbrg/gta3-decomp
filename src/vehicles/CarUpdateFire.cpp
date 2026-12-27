#include "common.h"

#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Rubbish.h"
#include "Particle.h"
#include "World.h"
#include "SurfaceTable.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "Remote.h"
#include "Population.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Garages.h"
#include "Ped.h"
#include "Automobile.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "CarUpdateHelpers.h"
#include "CarUpdateParts.h"
#include "CarUpdatePhysics.h"
#include "CarUpdateShake.h"
#include "CarUpdateFire.h"

#pragma optimize("", off) // that's what R* did

static void
BurnIfBadlyDamaged(CAutomobile *car, const CVector &damagePos)
{
	if(car->m_fHealth < 250.0f && car->GetStatus() != STATUS_WRECKED){
		// Car is on fire

		CParticle::AddParticle(PARTICLE_CARFLAME, damagePos,
			CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.01125f, 0.09f)),
			nil, 0.9f);

		CVector coors = damagePos;
		coors.x += CGeneral::GetRandomNumberInRange(-0.5625f, 0.5625f),
		coors.y += CGeneral::GetRandomNumberInRange(-0.5625f, 0.5625f),
		coors.z += CGeneral::GetRandomNumberInRange(0.5625f, 2.25f);
		CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, coors, CVector(0.0f, 0.0f, 0.0f));

		CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, CVector(0.0f, 0.0f, 0.0f), nil, 0.5f);

		// Blow up car after 5 seconds
		BurnUntilExplosion(car);
	}else
		car->m_fFireBlowUpTimer = 0.0f;
}

void
ProcessCarFire(CAutomobile *car)
{
	uint8 engineStatus = car->Damage.GetEngineStatus();
	CVector damagePos = ((CVehicleModelInfo*)CModelInfo::GetModelInfo(car->GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];

	MoveToEngine(car, damagePos);

	// move fire forward if in first person
	MoveFireForwardInFirstPerson(car, damagePos);

	damagePos = car->GetMatrix()*damagePos;
	damagePos.z += 0.15f;

	BurnIfBadlyDamaged(car, damagePos);

	// Decrease car health if engine is damaged badly
	if(engineStatus > ENGINE_STATUS_ON_FIRE && car->m_fHealth > 250.0f)
		car->m_fHealth -= 2.0f;
}
