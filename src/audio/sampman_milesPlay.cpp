#define WITHWINDOWS
#include "common.h"
#ifdef AUDIO_MSS
#include <shlobj.h>
#include <shlguid.h>
#include <time.h>
#include "eax.h"
#include "eax-util.h"
#include "mss.h"
#include "sampman.h"
#include "AudioManager.h"
#include "MusicManager.h"
#include "Frontend.h"
#include "Timer.h"

extern HSAMPLE opened_2dsamples[MAX2DCHANNELS];
#ifdef EXTERNAL_3D_SOUND
extern H3DSAMPLE opened_samples[MAXCHANNELS];
#endif

#ifdef EXTERNAL_3D_SOUND
static bool8
IsPoliceRadioChannel(uint32 nChannel)
{
	return nChannel == CHANNEL_POLICE_RADIO;
}

static void
SetSampleFrequency3D(uint32 nChannel, uint32 nFreq)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_playback_rate(opened_samples[nChannel], nFreq);
}

static void
SetSampleLoop3D(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_loop_block(opened_samples[nChannel], nLoopStart, nLoopEnd);
}

static void
SetSampleLoopCount3D(uint32 nChannel, uint32 nLoopCount)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_loop_count(opened_samples[nChannel], nLoopCount);
}

static bool8
IsSamplePlaying3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
		return AIL_3D_sample_status(opened_samples[nChannel]) == SMP_PLAYING;
	else
		return FALSE;
}

static void
StartSample3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
		AIL_start_3D_sample(opened_samples[nChannel]);
}
#endif

static void
SetSampleFrequency2D(uint32 nChannel, uint32 nFreq)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_set_sample_playback_rate(opened_2dsamples[nChannel - MAXCHANNELS], nFreq);
}

void
cSampleManager::SetChannelFrequency(uint32 nChannel, uint32 nFreq)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return SetSampleFrequency3D(nChannel, nFreq);
#endif
	SetSampleFrequency2D(nChannel, nFreq);
}

static void
SetSampleLoop2D(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_set_sample_loop_block(opened_2dsamples[nChannel - MAXCHANNELS], nLoopStart, nLoopEnd);
}

void
cSampleManager::SetChannelLoopPoints(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return SetSampleLoop3D(nChannel, nLoopStart, nLoopEnd);
#endif
	SetSampleLoop2D(nChannel, nLoopStart, nLoopEnd);
}

static void
SetSampleLoopCount2D(uint32 nChannel, uint32 nLoopCount)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_set_sample_loop_count(opened_2dsamples[nChannel - MAXCHANNELS], nLoopCount);
}

void
cSampleManager::SetChannelLoopCount(uint32 nChannel, uint32 nLoopCount)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return SetSampleLoopCount3D(nChannel, nLoopCount);
#endif
	SetSampleLoopCount2D(nChannel, nLoopCount);
}

static bool8
IsSamplePlaying2D(uint32 nChannel)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		return AIL_sample_status(opened_2dsamples[nChannel - MAXCHANNELS]) == SMP_PLAYING;
	else
		return FALSE;
}

bool8
cSampleManager::GetChannelUsedFlag(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return IsSamplePlaying3D(nChannel);
#endif
	return IsSamplePlaying2D(nChannel);
}

static void
StartSample2D(uint32 nChannel)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_start_sample(opened_2dsamples[nChannel - MAXCHANNELS]);
}

void
cSampleManager::StartChannel(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return StartSample3D(nChannel);
#endif
	StartSample2D(nChannel);
}

#ifdef EXTERNAL_3D_SOUND
static void
StopSample3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
	{
		if ( AIL_3D_sample_status(opened_samples[nChannel]) == SMP_PLAYING )
			AIL_end_3D_sample(opened_samples[nChannel]);
	}
}
#endif

static void
StopSample2D(uint32 nChannel)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_end_sample(opened_2dsamples[nChannel - MAXCHANNELS]);
}

void
cSampleManager::StopChannel(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return StopSample3D(nChannel);
#endif
	StopSample2D(nChannel);
}
#endif
