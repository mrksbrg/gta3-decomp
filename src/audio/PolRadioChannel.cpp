#include "common.h"
#include "DMAudio.h"
#include "AudioManager.h"
#include "AudioSamples.h"
#include "MusicManager.h"
#include "PlayerPed.h"
#include "PolRadio.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"
#include "Zones.h"
#include "sampman.h"
#include "Wanted.h"

extern bool8 gSpecialSuspectLastSeenReport;
extern uint32 g_nMissionAudioSfx;
extern int8 g_nMissionAudioPlayingStatus;

void
cAudioManager::DoPoliceRadioCrackle()
{
	m_sQueueSample.m_nEntityIndex = m_nPoliceChannelEntity;
	m_sQueueSample.m_nCounter = 0;
	m_sQueueSample.m_nSampleIndex = SFX_POLICE_RADIO_CRACKLE;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = TRUE;
	m_sQueueSample.m_nPriority = 10;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_POLICE_RADIO_CRACKLE);
	m_sQueueSample.m_nVolume = m_anRandomTable[2] % 20 + 15;
	m_sQueueSample.m_nLoopCount = 0;
	SET_EMITTING_VOLUME(m_sQueueSample.m_nVolume);
	SET_LOOP_OFFSETS(SFX_POLICE_RADIO_CRACKLE)
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_bReverb = FALSE;
	m_sQueueSample.m_nPan = 63;
	m_sQueueSample.m_nFramesToPlay = 3;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
}

static bool
IsPoliceRadioOff(void)
{
	return CReplay::IsPlayingBack() || !FindPlayerPed() || !FindPlayerPed()->m_pWanted;
}

static void
ReportLastSeen(cAudioManager *manager, int32 wantedLevel, uint32 &nLastSeen)
{
	if (wantedLevel != 0) {
		if (nLastSeen != 0) {
#ifdef FIX_BUGS
			nLastSeen -= CTimer::GetLogicalFramesPassed();
#else
			nLastSeen--;
#endif
		} else {
			nLastSeen = manager->m_anRandomTable[1] % 1000 + 2000;
			manager->SetupSuspectLastSeenReport();
		}
	}
}

void
cAudioManager::ServicePoliceRadio()
{
	int32 wantedLevel = 0; // uninitialized variable
	static uint32 nLastSeen = 300;

	if(!m_bIsInitialised) return;

	if(!m_bIsPaused) {
		bool8 crimeReport = SetupCrimeReport();
#ifdef FIX_BUGS // Crash at 0x5fe6ef
		if(IsPoliceRadioOff())
			return;
#endif
		wantedLevel = FindPlayerPed()->m_pWanted->GetWantedLevel();
		if (!crimeReport) {
			ReportLastSeen(this, wantedLevel, nLastSeen);
		}
	}
	ServicePoliceRadioChannel(wantedLevel);
}

static bool
IsNoiseOrNothing(uint32 sample)
{
	return ((sample >= SFX_POLICE_RADIO_MESSAGE_NOISE_1) && (sample <= SFX_POLICE_RADIO_MESSAGE_NOISE_3)) || sample == TOTAL_AUDIO_SAMPLES;
}

static bool
IsNoMissionAudioPlaying(void)
{
	return g_nMissionAudioSfx == TOTAL_AUDIO_SAMPLES || g_nMissionAudioPlayingStatus != PLAY_STATUS_PLAYING;
}

static bool
IsPoliceRadioSilent()
{
	return (IsNoMissionAudioPlaying()) &&
		!SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO);
}

static bool
IsMissionAudioPlaying(uint8 bMissionAudioPhysicalPlayingStatus)
{
	return g_nMissionAudioSfx != TOTAL_AUDIO_SAMPLES && bMissionAudioPhysicalPlayingStatus == PLAY_STATUS_PLAYING;
}

static uint32
GetMessageFrequency(cAudioManager *manager, uint32 sample, bool8 &bChannelOpen)
{
	uint32 freq;

	switch (sample) {
	case SFX_POLICE_RADIO_MESSAGE_NOISE_1:
	case SFX_POLICE_RADIO_MESSAGE_NOISE_2:
	case SFX_POLICE_RADIO_MESSAGE_NOISE_3:
		freq = manager->m_anRandomTable[4] % 2000 + 10025;
		bChannelOpen = bChannelOpen == FALSE;
		break;
	default: freq = SampleManager.GetSampleBaseFrequency(sample); break;
	}
	return freq;
}

static void
CloseChannelAfterNoise(uint32 sample, bool8 &bChannelOpen, bool8 &processed)
{
	if (gSpecialSuspectLastSeenReport) {
		gSpecialSuspectLastSeenReport = FALSE;
	} else if (IsNoiseOrNothing(sample)) {
		bChannelOpen = FALSE;
		processed = TRUE;
	}
}

static bool
IsMissionAudioStarting(uint8 physicalPlayingStatus)
{
	return g_nMissionAudioPlayingStatus == PLAY_STATUS_PLAYING && physicalPlayingStatus == PLAY_STATUS_STOPPED;
}

static bool
IsMissionAudioWaiting(bool8 bChannelOpen)
{
	return g_nMissionAudioSfx != TOTAL_AUDIO_SAMPLES && !bChannelOpen;
}

static bool
IsReadyForNextMessage(cAudioManager *manager)
{
	return IsPoliceRadioSilent() && manager->m_sPoliceRadioQueue.m_nSamplesInQueue != 0;
}

static void
PlayPoliceMessage(cAudioManager *manager, uint32 sample, bool8 &bChannelOpen, uint32 &PoliceChannelFreq)
{
	uint32 freq;

	SampleManager.InitialiseChannel(CHANNEL_POLICE_RADIO, sample, SFX_BANK_0);
	freq = GetMessageFrequency(manager, sample, bChannelOpen);
	PoliceChannelFreq = freq;
#ifdef USE_TIME_SCALE_FOR_AUDIO
	SampleManager.SetChannelFrequency(CHANNEL_POLICE_RADIO, freq * CTimer::GetTimeScale());
#else
	SampleManager.SetChannelFrequency(CHANNEL_POLICE_RADIO, freq);
#endif
	SampleManager.SetChannelVolume(CHANNEL_POLICE_RADIO, 100);
	SampleManager.SetChannelPan(CHANNEL_POLICE_RADIO, 63);
	SampleManager.SetChannelLoopCount(CHANNEL_POLICE_RADIO, 1);
#ifndef GTA_PS2
	SampleManager.SetChannelLoopPoints(CHANNEL_POLICE_RADIO, 0, -1);
#endif
	SampleManager.StartChannel(CHANNEL_POLICE_RADIO);
}

static void
FinishMissionAudio(uint8 &bMissionAudioPhysicalPlayingStatus, int &cWait)
{
	bMissionAudioPhysicalPlayingStatus = PLAY_STATUS_FINISHED;
	g_nMissionAudioPlayingStatus = PLAY_STATUS_FINISHED;
	g_nMissionAudioSfx = TOTAL_AUDIO_SAMPLES;
	cWait = 30;
}

static void
StartMissionAudio(uint32 &PoliceChannelFreq)
{
#ifdef GTA_PS2
	SampleManager.InitialiseChannel(CHANNEL_POLICE_RADIO, g_nMissionAudioSfx, SFX_BANK_PED_COMMENTS);
	PoliceChannelFreq = SampleManager.GetSampleBaseFrequency(g_nMissionAudioSfx);
	SampleManager.SetChannelFrequency(CHANNEL_POLICE_RADIO, PoliceChannelFreq);
	SampleManager.SetChannelVolume(CHANNEL_POLICE_RADIO, MAX_VOLUME);
	SampleManager.SetChannelPan(CHANNEL_POLICE_RADIO, 63);
	SampleManager.StartChannel(CHANNEL_POLICE_RADIO);
#else
	SampleManager.PreloadStreamedFile(g_nMissionAudioSfx, 1);
	SampleManager.SetStreamedVolumeAndPan(MAX_VOLUME, 63, TRUE, 1);
	SampleManager.StartPreloadedStreamedFile(1);
#endif
}

static void
PausePoliceRadio(uint8 bMissionAudioPhysicalPlayingStatus)
{
#ifdef GTA_PS2
	if (SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO))
		SampleManager.SetChannelFrequency(CHANNEL_POLICE_RADIO, 0);
#else
	if (SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO)) SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
	if (IsMissionAudioPlaying(bMissionAudioPhysicalPlayingStatus) &&
		SampleManager.IsStreamPlaying(1))
		SampleManager.PauseStream(TRUE, 1);
#endif
}

static void
CrackleUntilMissionAudioEnds(cAudioManager *manager, uint8 &bMissionAudioPhysicalPlayingStatus, int &cWait)
{
#ifdef GTA_PS2
	if (SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO)) {
#else
	if (SampleManager.IsStreamPlaying(1)) {
#endif
		manager->DoPoliceRadioCrackle();
	} else {
		FinishMissionAudio(bMissionAudioPhysicalPlayingStatus, cWait);
	}
}

static void
NoticeStartOfMissionAudio(uint8 &bMissionAudioPhysicalPlayingStatus)
{
	if (IsMissionAudioStarting(bMissionAudioPhysicalPlayingStatus) &&
#ifdef GTA_PS2
		SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO)) {
#else
		SampleManager.IsStreamPlaying(1)) {
#endif
		bMissionAudioPhysicalPlayingStatus = PLAY_STATUS_PLAYING;
	}
}

static bool
ServiceMissionAudio(cAudioManager *manager, uint8 &bMissionAudioPhysicalPlayingStatus, int &cWait, uint32 PoliceChannelFreq)
{
	if (g_nMissionAudioPlayingStatus != PLAY_STATUS_STOPPED) {
		NoticeStartOfMissionAudio(bMissionAudioPhysicalPlayingStatus);
		if (bMissionAudioPhysicalPlayingStatus == PLAY_STATUS_PLAYING) {
			CrackleUntilMissionAudioEnds(manager, bMissionAudioPhysicalPlayingStatus, cWait);
			return true;
		}
	} else if (!SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO)) {
		StartMissionAudio(PoliceChannelFreq);
		g_nMissionAudioPlayingStatus = PLAY_STATUS_PLAYING;
		bMissionAudioPhysicalPlayingStatus = PLAY_STATUS_STOPPED;
		return true;
	}
	return false;
}

static void
ResumePoliceRadio(bool8 wasPaused, uint8 playingStatus, uint32 freq)
{
#ifdef GTA_PS2
	if (wasPaused)
		SampleManager.SetChannelFrequency(CHANNEL_POLICE_RADIO, freq);
#else
	if (wasPaused && IsMissionAudioPlaying(playingStatus))
		SampleManager.PauseStream(FALSE, 1);
#endif
}

static void
CloseChannelIfQueueIsEmpty(cAudioManager *manager, bool8 &bChannelOpen)
{
	if (manager->m_sPoliceRadioQueue.m_nSamplesInQueue == 0) bChannelOpen = FALSE;
}

static void
CrackleIfChannelIsOpen(cAudioManager *manager, bool8 bChannelOpen)
{
	if (bChannelOpen) manager->DoPoliceRadioCrackle();
}

static void
WaitForNextMessage(bool8 processed, int &cWait)
{
	if (!processed) cWait = 30;
}

static void
CloseChannelIfNotWanted(uint8 wantedLevel, uint32 sample, bool8 &bChannelOpen, bool8 &processed)
{
	if (wantedLevel == 0) {
		CloseChannelAfterNoise(sample, bChannelOpen, processed);
	}
}

static void
ResetPoliceRadioIfProcessed(cAudioManager *manager, bool8 processed)
{
	if (processed) manager->ResetPoliceRadio();
}

void
cAudioManager::ServicePoliceRadioChannel(uint8 wantedLevel)
{
	bool8 processed = FALSE;
	uint32 sample;

	static int cWait = 0;
	static bool8 bChannelOpen = FALSE;
	static uint8 bMissionAudioPhysicalPlayingStatus = PLAY_STATUS_STOPPED;
	static uint32 PoliceChannelFreq = 5500;

	if (!m_bIsInitialised) return;

	if (m_bIsPaused) {
		PausePoliceRadio(bMissionAudioPhysicalPlayingStatus);
		return;
	}

	ResumePoliceRadio(m_bWasPaused, bMissionAudioPhysicalPlayingStatus, PoliceChannelFreq);
	CloseChannelIfQueueIsEmpty(this, bChannelOpen);
	if (cWait) {
#ifdef FIX_BUGS
		cWait -= CTimer::GetLogicalFramesPassed();
#else
		--cWait;
#endif
		return;
	}
	if (IsMissionAudioWaiting(bChannelOpen)) {
		if (ServiceMissionAudio(this, bMissionAudioPhysicalPlayingStatus, cWait, PoliceChannelFreq))
			return;
	}
	CrackleIfChannelIsOpen(this, bChannelOpen);
	if (IsReadyForNextMessage(this)) {
		sample = m_sPoliceRadioQueue.Remove();
		CloseChannelIfNotWanted(wantedLevel, sample, bChannelOpen, processed);
		if (sample == TOTAL_AUDIO_SAMPLES) {
			WaitForNextMessage(processed, cWait);
		} else {
			PlayPoliceMessage(this, sample, bChannelOpen, PoliceChannelFreq);
		}
		ResetPoliceRadioIfProcessed(this, processed);
	}
}
