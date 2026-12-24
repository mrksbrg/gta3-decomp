#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"
#include "DMAudio.h"
#include "Replay.h"
#include "AudioLogicScriptObjectShared.h"

extern uint32 gPornNextTime;
extern uint32 gSawMillNextTime;
extern uint32 gShopNextTime;
extern uint32 gAirportNextTime;
extern uint32 gCinemaNextTime;
extern uint32 gDocksNextTime;
extern uint32 gHomeNextTime;
extern uint32 gCellNextTime;

void
cAudioManager::ProcessPornCinema(uint8 sound)
{
	eSfxSample sample;
	uint32 time;
	int32 rand;
	float distSquared;
	float maxDistSquared;

	switch (sound) {
	case SCRIPT_SOUND_PORN_CINEMA_1_S:
	case SCRIPT_SOUND_MISTY_SEX_S:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_1_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_1;
		maxDistSquared = SQR(PORN_CINEMA_SHORT_MAX_DIST);
		sample = SFX_PORN_1_GROAN_1;
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_1_L:
	case SCRIPT_SOUND_MISTY_SEX_L:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_1_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_1;
		maxDistSquared = SQR(PORN_CINEMA_LONG_MAX_DIST);
		sample = SFX_PORN_1_GROAN_1;
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_LONG_MAX_DIST;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_2_S:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_2_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_2;
		maxDistSquared = SQR(PORN_CINEMA_SHORT_MAX_DIST);
		sample = SFX_PORN_2_GROAN_1;
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_2_L:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_2_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_2;
		maxDistSquared = SQR(PORN_CINEMA_LONG_MAX_DIST);
		sample = SFX_PORN_2_GROAN_1;
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_LONG_MAX_DIST;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_3_S:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_3_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_3;
		maxDistSquared = SQR(PORN_CINEMA_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_SHORT_MAX_DIST;
		sample = SFX_PORN_3_GROAN_1;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_3_L:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_3_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_3;
		maxDistSquared = SQR(PORN_CINEMA_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_LONG_MAX_DIST;
		sample = SFX_PORN_3_GROAN_1;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(m_sQueueSample.m_nBankIndex))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	if (sound != SCRIPT_SOUND_MISTY_SEX_S && sound != SCRIPT_SOUND_MISTY_SEX_L) {
		m_sQueueSample.m_nVolume = ComputeVolume(PORN_CINEMA_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			SET_EMITTING_VOLUME(PORN_CINEMA_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}

	time = CTimer::GetTimeInMilliseconds();
	if (!(time > gPornNextTime))
		return;

	m_sQueueSample.m_nVolume = ComputeVolume(PORN_CINEMA_MOAN_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	rand = m_anRandomTable[1] & 1;
	m_sQueueSample.m_nSampleIndex = rand + sample;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
	m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
	m_sQueueSample.m_nCounter = rand + 1;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_bStatic = TRUE;
	m_sQueueSample.m_nPriority = 6;
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
#ifdef FIX_BUGS
	SET_EMITTING_VOLUME(PORN_CINEMA_MOAN_VOLUME);
#endif
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	gPornNextTime = time + 2000 + m_anRandomTable[3] % 6000;
}

void
cAudioManager::ProcessWorkShopScriptObject(uint8 sound)
{
	float distSquared;
	float maxDistSquared;

	switch (sound) {
	case SCRIPT_SOUND_WORK_SHOP_LOOP_S:
	case SCRIPT_SOUND_WORK_SHOP_LOOP_L:
		maxDistSquared = SQR(WORK_SHOP_MAX_DIST);
		m_sQueueSample.m_MaxDistance = WORK_SHOP_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < maxDistSquared) {
#ifdef GTA_PS2
		if (!LoadBankIfNecessary(SFX_BANK_BUILDING_WORKSHOP))
			return;
#endif
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(WORK_SHOP_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nSampleIndex = SFX_WORKSHOP_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_WORKSHOP;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_WORKSHOP_1);
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			SET_EMITTING_VOLUME(WORK_SHOP_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
}

static void
SetPedCommentSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_bIs2D = FALSE;
	audio->m_sQueueSample.m_nLoopCount = 1;
	audio->m_sQueueSample.m_bStatic = TRUE;
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 2.0f;
}

void
cAudioManager::ProcessSawMillLoop()
{
	m_sQueueSample.m_nVolume = ComputeVolume(SAWMILL_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nSampleIndex = SFX_SAWMILL_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_SAWMILL;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SAWMILL_LOOP);
		m_sQueueSample.m_nCounter = 0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		SET_EMITTING_VOLUME(SAWMILL_VOLUME);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

void
cAudioManager::ProcessSawMillScriptObject(uint8 sound)
{
	uint32 time;
	float distSquared;
	float maxDistSquared;

	switch (sound) {
	case SCRIPT_SOUND_SAWMILL_LOOP_S:
	case SCRIPT_SOUND_SAWMILL_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(SFX_BANK_BUILDING_SAWMILL))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	ProcessSawMillLoop();
	time = CTimer::GetTimeInMilliseconds();
	if (!(time > gSawMillNextTime))
		return;

	m_sQueueSample.m_nVolume = ComputeVolume(SAWMILL_CUT_WOOD_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nSampleIndex = SFX_SAWMILL_CUT_WOOD;
	m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_SAWMILL;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
	m_sQueueSample.m_nCounter = 1;
	SetPedCommentSample(this);
#ifdef FIX_BUGS
	SET_EMITTING_VOLUME(SAWMILL_CUT_WOOD_VOLUME);
#endif
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	gSawMillNextTime = time + 2000 + m_anRandomTable[3] % 4000;
}

void
cAudioManager::ProcessLaunderetteScriptObject(uint8 sound)
{
	float maxDistSquared;

	switch (sound) {
	case SCRIPT_SOUND_LAUNDERETTE_LOOP_S:
	case SCRIPT_SOUND_LAUNDERETTE_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < maxDistSquared) {
#ifdef GTA_PS2
		if (!LoadBankIfNecessary(SFX_BANK_BUILDING_LAUNDERETTE))
			return;
#endif
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(LAUNDERETTE_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nSampleIndex = SFX_LAUNDERETTE_LOOP;
			m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_LAUNDERETTE;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_LAUNDERETTE_LOOP);
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			SET_EMITTING_VOLUME(LAUNDERETTE_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
		m_sQueueSample.m_nVolume = ComputeVolume(LAUNDERETTE_SONG_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nSampleIndex = SFX_LAUNDERETTE_SONG_LOOP;
			m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_LAUNDERETTE;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_LAUNDERETTE_SONG_LOOP);
			m_sQueueSample.m_nCounter = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			SET_EMITTING_VOLUME(LAUNDERETTE_SONG_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
}

void
cAudioManager::ProcessShopLoop()
{
	m_sQueueSample.m_nVolume = ComputeVolume(SHOP_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nSampleIndex = SFX_SHOP_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_SHOP;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHOP_LOOP);
		m_sQueueSample.m_nCounter = 0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		SET_EMITTING_VOLUME(SHOP_VOLUME);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

void
cAudioManager::ProcessShopScriptObject(uint8 sound)
{
	uint32 time;
	int32 rand;
	float distSquared;
	float maxDistSquared;

	switch (sound) {
	case SCRIPT_SOUND_SHOP_LOOP_S:
	case SCRIPT_SOUND_SHOP_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(SFX_BANK_BUILDING_SHOP))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	ProcessShopLoop();
	time = CTimer::GetTimeInMilliseconds();
	if (!(time > gShopNextTime))
		return;

	m_sQueueSample.m_nVolume = ComputeVolume(SHOP_TILL_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	rand = m_anRandomTable[1] & 1;
	m_sQueueSample.m_nSampleIndex = rand + SFX_SHOP_TILL_1;
	m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_SHOP;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
	m_sQueueSample.m_nCounter = rand + 1;
	SetPedCommentSample(this);
	SET_EMITTING_VOLUME(SHOP_TILL_VOLUME);
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	gShopNextTime = time + 3000 + m_anRandomTable[3] % 7000;
}

void
cAudioManager::ProcessAirportScriptObject(uint8 sound)
{
	float maxDistSquared;
	static uint8 iSound = 0;

	uint32 time = CTimer::GetTimeInMilliseconds();
	if (!(time > gAirportNextTime))
		return;

	switch (sound) {
	case SCRIPT_SOUND_AIRPORT_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_AIRPORT_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(SFX_BANK_BUILDING_AIRPORT))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	m_sQueueSample.m_nVolume = ComputeVolume(AIRPORT_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nSampleIndex = (m_anRandomTable[1] & 3) + SFX_AIRPORT_ANNOUNCEMENT_1;
	m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_AIRPORT;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
	m_sQueueSample.m_nCounter = iSound++;
	SetPedCommentSample(this);
	SET_EMITTING_VOLUME(AIRPORT_VOLUME);
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	gAirportNextTime = time + 10000 + m_anRandomTable[3] % 20000;
}

void
cAudioManager::ProcessCinemaScriptObject(uint8 sound)
{
	float maxDistSquared;
	uint8 Vol;

	static uint8 iSound = 0;

	uint32 time = CTimer::GetTimeInMilliseconds();
	if (!(time > gCinemaNextTime))
		return;

	switch (sound) {
	case SCRIPT_SOUND_CINEMA_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_CINEMA_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(SFX_BANK_BUILDING_CINEMA))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	Vol = m_anRandomTable[0] % 90 + CINEMA_VOLUME;
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nSampleIndex = iSound % 3 + SFX_CINEMA_BASS_1;
	m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CINEMA;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
	m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
	m_sQueueSample.m_nCounter = iSound++;
	SetPedCommentSample(this);
	SET_EMITTING_VOLUME(Vol);
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	gCinemaNextTime = time + 1000 + m_anRandomTable[3] % 4000;
}

void
cAudioManager::ProcessDocksScriptObject(uint8 sound)
{
	uint32 time;
	uint8 Vol;
	float distSquared;
	float maxDistSquared;

	static uint8 iSound = 0;

	time = CTimer::GetTimeInMilliseconds();
	if (!(time > gDocksNextTime))
		return;

	switch (sound) {
	case SCRIPT_SOUND_DOCKS_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_DOCKS_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(SFX_BANK_BUILDING_DOCKS))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	Vol = m_anRandomTable[0] % 60 + DOCKS_VOLUME;
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nSampleIndex = SFX_DOCKS_FOGHORN;
	m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_DOCKS;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_DOCKS_FOGHORN);
	m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
	m_sQueueSample.m_nCounter = iSound++;
	SetPedCommentSample(this);
	SET_EMITTING_VOLUME(Vol);
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	gDocksNextTime = time + 10000 + m_anRandomTable[3] % 40000;
}
void
cAudioManager::ProcessHomeScriptObject(uint8 sound)
{
	uint32 time;
	uint8 Vol;
	float dist;
	float maxDistSquared;

	static uint8 iSound = 0;

	time = CTimer::GetTimeInMilliseconds();
	if (!(time > gHomeNextTime))
		return;

	switch (sound) {
	case SCRIPT_SOUND_HOME_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_HOME_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	dist = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(dist < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(SFX_BANK_BUILDING_HOME))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(dist);
	Vol = m_anRandomTable[0] % 30 + HOME_VOLUME;
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 5 + SFX_HOME_1;
	m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_HOME;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
	m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
	m_sQueueSample.m_nCounter = iSound++;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_bStatic = TRUE;
	m_sQueueSample.m_nPriority = 3;
	m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	SET_EMITTING_VOLUME(Vol);
	RESET_LOOP_OFFSETS
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(TRUE);
	AddSampleToRequestedQueue();
	gHomeNextTime = time + 1000 + m_anRandomTable[3] % 4000;
}
void
cAudioManager::ProcessPoliceCellBeatingScriptObject(uint8 sound)
{
	uint32 time = CTimer::GetTimeInMilliseconds();
	int32 sampleIndex;
	uint8 Vol;
	float distSquared;
	float maxDistSquared;

	static uint8 iSound = 0;

	if (!(time > gCellNextTime))
		return;

	switch (sound) {
	case SCRIPT_SOUND_POLICE_CELL_BEATING_LOOP_S:
		maxDistSquared = SQR(SCRIPT_OBJECT_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_POLICE_CELL_BEATING_LOOP_L:
		maxDistSquared = SQR(SCRIPT_OBJECT_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_LONG_MAX_DIST;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	if (m_FrameCounter & 1)
		sampleIndex = (m_anRandomTable[1] & 3) + SFX_FIGHT_1;
	else
		sampleIndex = (m_anRandomTable[3] & 1) + SFX_BAT_HIT_LEFT;
	m_sQueueSample.m_nSampleIndex = sampleIndex;
	Vol = m_anRandomTable[0] % 50 + POLICE_CELL_BEATING_VOLUME;
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nCounter = iSound++;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bStatic = TRUE;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		SET_EMITTING_VOLUME(Vol);
		RESET_LOOP_OFFSETS
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
		cPedParams params;
		params.m_bDistanceCalculated = TRUE;
		params.m_fDistance = distSquared;
		SetupPedComments(params, SOUND_INJURED_PED_MALE_PRISON);
	}
	gCellNextTime = time + 500 + m_anRandomTable[3] % 1500;
}
