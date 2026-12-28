#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "General.h"
#include "sampman.h"
#include "ValueTable.h"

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

static const ValueRow<uint32, bool8> PoliceChannelSamples[] = {
	{ SFX_MISSION_J6_D, TRUE },
	{ SFX_MISSION_T4_A, TRUE },
	{ SFX_MISSION_S1_H, TRUE },
	{ SFX_MISSION_S3_B, TRUE },
	{ SFX_MISSION_EL3_A, TRUE },
	{ SFX_MISSION_A3_A, TRUE },
	{ SFX_MISSION_A5_A, TRUE },
	{ SFX_MISSION_K1_A, TRUE },
	{ SFX_MISSION_R1_A, TRUE },
	{ SFX_MISSION_R5_A, TRUE },
	{ SFX_MISSION_LO2_A, TRUE },
	{ SFX_MISSION_LO6_A, TRUE },
};

bool8
cAudioManager::MissionScriptAudioUsesPoliceChannel(uint32 soundMission)
{
	return FindValue<uint32, bool8>(PoliceChannelSamples, soundMission, FALSE);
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

