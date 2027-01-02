// The old and the new ProcessActiveQueues side by side: same queues, and every call of the sampler and all that is kept compared
// settings: AUDIO_REFLECTIONS, EXTERNAL_3D_SOUND, GTA_PS2, GTA_VERSION, USE_TIME_SCALE_FOR_AUDIO
// drawn: src/audio/AudioActive.cpp a8da82ee6 311b44371
// missed: SetXFromPan: `>` for `>=` in `else if (offset >= 63)`, 63 was asked for in the line above
// missed: cAudioManager::ClearActiveSamples: ` <= ` for ` < ` in `#if GTA_VERSION < GTA3_PC_10`, it builds in no setting that holds this line
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef uint8 bool8;
#define GTA3_PS2_160 1
#define GTA3_PC_10 2
#ifndef GTA_VERSION
#define GTA_VERSION 2
#endif
#define TRUE 1
#define FALSE 0
#define NO_SAMPLE 3032
#define AEHANDLE_NONE -5
#define INVALID_SFX_BANK 255
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
#define Clamp2(v, center, radius) ((v) > (center) ? Min(v, center + radius) : Max(v, center - radius))
#define HARNESS_EVENT(...)
#define CH 6
#define Const const
struct CVector { float x,y,z; CVector(){} CVector(float a,float b,float c):x(a),y(b),z(c){} };
class tSound
{
public:
	int32 m_nEntityIndex;		// audio entity index
#if GTA_VERSION >= GTA3_PC_10
	uint32 m_nCounter;			// I'm not sure what this is but it looks like a virtual counter to determine the same sound in queue
								// Values higher than 255 are used by reflections
#else
	uint8 m_nCounter;
#endif
	uint32 m_nSampleIndex;		// An index of sample from AudioSamples.h
	uint8 m_nBankIndex;			// A sound bank index. IDK what's the point of it here since samples are hardcoded anyway
	bool8 m_bIs2D;				// If TRUE then sound is played in 2D space (such as frontend or police radio)
	uint32 m_nPriority;			// The multiplier for the sound priority (see m_nFinalPriority below). Lesser value means higher priority
	uint32 m_nFrequency;		// Sound frequency, plain and simple
	uint8 m_nVolume;			// Sound volume (0..127), only used as an actual volume without EXTERNAL_3D_SOUND (see m_nEmittingVolume)
	float m_fDistance;			// Distance to camera (useless if m_bIs2D == TRUE)
	uint32 m_nLoopCount;		// 0 - always loop, 1 - don't loop, other values never seen
#ifndef GTA_PS2
	// Loop offsets
	uint32 m_nLoopStart;
	int32 m_nLoopEnd;
#endif
#ifdef EXTERNAL_3D_SOUND
	uint8 m_nEmittingVolume;	// The volume in 3D space, provided to 3D audio engine
#endif
	float m_fSpeedMultiplier;	// Used for doppler effect. 0.0f - unaffected by doppler
#if GTA_VERSION >= GTA3_PC_10
	float m_MaxDistance;		// The maximum distance at which sound could be heard. Minimum distance = MaxDistance / 5 or MaxDistance / 4 in case of emitting volume (useless if m_bIs2D == TRUE)
#else
	uint32 m_MaxDistance;
#endif
	bool8 m_bStatic;			// If TRUE then sound parameters cannot be changed during playback (frequency, position, etc.)
	CVector m_vecPos;			// Position of sound in 3D space. Unused if m_bIs2D == TRUE
	bool8 m_bReverb;			// Toggles reverb effect
#ifdef AUDIO_REFLECTIONS
	uint8 m_nReflectionDelay;	// Number of frames before reflection could be played. This is calculated internally by AudioManager and shouldn't be set by queued sample
	bool8 m_bReflections;		// Add sound reflections
#endif
	uint8 m_nPan;				// Sound panning (0-127). Controls the volume of the playback coming from left and right speaker. Calculated internally unless m_bIs2D==TRUE.
								// 0 =   L 100%  R 0%
								// 63 =  L 100%  R 100%
								// 127 = L 0%    R 100%
#ifndef FIX_BUGS
	uint32 m_nFramesToPlay;		// Number of frames the sound would be played (if it stops being queued).
								// This one is being set by queued sample for looping sounds, otherwise calculated inside AudioManager
#else
	float m_nFramesToPlay;		// Made into float for high fps fix
#endif

	// all fields below are internal to AudioManager calculations and aren't set by queued sample
	bool8 m_bIsBeingPlayed;		// Set to TRUE when the sound was added or changed on current frame to avoid it being overwritten
	bool8 m_bIsPlayingFinished;	// Not sure about the name. Set to TRUE when sampman channel becomes free
#if GTA_VERSION < GTA3_PC_10
	int32 unk;					// (inherited from GTA 2) Only on PS2, used by static non-looped sounds (AFAIK)
								// Looks like it's keeping a number of frames left to play with the purpose of setting m_bIsPlayingFinished=TRUE once value reaches 0
								// Default value is -3 for whatever reason
#endif
	uint32 m_nFinalPriority;	// Actual value used to compare priority, calculated using volume and m_nPriority. Lesser value means higher priority
	int8 m_nVolumeChange;		// How much m_nVolume should reduce per each frame.
#if defined(FIX_BUGS) && defined(EXTERNAL_3D_SOUND)
	int8 m_nEmittingVolumeChange; // same as above but for m_nEmittingVolume
#endif
};

std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
uint32 used, ready;
struct { 
 void StopChannel(int i){L(1);L(i);used&=~(1u<<i);} void SetChannelFrequency(int i,uint32 f){L(2);L(i);L(f);}
 void SetChannel3DPosition(int i,float x,float y,float z){L(3);L(i);F(x);F(y);F(z);} void SetChannel3DDistances(int i,float a,float b){L(4);L(i);F(a);F(b);}
 void SetChannelLoopCount(int i,uint32 n){L(5);L(i);L(n);} void SetChannelReverbFlag(int i,bool8 b){L(6);L(i);L(b);} bool GetChannelUsedFlag(int i){L(7);L(i);return used>>i&1;}
 void SetChannelEmittingVolume(int i,uint32 v){L(8);L(i);L(v);} uint32 GetSampleLength(uint32 s){L(9);L(s);return s*37%9000;} void StartChannel(int i){L(10);L(i);used|=1u<<i;}
 void SetChannelPan(int i,uint32 v){L(11);L(i);L(v);} void SetChannelVolume(int i,uint32 v){L(12);L(i);L(v);} bool InitialiseChannel(int i,uint32 a,uint8 b){L(13);L(i);L(a);L(b);return ready>>i&1;}
 void SetChannelLoopPoints(int i,uint32 a,int32 b){L(14);L(i);L(a);L(b);}
} SampleManager;
struct CTimer { static float s; static float GetTimeScale(){return s;} }; float CTimer::s=1;
struct State { uint8 m_nActiveSamples; bool8 m_bDoubleVolume,m_bIsPaused; uint8 m_nActiveQueue,m_nTimeSpent; uint32 m_FrameCounter; uint8 m_nRequestedCount[2],m_aRequestedOrderList[2][CH]; tSound m_aRequestedQueue[2][CH]; tSound m_asActiveSamples[CH]; struct{bool8 m_bIsUsed;}m_asAudioEntities[8]; State(){} };
namespace Old {
struct cAudioManager : State {
 void TranslateEntity(const CVector*a,CVector*b){L(20);b->x=a->y;b->y=a->z*2;b->z=a->x;} int32 ComputePan(float d,CVector*v){L(21);F(d);F(v->x);F(v->y);F(v->z);return (int32)(v->x+d)&127;}
 uint32 ComputeDopplerEffectedFrequency(uint32 f,float a,float b,float s){L(22);L(f);F(a);F(b);F(s);return f+(int)((a-b)*s);}
 void ProcessActiveQueues(); void ClearActiveSamples(); void AdjustSamplesVolume(); uint8 ComputeEmittingVolume(uint8,float,float);
};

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
}
namespace New {
struct cAudioManager : State {
 void TranslateEntity(const CVector*a,CVector*b){L(20);b->x=a->y;b->y=a->z*2;b->z=a->x;} int32 ComputePan(float d,CVector*v){L(21);F(d);F(v->x);F(v->y);F(v->z);return (int32)(v->x+d)&127;}
 uint32 ComputeDopplerEffectedFrequency(uint32 f,float a,float b,float s){L(22);L(f);F(a);F(b);F(s);return f+(int)((a-b)*s);}
 void ProcessActiveQueues(); void ClearActiveSamples(); void AdjustSamplesVolume(); uint8 ComputeEmittingVolume(uint8,float,float);
};
// NEW CODE: above stand the stand-ins, below the words of the draft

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
static float
FindTimeScale(cAudioManager *manager)
{
	return manager->m_bIsPaused ? 1.0f : CTimer::GetTimeScale();
}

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

#ifdef EXTERNAL_3D_SOUND
#define WORKING_VOLUME_FIELD m_nEmittingVolume
#else
#define WORKING_VOLUME_FIELD m_nVolume
#endif

static uint8
FindLoudness(cAudioManager *manager, uint8 volume)
{
	return manager->m_bDoubleVolume ? 2 * Min(63, volume) : volume;
}

static void
SetFrequency(cAudioManager *manager, uint8 j, uint32 freq)
{
#ifdef USE_TIME_SCALE_FOR_AUDIO
	SampleManager.SetChannelFrequency(j, freq * FindTimeScale(manager));
#else
	SampleManager.SetChannelFrequency(j, freq);
#endif
}

static bool
HasSampleFinished(cAudioManager *manager, uint8 j)
{
#if GTA_VERSION >= GTA3_PC_10
	bool8 flag;
	FindFlagOfFrame(manager, j, flag);
	return HasChannelFinished(flag, j);
#else
	tSound &active = manager->m_asActiveSamples[j];
	if (active.unk != 0) {
		active.unk--;
		return false;
	}
	if (SampleManager.GetChannelUsedFlag(j)) {
		active.unk = manager->m_nTimeSpent * SampleManager.GetSampleLength(active.m_nSampleIndex) / active.m_nFrequency;
		return false;
	}
	return true;
#endif
}

static void
UpdateSound2D(cAudioManager *manager, tSound &sample, uint8 j)
{
	uint8 emittingVol = FindLoudness(manager, sample.WORKING_VOLUME_FIELD);
	SetFrequency(manager, j, sample.m_nFrequency);
#ifdef EXTERNAL_3D_SOUND
	SampleManager.SetChannelEmittingVolume(j, emittingVol);
#else
	SampleManager.SetChannelPan(j, sample.m_nPan);
	SampleManager.SetChannelVolume(j, emittingVol);
#endif
}

#ifndef EXTERNAL_3D_SOUND
static void
UpdateVolumeAndPan(cAudioManager *manager, tSound &sample, uint8 j)
{
	CVector position;
	tSound &active = manager->m_asActiveSamples[j];

	if (sample.m_nVolume != active.m_nVolume)
		active.m_nVolume = Clamp2((int8)sample.m_nVolume, (int8)active.m_nVolume, 10);
	SampleManager.SetChannelVolume(j, FindLoudness(manager, active.m_nVolume));
	manager->TranslateEntity(&sample.m_vecPos, &position);
	sample.m_nPan = manager->ComputePan(sample.m_MaxDistance, &position);
	if (sample.m_nPan != active.m_nPan)
		active.m_nPan = Clamp2((int8)sample.m_nPan, (int8)active.m_nPan, 10);
	SampleManager.SetChannelPan(j, active.m_nPan);
}
#endif

static void
UpdateSound3D(cAudioManager *manager, tSound &sample, uint8 j)
{
	tSound &active = manager->m_asActiveSamples[j];

	ApplyDopplerEffect(manager, sample, j);
	if (sample.m_nFrequency != active.m_nFrequency) {
		uint32 freq = Clamp2((int32)sample.m_nFrequency, (int32)active.m_nFrequency, 6000);
		active.m_nFrequency = freq;
		SetFrequency(manager, j, freq);
	}

#ifdef EXTERNAL_3D_SOUND
	CVector position;
	UpdateEmittingVolume(manager, sample, j);
	PlaceChannel(manager, j, sample, position);
#else
	UpdateVolumeAndPan(manager, sample, j);
#endif
}

static void
UpdateSound(cAudioManager *manager, tSound &sample, uint8 j)
{
	if (sample.m_bIs2D)
		UpdateSound2D(manager, sample, j);
	else
		UpdateSound3D(manager, sample, j);
	SampleManager.SetChannelReverbFlag(j, sample.m_bReverb);
}

// true: the sample has its channel, and the search is over
static bool
UpdateIfPlaying(cAudioManager *manager, tSound &sample, uint8 j)
{
	tSound &active = manager->m_asActiveSamples[j];

	if (!IsSameSample(sample, active))
		return false;
	if (sample.m_nLoopCount > 0 && HasSampleFinished(manager, j)) {
		MarkAsFinished(sample, active);
		return false;
	}
	MarkAsPlayed(sample, active);
	if (sample.m_bStatic) {
		MarkAsNotPlayed(sample, active);
		return false;
	}
	UpdateSound(manager, sample, j);
	return true;
}

static void
UpdatePlayingSample(cAudioManager *manager, tSound &sample)
{
	for (uint8 j = 0; j < manager->m_nActiveSamples; j++) {
		if (UpdateIfPlaying(manager, sample, j))
			break;
	}
}

static bool
IsChannelReady(uint8 j, const tSound &active)
{
#ifdef GTA_PS2
	SampleManager.InitialiseChannel(j, active.m_nSampleIndex, active.m_nBankIndex);
	return true;
#else
	return SampleManager.InitialiseChannel(j, active.m_nSampleIndex, active.m_nBankIndex);
#endif
}

static void
StartSampleInChannel(cAudioManager *manager, tSound &sample, uint8 j)
{
	CVector position;
	tSound &active = manager->m_asActiveSamples[j];

	memcpy(&active, &sample, sizeof(tSound));
	FindPositionOfNewSample(manager, j, position);
	uint8 emittingVol = FindLoudness(manager, active.WORKING_VOLUME_FIELD);
	if (IsChannelReady(j, active)) {
		SetFrequency(manager, j, active.m_nFrequency);
#ifdef EXTERNAL_3D_SOUND
		SampleManager.SetChannelEmittingVolume(j, emittingVol);
#else
		SampleManager.SetChannelVolume(j, emittingVol);
		SampleManager.SetChannelPan(j, active.m_nPan);
#endif
#ifndef GTA_PS2
		SampleManager.SetChannelLoopPoints(j, active.m_nLoopStart, active.m_nLoopEnd);
#endif
		StartChannelOfSample(active, j, position);
	}
	MarkAsStarted(sample, active);
}

static void
StartSample(cAudioManager *manager, tSound &sample)
{
#ifdef AUDIO_REFLECTIONS
	if (IsReflectionToDelay(sample)) { // check if reflection
		DelayReflection(sample);
		return;
	}
#endif
	for (uint8 j = 0; j < manager->m_nActiveSamples; j++) {
		if (manager->m_asActiveSamples[j].m_bIsBeingPlayed || HasNoFramesToPlay(manager, sample))
			continue;
		StartSampleInChannel(manager, sample, j);
		break;
	}
}

#undef WORKING_VOLUME_FIELD

static void
UpdatePlayingSamples(cAudioManager *manager)
{
	for (uint8 i = 0; i < manager->m_nRequestedCount[manager->m_nActiveQueue]; i++) {
		tSound &sample = manager->m_aRequestedQueue[manager->m_nActiveQueue][manager->m_aRequestedOrderList[manager->m_nActiveQueue][i]];
		if (sample.m_nSampleIndex != NO_SAMPLE)
			UpdatePlayingSample(manager, sample);
	}
}

static void
StartNewSamples(cAudioManager *manager)
{
	for (uint8 i = 0; i < manager->m_nRequestedCount[manager->m_nActiveQueue]; i++) {
		tSound &sample = manager->m_aRequestedQueue[manager->m_nActiveQueue][manager->m_aRequestedOrderList[manager->m_nActiveQueue][i]];
		if (IsSampleToStart(manager, sample))
			StartSample(manager, sample);
	}
}

void
cAudioManager::ProcessActiveQueues()
{
#ifdef USE_TIME_SCALE_FOR_AUDIO
	float timeScale = FindTimeScale(this);
#endif

	ClearPlayedFlags(this);

	UpdatePlayingSamples(this);
	StopUnusedChannels(this);
	StartNewSamples(this);

#ifdef USE_TIME_SCALE_FOR_AUDIO
	ApplyTimeScale(this, timeScale);
#endif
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
}
// END OF NEW
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
float v_[3]; // one after the other: a compiler may choose the order of arguments
#define VEC(a,b,c) (v_[0]=(a),v_[1]=(b),v_[2]=(c),CVector(v_[0],v_[1],v_[2]))
void snd(tSound&s){ static const int32 id[]={0,1,2,3,-5}; s.m_nEntityIndex=id[R(4)];s.m_nCounter=R(5)?R(2):255+R(3);if(R(8)){int a=R(2)*50;s.m_nSampleIndex=a+R(2);}else s.m_nSampleIndex=NO_SAMPLE;s.m_nBankIndex=R(3);s.m_bIs2D=R(3)==0;
#if GTA_VERSION >= GTA3_PC_10
 s.m_nFrequency=R(9)?R(40000):R(30);
#else
 s.m_nFrequency=10000+R(30000); // the code for the PS2 divides by it, and by it over the time, and asks for neither; no Doppler shift brings it to 0
#endif
s.m_nVolume=R(128);s.m_fDistance=R(100);s.m_nLoopCount=R(3);
#ifndef GTA_PS2
 s.m_nLoopStart=R(99);s.m_nLoopEnd=R(99)-1;
#endif
#ifdef EXTERNAL_3D_SOUND
 s.m_nEmittingVolume=R(128);
#endif
 s.m_fSpeedMultiplier=R(4);s.m_MaxDistance=R(200)+1;s.m_bStatic=R(4)==0;s.m_vecPos=VEC(R(90),R(90),R(90));s.m_bReverb=R(2);
#ifdef AUDIO_REFLECTIONS
 s.m_nReflectionDelay=R(3);s.m_bReflections=R(2);
#endif
 s.m_nPan=R(6)?R(128):62+R(3);s.m_nFramesToPlay=R(9);s.m_bIsBeingPlayed=R(2);s.m_bIsPlayingFinished=R(4)==0;s.m_nVolumeChange=R(5);s.m_nFinalPriority=R(50);s.m_nPriority=R(9);
#if GTA_VERSION < GTA3_PC_10
 s.unk=(int)R(5)-3;
#endif
}
template<class M> void run(State&st,int turns,std::vector<uint32>&l){lg=&l;M*m=new M;memcpy((void*)static_cast<State*>(m),(void*)&st,sizeof(State));for(int i=0;i<turns;i++){m->ProcessActiveQueues();m->m_FrameCounter++;L(99);}
#ifdef EXTERNAL_3D_SOUND
 m->AdjustSamplesVolume();
#endif
 const uint8*p=(const uint8*)static_cast<State*>(m);for(size_t i=0;i+4<=sizeof(State);i+=4){uint32 v;memcpy(&v,p+i,4);L(v);}
 m->ClearActiveSamples();for(size_t i=0;i+4<=sizeof(State);i+=4){uint32 v;memcpy(&v,p+i,4);L(v);} delete m;}
int main(){ const int n=60000; for(int k=0;k<n;k++){ static State st;memset((void*)&st,0,sizeof st);st.m_nActiveSamples=1+R(CH);st.m_bDoubleVolume=R(2);st.m_bIsPaused=R(4)==0;st.m_nActiveQueue=R(2);st.m_nTimeSpent=1+R(60);st.m_FrameCounter=R(9);
 for(int q=0;q<2;q++){st.m_nRequestedCount[q]=R(st.m_nActiveSamples+1);int o=R(CH);for(int i=0;i<CH;i++){st.m_aRequestedOrderList[q][i]=(i+o)%CH;snd(st.m_aRequestedQueue[q][i]);}} for(int i=0;i<CH;i++){if(R(2))snd(st.m_asActiveSamples[i]);else{int a=R(2),b=R(CH);st.m_asActiveSamples[i]=st.m_aRequestedQueue[a][b];}if(R(3)==0)snd(st.m_asActiveSamples[i]);} for(int i=0;i<8;i++)st.m_asAudioEntities[i].m_bIsUsed=R(6)!=0;
 CTimer::s=R(3)?1.0f:0.25f*(1+R(6)); uint32 u=R(64),r=R(4)?63:R(64); int t=1+R(3); static std::vector<uint32>a,b;a.clear();b.clear(); used=u;ready=r;run<Old::cAudioManager>(st,t,a);used=u;ready=r;run<New::cAudioManager>(st,t,b);
 if(a!=b){size_t i=0;while(i<a.size()&&i<b.size()&&a[i]==b[i])i++;printf("differs at try %d, entry %zu\n",k,i);return 1;}} printf("same: %d queues\n",n);}
