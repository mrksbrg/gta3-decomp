#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"
#include "General.h"
#include "sampman.h"
#include "AudioLogicMissionUpdate.h"

bool
HasMissionAudio(cAudioManager *audio)
{
	return audio->m_bIsInitialised && audio->m_nMissionAudioSampleIndex != NO_SAMPLE;
}

void
PretendToPlayMissionAudio(cAudioManager *audio, uint8 &nFrames)
{
	if (++nFrames >= 120) {
		audio->m_nMissionAudioPlayStatus = PLAY_STATUS_FINISHED;
		audio->m_nMissionAudioSampleIndex = NO_SAMPLE;
	} else
		audio->m_nMissionAudioPlayStatus = PLAY_STATUS_PLAYING;
}

#ifndef GTA_PS2
static bool
HasMissionAudioEnded(cAudioManager *audio)
{
	return !SampleManager.IsStreamPlaying(1) && !audio->m_bIsPaused && !audio->m_bWasPaused;
}
#endif

static void
PauseOrResumeMissionAudio(cAudioManager *audio)
{
#ifdef GTA_PS2
	if (audio->m_bIsPaused)
		SampleManager.SetChannelFrequency(CHANNEL_MISSION_AUDIO, 0);
	else
		SampleManager.SetChannelFrequency(CHANNEL_MISSION_AUDIO, SampleManager.GetSampleBaseFrequency(audio->m_nMissionAudioSampleIndex));
#else
	if (audio->m_bIsPaused)
		SampleManager.PauseStream(TRUE, 1);
	else
		SampleManager.PauseStream(FALSE, 1);
#endif
}

static void
UpdatePoliceMissionAudio(cAudioManager *manager, uint8 &nCheckPlayingDelay)
{
	if (!manager->m_bIsPaused) {
		if (nCheckPlayingDelay > 0) {
			nCheckPlayingDelay--;
		} else if (manager->GetMissionScriptPoliceAudioPlayingStatus() == PLAY_STATUS_FINISHED || manager->m_nMissionAudioFramesToPlay-- == 0) {
			manager->m_nMissionAudioPlayStatus = PLAY_STATUS_FINISHED;
			manager->m_nMissionAudioSampleIndex = NO_SAMPLE;
#ifdef GTA_PS2
			SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
#else
			SampleManager.StopStreamedFile(1);
#endif
			manager->m_nMissionAudioFramesToPlay = 0;
		}
	}
}

#ifdef GTA_PS2
static bool
IsMissionChannelFree(cAudioManager *manager)
{
	return !SampleManager.GetChannelUsedFlag(CHANNEL_MISSION_AUDIO) && !manager->m_bIsPaused && !manager->m_bWasPaused;
}
#endif

static void
UpdatePlayingMissionAudio(cAudioManager *manager)
{
#ifdef GTA_PS2
	if (IsMissionChannelFree(manager)) {
#else
	if (HasMissionAudioEnded(manager)) {
#endif
		manager->m_nMissionAudioPlayStatus = PLAY_STATUS_FINISHED;
		manager->m_nMissionAudioSampleIndex = NO_SAMPLE;
#ifdef GTA_PS2
		SampleManager.StopChannel(CHANNEL_MISSION_AUDIO);
#else
		SampleManager.StopStreamedFile(1);
#endif
		manager->m_nMissionAudioFramesToPlay = 0;
	} else {
		PauseOrResumeMissionAudio(manager);
	}
}

static void
WaitForMissionAudio(cAudioManager *manager, uint8 &nCheckPlayingDelay)
{
	if (manager->m_bIsPaused)
		return;
	if (nCheckPlayingDelay-- > 0) {
#ifdef GTA_PS2
		if (!SampleManager.GetChannelUsedFlag(CHANNEL_MISSION_AUDIO))
#else
		if (!SampleManager.IsStreamPlaying(1))
#endif
			return;
		nCheckPlayingDelay = 0;
	}
	manager->m_bIsMissionAudioPlaying = TRUE;
}

void
UpdateMissionAudio(cAudioManager *audio, uint8 &nCheckPlayingDelay)
{
	if (audio->MissionScriptAudioUsesPoliceChannel(audio->m_nMissionAudioSampleIndex)) {
		UpdatePoliceMissionAudio(audio, nCheckPlayingDelay);
	} else if (audio->m_bIsMissionAudioPlaying) {
		UpdatePlayingMissionAudio(audio);
	} else {
		WaitForMissionAudio(audio, nCheckPlayingDelay);
	}
}
