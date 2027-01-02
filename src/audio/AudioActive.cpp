#include "common.h"
#include "harness.h"
#include "AudioManager.h"
#include "audio_enums.h"
#include "AudioScriptObject.h"
#include "MusicManager.h"
#include "Timer.h"
#include "DMAudio.h"
#include "sampman.h"
#include "Camera.h"
#include "World.h"
#include "Entity.h"

static bool
IsSameSample(const tSound &sample, const tSound &active)
{
	return sample.m_nEntityIndex == active.m_nEntityIndex && sample.m_nCounter == active.m_nCounter &&
		sample.m_nSampleIndex == active.m_nSampleIndex;
}

static void
StopUnusedChannels(cAudioManager *manager)
{
	for (uint8 i = 0; i < manager->m_nActiveSamples; i++) {
		if (manager->m_asActiveSamples[i].m_nSampleIndex != NO_SAMPLE && !manager->m_asActiveSamples[i].m_bIsBeingPlayed) {
			SampleManager.StopChannel(i);
			manager->m_asActiveSamples[i].m_nSampleIndex = NO_SAMPLE;
			manager->m_asActiveSamples[i].m_nEntityIndex = AEHANDLE_NONE;
		}
	}
}

static void
MarkAsFinished(tSound &sample, tSound &active)
{
	sample.m_bIsPlayingFinished = TRUE;
	active.m_bIsPlayingFinished = TRUE;
	active.m_nSampleIndex = NO_SAMPLE;
	active.m_nEntityIndex = AEHANDLE_NONE;
}

static void
ClearPlayedFlags(cAudioManager *manager)
{
	for (uint8 i = 0; i < manager->m_nActiveSamples; i++) {
		manager->m_aRequestedQueue[manager->m_nActiveQueue][i].m_bIsBeingPlayed = FALSE;
		manager->m_asActiveSamples[i].m_bIsBeingPlayed = FALSE;
	}
}

static bool
IsSampleToStart(cAudioManager *manager, tSound &sample)
{
	return !sample.m_bIsBeingPlayed && !sample.m_bIsPlayingFinished && manager->m_asAudioEntities[sample.m_nEntityIndex].m_bIsUsed && sample.m_nSampleIndex < NO_SAMPLE;
}

#ifdef USE_TIME_SCALE_FOR_AUDIO
static void
ApplyTimeScale(cAudioManager *manager, float timeScale)
{
	for (uint8 i = 0; i < manager->m_nActiveSamples; i++) {
		if (manager->m_asActiveSamples[i].m_nSampleIndex != NO_SAMPLE && manager->m_asActiveSamples[i].m_bIsBeingPlayed)
			SampleManager.SetChannelFrequency(i, manager->m_asActiveSamples[i].m_nFrequency * timeScale);
	}
}
#endif

#ifdef AUDIO_REFLECTIONS
static bool
IsReflectionToDelay(tSound &sample)
{
	return sample.m_nCounter > 255 && sample.m_nLoopCount > 0 && sample.m_nReflectionDelay > 0;
}
#endif

#ifdef EXTERNAL_3D_SOUND
static void
SetXFromPan(const tSound &sample, float &x)
{
	uint8 offset = sample.m_nPan;
	if (offset == 63)
		x = 0.f;
	else if (offset >= 63)
		x = (offset - 63) * 1000.0f / 63;
	else
		x = -(63 - offset) * 1000.0f / 63;
}
#endif

#if GTA_VERSION >= GTA3_PC_10
static void
FindFlagOfFrame(cAudioManager *manager, uint8 j, bool8 &flag)
{
	if (manager->m_FrameCounter & 1)
		flag = !!(j & 1);
	else
		flag = !(j & 1);
}
#endif

#ifdef AUDIO_REFLECTIONS
static void
DelayReflection(tSound &sample)
{
	sample.m_nReflectionDelay--;
	sample.m_nFramesToPlay = 1;
}
#endif

static void
MarkAsPlayed(tSound &sample, tSound &active)
{
	sample.m_bIsBeingPlayed = TRUE;
	active.m_bIsBeingPlayed = TRUE;
	sample.m_nVolumeChange = -1;
}

static void
MarkAsNotPlayed(tSound &sample, tSound &active)
{
	sample.m_bIsBeingPlayed = FALSE;
	active.m_bIsBeingPlayed = FALSE;
}

#ifdef EXTERNAL_3D_SOUND
static void
PlaceChannel(cAudioManager *manager, uint8 j, tSound &sample, CVector &position)
{
	manager->TranslateEntity(&sample.m_vecPos, &position);
	SampleManager.SetChannel3DPosition(j, position.x, position.y, position.z);
	SampleManager.SetChannel3DDistances(j, sample.m_MaxDistance, 0.25f * sample.m_MaxDistance);
}
#endif

static void
SetLoopCountAndReverb(uint8 j, const tSound &active)
{
	SampleManager.SetChannelLoopCount(j, active.m_nLoopCount);
	SampleManager.SetChannelReverbFlag(j, active.m_bReverb);
}

#ifdef EXTERNAL_3D_SOUND
static void
SetStartPosition(tSound &sample, uint8 j, const CVector &position)
{
	float x;
	float usedX;
	float usedY;
	float usedZ;

	if (sample.m_bIs2D) {
		SetXFromPan(sample, x);
		usedX = x;
		usedY = 0.0f;
		usedZ = 0.0f;
		sample.m_MaxDistance = 100000.0f;
	} else {
		usedX = position.x;
		usedY = position.y;
		usedZ = position.z;
	}
	SampleManager.SetChannel3DPosition(j, usedX, usedY, usedZ);
	SampleManager.SetChannel3DDistances(j, sample.m_MaxDistance, 0.25f * sample.m_MaxDistance);
}
#endif

#if GTA_VERSION >= GTA3_PC_10
static bool
HasChannelFinished(bool8 flag, uint8 j)
{
	return flag && !SampleManager.GetChannelUsedFlag(j);
}
#endif

#ifdef EXTERNAL_3D_SOUND
static void
UpdateEmittingVolume(cAudioManager *manager, tSound &sample, uint8 j)
{
	if (sample.m_nEmittingVolume != manager->m_asActiveSamples[j].m_nEmittingVolume) {
		uint8 vol = Clamp2((int8)sample.m_nEmittingVolume, (int8)manager->m_asActiveSamples[j].m_nEmittingVolume, 10);
		SampleManager.SetChannelEmittingVolume(j, manager->m_bDoubleVolume ? 2 * Min(63, vol) : vol);
		manager->m_asActiveSamples[j].m_nEmittingVolume = vol;
	}
}
#endif

static bool
CountFramesToPlay(cAudioManager *manager, tSound &sample)
{
	uint32 samplesPerFrame = sample.m_nFrequency / manager->m_nTimeSpent;
	uint32 samplesToPlay = sample.m_nLoopCount * SampleManager.GetSampleLength(sample.m_nSampleIndex);
	if (samplesPerFrame == 0)
		return false;
	sample.m_nFramesToPlay = samplesToPlay / samplesPerFrame + 1;
	return true;
}

static void
ApplyDopplerEffect(cAudioManager *manager, tSound &sample, uint8 j)
{
	float position2;
	float position1;

	position2 = sample.m_fDistance;
	position1 = manager->m_asActiveSamples[j].m_fDistance;
	manager->m_asActiveSamples[j].m_fDistance = sample.m_fDistance;
	sample.m_nFrequency = manager->ComputeDopplerEffectedFrequency(sample.m_nFrequency, position1, position2, sample.m_fSpeedMultiplier);
}

static void
FindPositionOfNewSample(cAudioManager *manager, uint8 j, CVector &position)
{
	if (!manager->m_asActiveSamples[j].m_bIs2D) {
		manager->TranslateEntity(&manager->m_asActiveSamples[j].m_vecPos, &position);
#ifndef EXTERNAL_3D_SOUND
		manager->m_asActiveSamples[j].m_nPan = manager->ComputePan(manager->m_asActiveSamples[j].m_MaxDistance, &position);
#endif
	}
}

static bool
HasNoFramesToPlay(cAudioManager *manager, tSound &sample)
{
	return sample.m_nLoopCount > 0 && !CountFramesToPlay(manager, sample);
}

static void
MarkAsStarted(tSound &sample, tSound &activeSample)
{
	activeSample.m_bIsBeingPlayed = TRUE;
	sample.m_bIsBeingPlayed = TRUE;
	sample.m_nVolumeChange = -1;
}

static void
StartChannelOfSample(tSound &activeSample, uint8 j, const CVector &position)
{
	SetLoopCountAndReverb(j, activeSample);
#ifdef EXTERNAL_3D_SOUND
	SetStartPosition(activeSample, j, position);
#endif
	SampleManager.StartChannel(j);
}

static void
UpdateVolumeAndPlace(cAudioManager *manager, tSound &sample, uint8 j, CVector &position)
{
	uint8 vol;

#ifdef EXTERNAL_3D_SOUND
	UpdateEmittingVolume(manager, sample, j);
	PlaceChannel(manager, j, sample, position);
#else
	if (sample.m_nVolume != manager->m_asActiveSamples[j].m_nVolume) {
		vol = Clamp2((int8)sample.m_nVolume, (int8)manager->m_asActiveSamples[j].m_nVolume, 10);
		manager->m_asActiveSamples[j].m_nVolume = vol;
	}
	SampleManager.SetChannelVolume(j, manager->m_bDoubleVolume ? 2 * Min(63, manager->m_asActiveSamples[j].m_nVolume) : manager->m_asActiveSamples[j].m_nVolume);
	manager->TranslateEntity(&sample.m_vecPos, &position);
	sample.m_nPan = manager->ComputePan(sample.m_MaxDistance, &position);
	if (sample.m_nPan != manager->m_asActiveSamples[j].m_nPan)
		manager->m_asActiveSamples[j].m_nPan = Clamp2((int8)sample.m_nPan, (int8)manager->m_asActiveSamples[j].m_nPan, 10);
	SampleManager.SetChannelPan(j, manager->m_asActiveSamples[j].m_nPan);
#endif
}

void
cAudioManager::ProcessActiveQueues()
{
	bool8 flag;
	uint8 emittingVol;
	CVector position;

#ifdef EXTERNAL_3D_SOUND
	#define WORKING_VOLUME_FIELD m_nEmittingVolume
#else
	#define WORKING_VOLUME_FIELD m_nVolume
#endif

#ifdef USE_TIME_SCALE_FOR_AUDIO
	float timeScale = m_bIsPaused ? 1.0f : CTimer::GetTimeScale();
#endif

	ClearPlayedFlags(this);

	for (uint8 i = 0; i < m_nRequestedCount[m_nActiveQueue]; i++) {
		tSound &sample = m_aRequestedQueue[m_nActiveQueue][m_aRequestedOrderList[m_nActiveQueue][i]];
		if (!(sample.m_nSampleIndex != NO_SAMPLE))
			continue;

		for (uint8 j = 0; j < m_nActiveSamples; j++) {
			if (IsSameSample(sample, m_asActiveSamples[j])) {
				if (sample.m_nLoopCount > 0) {
#if GTA_VERSION >= GTA3_PC_10
					FindFlagOfFrame(this, j, flag);
					if (HasChannelFinished(flag, j)) {
#else
					if (m_asActiveSamples[j].unk != 0)
						m_asActiveSamples[j].unk--;
					else if (SampleManager.GetChannelUsedFlag(j))
						m_asActiveSamples[j].unk = m_nTimeSpent * SampleManager.GetSampleLength(m_asActiveSamples[j].m_nSampleIndex) / m_asActiveSamples[j].m_nFrequency;
					else {
#endif
						MarkAsFinished(sample, m_asActiveSamples[j]);
						continue;
					}
				}
				MarkAsPlayed(sample, m_asActiveSamples[j]);
				if (!sample.m_bStatic) {
					if (sample.m_bIs2D) {
						emittingVol = m_bDoubleVolume ? 2 * Min(63, sample.WORKING_VOLUME_FIELD) : sample.WORKING_VOLUME_FIELD;
#ifdef USE_TIME_SCALE_FOR_AUDIO
						SampleManager.SetChannelFrequency(j, sample.m_nFrequency * timeScale);
#else
						SampleManager.SetChannelFrequency(j, sample.m_nFrequency);
#endif
#ifdef EXTERNAL_3D_SOUND
						SampleManager.SetChannelEmittingVolume(j, emittingVol);
#else
						SampleManager.SetChannelPan(j, sample.m_nPan);
						SampleManager.SetChannelVolume(j, emittingVol);
#endif
					} else {
						ApplyDopplerEffect(this, sample, j);
						if (sample.m_nFrequency != m_asActiveSamples[j].m_nFrequency) {
							uint32 freq = Clamp2((int32)sample.m_nFrequency, (int32)m_asActiveSamples[j].m_nFrequency, 6000);
							m_asActiveSamples[j].m_nFrequency = freq;
#ifdef USE_TIME_SCALE_FOR_AUDIO
							SampleManager.SetChannelFrequency(j, freq * timeScale);
#else
							SampleManager.SetChannelFrequency(j, freq);
#endif
						}

						UpdateVolumeAndPlace(this, sample, j, position);
					}
					SampleManager.SetChannelReverbFlag(j, sample.m_bReverb);
					break;
				}
				MarkAsNotPlayed(sample, m_asActiveSamples[j]);
			}
		}
	}
	StopUnusedChannels(this);
	for (uint8 i = 0; i < m_nRequestedCount[m_nActiveQueue]; i++) {
		tSound &sample = m_aRequestedQueue[m_nActiveQueue][m_aRequestedOrderList[m_nActiveQueue][i]];
		if (IsSampleToStart(this, sample)) {
#ifdef AUDIO_REFLECTIONS
			if (IsReflectionToDelay(sample)) { // check if reflection
				DelayReflection(sample);
			} else
#endif
			{
				for (uint8 j = 0; j < m_nActiveSamples; j++) {
					if (!m_asActiveSamples[j].m_bIsBeingPlayed) {
						if (HasNoFramesToPlay(this, sample))
							continue;
						memcpy(&m_asActiveSamples[j], &sample, sizeof(tSound));
						FindPositionOfNewSample(this, j, position);
						emittingVol = m_bDoubleVolume ? 2 * Min(63, m_asActiveSamples[j].WORKING_VOLUME_FIELD) : m_asActiveSamples[j].WORKING_VOLUME_FIELD;
#ifdef GTA_PS2
						{
							SampleManager.InitialiseChannel(j, m_asActiveSamples[j].m_nSampleIndex, m_asActiveSamples[j].m_nBankIndex);
#else
						if (SampleManager.InitialiseChannel(j, m_asActiveSamples[j].m_nSampleIndex, m_asActiveSamples[j].m_nBankIndex)) {
#endif
#ifdef USE_TIME_SCALE_FOR_AUDIO
							SampleManager.SetChannelFrequency(j, m_asActiveSamples[j].m_nFrequency * timeScale);
#else
							SampleManager.SetChannelFrequency(j, m_asActiveSamples[j].m_nFrequency);
#endif
#ifdef EXTERNAL_3D_SOUND
							SampleManager.SetChannelEmittingVolume(j, emittingVol);
#else
							SampleManager.SetChannelVolume(j, emittingVol);
							SampleManager.SetChannelPan(j, m_asActiveSamples[j].m_nPan);
#endif
#ifndef GTA_PS2
							SampleManager.SetChannelLoopPoints(j, m_asActiveSamples[j].m_nLoopStart, m_asActiveSamples[j].m_nLoopEnd);
#endif
							StartChannelOfSample(m_asActiveSamples[j], j, position);
						}
						MarkAsStarted(sample, m_asActiveSamples[j]);
						break;
					}
				}
			}
		}
	}

#ifdef USE_TIME_SCALE_FOR_AUDIO
	ApplyTimeScale(this, timeScale);
#endif

	#undef WORKING_VOLUME_FIELD
}

void
cAudioManager::ClearActiveSamples()
{
	for (uint8 i = 0; i < m_nActiveSamples; i++) {
		m_asActiveSamples[i].m_nEntityIndex = AEHANDLE_NONE;
		m_asActiveSamples[i].m_nCounter = 0;
		m_asActiveSamples[i].m_nSampleIndex = NO_SAMPLE;
		m_asActiveSamples[i].m_nBankIndex = INVALID_SFX_BANK;
		m_asActiveSamples[i].m_bIs2D = FALSE;
		m_asActiveSamples[i].m_nPriority = 5;
		m_asActiveSamples[i].m_nFrequency = 0;
		m_asActiveSamples[i].m_nVolume = 0;
#ifdef EXTERNAL_3D_SOUND
		m_asActiveSamples[i].m_nEmittingVolume = 0;
#endif
		m_asActiveSamples[i].m_fDistance = 0.0f;
		m_asActiveSamples[i].m_bIsBeingPlayed = FALSE;
		m_asActiveSamples[i].m_bIsPlayingFinished = FALSE;
		m_asActiveSamples[i].m_nLoopCount = 1;
#ifndef GTA_PS2
		m_asActiveSamples[i].m_nLoopStart = 0;
		m_asActiveSamples[i].m_nLoopEnd = -1;
#endif
		m_asActiveSamples[i].m_fSpeedMultiplier = 0.0f;
		m_asActiveSamples[i].m_MaxDistance = 200.0f;
		m_asActiveSamples[i].m_nPan = 63;
		m_asActiveSamples[i].m_bStatic = FALSE;
#if GTA_VERSION < GTA3_PC_10
		m_asActiveSamples[i].unk = -3;
#endif
		m_asActiveSamples[i].m_nFinalPriority = 0;
		m_asActiveSamples[i].m_nFramesToPlay = 0;
		m_asActiveSamples[i].m_nVolumeChange = -1;
		m_asActiveSamples[i].m_vecPos = CVector(0.0f, 0.0f, 0.0f);
		m_asActiveSamples[i].m_bReverb = FALSE;
#ifdef AUDIO_REFLECTIONS
		m_asActiveSamples[i].m_nReflectionDelay = 0;
		m_asActiveSamples[i].m_bReflections = FALSE;
#endif
	}
}

#ifdef EXTERNAL_3D_SOUND
void
cAudioManager::AdjustSamplesVolume()
{
	for (uint8 i = 0; i < m_nRequestedCount[m_nActiveQueue]; i++) {
		tSound *pSample = &m_aRequestedQueue[m_nActiveQueue][m_aRequestedOrderList[m_nActiveQueue][i]];

		if (!pSample->m_bIs2D)
			pSample->m_nEmittingVolume = ComputeEmittingVolume(pSample->m_nEmittingVolume, pSample->m_MaxDistance, pSample->m_fDistance);
	}
}

uint8
cAudioManager::ComputeEmittingVolume(uint8 emittingVolume, float maxDistance, float distance)
{
	float minDistance = maxDistance / 4.0f;
	float diffDistance = maxDistance - minDistance;
	if (distance > diffDistance)
		return (minDistance - (distance - diffDistance)) * (float)emittingVolume / minDistance;
	return emittingVolume;
}
#endif
