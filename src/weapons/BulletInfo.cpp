#include "common.h"

#include "BulletInfo.h"

#include "AnimBlendAssociation.h"
#include "DMAudio.h"
#include "AudioScriptObject.h"
#ifdef FIX_BUGS
#include "Collision.h"
#endif
#include "RpAnimBlend.h"
#include "Entity.h"
#include "EventList.h"
#include "Fire.h"
#include "Glass.h"
#include "Particle.h"
#include "Ped.h"
#include "Object.h"
#include "Stats.h"
#include "Timer.h"
#include "Vehicle.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "World.h"
#include "SurfaceTable.h"

#ifdef SQUEEZE_PERFORMANCE
uint32 bulletInfoInUse;
#endif

#define BULLET_LIFETIME (1000)
#define NUM_PED_BLOOD_PARTICLES (8)
#define BLOOD_PARTICLE_OFFSET (CVector(0.0f, 0.0f, 0.0f))
#define NUM_VEHICLE_SPARKS (16)
#define NUM_OTHER_SPARKS (8)
#define BULLET_HIT_FORCE (7.5f)
#define MAP_BORDER (1960.0f)

CBulletInfo gaBulletInfo[CBulletInfo::NUM_BULLETS];
bool bPlayerSniperBullet;
CVector PlayerSniperBulletStart;
CVector PlayerSniperBulletEnd;

void CBulletInfo::Initialise(void)
{
	debug("Initialising CBulletInfo...\n");
	for (int i = 0; i < NUM_BULLETS; i++) {
		gaBulletInfo[i].m_bInUse = false;
		gaBulletInfo[i].m_eWeaponType = WEAPONTYPE_COLT45;
		gaBulletInfo[i].m_fTimer = 0.0f;
		gaBulletInfo[i].m_pSource = nil;
	}
	debug("CBulletInfo ready\n");
#ifdef SQUEEZE_PERFORMANCE
	bulletInfoInUse = 0;
#endif
}

void CBulletInfo::Shutdown(void)
{
	debug("Shutting down CBulletInfo...\n");
	debug("CBulletInfo shut down\n");
}

bool CBulletInfo::AddBullet(CEntity* pSource, eWeaponType type, CVector vecPosition, CVector vecSpeed)
{
	int i;
	for (i = 0; i < NUM_BULLETS; i++) {
		if (!gaBulletInfo[i].m_bInUse)
			break;
	}
	if (i == NUM_BULLETS)
		return false;
	gaBulletInfo[i].m_pSource = pSource;
	gaBulletInfo[i].m_eWeaponType = type;
	gaBulletInfo[i].m_nDamage = CWeaponInfo::GetWeaponInfo(type)->m_nDamage;
	gaBulletInfo[i].m_vecPosition = vecPosition;
	gaBulletInfo[i].m_vecSpeed = vecSpeed;
	gaBulletInfo[i].m_fTimer = CTimer::GetTimeInMilliseconds() + BULLET_LIFETIME;
	gaBulletInfo[i].m_bInUse = true;

#ifdef SQUEEZE_PERFORMANCE
	bulletInfoInUse++;
#endif
	return true;
}

static void
RestartAnim(CAnimBlendAssociation *pAnim)
{
	if (pAnim) {
		pAnim->SetCurrentTime(0.0f);
		pAnim->flags |= ASSOC_RUNNING;
		pAnim->flags &= ~ASSOC_FADEOUTWHENDONE;
	}
}

static void PlayDeadPedHitAnim(CPed* pPed)
{
	if (pPed->GetPedState() == PED_DEAD) {
		CAnimBlendAssociation* pAnim;
		if (RpAnimBlendClumpGetFirstAssociation(pPed->GetClump(), ASSOC_FRONTAL))
			pAnim = CAnimManager::BlendAnimation(pPed->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
		else
			pAnim = CAnimManager::BlendAnimation(pPed->GetClump(), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
		RestartAnim(pAnim);
	}
}

static bool IsPedGone(CEntity* pSource)
{
	return pSource && pSource->IsPed() && !((CPed*)pSource)->IsPointerValid();
}

static bool IsOutsideMap(const CVector& vecPosition)
{
	return vecPosition.x < -MAP_BORDER || vecPosition.x > MAP_BORDER ||
		vecPosition.y < -MAP_BORDER || vecPosition.y > MAP_BORDER;
}

static bool
CanBeUprooted(CObject *pObject)
{
	return pObject->GetIsStatic() && pObject->m_fUprootLimit <= 0.0f;
}

static void
PushObject(CObject *pObject, const CColPoint &point)
{
	if (CanBeUprooted(pObject)) {
		pObject->SetIsStatic(false);
		pObject->AddToMovingList();
	}
	if (!pObject->GetIsStatic())
		pObject->ApplyMoveForce(-BULLET_HIT_FORCE * point.normal);
}

static void PushHitObject(CEntity* pHitEntity, const CColPoint& point)
{
	if (pHitEntity->IsObject()) {
		CObject* pObject = (CObject*)pHitEntity;
		if (!pObject->bInfiniteMass) {
			PushObject(pObject, point);
		}
	}
}

static bool
CanFallDown(CPed *pPed)
{
	return pPed->IsPedInControl() && !pPed->bIsDucking;
}

static void PlayHitByGunAnim(CPed* pPed)
{
	if (CanFallDown(pPed)) {
		pPed->ClearAttackByRemovingAnim();
		CAnimBlendAssociation* pAnim = CAnimManager::AddAnimation(pPed->GetClump(), ASSOCGRP_STD, ANIM_STD_HITBYGUN_FRONT);
		pAnim->SetBlend(0.0f, 8.0f);
	}
}

static void
AddVehicleHitEffects(eWeaponType weaponType, CEntity *pSource, CVehicle *pVehicle, const CColPoint &point)
{
	if (weaponType == WEAPONTYPE_FLAMETHROWER) // huh?
		gFireManager.StartFire(pVehicle, pSource, 0.8f, true);
	else {
		for (int j = 0; j < NUM_VEHICLE_SPARKS; j++)
			CParticle::AddParticle(PARTICLE_SPARK, point.point, point.normal / 20);
	}
}

static bool
IsPedOrVehicle(CEntity *pHitEntity)
{
	return pHitEntity->IsPed() || pHitEntity->IsVehicle();
}

static bool
IsHitByPlayer(CEntity *pSource, CEntity *pHitEntity)
{
	return pSource && IsPedOrVehicle(pHitEntity);
}

static bool
CanHurt(CPed *pPed, CEntity *pSource)
{
	return !pPed->DyingOrDead() && pPed != pSource;
}

static bool
IsHeardOnHit(eWeaponType weaponType, bool bAddSound)
{
	return weaponType == WEAPONTYPE_SNIPERRIFLE && bAddSound;
}

static void
AddSparks(const CColPoint &point)
{
	for (int j = 0; j < NUM_OTHER_SPARKS; j++)
		CParticle::AddParticle(PARTICLE_SPARK, point.point, point.normal / 20);
}

static void
RememberSniperBullet(eWeaponType weaponType, const CVector &vecStart, const CVector &vecEnd)
{
	if (weaponType == WEAPONTYPE_SNIPERRIFLE) {
		bPlayerSniperBullet = true;
		PlayerSniperBulletStart = vecStart;
		PlayerSniperBulletEnd = vecEnd;
	}
}

static void
ForgetPedThatIsGone(CEntity *&pSource)
{
	if (IsPedGone(pSource))
		pSource = nil;
}

static void
AddBloodParticles(CPed* pPed, const CColPoint& point)
{
	CVector vecParticleDirection = (point.point - pPed->GetPosition()) * 0.01f;
	vecParticleDirection.z = 0.01f;
	if (pPed->GetIsOnScreen()) {
		for (int j = 0; j < NUM_PED_BLOOD_PARTICLES; j++)
			CParticle::AddParticle(PARTICLE_BLOOD_SMALL, point.point + BLOOD_PARTICLE_OFFSET, vecParticleDirection);
	}
}

void CBulletInfo::HitVehicleWithBullet(CEntity *pHitEntity, const CColPoint &point, CVector &vecNewPos)
{
	CVehicle* pVehicle = (CVehicle*)pHitEntity;
	pVehicle->InflictDamage(m_pSource, m_eWeaponType, m_nDamage);
	AddVehicleHitEffects(m_eWeaponType, m_pSource, pVehicle, point);
#ifdef FIX_BUGS
	m_bInUse = false;
#ifdef SQUEEZE_PERFORMANCE
	bulletInfoInUse--;
#endif
	vecNewPos = point.point;
#endif
}

void CBulletInfo::StopInBody(CPed *pPed, const CColPoint &point, CVector &vecNewPos)
{
	AddBloodParticles(pPed, point);
	PlayDeadPedHitAnim(pPed);
	m_bInUse = false;
#ifdef SQUEEZE_PERFORMANCE
	bulletInfoInUse--;
#endif
	vecNewPos = point.point;
}

static void
PlaySoundOfBulletHit(CEntity* pHitEntity)
{
	cAudioScriptObject* pAudio;
	switch (pHitEntity->GetType()) {
	case ENTITY_TYPE_BUILDING:
		pAudio = new cAudioScriptObject();
		pAudio->Posn = pHitEntity->GetPosition();
		pAudio->AudioId = SCRIPT_SOUND_BULLET_HIT_GROUND_1;
		pAudio->AudioEntity = AEHANDLE_NONE;
		DMAudio.CreateOneShotScriptObject(pAudio);
		break;
	case ENTITY_TYPE_OBJECT:
		pAudio = new cAudioScriptObject();
		pAudio->Posn = pHitEntity->GetPosition();
		pAudio->AudioId = SCRIPT_SOUND_BULLET_HIT_GROUND_2;
		pAudio->AudioEntity = AEHANDLE_NONE;
		DMAudio.CreateOneShotScriptObject(pAudio);
		break;
	case ENTITY_TYPE_DUMMY:
		pAudio = new cAudioScriptObject();
		pAudio->Posn = pHitEntity->GetPosition();
		pAudio->AudioId = SCRIPT_SOUND_BULLET_HIT_GROUND_3;
		pAudio->AudioEntity = AEHANDLE_NONE;
		DMAudio.CreateOneShotScriptObject(pAudio);
		break;
	case ENTITY_TYPE_PED:
		DMAudio.PlayOneShot(((CPed*)pHitEntity)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
		((CPed*)pHitEntity)->Say(SOUND_PED_BULLET_HIT);
		break;
	case ENTITY_TYPE_VEHICLE:
		DMAudio.PlayOneShot(((CVehicle*)pHitEntity)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
		break;
	default: break;
	}
}

void
CBulletInfo::HitPedWithBullet(CPed *pPed, CColPoint &point, CVector &vecNewPos, bool &bAddSound)
{
	if (pPed->DoesLOSBulletHitPed(point)) {
		PlayHitByGunAnim(pPed);
		pPed->InflictDamage(m_pSource, m_eWeaponType, m_nDamage, { (ePedPieceTypes)point.pieceB, (uint8)pPed->GetLocalDirection(pPed->GetPosition() - point.point) });
		CEventList::RegisterEvent(pPed->m_nPedType == PEDTYPE_COP ? EVENT_SHOOT_COP : EVENT_SHOOT_PED, EVENT_ENTITY_PED, pPed, (CPed*)m_pSource, 1000);
		m_bInUse = false;
#ifdef SQUEEZE_PERFORMANCE
		bulletInfoInUse--;
#endif
		vecNewPos = point.point;
	}
	else {
		bAddSound = false;
	}
}

void
CBulletInfo::HitBody(CEntity *pHitEntity, CColPoint &point, CVector &vecNewPos, bool &bAddSound)
{
	CPed* pPed = (CPed*)pHitEntity;
	if (CanHurt(pPed, m_pSource)) {
		HitPedWithBullet(pPed, point, vecNewPos, bAddSound);
	}
	if (CGame::nastyGame) {
		StopInBody(pPed, point, vecNewPos);
	}
}

void
CBulletInfo::StopOutsideMap(void)
{
	if (IsOutsideMap(m_vecPosition)) {
		m_bInUse = false;
#ifdef SQUEEZE_PERFORMANCE
		bulletInfoInUse--;
#endif
	}
}

void CBulletInfo::StopInTime(void)
{
	if (CTimer::GetTimeInMilliseconds() > m_fTimer) {
		m_bInUse = false;
#ifdef SQUEEZE_PERFORMANCE
		bulletInfoInUse--;
#endif
	}
}

static void
CountBulletHitOfPlayer(CEntity *pSource, CEntity *pHitEntity)
{
	if (IsHitByPlayer(pSource, pHitEntity))
		CStats::InstantHitsHitByPlayer++;
}

static void
PlaySoundIfHeard(eWeaponType weaponType, bool bAddSound, CEntity *pHitEntity)
{
	if (IsHeardOnHit(weaponType, bAddSound)) {
		PlaySoundOfBulletHit(pHitEntity);
	}
}

void
CBulletInfo::MoveBullet(CBulletInfo *pBullet, bool &bAddSound)
{
	CVector vecOldPos = pBullet->m_vecPosition;
	CVector vecNewPos = pBullet->m_vecPosition + pBullet->m_vecSpeed * CTimer::GetTimeStep() * 0.5f;
	CWorld::bIncludeCarTyres = true;
	CWorld::bIncludeDeadPeds = true;
	CWorld::pIgnoreEntity = pBullet->m_pSource;
	CColPoint point;
	CEntity* pHitEntity;
	if (CWorld::ProcessLineOfSight(vecOldPos, vecNewPos, { &point, &pHitEntity, true, true, true, true, true, true })) {
		CountBulletHitOfPlayer(pBullet->m_pSource, pHitEntity);
		if (pHitEntity->IsPed()) {
			pBullet->HitBody(pHitEntity, point, vecNewPos, bAddSound);
		}
		else if (pHitEntity->IsVehicle()) {
			pBullet->HitVehicleWithBullet(pHitEntity, point, vecNewPos);
		}
		else {
			AddSparks(point);
			PushHitObject(pHitEntity, point);
#ifdef FIX_BUGS
			pBullet->m_bInUse = false;
#ifdef SQUEEZE_PERFORMANCE
			bulletInfoInUse--;
#endif
			vecNewPos = point.point;
#endif
		}
		PlaySoundIfHeard(pBullet->m_eWeaponType, bAddSound, pHitEntity);
		CGlass::WasGlassHitByBullet(pHitEntity, point.point);
		CWeapon::BlowUpExplosiveThings(pHitEntity);
	}
	CWorld::pIgnoreEntity = nil;
	CWorld::bIncludeDeadPeds = false;
	CWorld::bIncludeCarTyres = false;
	RememberSniperBullet(pBullet->m_eWeaponType, pBullet->m_vecPosition, vecNewPos);
	pBullet->m_vecPosition = vecNewPos;
	pBullet->StopOutsideMap();
}

void CBulletInfo::Update(void)
{
#ifdef SQUEEZE_PERFORMANCE
	if (bulletInfoInUse == 0)
		return;
#endif
	bool bAddSound = true;
	bPlayerSniperBullet = false;
	for (int i = 0; i < NUM_BULLETS; i++) {
		CBulletInfo* pBullet = &gaBulletInfo[i];
		ForgetPedThatIsGone(pBullet->m_pSource);
		if (!pBullet->m_bInUse)
			continue;
		pBullet->StopInTime();
		MoveBullet(pBullet, bAddSound);
	}
}
