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
cAudioManager::ProcessShopTill()
{
	uint32 time;
	int32 rand;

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
