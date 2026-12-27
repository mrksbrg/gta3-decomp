#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"
#include "DMAudio.h"
#include "Entity.h"
#include "Fire.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "SurfaceTable.h"
#include "sampman.h"
#include "AudioLogicScriptObjectShared.h"
#include "AudioLogicScriptOneShotSamples.h"

void
SetCollisionSample(cAudioManager *audio, uint32 sample)
{
	audio->m_sQueueSample.m_MaxDistance = COLLISION_MAX_DIST;
	audio->m_sQueueSample.m_nSampleIndex = sample;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 4);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_bIs2D = FALSE;
}

void
SetGlassSmashSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GLASS_BREAK_MAX_DIST;
	audio->m_sQueueSample.m_nSampleIndex = SFX_GLASS_SMASH;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_SMASH);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_bIs2D = FALSE;
}

void
SetShellOnHardGroundSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_BULLET_SHELL_HIT_GROUND_1;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(750) + 18000;
	audio->m_sQueueSample.m_nPriority = 15;
}

void
SetShellOnSoftGroundSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_BULLET_SHELL_HIT_GROUND_2;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(500) + 11000;
	audio->m_sQueueSample.m_nPriority = 18;
}

uint8
SetShellRangeAndChooseVolume(cAudioManager *audio)
{
	audio->m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GUNSHELL_MAX_DIST;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_bIs2D = FALSE;
	return audio->m_anRandomTable[2] % 20 + SCRIPT_OBJECT_GUNSHELL_VOLUME;
}

uint8
SetLightBreakSampleAndChooseVolume(cAudioManager *audio)
{
	audio->m_sQueueSample.m_MaxDistance = SCRIPT_OBJECT_GLASS_LIGHT_BREAK_MAX_DIST;
	audio->m_sQueueSample.m_nSampleIndex = (audio->m_anRandomTable[4] & 3) + SFX_GLASS_SHARD_1;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nFrequency = audio->RandomDisplacement(2000) + 19000;
	audio->m_sQueueSample.m_nPriority = 9;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_bIs2D = FALSE;
	return audio->RandomDisplacement(11) + SCRIPT_OBJECT_GLASS_LIGHT_BREAK_VOLUME;
}

void
SetGateClunkSample(cAudioManager *self, uint8 sound)
{
	self->m_sQueueSample.m_nSampleIndex = SFX_COL_GATE;
	self->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	if (sound == SCRIPT_SOUND_GATE_START_CLUNK)
		self->m_sQueueSample.m_nFrequency = 10600;
	else
		self->m_sQueueSample.m_nFrequency = 9000;
}

bool
CanHearScriptObject(cAudioManager *audio, uint8 Vol)
{
	float distSquared = audio->GetDistanceSquared(audio->m_sQueueSample.m_vecPos);
	if (!(distSquared < SQR(audio->m_sQueueSample.m_MaxDistance)))
		return false;

	audio->m_sQueueSample.m_fDistance = Sqrt(distSquared);
	audio->m_sQueueSample.m_nVolume = audio->ComputeVolume(Vol, audio->m_sQueueSample.m_MaxDistance, audio->m_sQueueSample.m_fDistance);
	if (!(audio->m_sQueueSample.m_nVolume > 0))
		return false;
	return true;
}
