#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "General.h"
#include "sampman.h"

enum
{
	MISSION_AUDIO_MAX_DIST = 50,
#ifdef GTA_PS2
	MISSION_AUDIO_VOLUME = MAX_VOLUME,
#else
	MISSION_AUDIO_VOLUME = 80,
#endif
};

extern bool8 g_bMissionAudioLoadFailed;

static bool
HasMissionAudio(cAudioManager *audio)
{
	return audio->m_bIsInitialised && audio->m_nMissionAudioSampleIndex != NO_SAMPLE;
}

static void
PretendToPlayMissionAudio(cAudioManager *audio, uint8 &nFrames)
{
	if (++nFrames >= 120) {
		audio->m_nMissionAudioPlayStatus = PLAY_STATUS_FINISHED;
		audio->m_nMissionAudioSampleIndex = NO_SAMPLE;
	} else
		audio->m_nMissionAudioPlayStatus = PLAY_STATUS_PLAYING;
}

static void
FindMissionAudioVolumeAndPan(cAudioManager *audio, uint8 &Vol, uint8 &pan)
{
	float dist;
	float distSquared;
	CVector vec;

	distSquared = audio->GetDistanceSquared(audio->m_vecMissionAudioPosition);
	if (distSquared < SQR(MISSION_AUDIO_MAX_DIST)) {
		dist = Sqrt(distSquared);
		Vol = audio->ComputeVolume(MISSION_AUDIO_VOLUME, MISSION_AUDIO_MAX_DIST, dist);
		audio->TranslateEntity(&audio->m_vecMissionAudioPosition, &vec);
		pan = audio->ComputePan(MISSION_AUDIO_MAX_DIST, &vec);
	} else {
		Vol = 0;
		pan = 63;
	}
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
StartMissionAudio(cAudioManager *manager)
{
	uint8 Vol;
	uint8 pan;

#ifdef GTA_PS2
	SampleManager.InitialiseChannel(CHANNEL_MISSION_AUDIO, manager->m_nMissionAudioSampleIndex, SFX_BANK_PED_COMMENTS);
	if (manager->m_bIsPaused)
		SampleManager.SetChannelFrequency(CHANNEL_MISSION_AUDIO, 0);
	else
		SampleManager.SetChannelFrequency(CHANNEL_MISSION_AUDIO, SampleManager.GetSampleBaseFrequency(manager->m_nMissionAudioSampleIndex));
#else
	if (manager->m_bIsPaused)
		SampleManager.PauseStream(TRUE, 1);
#endif
	if (manager->m_bIsMissionAudio2D) {
#ifdef GTA_PS2
		SampleManager.SetChannelVolume(CHANNEL_MISSION_AUDIO, MISSION_AUDIO_VOLUME);
		SampleManager.SetChannelPan(CHANNEL_MISSION_AUDIO, 63);
		SampleManager.SetChannelReverbFlag(CHANNEL_MISSION_AUDIO, FALSE);
#else
		SampleManager.SetStreamedVolumeAndPan(MISSION_AUDIO_VOLUME, 63, TRUE, 1);
#endif
	} else {
		FindMissionAudioVolumeAndPan(manager, Vol, pan);
#ifdef GTA_PS2
		SampleManager.SetChannelVolume(CHANNEL_MISSION_AUDIO, Vol);
		SampleManager.SetChannelPan(CHANNEL_MISSION_AUDIO, pan);
		SampleManager.SetChannelReverbFlag(CHANNEL_MISSION_AUDIO, TRUE);
#else
		SampleManager.SetStreamedVolumeAndPan(Vol, pan, TRUE, 1);
#endif
	}
#ifdef GTA_PS2
	SampleManager.StartChannel(CHANNEL_MISSION_AUDIO);
#else
	SampleManager.StartPreloadedStreamedFile(1);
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

static void
UpdatePlayingMissionAudio(cAudioManager *manager)
{
#ifdef GTA_PS2
	if (!SampleManager.GetChannelUsedFlag(CHANNEL_MISSION_AUDIO) && !manager->m_bIsPaused && !manager->m_bWasPaused) {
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

static void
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

static void
StartAudioOnItsChannel(cAudioManager *audio)
{
	if (audio->MissionScriptAudioUsesPoliceChannel(audio->m_nMissionAudioSampleIndex))
		audio->SetMissionScriptPoliceAudio(audio->m_nMissionAudioSampleIndex);
	else {
		StartMissionAudio(audio);
	}
}

void
cAudioManager::ProcessMissionAudio()
{
	static uint8 nCheckPlayingDelay = 0;
	static uint8 nFramesUntilFailedLoad = 0;
	static uint8 nFramesForPretendPlaying = 0;

	if (HasMissionAudio(this)) {
		switch (m_nMissionAudioLoadingStatus) {
		case LOADING_STATUS_NOT_LOADED:
#ifdef GTA_PS2
			SampleManager.LoadPedComment(m_nMissionAudioSampleIndex);
			m_nMissionAudioLoadingStatus = LOADING_STATUS_LOADING;
#else
			SampleManager.PreloadStreamedFile(m_nMissionAudioSampleIndex, 1);
			m_nMissionAudioLoadingStatus = LOADING_STATUS_LOADED;
#endif
			nFramesUntilFailedLoad = 0;
			break;
		case LOADING_STATUS_LOADING:
#ifdef GTA_PS2
			if (SampleManager.IsPedCommentLoaded(m_nMissionAudioSampleIndex) == TRUE)
				m_nMissionAudioLoadingStatus = LOADING_STATUS_LOADED;
				// fallthrough
			else
#endif
			if (++nFramesUntilFailedLoad >= 90) {
				nFramesForPretendPlaying = 0;
				g_bMissionAudioLoadFailed = TRUE;
				nFramesUntilFailedLoad = 0;
				m_nMissionAudioLoadingStatus = LOADING_STATUS_LOADED;
				return;
			}
#ifdef GTA_PS2
			else {
				// try loading again
				SampleManager.LoadPedComment(m_nMissionAudioSampleIndex);
				return;
			}
#endif
		case LOADING_STATUS_LOADED:
			if (!m_bIsMissionAudioAllowedToPlay)
				break;
			if (g_bMissionAudioLoadFailed) {
				if (m_bTimerJustReset) {
					ClearMissionAudio();
#ifdef GTA_PS2
					SampleManager.StopChannel(CHANNEL_POLICE_RADIO); // why?
					SampleManager.StopChannel(CHANNEL_MISSION_AUDIO);
#else
					SampleManager.StopStreamedFile(1);
#endif
					nFramesForPretendPlaying = 0;
					nCheckPlayingDelay = 0;
					nFramesUntilFailedLoad = 0;
				} else if (!m_bIsPaused) {
					PretendToPlayMissionAudio(this, nFramesForPretendPlaying);
				}
				break;
			}
			switch (m_nMissionAudioPlayStatus) {
			case PLAY_STATUS_STOPPED:
				StartAudioOnItsChannel(this);
				m_nMissionAudioPlayStatus = PLAY_STATUS_PLAYING;
				nCheckPlayingDelay = 30;
				break;
			case PLAY_STATUS_PLAYING:
				if (m_bTimerJustReset) {
					ClearMissionAudio();
#ifdef GTA_PS2
					SampleManager.StopChannel(CHANNEL_POLICE_RADIO); // why?
					SampleManager.StopChannel(CHANNEL_MISSION_AUDIO);
#else
					SampleManager.StopStreamedFile(1);
#endif
					return;
				}
				UpdateMissionAudio(this, nCheckPlayingDelay);
				break;
			default:
				break;
			}
			break;
		default:
			return;
		}
	}
}
