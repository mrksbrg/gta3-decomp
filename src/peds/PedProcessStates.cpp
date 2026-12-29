#include "common.h"
#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"
#include "PedInAir.h"

static void
UpdateFleePosition(CPed *ped)
{
	if (ped->m_fleeFrom) {
		CPed::ms_vec2DFleePosition = ped->m_fleeFrom->GetPosition();
	} else {
		CPed::ms_vec2DFleePosition.x = ped->m_fleeFromPosX;
		CPed::ms_vec2DFleePosition.y = ped->m_fleeFromPosY;
	}
}

void
CPed::BurnAndFlee(void)
{
	if (IsPlayer())
		return;

	if (CTimer::GetTimeInMilliseconds() <= m_fleeTimer) {
		UpdateFleePosition(this);
		Flee();
	} else {
		if (m_pFire)
			m_pFire->Extinguish();
	}
}

static bool
IsPointingGunAtPed(CPed *ped)
{
	bool isPointingAtPed = ped->m_pPointGunAt && ped->m_pPointGunAt->IsPed();
#ifdef FIX_BUGS
	return isPointingAtPed && !ped->GetWeapon()->IsTypeMelee();
#else
	return isPointingAtPed;
#endif
}

void
CPed::AimAtEntity(void)
{
	if (IsPointingGunAtPed(this)
		&& ((CPed*)m_pPointGunAt)->CanSeeEntity(this, CAN_SEE_ENTITY_ANGLE_THRESHOLD * 2)) {
		((CPed*)m_pPointGunAt)->ReactToPointGun(this);
	}
	PointGunAt();
}

void
CPed::FleeFromEntity(void)
{
	if (!m_fleeFrom) {
		SetIdle();
		return;
	}

	if (CTimer::GetTimeInMilliseconds() <= m_nPedStateTimer)
		return;

	ms_vec2DFleePosition = m_fleeFrom->GetPosition();
	Flee();
}
