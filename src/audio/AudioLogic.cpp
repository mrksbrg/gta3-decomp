#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "Automobile.h"
#include "Boat.h"
#include "Bridge.h"
#include "Camera.h"
#include "Cranes.h"
#include "DMAudio.h"
#include "Entity.h"
#include "Explosion.h"
#include "Fire.h"
#include "Garages.h"
#include "General.h"
#include "HandlingMgr.h"
#include "Heli.h"
#include "ModelIndices.h"
#include "MusicManager.h"
#include "Pad.h"
#include "ParticleObject.h"
#include "Ped.h"
#include "Physical.h"
#include "Placeable.h"
#include "Plane.h"
#include "PlayerPed.h"
#include "Pools.h"
#include "Projectile.h"
#include "ProjectileInfo.h"
#include "Replay.h"
#include "Stats.h"
#include "SurfaceTable.h"
#include "Train.h"
#include "Transmission.h"
#include "Vehicle.h"
#include "WaterCannon.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "sampman.h"

uint32 gPornNextTime;
uint32 gSawMillNextTime;
uint32 gShopNextTime;
uint32 gAirportNextTime;
uint32 gCinemaNextTime;
uint32 gDocksNextTime;
uint32 gHomeNextTime;
uint32 gCellNextTime;
uint32 gNextCryTime;

void
cAudioManager::PreInitialiseGameSpecificSetup()
{
	BankStartOffset[SFX_BANK_0] = SAMPLEBANK_START;
#ifdef GTA_PS2
	BankStartOffset[SFX_BANK_PACARD] = SFX_CAR_ACCEL_1;
	BankStartOffset[SFX_BANK_PATHFINDER] = SFX_CAR_ACCEL_2;
	BankStartOffset[SFX_BANK_PORSCHE] = SFX_CAR_ACCEL_3;
	BankStartOffset[SFX_BANK_SPIDER] = SFX_CAR_ACCEL_4;
	BankStartOffset[SFX_BANK_MERC] = SFX_CAR_ACCEL_5;
	BankStartOffset[SFX_BANK_TRUCK] = SFX_CAR_ACCEL_6;
	BankStartOffset[SFX_BANK_HOTROD] = SFX_CAR_ACCEL_7;
	BankStartOffset[SFX_BANK_COBRA] = SFX_CAR_ACCEL_8;
	BankStartOffset[SFX_BANK_NONE] = SFX_CAR_ACCEL_9;
	BankStartOffset[SFX_BANK_FRONT_END_MENU] = SFX_PAGE_CHANGE_AND_BACK_LEFT;
	BankStartOffset[SFX_BANK_TRAIN] = SFX_TRAIN_STATION_AMBIENCE_LOOP;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_1] = SFX_CLUB_1;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_2] = SFX_CLUB_2;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_3] = SFX_CLUB_3;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_4] = SFX_CLUB_4;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_5] = SFX_CLUB_5;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_6] = SFX_CLUB_6;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_7] = SFX_CLUB_7;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_8] = SFX_CLUB_8;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_9] = SFX_CLUB_9;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_10] = SFX_CLUB_10;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_11] = SFX_CLUB_11;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_12] = SFX_CLUB_12;
	BankStartOffset[SFX_BANK_BUILDING_CLUB_RAGGA] = SFX_CLUB_RAGGA;
	BankStartOffset[SFX_BANK_BUILDING_STRIP_CLUB_1] = SFX_STRIP_CLUB_1;
	BankStartOffset[SFX_BANK_BUILDING_STRIP_CLUB_2] = SFX_STRIP_CLUB_2;
	BankStartOffset[SFX_BANK_BUILDING_WORKSHOP] = SFX_WORKSHOP_1;
	BankStartOffset[SFX_BANK_BUILDING_PIANO_BAR] = SFX_PIANO_BAR_1;
	BankStartOffset[SFX_BANK_BUILDING_SAWMILL] = SFX_SAWMILL_LOOP;
	BankStartOffset[SFX_BANK_BUILDING_DOG_FOOD_FACTORY] = SFX_DOG_FOOD_FACTORY;
	BankStartOffset[SFX_BANK_BUILDING_LAUNDERETTE] = SFX_LAUNDERETTE_LOOP;
	BankStartOffset[SFX_BANK_BUILDING_RESTAURANT_CHINATOWN] = SFX_RESTAURANT_CHINATOWN;
	BankStartOffset[SFX_BANK_BUILDING_RESTAURANT_ITALY] = SFX_RESTAURANT_ITALY;
	BankStartOffset[SFX_BANK_BUILDING_RESTAURANT_GENERIC_1] = SFX_RESTAURANT_GENERIC_1;
	BankStartOffset[SFX_BANK_BUILDING_RESTAURANT_GENERIC_2] = SFX_RESTAURANT_GENERIC_2;
	BankStartOffset[SFX_BANK_BUILDING_AIRPORT] = SFX_AIRPORT_ANNOUNCEMENT_1;
	BankStartOffset[SFX_BANK_BUILDING_SHOP] = SFX_SHOP_LOOP;
	BankStartOffset[SFX_BANK_BUILDING_CINEMA] = SFX_CINEMA_BASS_1;
	BankStartOffset[SFX_BANK_BUILDING_DOCKS] = SFX_DOCKS_FOGHORN;
	BankStartOffset[SFX_BANK_BUILDING_HOME] = SFX_HOME_1;
	BankStartOffset[SFX_BANK_BUILDING_PORN_1] = SFX_PORN_1_LOOP;
	BankStartOffset[SFX_BANK_BUILDING_PORN_2] = SFX_PORN_2_LOOP;
	BankStartOffset[SFX_BANK_BUILDING_PORN_3] = SFX_PORN_3_LOOP;
	BankStartOffset[SFX_BANK_BUILDING_POLICE_BALL] = SFX_POLICE_BALL_1;
	BankStartOffset[SFX_BANK_BUILDING_BANK_ALARM] = SFX_BANK_ALARM_1;
	BankStartOffset[SFX_BANK_BUILDING_RAVE_INDUSTRIAL] = SFX_RAVE_INDUSTRIAL;
	BankStartOffset[SFX_BANK_BUILDING_RAVE_COMMERCIAL] = SFX_RAVE_COMMERCIAL;
	BankStartOffset[SFX_BANK_BUILDING_RAVE_SUBURBAN] = SFX_RAVE_SUBURBAN;
	BankStartOffset[SFX_BANK_BUILDING_RAVE_COMMERCIAL_2] = SFX_RAVE_COMMERCIAL_2;
	BankStartOffset[SFX_BANK_BUILDING_39] = SFX_CLUB_1_1;
	BankStartOffset[SFX_BANK_BUILDING_40] = SFX_CLUB_1_2;
	BankStartOffset[SFX_BANK_BUILDING_41] = SFX_CLUB_1_3;
	BankStartOffset[SFX_BANK_BUILDING_42] = SFX_CLUB_1_4;
	BankStartOffset[SFX_BANK_BUILDING_43] = SFX_CLUB_1_5;
	BankStartOffset[SFX_BANK_BUILDING_44] = SFX_CLUB_1_6;
	BankStartOffset[SFX_BANK_BUILDING_45] = SFX_CLUB_1_7;
	BankStartOffset[SFX_BANK_BUILDING_46] = SFX_CLUB_1_8;
	BankStartOffset[SFX_BANK_BUILDING_47] = SFX_CLUB_1_9;
	BankStartOffset[SFX_BANK_GENERIC_EXTRA] = SFX_EXPLOSION_1;
#endif // GTA_PS2
	BankStartOffset[SFX_BANK_PED_COMMENTS] = SAMPLEBANK_PED_START;
}

static void
ActivateEntity(cAudioManager *audio, int32 entity)
{
	if (entity >= 0)
		audio->SetEntityStatus(entity, TRUE);
}

void
cAudioManager::PostInitialiseGameSpecificSetup()
{
	m_nFireAudioEntity = CreateEntity(AUDIOTYPE_FIRE, &gFireManager);
	ActivateEntity(this, m_nFireAudioEntity);

	m_nCollisionEntity = CreateEntity(AUDIOTYPE_COLLISION, (void *)1);
	ActivateEntity(this, m_nCollisionEntity);

	m_nFrontEndEntity = CreateEntity(AUDIOTYPE_FRONTEND, (void *)1);
	ActivateEntity(this, m_nFrontEndEntity);

	m_nProjectileEntity = CreateEntity(AUDIOTYPE_PROJECTILE, (void *)1);
	ActivateEntity(this, m_nProjectileEntity);

	m_nWaterCannonEntity = CreateEntity(AUDIOTYPE_WATERCANNON, (void *)1);
	ActivateEntity(this, m_nWaterCannonEntity);

	m_nPoliceChannelEntity = CreateEntity(AUDIOTYPE_POLICERADIO, (void *)1);
	ActivateEntity(this, m_nPoliceChannelEntity);

	m_nBridgeEntity = CreateEntity(AUDIOTYPE_BRIDGE, (void *)1);
	ActivateEntity(this, m_nBridgeEntity);

	m_nMissionAudioSampleIndex = NO_SAMPLE;
	m_nMissionAudioLoadingStatus = LOADING_STATUS_NOT_LOADED;
	m_nMissionAudioPlayStatus = PLAY_STATUS_STOPPED;
	m_bIsMissionAudioPlaying = FALSE;
	m_bIsMissionAudioAllowedToPlay = FALSE;
	m_bIsMissionAudio2D = TRUE;
	m_nMissionAudioFramesToPlay = 0;
	ResetAudioLogicTimers(CTimer::GetTimeInMilliseconds());
}

static void
DestroyEntityIfCreated(cAudioManager *audio, int32 &entity)
{
	if (entity >= 0) {
		audio->DestroyEntity(entity);
		entity = AEHANDLE_NONE;
	}
}

void
cAudioManager::PreTerminateGameSpecificShutdown()
{
	DestroyEntityIfCreated(this, m_nBridgeEntity);
	DestroyEntityIfCreated(this, m_nPoliceChannelEntity);
	DestroyEntityIfCreated(this, m_nWaterCannonEntity);
	DestroyEntityIfCreated(this, m_nFireAudioEntity);
	DestroyEntityIfCreated(this, m_nCollisionEntity);
	DestroyEntityIfCreated(this, m_nFrontEndEntity);
	DestroyEntityIfCreated(this, m_nProjectileEntity);
}

void
cAudioManager::PostTerminateGameSpecificShutdown()
{
	;
}

static void
ResetPedSoundTimers(cAudioManager *audio, CPed *ped, uint32 timer)
{
	if (ped->IsPed()) {
		ped->m_lastSoundStart = timer;
		ped->m_soundStart = timer + audio->m_anRandomTable[0] % 3000;
	}
}

static void
ResetNextSoundTimes(uint32 timer)
{
	gPornNextTime = timer;
	gNextCryTime = timer;
	gSawMillNextTime = timer;
	gCellNextTime = timer;
	gShopNextTime = timer;
	gHomeNextTime = timer;
	gAirportNextTime = timer;
	gDocksNextTime = timer;
	gCinemaNextTime = timer;
}

void
cAudioManager::ResetAudioLogicTimers(uint32 timer)
{
	ResetNextSoundTimes(timer);
	for (uint32 i = 0; i < m_nAudioEntitiesCount; i++) {
		if (m_asAudioEntities[m_aAudioEntityOrderList[i]].m_nType == AUDIOTYPE_PHYSICAL) {
			CPed *ped = (CPed *)m_asAudioEntities[m_aAudioEntityOrderList[i]].m_pEntity;
			ResetPedSoundTimers(this, ped, timer);
		}
	}
	ClearMissionAudio();
	SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
}

void
cAudioManager::ProcessReverb()
{
#ifdef GTA_PS2
	static uint8 OldVolL = 0;
	static uint8 OldVolR = 0;

	uint8 VolL = Min(40, 3 * (20 - TheCamera.SoundDistLeft)) + 20;
	uint8 VolR = Min(40, 3 * (20 - TheCamera.SoundDistRight)) + 20;

	uint8 VolUp = 5 * (20 - TheCamera.SoundDistUp);

	VolL = Min(MAX_VOLUME, VolL + VolUp);
	VolR = Min(MAX_VOLUME, VolR + VolUp);

	if (OldVolL != VolL || OldVolR != VolR) {
		SampleManager.UpdateReverb(VolL, VolR, 100, 15, 80);
		OldVolL = VolL;
		OldVolR = VolR;
	}
#elif defined(EXTERNAL_3D_SOUND)
	if (SampleManager.UpdateReverb() && m_bDynamicAcousticModelingStatus) {
#ifdef FIX_BUGS
		for (uint32 i = 0; i < NUM_CHANNELS_GENERIC; i++)
#else
		for (uint32 i = 0; i < NUM_CHANNELS_GENERIC + 1; i++)
#endif
			if (m_asActiveSamples[i].m_bReverb)
				SampleManager.SetChannelReverbFlag(i, TRUE);
	}
#endif
}

float
cAudioManager::GetDistanceSquared(const CVector &v)
{
	const CVector &c = TheCamera.GetPosition();
	return sq(v.x - c.x) + sq(v.y - c.y) + sq((v.z - c.z) * 0.2f);
}

void
cAudioManager::CalculateDistance(bool8 &distCalculated, float dist)
{
	if (!distCalculated) {
		m_sQueueSample.m_fDistance = Sqrt(dist);
		distCalculated = TRUE;
	}
}

static bool
StartWithReverb(cAudioManager *audio)
{
	if (audio->m_bIsPaused)
		return false;
	audio->m_sQueueSample.m_bReverb = TRUE;
	return true;
}

static void
ProcessGarageOrWater(cAudioManager *audio, int32 id)
{
	switch (audio->m_asAudioEntities[id].m_nType) {
	case AUDIOTYPE_GARAGE:
		if (!audio->m_bIsPaused)
			audio->ProcessGarages();
		break;
	case AUDIOTYPE_FIREHYDRANT:
		if (StartWithReverb(audio))
			audio->ProcessFireHydrant();
		break;
	case AUDIOTYPE_WATERCANNON:
		if (StartWithReverb(audio))
			audio->ProcessWaterCannon(id);
		break;
	default:
		return;
	}
}

static void
ProcessBridgeMenuOrProjectile(cAudioManager *audio, int32 id)
{
	switch (audio->m_asAudioEntities[id].m_nType) {
	case AUDIOTYPE_BRIDGE:
		if (StartWithReverb(audio))
			audio->ProcessBridge();
		break;
	case AUDIOTYPE_FRONTEND:
		audio->m_sQueueSample.m_bReverb = FALSE;
		audio->ProcessFrontEnd();
		break;
	case AUDIOTYPE_PROJECTILE:
		if (StartWithReverb(audio))
			audio->ProcessProjectiles();
		break;
	default:
		ProcessGarageOrWater(audio, id);
		break;
	}
}

static void
ProcessCraneOrScriptObject(cAudioManager *audio, int32 id)
{
	switch (audio->m_asAudioEntities[id].m_nType) {
	case AUDIOTYPE_CRANE:
		if (StartWithReverb(audio))
			audio->ProcessCrane();
		break;
	case AUDIOTYPE_SCRIPTOBJECT:
		if (StartWithReverb(audio))
			audio->ProcessScriptObject(id);
		break;
	default:
		ProcessBridgeMenuOrProjectile(audio, id);
		break;
	}
}

static void
StartExplosions(cAudioManager *audio, int32 id)
{
	if (StartWithReverb(audio))
		audio->ProcessExplosions(id);
}

static void
StartFires(cAudioManager *audio, int32 id)
{
	if (StartWithReverb(audio))
		audio->ProcessFires(id);
}

static void
StartWeather(cAudioManager *audio, int32 id)
{
	if (StartWithReverb(audio))
		audio->ProcessWeather(id);
}

void
cAudioManager::ProcessEntity(int32 id)
{
	if (!m_asAudioEntities[id].m_bStatus)
		return;
	m_sQueueSample.m_nEntityIndex = id;
	switch (m_asAudioEntities[id].m_nType) {
	case AUDIOTYPE_PHYSICAL:
		if (StartWithReverb(this))
			ProcessPhysical(id);
		break;
	case AUDIOTYPE_EXPLOSION:
		StartExplosions(this, id);
		break;
	case AUDIOTYPE_FIRE:
		StartFires(this, id);
		break;
	case AUDIOTYPE_WEATHER:
		StartWeather(this, id);
		break;
	default:
		ProcessCraneOrScriptObject(this, id);
		break;
	}
}

void
cAudioManager::ProcessPhysical(int32 id)
{
	CPhysical *entity = (CPhysical *)m_asAudioEntities[id].m_pEntity;
	if (entity) {
		switch (entity->GetType()) {
		case ENTITY_TYPE_VEHICLE:
			ProcessVehicle((CVehicle *)entity);
			break;
		case ENTITY_TYPE_PED:
			ProcessPed(entity);
			break;
		default:
			return;
		}
	}
}
