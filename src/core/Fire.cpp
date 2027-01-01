#include "common.h"

#include "Vector.h"
#include "PlayerPed.h"
#include "Entity.h"
#include "PointLights.h"
#include "Particle.h"
#include "Timer.h"
#include "Vehicle.h"
#include "Shadows.h"
#include "Automobile.h"
#include "World.h"
#include "General.h"
#include "EventList.h"
#include "DamageManager.h"
#include "Ped.h"
#include "Fire.h"

CFireManager gFireManager;

CFire::CFire()
{
	m_bIsOngoing = false;
	m_bIsScriptFire = false;
	m_bPropagationFlag = true;
	m_bAudioSet = true;
	m_vecPos = CVector(0.0f, 0.0f, 0.0f);
	m_pEntity = nil;
	m_pSource = nil;
	m_nFiremenPuttingOut = 0;
	m_nExtinguishTime = 0;
	m_nStartTime = 0;
	field_20 = 1;
	m_nNextTimeToAddFlames = 0;
	m_fStrength = 0.8f;
}

CFire::~CFire() {}

static void
MoveFlamesToHeadlights(CVehicle *veh, CEntity *entity, CVector &firePos)
{
	CVehicleModelInfo *mi = ((CVehicleModelInfo*)CModelInfo::GetModelInfo(veh->GetModelIndex()));
	CVector ModelInfo = mi->m_positions[CAR_POS_HEADLIGHTS];
	ModelInfo = entity->GetMatrix() * ModelInfo;

	firePos.x = ModelInfo.x;
	firePos.y = ModelInfo.y;
	firePos.z = ModelInfo.z + 0.15f;
}

static void
BurnPlayer(CFire *fire)
{
	float fDamagePlayer = 1.2f * CTimer::GetTimeStep();

	((CPlayerPed *)fire->m_pEntity)->InflictDamage(
		(CPlayerPed *)fire->m_pSource, WEAPONTYPE_FLAMETHROWER,
			fDamagePlayer, { PEDPIECE_TORSO, 0 });
}

static void
BurnOtherPed(CFire *fire)
{
	float fDamagePeds = 1.2f * CTimer::GetTimeStep();

	if (((CPlayerPed *)fire->m_pEntity)->InflictDamage(
		(CPlayerPed *)fire->m_pSource, WEAPONTYPE_FLAMETHROWER,
		fDamagePeds, { PEDPIECE_TORSO, 0 })) {
		fire->m_pEntity->bRenderScorched = true;
	}
}

static void
BurnPed(CFire *fire, CPed *ped)
{
	if (ped->bInVehicle && ped->m_pMyVehicle) {
		if (ped->m_pMyVehicle->IsCar())
			ped->m_pMyVehicle->m_fHealth = 75.0f;
	} else if (fire->m_pEntity == (CPed *)FindPlayerPed()) {
		BurnPlayer(fire);
	} else {
		BurnOtherPed(fire);
	}
}

static void
AddCarFlame(CFire *fire, const CVector &firePos)
{
	CParticle::AddParticle(PARTICLE_CARFLAME, firePos,
		CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.0125f, 0.1f) * fire->m_fStrength),
			0, fire->m_fStrength, 0, 0, 0, 0);

	CGeneral::GetRandomNumber(); CGeneral::GetRandomNumber(); CGeneral::GetRandomNumber(); /* unsure why these three rands are called */

	CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, firePos,
		CVector(0.0f, 0.0f, 0.0f), 0, 0.0f, 0, 0, 0, 0);
}

static int16
RestartFlame(CFire *fire)
{
	int16 nRandNumber;
	if (CTimer::GetTimeInMilliseconds() > fire->m_nStartTime)
		fire->m_nStartTime = CTimer::GetTimeInMilliseconds() + 400;

	nRandNumber = CGeneral::GetRandomNumber() & 127;
	return nRandNumber;
}

static bool
IsCar(CVehicle *veh)
{
	return veh && veh->IsVehicle() && veh->IsCar();
}

static bool
CanPlayerCatchFire(CFire *fire)
{
	return !FindPlayerVehicle() &&
#ifdef FIX_BUGS
		FindPlayerPed() && 
#endif
		!FindPlayerPed()->m_pFire && !(FindPlayerPed()->bFireProof)
		&& ((FindPlayerPed()->GetPosition() - fire->m_vecPos).MagnitudeSqr() < 2.0f);
}

static bool
BurnVehicle(CFire *fire, CVehicle *veh)
{
	float fDamageVehicle;

	if (veh->m_pCarFire != fire) {
		fire->Extinguish();
		return true;
	}
	if (!fire->m_bIsScriptFire) {
		fDamageVehicle = 1.2f * CTimer::GetTimeStep();
		veh->InflictDamage((CVehicle *)fire->m_pSource, WEAPONTYPE_FLAMETHROWER, fDamageVehicle);
	}
	return false;
}

static bool
BurnEntity(CFire *fire, CPed *ped, CVehicle *veh)
{
	if (fire->m_pEntity) {
		fire->m_vecPos = fire->m_pEntity->GetPosition();

		if (((CPed *)fire->m_pEntity)->IsPed()) {
			if (ped->m_pFire != fire) {
				fire->Extinguish();
				return true;
			}
			if (ped->m_nMoveState != PEDMOVE_RUN)
				fire->m_vecPos.z -= 1.0f;
			BurnPed(fire, ped);
		} else if (fire->m_pEntity->IsVehicle()) {
			return BurnVehicle(fire, veh);
		}
	}
	return false;
}

static void
LightUpFire(CFire *fire, int16 nRandNumber, CVector &lightpos)
{
	float fGreen;
	float fRed;

	if (!fire->m_pEntity) {
		CShadows::StoreStaticShadow((uintptr)fire, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &lightpos, 7.0f, 0.0f, 0.0f, -7.0f, 0, nRandNumber / 2,
		                            nRandNumber / 2, 0, 10.0f, 1.0f, 40.0f, 0, 0.0f);
	}
	fGreen = nRandNumber / 128.f;
	fRed = nRandNumber / 128.f;

	CPointLights::AddLight(CPointLights::LIGHT_POINT, fire->m_vecPos, CVector(0.0f, 0.0f, 0.0f), 12.0f, fRed, fGreen, 0, 0, 0);
}

void
CFire::ProcessFire(void)
{
	int16 nRandNumber;
	CVector lightpos;
	CVector firePos;
	CPed *ped = (CPed *)m_pEntity;
	CVehicle *veh = (CVehicle*)m_pEntity;

	if (BurnEntity(this, ped, veh))
		return;
	if (CanPlayerCatchFire(this)) {
		FindPlayerPed()->DoStuffToGoOnFire();
		gFireManager.StartFire(FindPlayerPed(), m_pSource, 0.8f, 1);
	}
	if (CTimer::GetTimeInMilliseconds() > m_nNextTimeToAddFlames) {
		m_nNextTimeToAddFlames = CTimer::GetTimeInMilliseconds() + 80;
		firePos = m_vecPos;

		if (IsCar(veh)) {
			MoveFlamesToHeadlights(veh, m_pEntity, firePos);
		}

		AddCarFlame(this, firePos);
	}
	if (CTimer::GetTimeInMilliseconds() < m_nExtinguishTime || m_bIsScriptFire) {
		nRandNumber = RestartFlame(this);
		lightpos.x = m_vecPos.x;
		lightpos.y = m_vecPos.y;
		lightpos.z = m_vecPos.z + 5.0f;

		LightUpFire(this, nRandNumber, lightpos);
	} else {
		Extinguish();
	}
}

void
CFire::ReportThisFire(void)
{
	gFireManager.m_nTotalFires++;
	CEventList::RegisterEvent(EVENT_FIRE, m_vecPos, 1000);
}

void
CFire::Extinguish(void)
{
	if (!m_bIsOngoing)
		return;

	if (!m_bIsScriptFire)
		gFireManager.m_nTotalFires--;

	m_nExtinguishTime = 0;
	m_bIsOngoing = false;

	if (m_pEntity) {
		if (m_pEntity->IsPed()) {
			((CPed *)m_pEntity)->RestorePreviousState();
			((CPed *)m_pEntity)->m_pFire = nil;
		} else if (m_pEntity->IsVehicle()) {
			((CVehicle *)m_pEntity)->m_pCarFire = nil;
		}
		m_pEntity = nil;
	}
}

void
CFireManager::StartFire(CVector pos, float size, bool propagation)
{
	CFire *fire = GetNextFreeFire();

	if (fire) {
		fire->m_bIsOngoing = true;
		fire->m_bIsScriptFire = false;
		fire->m_bPropagationFlag = propagation;
		fire->m_bAudioSet = true;
		fire->m_vecPos = pos;
		fire->m_nExtinguishTime = CTimer::GetTimeInMilliseconds() + 10000;
		fire->m_nStartTime = CTimer::GetTimeInMilliseconds() + 400;
		fire->m_pEntity = nil;
		fire->m_pSource = nil;
		fire->m_nNextTimeToAddFlames = 0;
		fire->ReportThisFire();
		fire->m_fStrength = size;
	}
}

static bool
CanCatchFire(CEntity *entityOnFire)
{
	CPed *ped = (CPed *)entityOnFire;
	CVehicle *veh = (CVehicle *)entityOnFire;

	if (entityOnFire->IsPed()) {
		return !ped->m_pFire && ped->IsPedInControl();
	} else if (entityOnFire->IsVehicle()) {
		if (veh->m_pCarFire)
			return false;
		if (veh->IsCar() &&  ((CAutomobile *)veh)->Damage.GetEngineStatus() >= 225)
			return false;
	}
	return true;
}

static void
ReactToFire(CPed *ped, CEntity *entityOnFire, CEntity *fleeFrom)
{
	if (ped != FindPlayerPed()) {
		if (fleeFrom) {
			ped->SetFlee(fleeFrom, 10000);
		} else {
			CVector2D pos = entityOnFire->GetPosition();
			ped->SetFlee(pos, 10000);
			ped->m_fleeFrom = nil;
		}
		ped->bDrawLast = false;
		ped->SetMoveState(PEDMOVE_SPRINT);
		ped->SetMoveAnim();
		ped->SetPedState(PED_ON_FIRE);
	}
}

static void
RegisterPedOnFire(CPed *ped, CEntity *entityOnFire, CEntity *fleeFrom)
{
	if (fleeFrom) {
		if (ped->m_nPedType == PEDTYPE_COP) {
			CEventList::RegisterEvent(EVENT_COP_SET_ON_FIRE, { EVENT_ENTITY_PED,
				entityOnFire }, (CPed *)fleeFrom, 10000);
		} else {
			CEventList::RegisterEvent(EVENT_PED_SET_ON_FIRE, { EVENT_ENTITY_PED,
				entityOnFire }, (CPed *)fleeFrom, 10000);
		}
	}
}

static void
RegisterCarOnFire(CEntity *entityOnFire, CEntity *fleeFrom)
{
	if (fleeFrom) {
		CEventList::RegisterEvent(EVENT_CAR_SET_ON_FIRE, { EVENT_ENTITY_VEHICLE,
			entityOnFire }, (CPed *)fleeFrom, 10000);
	}
}

static void
SetVehicleOnFire(CEntity *entityOnFire, CFire *fire, CEntity *fleeFrom, CVehicle *veh)
{
	if (entityOnFire->IsVehicle()) {
		veh->m_pCarFire = fire;
		RegisterCarOnFire(entityOnFire, fleeFrom);
	}
}

static bool
IsPlayerPed(CEntity *entityOnFire, CPed *ped)
{
	return entityOnFire->IsPed() && ped->IsPlayer();
}

CFire *
CFireManager::StartFire(CEntity *entityOnFire, CEntity *fleeFrom, float strength, bool propagation)
{
	CPed *ped = (CPed *)entityOnFire;
	CVehicle *veh = (CVehicle *)entityOnFire;

	if (!CanCatchFire(entityOnFire))
		return nil;
	CFire *fire = GetNextFreeFire();

	if (fire) {
		if (entityOnFire->IsPed()) {
			ped->m_pFire = fire;
			ReactToFire(ped, entityOnFire, fleeFrom);
			RegisterPedOnFire(ped, entityOnFire, fleeFrom);
		} else {
			SetVehicleOnFire(entityOnFire, fire, fleeFrom, veh);
		}

		fire->m_bIsOngoing = true;
		fire->m_bIsScriptFire = false;
		fire->m_vecPos = entityOnFire->GetPosition();

		if (entityOnFire && IsPlayerPed(entityOnFire, ped)) {
			fire->m_nExtinguishTime = CTimer::GetTimeInMilliseconds() + 3333;
		} else if (entityOnFire->IsVehicle()) {
			fire->m_nExtinguishTime = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(4000, 5000);
		} else {
			fire->m_nExtinguishTime = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(10000, 11000);
		}
		fire->m_nStartTime = CTimer::GetTimeInMilliseconds() + 400;
		fire->m_pEntity = entityOnFire;

		entityOnFire->RegisterReference(&fire->m_pEntity);
		fire->m_pSource = fleeFrom;

		if (fleeFrom)
			fleeFrom->RegisterReference(&fire->m_pSource);
		fire->ReportThisFire();
		fire->m_nNextTimeToAddFlames = 0;
		fire->m_fStrength = strength;
		fire->m_bPropagationFlag = propagation;
		fire->m_bAudioSet = true;
	}
	return fire;
}

void
CFireManager::Update(void)
{
	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsOngoing)
			m_aFires[i].ProcessFire();
	}
}

static bool
IsFireWithFiremen(const CFire &fire, int firemen)
{
	return fire.m_bIsOngoing && !fire.m_bIsScriptFire && fire.m_nFiremenPuttingOut == firemen;
}

CFire* CFireManager::FindNearestFire(CVector vecPos, float *pDistance)
{
	for (int i = 0; i < MAX_FIREMEN_ATTENDING; i++) {
		int fireId = -1;
		float minDistance = 999999;
		for (int j = 0; j < NUM_FIRES; j++) {
			if (!IsFireWithFiremen(m_aFires[j], i))
				continue;
			float distance = (m_aFires[j].m_vecPos - vecPos).Magnitude2D();
			if (distance < minDistance) {
				minDistance = distance;
				fireId = j;
			}
		}
		*pDistance = minDistance;
		if (fireId != -1)
			return &m_aFires[fireId];
	}
	return nil;
}

static bool
IsFurthestInRange(float fireDist, float minRange, float maxRange, float lastFireDist)
{
	return fireDist > minRange && fireDist < maxRange && fireDist > lastFireDist;
}

CFire *
CFireManager::FindFurthestFire_NeverMindFireMen(CVector coords, float minRange, float maxRange)
{
	int furthestFire = -1;
	float lastFireDist = 0.0f;
	float fireDist;

	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsOngoing && !m_aFires[i].m_bIsScriptFire) {
			fireDist = (m_aFires[i].m_vecPos - coords).Magnitude2D();
			if (IsFurthestInRange(fireDist, minRange, maxRange, lastFireDist)) {
				lastFireDist = fireDist;
				furthestFire = i;
			}
		}
	}
	if (furthestFire == -1)
		return nil;
	else
		return &m_aFires[furthestFire];
}

CFire *
CFireManager::GetNextFreeFire(void)
{
	for (int i = 0; i < NUM_FIRES; i++) {
		if (!m_aFires[i].m_bIsOngoing && !m_aFires[i].m_bIsScriptFire)
			return &m_aFires[i];
	}
	return nil;
}

uint32
CFireManager::GetTotalActiveFires(void) const
{
	return m_nTotalFires;
}

void
CFireManager::ExtinguishPoint(CVector point, float range)
{
	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsOngoing) {
			if ((point - m_aFires[i].m_vecPos).MagnitudeSqr() < sq(range))
				m_aFires[i].Extinguish();
		}
	}
}

static void
EndFireOfVehicle(CVehicle *veh)
{
	if (veh->m_pCarFire)
		veh->m_pCarFire->Extinguish();
	if (veh->IsCar() && ((CAutomobile *)veh)->Damage.GetEngineStatus() >= 225) {
		((CAutomobile *)veh)->Damage.SetEngineStatus(215);
	}
}

static void
EndFireOf(CEntity *target)
{
	CPed *ped = (CPed *)target;
	CVehicle *veh = (CVehicle *)target;

	if (target) {
		if (target->IsPed()) {
			if (ped->m_pFire)
				ped->m_pFire->Extinguish();
		} else if (target->IsVehicle()) {
			EndFireOfVehicle(veh);
		}
	}
}

static void
SetTargetOnFire(CEntity *target, CFire *fire)
{
	CPed *ped = (CPed *)target;
	CVehicle *veh = (CVehicle *)target;

	if (target) {
		if (target->IsPed()) {
			ped->m_pFire = fire;
			if (target != FindPlayerPed()) {
				CVector2D pos = target->GetPosition();
				ped->SetFlee(pos, 10000);
				ped->SetMoveAnim();
				ped->SetPedState(PED_ON_FIRE);
			}
		} else if (target->IsVehicle()) {
			veh->m_pCarFire = fire;
		}
	}
}

int32
CFireManager::StartScriptFire(const CVector &pos, CEntity *target, float strength, bool propagation)
{
	CFire *fire;
	CPed *ped = (CPed *)target;
	CVehicle *veh = (CVehicle *)target;

	EndFireOf(target);

	fire = GetNextFreeFire();
	fire->m_bIsOngoing = true;
	fire->m_bIsScriptFire = true;
	fire->m_bPropagationFlag = propagation;
	fire->m_bAudioSet = true;
	fire->m_vecPos = pos;
	fire->m_nStartTime = CTimer::GetTimeInMilliseconds() + 400;
	fire->m_pEntity = target;

	if (target)
		target->RegisterReference(&fire->m_pEntity);
	fire->m_pSource = nil;
	fire->m_nNextTimeToAddFlames = 0;
	fire->m_fStrength = strength;
	SetTargetOnFire(target, fire);
	return fire - m_aFires;
}

bool
CFireManager::IsScriptFireExtinguish(int16 index)
{
	return !m_aFires[index].m_bIsOngoing;
}

void
CFireManager::RemoveAllScriptFires(void)
{
	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsScriptFire) {
			m_aFires[i].Extinguish();
			m_aFires[i].m_bIsScriptFire = false;
		}
	}
}

void
CFireManager::RemoveScriptFire(int16 index)
{
	m_aFires[index].Extinguish();
	m_aFires[index].m_bIsScriptFire = false;
}

void
CFireManager::SetScriptFireAudio(int16 index, bool state)
{
	m_aFires[index].m_bAudioSet = state;
}
