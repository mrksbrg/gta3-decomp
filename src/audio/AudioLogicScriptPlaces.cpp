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
SetLoopingPlaceSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nCounter = 0;
	audio->m_sQueueSample.m_bIs2D = FALSE;
	audio->m_sQueueSample.m_nLoopCount = 0;
	audio->m_sQueueSample.m_bStatic = FALSE;
}

void
cAudioManager::QueuePornCinemaLoop()
{
	m_sQueueSample.m_nVolume = ComputeVolume(PORN_CINEMA_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		SetLoopingPlaceSample(this);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		SET_EMITTING_VOLUME(PORN_CINEMA_VOLUME);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

void
cAudioManager::QueuePornCinemaSamples(uint8 sound, eSfxSample sample)
{
	uint32 time;
	int32 rand;

	if (sound != SCRIPT_SOUND_MISTY_SEX_S && sound != SCRIPT_SOUND_MISTY_SEX_L) {
		QueuePornCinemaLoop();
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

// A cinema or a flat: what is heard there and how far
struct tPornCinema
{
	uint8 sound;
	uint32 loop;
	uint8 bank;
	eSfxSample groan;
	float maxDistance;
};

static const tPornCinema aPornCinemas[] = {
	{ SCRIPT_SOUND_PORN_CINEMA_1_S, SFX_PORN_1_LOOP, SFX_BANK_BUILDING_PORN_1, SFX_PORN_1_GROAN_1, PORN_CINEMA_SHORT_MAX_DIST },
	{ SCRIPT_SOUND_MISTY_SEX_S, SFX_PORN_1_LOOP, SFX_BANK_BUILDING_PORN_1, SFX_PORN_1_GROAN_1, PORN_CINEMA_SHORT_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_1_L, SFX_PORN_1_LOOP, SFX_BANK_BUILDING_PORN_1, SFX_PORN_1_GROAN_1, PORN_CINEMA_LONG_MAX_DIST },
	{ SCRIPT_SOUND_MISTY_SEX_L, SFX_PORN_1_LOOP, SFX_BANK_BUILDING_PORN_1, SFX_PORN_1_GROAN_1, PORN_CINEMA_LONG_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_2_S, SFX_PORN_2_LOOP, SFX_BANK_BUILDING_PORN_2, SFX_PORN_2_GROAN_1, PORN_CINEMA_SHORT_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_2_L, SFX_PORN_2_LOOP, SFX_BANK_BUILDING_PORN_2, SFX_PORN_2_GROAN_1, PORN_CINEMA_LONG_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_3_S, SFX_PORN_3_LOOP, SFX_BANK_BUILDING_PORN_3, SFX_PORN_3_GROAN_1, PORN_CINEMA_SHORT_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_3_L, SFX_PORN_3_LOOP, SFX_BANK_BUILDING_PORN_3, SFX_PORN_3_GROAN_1, PORN_CINEMA_LONG_MAX_DIST },
};

static const tPornCinema *
FindPornCinema(uint8 sound)
{
	for (uint32 i = 0; i < ARRAY_SIZE(aPornCinemas); i++) {
		if (aPornCinemas[i].sound == sound)
			return &aPornCinemas[i];
	}
	return nil;
}

void
cAudioManager::ProcessPornCinema(uint8 sound)
{
	eSfxSample sample;
	float distSquared;
	float maxDistSquared;

	const tPornCinema *cinema = FindPornCinema(sound);
	if (cinema == nil)
		return;
	m_sQueueSample.m_nSampleIndex = cinema->loop;
	m_sQueueSample.m_nBankIndex = cinema->bank;
	maxDistSquared = SQR(cinema->maxDistance);
	sample = cinema->groan;
	m_sQueueSample.m_MaxDistance = cinema->maxDistance;
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(m_sQueueSample.m_nBankIndex))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	QueuePornCinemaSamples(sound, sample);
}

void
cAudioManager::ProcessPlaceLoop(uint8 volume, uint32 sample, uint8 bank)
{
	m_sQueueSample.m_nVolume = ComputeVolume(volume, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nSampleIndex = sample;
		m_sQueueSample.m_nBankIndex = bank;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(sample);
		SetLoopingPlaceSample(this);
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		SET_EMITTING_VOLUME(volume);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

