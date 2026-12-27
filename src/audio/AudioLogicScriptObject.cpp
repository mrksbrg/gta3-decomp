#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "DMAudio.h"
#include "Entity.h"
#include "Fire.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "SurfaceTable.h"
#include "sampman.h"
#include "AudioLogicScriptObjectShared.h"

extern uint32 gPornNextTime;
extern uint32 gSawMillNextTime;
extern uint32 gShopNextTime;
extern uint32 gAirportNextTime;
extern uint32 gCinemaNextTime;
extern uint32 gDocksNextTime;
extern uint32 gHomeNextTime;
extern uint32 gCellNextTime;

static bool
IsFireAudible(uint8 i)
{
	return gFireManager.m_aFires[i].m_bIsOngoing && gFireManager.m_aFires[i].m_bAudioSet;
}

static uint8
SetFireSample(cAudioManager *audio, CEntity *entity, uint8 i)
{
	uint8 Vol;
	if (entity) {
		switch (entity->GetType()) {
		case ENTITY_TYPE_BUILDING:
			audio->m_sQueueSample.m_MaxDistance = FIRE_BUILDING_MAX_DIST;
			audio->m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
			Vol = FIRE_BUILDING_VOLUME;
			audio->m_sQueueSample.m_nFrequency = 8 * SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE) / 10;
			audio->m_sQueueSample.m_nFrequency += i * (audio->m_sQueueSample.m_nFrequency >> 6);
			audio->m_sQueueSample.m_nPriority = 6;
			break;
		case ENTITY_TYPE_PED:
			audio->m_sQueueSample.m_MaxDistance = FIRE_PED_MAX_DIST;
			audio->m_sQueueSample.m_nSampleIndex = SFX_PED_ON_FIRE;
			audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PED_ON_FIRE);
			Vol = FIRE_PED_VOLUME;
			audio->m_sQueueSample.m_nFrequency += i * (audio->m_sQueueSample.m_nFrequency >> 6);
			audio->m_sQueueSample.m_nPriority = 10;
			break;
		default:
			audio->m_sQueueSample.m_MaxDistance = FIRE_DEFAULT_MAX_DIST;
			audio->m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
			audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
			audio->m_sQueueSample.m_nFrequency += i * (audio->m_sQueueSample.m_nFrequency >> 6);
			Vol = FIRE_DEFAULT_VOLUME;
			audio->m_sQueueSample.m_nPriority = 8;
		}
	} else {
		audio->m_sQueueSample.m_MaxDistance = FIRE_DEFAULT_MAX_DIST;
		audio->m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
		audio->m_sQueueSample.m_nFrequency += i * (audio->m_sQueueSample.m_nFrequency >> 6);
		Vol = FIRE_DEFAULT_VOLUME;
		audio->m_sQueueSample.m_nPriority = 8;
	}
	return Vol;
}

void
cAudioManager::ProcessFires(int32 id)
{
	CEntity *entity;
	uint8 Vol;
	float distSquared;

	for (uint8 i = 0; i < NUM_FIRES; i++) {
		if (!(IsFireAudible(i)))
			continue;

		entity = gFireManager.m_aFires[i].m_pEntity;
		Vol = SetFireSample(this, entity, i);
		m_sQueueSample.m_vecPos = gFireManager.m_aFires[i].m_vecPos;
		distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
		if (!(distSquared < SQR(m_sQueueSample.m_MaxDistance)))
			continue;

		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (!(m_sQueueSample.m_nVolume > 0))
			continue;

		m_sQueueSample.m_nCounter = i;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_nFramesToPlay = 10;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_bStatic = FALSE;
		SET_EMITTING_VOLUME(Vol);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

void
cAudioManager::ProcessScriptObject(int32 id)
{
	cAudioScriptObject *entity = (cAudioScriptObject *)m_asAudioEntities[id].m_pEntity;
	if (entity != nil) {
		m_sQueueSample.m_vecPos = entity->Posn;
		if (m_asAudioEntities[id].m_AudioEvents == 1)
			ProcessOneShotScriptObject(m_asAudioEntities[id].m_awAudioEvent[0]);
		else
			ProcessLoopingScriptObject(entity->AudioId);
	}
}

static void
SetCollisionSample(cAudioManager *audio, uint32 sample)
{
	audio->m_sQueueSample.m_MaxDistance = COLLISION_MAX_DIST;
	audio->m_sQueueSample.m_nSampleIndex = sample;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 4);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_bIs2D = FALSE;
}

static void
SetGlassSmashSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GLASS_BREAK_MAX_DIST;
	audio->m_sQueueSample.m_nSampleIndex = SFX_GLASS_SMASH;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_SMASH);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_bIs2D = FALSE;
}

static void
SetShellOnHardGroundSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_BULLET_SHELL_HIT_GROUND_1;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(750) + 18000;
	audio->m_sQueueSample.m_nPriority = 15;
}

static void
SetShellOnSoftGroundSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_BULLET_SHELL_HIT_GROUND_2;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(500) + 11000;
	audio->m_sQueueSample.m_nPriority = 18;
}

static uint8
SetShellRangeAndChooseVolume(cAudioManager *audio)
{
	audio->m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GUNSHELL_MAX_DIST;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_bIs2D = FALSE;
	return audio->m_anRandomTable[2] % 20 + SCRIPT_OBJECT_GUNSHELL_VOLUME;
}

static uint8
SetLightBreakSampleAndChooseVolume(cAudioManager *audio)
{
	audio->m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GLASS_LIGHT_BREAK_MAX_DIST;
	audio->m_sQueueSample.m_nSampleIndex = (audio->m_anRandomTable[4] & 3) + SFX_GLASS_SHARD_1;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(2000) + 19000;
	audio->m_sQueueSample.m_nPriority = 9;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_bIs2D = FALSE;
	return audio->RandomDisplacement(11) + SCRIPT_OBJECT_GLASS_LIGHT_BREAK_VOLUME;
}

static void
SetGateClunkSample(cAudioManager *self, uint8 sound)
{
	self->m_sQueueSample.m_nSampleIndex = SFX_COL_GATE;
	self->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	if (sound == SCRIPT_SOUND_GATE_START_CLUNK)
		self->m_sQueueSample.m_nFrequency = 10600;
	else
		self->m_sQueueSample.m_nFrequency = 9000;
}

static bool
CanHearScriptObject(cAudioManager *audio, uint8 Vol)
{
	float distSquared = audio->GetDistanceSquared(audio->m_sQueueSample.m_vecPos);
	if (!(distSquared < SQR(audio->m_sQueueSample.m_MaxDistance)))
		return false;

	audio->m_sQueueSample.m_fDistance = Sqrt(distSquared);
	audio->m_sQueueSample.m_nVolume = audio->ComputeVolume(Vol, audio->m_sQueueSample.m_MaxDistance, audio->m_sQueueSample.m_fDistance);
	if (!(audio->m_sQueueSample.m_nVolume > 0))
		return false;
	return true;
}

void
cAudioManager::ProcessOneShotScriptObject(uint8 sound)
{
	CPlayerPed *playerPed;
	uint8 Vol;
	float distSquared;

	static uint8 iSound = 0;

	switch (sound) {
	case SCRIPT_SOUND_BOX_DESTROYED_1:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_BOX_DESTROYED_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_WOODEN_BOX_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(TRUE);
		Vol = m_anRandomTable[2] % 20 + SCRIPT_OBJECT_BOX_DESTROYED_VOLUME;
		break;
	case SCRIPT_SOUND_BOX_DESTROYED_2:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_BOX_DESTROYED_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_CARDBOARD_BOX_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(TRUE);
		Vol = m_anRandomTable[2] % 20 + SCRIPT_OBJECT_BOX_DESTROYED_VOLUME;
		break;
	case SCRIPT_SOUND_METAL_COLLISION:
		SetCollisionSample(this, m_anRandomTable[3] % 5 + SFX_COL_CAR_1);
		SET_SOUND_REFLECTION(TRUE);
		Vol = m_anRandomTable[2] % 30 + SCRIPT_OBJECT_METAL_COLLISION_VOLUME;
		break;
	case SCRIPT_SOUND_TIRE_COLLISION:
		SetCollisionSample(this, SFX_TYRE_BUMP);
		SET_SOUND_REFLECTION(TRUE);
		Vol = m_anRandomTable[2] % 30 + SCRIPT_OBJECT_TIRE_COLLISION_VOLUME;
		break;
	case SCRIPT_SOUND_GUNSHELL_DROP:
		playerPed = FindPlayerPed();
		if (playerPed) {
			switch (playerPed->m_nSurfaceTouched) {
			case SURFACE_GRASS:
			case SURFACE_GRAVEL:
			case SURFACE_MUD_DRY:
			case SURFACE_TRANSPARENT_CLOTH:
			case SURFACE_PED:
			case SURFACE_SAND:
			case SURFACE_RUBBER:
			case SURFACE_HEDGE:
				SetShellOnSoftGroundSample(this);
				break;
			case SURFACE_WATER:
				return;
			default:
				SetShellOnHardGroundSample(this);
				break;
			}
		} else {
			SetShellOnHardGroundSample(this);
		}
		Vol = SetShellRangeAndChooseVolume(this);
		break;
	case SCRIPT_SOUND_GUNSHELL_DROP_SOFT:
		SetShellOnSoftGroundSample(this);
		Vol = SetShellRangeAndChooseVolume(this);
		break;
	case SCRIPT_SOUND_BULLET_HIT_GROUND_1:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_2:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_3:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_BULLET_HIT_GROUND_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[iSound % 5] % 3 + SFX_BULLET_WALL_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
		m_sQueueSample.m_nPriority = 9;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		Vol = m_anRandomTable[2] % 20 + SCRIPT_OBJECT_BULLET_HIT_GROUND_VOLUME;
		break;
	case SCRIPT_SOUND_TRAIN_ANNOUNCEMENT_1:
	case SCRIPT_SOUND_TRAIN_ANNOUNCEMENT_2:
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_TRAIN) != LOADING_STATUS_LOADED)
			return;
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_TRAIN_ANNOUNCEMENT_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_TRAIN_STATION_ANNOUNCE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_TRAIN;
		Vol = SCRIPT_OBJECT_TRAIN_ANNOUNCEMENT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TRAIN_STATION_ANNOUNCE);
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_PAYPHONE_RINGING:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_PAYPHONE_RINGING_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_PHONE_RING;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		Vol = SCRIPT_OBJECT_PAYPHONE_RINGING_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PHONE_RING);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		break;
	case SCRIPT_SOUND_GLASS_BREAK_L:
		SetGlassSmashSample(this);
		Vol = SCRIPT_OBJECT_GLASS_BREAK_LONG_VOLUME;
		break;
	case SCRIPT_SOUND_GLASS_BREAK_S:
		SetGlassSmashSample(this);
		Vol = SCRIPT_OBJECT_GLASS_BREAK_SHORT_VOLUME;
		break;
	case SCRIPT_SOUND_GLASS_CRACK:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GLASS_BREAK_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		Vol = SCRIPT_OBJECT_GLASS_BREAK_LONG_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(TRUE);
		break;
	case SCRIPT_SOUND_GLASS_LIGHT_BREAK:
		Vol = SetLightBreakSampleAndChooseVolume(this);
		break;
	case SCRIPT_SOUND_INJURED_PED_MALE_OUCH_S:
	case SCRIPT_SOUND_INJURED_PED_MALE_OUCH_L:
	{
		cPedParams pedParams;
		pedParams.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
		SetupPedComments(pedParams, SOUND_INJURED_PED_MALE_OUCH);
		return;
	}
	case SCRIPT_SOUND_INJURED_PED_FEMALE_OUCH_S:
	case SCRIPT_SOUND_INJURED_PED_FEMALE_OUCH_L:
	{
		cPedParams pedParams;
		pedParams.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
		SetupPedComments(pedParams, SOUND_INJURED_PED_FEMALE);
		return;
	}
	case SCRIPT_SOUND_GATE_START_CLUNK:
	case SCRIPT_SOUND_GATE_STOP_CLUNK:
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GATE_MAX_DIST;
		SetGateClunkSample(this, sound);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		SET_SOUND_REFLECTION(TRUE);
		Vol = RandomDisplacement(10) + 50;
		break;
	default:
		return;
	}

	if (!CanHearScriptObject(this, Vol))
		return;

	m_sQueueSample.m_nCounter = iSound++;
	m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_bStatic = TRUE;
	SET_EMITTING_VOLUME(Vol);
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	AddSampleToRequestedQueue();
}

void
cAudioManager::RequestLoopingScriptObject(uint8 Vol, float maxDistSquared, bool8 bLoadBank)
{
	float distSquared;

	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < maxDistSquared) {
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
#ifdef GTA_PS2
			if (bLoadBank && !LoadBankIfNecessary(m_sQueueSample.m_nBankIndex))
				return;
#endif
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReverb = TRUE;
			SET_EMITTING_VOLUME(Vol);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
}

void
cAudioManager::ProcessLoopingScriptObject(uint8 sound)
{
	uint8 Vol;
	float maxDistSquared;
	bool8 bLoadBank = FALSE;

	switch (sound) {
	case SCRIPT_SOUND_PORN_CINEMA_1_S:
	case SCRIPT_SOUND_PORN_CINEMA_1_L:
	case SCRIPT_SOUND_PORN_CINEMA_2_S:
	case SCRIPT_SOUND_PORN_CINEMA_2_L:
	case SCRIPT_SOUND_PORN_CINEMA_3_S:
	case SCRIPT_SOUND_PORN_CINEMA_3_L:
	case SCRIPT_SOUND_MISTY_SEX_S:
	case SCRIPT_SOUND_MISTY_SEX_L:
		ProcessPornCinema(sound);
		return;
	case SCRIPT_SOUND_WORK_SHOP_LOOP_S:
	case SCRIPT_SOUND_WORK_SHOP_LOOP_L:
		ProcessWorkShopScriptObject(sound);
		return;
	case SCRIPT_SOUND_SAWMILL_LOOP_S:
	case SCRIPT_SOUND_SAWMILL_LOOP_L:
		ProcessSawMillScriptObject(sound);
		return;
	case SCRIPT_SOUND_LAUNDERETTE_LOOP_S:
	case SCRIPT_SOUND_LAUNDERETTE_LOOP_L:
		ProcessLaunderetteScriptObject(sound);
		return;
	case SCRIPT_SOUND_SHOP_LOOP_S:
	case SCRIPT_SOUND_SHOP_LOOP_L:
		ProcessShopScriptObject(sound);
		return;
	case SCRIPT_SOUND_AIRPORT_LOOP_S:
	case SCRIPT_SOUND_AIRPORT_LOOP_L:
		ProcessAirportScriptObject(sound);
		return;
	case SCRIPT_SOUND_CINEMA_LOOP_S:
	case SCRIPT_SOUND_CINEMA_LOOP_L:
		ProcessCinemaScriptObject(sound);
		return;
	case SCRIPT_SOUND_DOCKS_LOOP_S:
	case SCRIPT_SOUND_DOCKS_LOOP_L:
		ProcessDocksScriptObject(sound);
		return;
	case SCRIPT_SOUND_HOME_LOOP_S:
	case SCRIPT_SOUND_HOME_LOOP_L:
		ProcessHomeScriptObject(sound);
		return;
	case SCRIPT_SOUND_POLICE_CELL_BEATING_LOOP_S:
	case SCRIPT_SOUND_POLICE_CELL_BEATING_LOOP_L:
		ProcessPoliceCellBeatingScriptObject(sound);
		return;
	case SCRIPT_SOUND_BANK_ALARM_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto BankAlarm;
	case SCRIPT_SOUND_BANK_ALARM_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
BankAlarm:
		m_sQueueSample.m_nSampleIndex = SFX_BANK_ALARM_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_BANK_ALARM;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_BANK_ALARM_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BANK_ALARM_1);
		m_sQueueSample.m_nPriority = 2;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_POLICE_BALL_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto PoliceBall;
	case SCRIPT_SOUND_POLICE_BALL_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
PoliceBall:
		m_sQueueSample.m_nSampleIndex = SFX_POLICE_BALL_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_POLICE_BALL;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_POLICE_BALL_1);
		m_sQueueSample.m_nPriority = 2;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_1_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party1;
	case SCRIPT_SOUND_PARTY_1_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party1:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_1;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_1);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_2_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party2;
	case SCRIPT_SOUND_PARTY_2_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party2:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_2;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_2);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_3_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party3;
	case SCRIPT_SOUND_PARTY_3_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party3:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_3;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_3;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_3);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_4_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party4;
	case SCRIPT_SOUND_PARTY_4_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party4:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_4;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_4;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_4);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_5_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party5;
	case SCRIPT_SOUND_PARTY_5_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party5:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_5;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_5;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_5);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_6_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party6;
	case SCRIPT_SOUND_PARTY_6_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party6:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_6;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_6;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_6);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_7_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party7;
	case SCRIPT_SOUND_PARTY_7_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party7:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_7;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_7;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_7);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_8_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party8;
	case SCRIPT_SOUND_PARTY_8_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party8:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_8;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_8;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_8);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_9_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party9;
	case SCRIPT_SOUND_PARTY_9_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party9:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_9;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_9;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_9);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_10_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party10;
	case SCRIPT_SOUND_PARTY_10_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party10:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_10;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_10;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_10);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_11_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party11;
	case SCRIPT_SOUND_PARTY_11_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party11:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_11;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_11;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_11);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_12_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party12;
	case SCRIPT_SOUND_PARTY_12_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party12:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_12;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_12;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_12);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_13_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party13;
	case SCRIPT_SOUND_PARTY_13_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Party13:
		m_sQueueSample.m_nSampleIndex = SFX_CLUB_RAGGA;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CLUB_RAGGA;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CLUB_RAGGA);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_STRIP_CLUB_LOOP_1_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto StripClub1;
	case SCRIPT_SOUND_STRIP_CLUB_LOOP_1_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
StripClub1:
		m_sQueueSample.m_nSampleIndex = SFX_STRIP_CLUB_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_STRIP_CLUB_1;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_STRIP_CLUB_1);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_STRIP_CLUB_LOOP_2_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto StripClub2;
	case SCRIPT_SOUND_STRIP_CLUB_LOOP_2_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
StripClub2:
		m_sQueueSample.m_nSampleIndex = SFX_STRIP_CLUB_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_STRIP_CLUB_2;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_STRIP_CLUB_2);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PARTY_1_LOOP:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Party1; // BUG? Shouldn't this be Frankie piano?
	case SCRIPT_SOUND_FRANKIE_PIANO:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_PIANO_BAR_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PIANO_BAR;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PIANO_BAR_1);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_DOG_FOOD_FACTORY_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto DogFoodFactory;
	case SCRIPT_SOUND_DOG_FOOD_FACTORY_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
DogFoodFactory:
		m_sQueueSample.m_nSampleIndex = SFX_DOG_FOOD_FACTORY;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_DOG_FOOD_FACTORY;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_RESAURANT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_DOG_FOOD_FACTORY);
		m_sQueueSample.m_nPriority = 6;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_CHINATOWN_RESTAURANT_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto ChinatownRestaurant;
	case SCRIPT_SOUND_CHINATOWN_RESTAURANT_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
ChinatownRestaurant:
		m_sQueueSample.m_nSampleIndex = SFX_RESTAURANT_CHINATOWN;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_RESTAURANT_CHINATOWN;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_RESAURANT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RESTAURANT_CHINATOWN);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_CIPRIANI_RESAURANT_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto CiprianiRestaurant;
	case SCRIPT_SOUND_CIPRIANI_RESAURANT_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
CiprianiRestaurant:
		m_sQueueSample.m_nSampleIndex = SFX_RESTAURANT_ITALY;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_RESTAURANT_ITALY;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_RESAURANT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RESTAURANT_ITALY);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_47_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto GenericRestaurant1;
	case SCRIPT_SOUND_46_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
GenericRestaurant1:
		m_sQueueSample.m_nSampleIndex = SFX_RESTAURANT_GENERIC_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_RESTAURANT_GENERIC_1;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_RESAURANT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RESTAURANT_GENERIC_1);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_MARCO_BISTRO_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto GenericRestaurant2;
	case SCRIPT_SOUND_MARCO_BISTRO_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
GenericRestaurant2:
		m_sQueueSample.m_nSampleIndex = SFX_RESTAURANT_GENERIC_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_RESTAURANT_GENERIC_2;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_RESAURANT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RESTAURANT_GENERIC_2);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_RAVE_LOOP_INDUSTRIAL_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto RaveLoop;
	case SCRIPT_SOUND_RAVE_LOOP_INDUSTRIAL_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
RaveLoop:
		m_sQueueSample.m_nSampleIndex = SFX_RAVE_INDUSTRIAL;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_RAVE_INDUSTRIAL;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RAVE_INDUSTRIAL);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_RAVE_1_LOOP_L:
	case SCRIPT_SOUND_RAVE_2_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Rave1;
	case SCRIPT_SOUND_RAVE_1_LOOP_S:
	case SCRIPT_SOUND_RAVE_2_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Rave1:
		m_sQueueSample.m_nSampleIndex = SFX_RAVE_COMMERCIAL;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_RAVE_COMMERCIAL;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_RAVE_3_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		goto Rave3;
	case SCRIPT_SOUND_RAVE_3_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
Rave3:
		m_sQueueSample.m_nSampleIndex = SFX_RAVE_SUBURBAN;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_RAVE_SUBURBAN;
		bLoadBank = TRUE;
		Vol = SCRIPT_OBJECT_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RAVE_SUBURBAN);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	case SCRIPT_SOUND_PRETEND_FIRE_LOOP:
		maxDistSquared = SQR(FIRE_DEFAULT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = FIRE_DEFAULT_MAX_DIST;
		m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		Vol = FIRE_DEFAULT_VOLUME;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
		m_sQueueSample.m_nPriority = 8;
		m_sQueueSample.m_nFramesToPlay = 10;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		break;
	default:
		return;
	}

	RequestLoopingScriptObject(Vol, maxDistSquared, bLoadBank);
}
