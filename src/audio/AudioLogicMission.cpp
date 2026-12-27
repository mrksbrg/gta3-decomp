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

bool8 g_bMissionAudioLoadFailed;

struct MissionAudioData {
	const char *m_pName;
	uint32 m_nId;
};

Const MissionAudioData MissionAudioNameSfxAssoc[] = {
	{"lib_a1", SFX_MISSION_LIB_A1}, {"lib_a2", SFX_MISSION_LIB_A2},   {"lib_a", SFX_MISSION_LIB_A},
	{"lib_b", SFX_MISSION_LIB_B},   {"lib_c", SFX_MISSION_LIB_C},     {"lib_d", SFX_MISSION_LIB_D},
	{"l2_a", SFX_MISSION_L2_A},     {"j4t_1", SFX_MISSION_J4T_1},     {"j4t_2", SFX_MISSION_J4T_2},
	{"j4t_3", SFX_MISSION_J4T_3},   {"j4t_4", SFX_MISSION_J4T_4},     {"j4_a", SFX_MISSION_J4_A},
	{"j4_b", SFX_MISSION_J4_B},     {"j4_c", SFX_MISSION_J4_C},       {"j4_d", SFX_MISSION_J4_D},
	{"j4_e", SFX_MISSION_J4_E},     {"j4_f", SFX_MISSION_J4_F},       {"j6_1", SFX_MISSION_J6_1},
	{"j6_a", SFX_MISSION_J6_A},     {"j6_b", SFX_MISSION_J6_B},       {"j6_c", SFX_MISSION_J6_C},
	{"j6_d", SFX_MISSION_J6_D},     {"t4_a", SFX_MISSION_T4_A},       {"s1_a", SFX_MISSION_S1_A},
	{"s1_a1", SFX_MISSION_S1_A1},   {"s1_b", SFX_MISSION_S1_B},       {"s1_c", SFX_MISSION_S1_C},
	{"s1_c1", SFX_MISSION_S1_C1},   {"s1_d", SFX_MISSION_S1_D},       {"s1_e", SFX_MISSION_S1_E},
	{"s1_f", SFX_MISSION_S1_F},     {"s1_g", SFX_MISSION_S1_G},       {"s1_h", SFX_MISSION_S1_H},
	{"s1_i", SFX_MISSION_S1_I},     {"s1_j", SFX_MISSION_S1_J},       {"s1_k", SFX_MISSION_S1_K},
	{"s1_l", SFX_MISSION_S1_L},     {"s3_a", SFX_MISSION_S3_A},       {"s3_b", SFX_MISSION_S3_B},
	{"el3_a", SFX_MISSION_EL3_A},   {"mf1_a", SFX_MISSION_MF1_A},     {"mf2_a", SFX_MISSION_MF2_A},
	{"mf3_a", SFX_MISSION_MF3_A},   {"mf3_b", SFX_MISSION_MF3_B},     {"mf3_b1", SFX_MISSION_MF3_B1},
	{"mf3_c", SFX_MISSION_MF3_C},   {"mf4_a", SFX_MISSION_MF4_A},     {"mf4_b", SFX_MISSION_MF4_B},
	{"mf4_c", SFX_MISSION_MF4_C},   {"a1_a", SFX_MISSION_A1_A},       {"a3_a", SFX_MISSION_A3_A},
	{"a5_a", SFX_MISSION_A5_A},     {"a4_a", SFX_MISSION_A4_A},       {"a4_b", SFX_MISSION_A4_B},
	{"a4_c", SFX_MISSION_A4_C},     {"a4_d", SFX_MISSION_A4_D},       {"k1_a", SFX_MISSION_K1_A},
	{"k3_a", SFX_MISSION_K3_A},     {"r1_a", SFX_MISSION_R1_A},       {"r2_a", SFX_MISSION_R2_A},
	{"r2_b", SFX_MISSION_R2_B},     {"r2_c", SFX_MISSION_R2_C},       {"r2_d", SFX_MISSION_R2_D},
	{"r2_e", SFX_MISSION_R2_E},     {"r2_f", SFX_MISSION_R2_F},       {"r2_g", SFX_MISSION_R2_G},
	{"r2_h", SFX_MISSION_R2_H},     {"r5_a", SFX_MISSION_R5_A},       {"r6_a", SFX_MISSION_R6_A},
	{"r6_a1", SFX_MISSION_R6_A1},   {"r6_b", SFX_MISSION_R6_B},       {"lo2_a", SFX_MISSION_LO2_A},
	{"lo6_a", SFX_MISSION_LO6_A},   {"yd2_a", SFX_MISSION_YD2_A},     {"yd2_b", SFX_MISSION_YD2_B},
	{"yd2_c", SFX_MISSION_YD2_C},   {"yd2_c1", SFX_MISSION_YD2_C1},   {"yd2_d", SFX_MISSION_YD2_D},
	{"yd2_e", SFX_MISSION_YD2_E},   {"yd2_f", SFX_MISSION_YD2_F},     {"yd2_g", SFX_MISSION_YD2_G},
	{"yd2_h", SFX_MISSION_YD2_H},   {"yd2_ass", SFX_MISSION_YD2_ASS}, {"yd2_ok", SFX_MISSION_YD2_OK},
	{"h5_a", SFX_MISSION_H5_A},     {"h5_b", SFX_MISSION_H5_B},       {"h5_c", SFX_MISSION_H5_C},
	{"ammu_a", SFX_MISSION_AMMU_A}, {"ammu_b", SFX_MISSION_AMMU_B},   {"ammu_c", SFX_MISSION_AMMU_C},
#if GTA_VERSION < GTA3_PC_10
	{"ammu_d", SFX_AMMU_D }, {"ammu_e", SFX_AMMU_E}, {"ammu_f", SFX_AMMU_F},
	{"ammu_g", SFX_MISSION_AMMU_A},  {"ammu_h", SFX_MISSION_AMMU_A}, {"ammu_i", SFX_MISSION_AMMU_A},
	{"ammu_j", SFX_MISSION_AMMU_A}, {"ammu_k", SFX_MISSION_AMMU_A},
#endif
	{"door_1", SFX_MISSION_DOOR_1}, {"door_2", SFX_MISSION_DOOR_2},   {"door_3", SFX_MISSION_DOOR_3},
	{"door_4", SFX_MISSION_DOOR_4}, {"door_5", SFX_MISSION_DOOR_5},   {"door_6", SFX_MISSION_DOOR_6},
	{"t3_a", SFX_MISSION_T3_A},     {"t3_b", SFX_MISSION_T3_B},       {"t3_c", SFX_MISSION_T3_C},
	{"k1_b", SFX_MISSION_K1_B},     {"c_1", SFX_MISSION_CAT1},        {nil, 0}};

uint32
FindMissionAudioSfx(const char *name)
{
	for (uint32 i = 0; MissionAudioNameSfxAssoc[i].m_pName != nil; i++) {
		if (!CGeneral::faststricmp(MissionAudioNameSfxAssoc[i].m_pName, name))
			return MissionAudioNameSfxAssoc[i].m_nId;
	}
	debug("Can't find mission audio %s", name);
	return NO_SAMPLE;
}

bool8
cAudioManager::MissionScriptAudioUsesPoliceChannel(uint32 soundMission)
{
	switch (soundMission) {
	case SFX_MISSION_J6_D:
	case SFX_MISSION_T4_A:
	case SFX_MISSION_S1_H:
	case SFX_MISSION_S3_B:
	case SFX_MISSION_EL3_A:
	case SFX_MISSION_A3_A:
	case SFX_MISSION_A5_A:
	case SFX_MISSION_K1_A:
	case SFX_MISSION_R1_A:
	case SFX_MISSION_R5_A:
	case SFX_MISSION_LO2_A:
	case SFX_MISSION_LO6_A:
		return TRUE;
	default:
		return FALSE;
	}
}

void
cAudioManager::PreloadMissionAudio(Const char *name)
{
	if (m_bIsInitialised) {
		uint32 missionAudioSfx = FindMissionAudioSfx(name);
		if (missionAudioSfx != NO_SAMPLE) {
			m_nMissionAudioSampleIndex = missionAudioSfx;
			m_nMissionAudioLoadingStatus = LOADING_STATUS_NOT_LOADED;
			m_nMissionAudioPlayStatus = PLAY_STATUS_STOPPED;
			m_bIsMissionAudioPlaying = FALSE;
#ifdef GTA_PS2
			m_nMissionAudioFramesToPlay = m_nTimeSpent * SampleManager.GetSampleLength(missionAudioSfx) / SampleManager.GetSampleBaseFrequency(missionAudioSfx);
			m_nMissionAudioFramesToPlay = 11 * m_nMissionAudioFramesToPlay / 10;
#else
			m_nMissionAudioFramesToPlay = m_nTimeSpent * SampleManager.GetStreamedFileLength(missionAudioSfx) / 1000;
			m_nMissionAudioFramesToPlay *= 4;
#endif
			m_bIsMissionAudioAllowedToPlay = FALSE;
			m_bIsMissionAudio2D = TRUE;
			g_bMissionAudioLoadFailed = FALSE;
		}
	}
}

uint8
cAudioManager::GetMissionAudioLoadingStatus()
{
	if (m_bIsInitialised)
		return m_nMissionAudioLoadingStatus;

	return LOADING_STATUS_LOADED;
}

void
cAudioManager::SetMissionAudioLocation(float x, float y, float z)
{
	if (m_bIsInitialised) {
		m_bIsMissionAudio2D = FALSE;
		m_vecMissionAudioPosition = CVector(x, y, z);
	}
}

static bool
IsMissionAudioReadyToPlay(cAudioManager *audio)
{
	return audio->m_bIsInitialised && audio->m_nMissionAudioSampleIndex != NO_SAMPLE && audio->m_nMissionAudioLoadingStatus == LOADING_STATUS_LOADED &&
		audio->m_nMissionAudioPlayStatus == PLAY_STATUS_STOPPED;
}

void
cAudioManager::PlayLoadedMissionAudio()
{
	if (IsMissionAudioReadyToPlay(this))
		m_bIsMissionAudioAllowedToPlay = TRUE;
}

bool8
cAudioManager::IsMissionAudioSampleFinished()
{
	if (m_bIsInitialised)
		return m_nMissionAudioPlayStatus == PLAY_STATUS_FINISHED;

	static uint32 cPretendFrame = 1;

	return (cPretendFrame++ & 63) == 0;
}

void
cAudioManager::ClearMissionAudio()
{
	if (m_bIsInitialised) {
		m_nMissionAudioSampleIndex = NO_SAMPLE;
		m_nMissionAudioLoadingStatus = LOADING_STATUS_NOT_LOADED;
		m_nMissionAudioPlayStatus = PLAY_STATUS_STOPPED;
		m_bIsMissionAudioPlaying = FALSE;
		m_bIsMissionAudioAllowedToPlay = FALSE;
		m_bIsMissionAudio2D = TRUE;
		m_nMissionAudioFramesToPlay = 0;
	}
}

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
