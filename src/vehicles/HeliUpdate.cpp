#include "common.h"
#include "main.h"

#include "General.h"
#include "Darkel.h"
#include "Stats.h"
#include "SurfaceTable.h"
#include "ModelIndices.h"
#include "Streaming.h"
#include "Camera.h"
#include "VisibilityPlugins.h"
#include "ZoneCull.h"
#include "Particle.h"
#include "Shadows.h"
#include "Coronas.h"
#include "Explosion.h"
#include "Timecycle.h"
#include "TempColModels.h"
#include "World.h"
#include "WaterLevel.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Object.h"
#include "HandlingMgr.h"
#include "Heli.h"
#ifdef FIX_BUGS
#include "Replay.h"
#endif
#include "HeliShared.h"
#include "HeliSpawn.h"

static bool
HasFlownAway(CHeli *heli)
{
	return heli && heli->m_heliStatus == HELI_STATUS_FLY_AWAY && heli->GetPosition().z > 150.0f;
}

static void
SendAwayExtraHelis(int numHelisRequired)
{
	int i;

	for(i = 0; i < 2; i++)
		if(CHeli::pHelis[i] && CHeli::pHelis[i]->m_heliStatus != HELI_STATUS_FLY_AWAY){
			if(numHelisRequired > 0)
				numHelisRequired--;
			else
				CHeli::pHelis[i]->m_heliStatus = HELI_STATUS_FLY_AWAY;
		}
}

static void
SendAwayHelisWhenUnderGround(int i)
{
	if(FindPlayerCoors().z < - 2.0f)
		for(i = 0; i < NUM_HELIS; i++)
			if(CHeli::pHelis[i] && CHeli::pHelis[i]->m_heliStatus != HELI_STATUS_SHOT_DOWN)
				CHeli::pHelis[i]->m_heliStatus = HELI_STATUS_FLY_AWAY;
}

static void
RemoveShotDownHeli(int &i)
{
	CHeli::pHelis[i]->SpawnFlyingComponent(HELI_SKID_LEFT);
	CHeli::pHelis[i]->SpawnFlyingComponent(HELI_SKID_RIGHT);
	CHeli::pHelis[i]->SpawnFlyingComponent(HELI_TOPROTOR);

	CDarkel::RegisterCarBlownUpByPlayer(CHeli::pHelis[i]);
	CWorld::Remove(CHeli::pHelis[i]);
	delete CHeli::pHelis[i];
	CHeli::pHelis[i] = nil;
	if(i != HELI_SCRIPT && i != HELI_CATALINA)
		CHeli::NumRandomHelis--;
	if(i == HELI_CATALINA)
		CHeli::CatalinaHasBeenShotDown = true;
}

static void
SetExplosionColors(CRGBA *colors)
{
	colors[0] = CRGBA(0, 0, 0, 255);
	colors[1] = CRGBA(224, 230, 238, 255);
	colors[2] = CRGBA(0, 0, 0, 255);
	colors[3] = CRGBA(0, 0, 0, 255);
	colors[4] = CRGBA(66, 162, 252, 255);
	colors[5] = CRGBA(0, 0, 0, 255);
	colors[6] = CRGBA(0, 0, 0, 255);
	colors[7] = CRGBA(0, 0, 0, 255);
}

static void
RewardForDestroyingHeli(CVector &pos, int i)
{
	CStats::HelisDestroyed++;
	CStats::PeopleKilledByPlayer += 2;
	CStats::PedsKilledOfThisType[PEDTYPE_COP] += 2;
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 250;
	pos = CWorld::Players[CWorld::PlayerInFocus].m_pPed->GetPosition();
	CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_pWanted->RegisterCrime_Immediately(CRIME_SHOOT_HELI,
		pos, i + 19843, false);
}

static void
LoseTailAndSpin(int i)
{
	CHeli::pHelis[i]->SpawnFlyingComponent(HELI_BACKROTOR);
	CHeli::pHelis[i]->SpawnFlyingComponent(HELI_TAIL);
	CHeli::pHelis[i]->m_fAngularSpeed *= -2.5f;
	CHeli::pHelis[i]->bRenderScorched = true;

	TheCamera.CamShake(0.4f, CHeli::pHelis[i]->GetPosition().x, CHeli::pHelis[i]->GetPosition().y, CHeli::pHelis[i]->GetPosition().z);
}

static void
DeleteHeliThatFlewAway(int i)
{
	if(HasFlownAway(CHeli::pHelis[i])){
		CWorld::Remove(CHeli::pHelis[i]);
		delete CHeli::pHelis[i];
		CHeli::pHelis[i] = nil;
		if(i != HELI_SCRIPT && i != HELI_CATALINA)
			CHeli::NumRandomHelis--;
	}
}

static void
AddHeliDebris(const CVector &pos, CRGBA *colors, int &nFrameGen)
{
	CVector dir;
	for(int j = 0; j < 40; j++){
		dir.x = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
		dir.y = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
		dir.z = CGeneral::GetRandomNumberInRange(0.0f, 2.0f);
		int rotSpeed = CGeneral::GetRandomNumberInRange(10, 30);
		if(CGeneral::GetRandomNumber() & 1)
			rotSpeed = -rotSpeed;
		int f = ++nFrameGen & 3;
		CParticle::AddParticle(PARTICLE_HELI_DEBRIS, pos, dir,
			nil, CGeneral::GetRandomNumberInRange(0.1f, 1.0f),
			colors[nFrameGen], rotSpeed, 0, f, 0);
	}
}

static void
StartHeliExplosion(int i)
{
	// First part of explosion
	if(CTimer::GetPreviousTimeInMilliseconds()+7000 < CHeli::pHelis[i]->m_nExplosionTimer){
		LoseTailAndSpin(i);

		CVector pos = CHeli::pHelis[i]->GetPosition() - 2.5f*CHeli::pHelis[i]->GetForward();
		CExplosion::AddExplosion({ nil, nil }, EXPLOSION_HELI, pos, 0);
	}else
		CHeli::pHelis[i]->m_fAngularSpeed *= 1.03f;
}

static bool
IsTimeToBurst(CHeli *heli)
{
	return heli && heli->m_heliStatus == HELI_STATUS_SHOT_DOWN && CTimer::GetTimeInMilliseconds() > heli->m_nExplosionTimer;
}

static bool
IsAboutToBurst(CHeli *heli)
{
	return heli && heli->m_heliStatus == HELI_STATUS_SHOT_DOWN && CTimer::GetTimeInMilliseconds()+7000 > heli->m_nExplosionTimer;
}

void
CHeli::UpdateHelis(void)
{
	int i;

	// Spawn new police helis
	int numHelisRequired = 
#ifdef FIX_BUGS
		CReplay::IsPlayingBack() ? 0 :
#endif
		FindPlayerPed()->m_pWanted->NumOfHelisRequired();
	SpawnRequiredHelis(numHelisRequired);

	// Handle script heli
	UpdateHeliOfMission(ScriptHeliOn, { HELI_SCRIPT, MI_CHOPPER, 0, false, HELI_TYPE_SCRIPT });

	// Handle Catalina's heli
	UpdateHeliOfMission(CatalinaHeliOn, { HELI_CATALINA, MI_ESCAPE, STREAMFLAGS_DONT_REMOVE, true, HELI_TYPE_CATALINA });

	// Delete helis that we no longer need
	for(i = 0; i < NUM_HELIS; i++)
		DeleteHeliThatFlewAway(i);

	// Handle explosions
	for(i = 0; i < NUM_HELIS; i++){
		if(IsTimeToBurst(pHelis[i])){
			// Second part of explosion
			static int nFrameGen;
			CRGBA colors[8];

			TheCamera.CamShake(0.7f, pHelis[i]->GetPosition().x, pHelis[i]->GetPosition().y, pHelis[i]->GetPosition().z);

			SetExplosionColors(colors);

			CVector pos = pHelis[i]->GetPosition();
			AddHeliDebris(pos, colors, nFrameGen);

			CExplosion::AddExplosion({ nil, nil }, EXPLOSION_HELI, pos, 0);

			RemoveShotDownHeli(i);

			RewardForDestroyingHeli(pos, i);

			TestForNewRandomHelisTimer = CTimer::GetTimeInMilliseconds() + 50000;
		}else if(IsAboutToBurst(pHelis[i])){
			StartHeliExplosion(i);
		}
	}

	// Find police helis to remove
	SendAwayExtraHelis(numHelisRequired);

	// Remove all helis if in a tunnel or under water
	SendAwayHelisWhenUnderGround(i);
}
