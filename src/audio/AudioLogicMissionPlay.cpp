#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "General.h"
#include "sampman.h"
#include "AudioLogicMissionUpdate.h"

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
StartAudioOnItsChannel(cAudioManager *audio)
{
	if (audio->MissionScriptAudioUsesPoliceChannel(audio->m_nMissionAudioSampleIndex))
		audio->SetMissionScriptPoliceAudio(audio->m_nMissionAudioSampleIndex);
	else {
		StartMissionAudio(audio);
	}
}

static void
ClearAndStopMissionAudio(cAudioManager *manager)
{
	manager->ClearMissionAudio();
#ifdef GTA_PS2
	SampleManager.StopChannel(CHANNEL_POLICE_RADIO); // why?
	SampleManager.StopChannel(CHANNEL_MISSION_AUDIO);
#else
	SampleManager.StopStreamedFile(1);
#endif
}

static void
PlayMissionAudio(cAudioManager *audio, uint8 &nCheckPlayingDelay)
{
	switch (audio->m_nMissionAudioPlayStatus) {
	case PLAY_STATUS_STOPPED:
		StartAudioOnItsChannel(audio);
		audio->m_nMissionAudioPlayStatus = PLAY_STATUS_PLAYING;
		nCheckPlayingDelay = 30;
		break;
	case PLAY_STATUS_PLAYING:
		if (audio->m_bTimerJustReset) {
			ClearAndStopMissionAudio(audio);
			return;
		}
		UpdateMissionAudio(audio, nCheckPlayingDelay);
		break;
	default:
		break;
	}
}

static void
PlayOrPretendMissionAudio(cAudioManager *audio, uint8 &nCheckPlayingDelay, uint8 &nFramesUntilFailedLoad, uint8 &nFramesForPretendPlaying)
{
	if (!audio->m_bIsMissionAudioAllowedToPlay)
		return;
	if (g_bMissionAudioLoadFailed) {
		if (audio->m_bTimerJustReset) {
			ClearAndStopMissionAudio(audio);
			nFramesForPretendPlaying = 0;
			nCheckPlayingDelay = 0;
			nFramesUntilFailedLoad = 0;
		} else if (!audio->m_bIsPaused) {
			PretendToPlayMissionAudio(audio, nFramesForPretendPlaying);
		}
		return;
	}
	PlayMissionAudio(audio, nCheckPlayingDelay);
}

void
cAudioManager::ProcessMissionAudio()
{
	static uint8 nCheckPlayingDelay = 0;
	static uint8 nFramesUntilFailedLoad = 0;
	static uint8 nFramesForPretendPlaying = 0;

	if (!HasMissionAudio(this))
		return;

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
		PlayOrPretendMissionAudio(this, nCheckPlayingDelay, nFramesUntilFailedLoad, nFramesForPretendPlaying);
		break;
	default:
		return;
	}
}
