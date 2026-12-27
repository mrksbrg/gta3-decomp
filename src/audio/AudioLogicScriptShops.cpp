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
cAudioManager::ProcessSawMillLoop()
{
	ProcessPlaceLoop(SAWMILL_VOLUME, SFX_SAWMILL_LOOP, SFX_BANK_BUILDING_SAWMILL);
}

void
cAudioManager::ProcessShopLoop()
{
	ProcessPlaceLoop(SHOP_VOLUME, SFX_SHOP_LOOP, SFX_BANK_BUILDING_SHOP);
}

void
cAudioManager::ProcessShopScriptObject(uint8 sound)
{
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
	ProcessShopTill();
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
