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
#include "sampman_milesMP3.h"
#include "sampman_milesMP3List.h"

extern uint8 nChannelVolume[MAXCHANNELS+MAX2DCHANNELS];
extern bool8 _bSampmanInitialised;
#ifdef EXTERNAL_3D_SOUND
extern H3DSAMPLE opened_samples[MAXCHANNELS];
#endif
extern HSAMPLE opened_2dsamples[MAX2DCHANNELS];

#ifdef EXTERNAL_3D_SOUND
static void
SetVolumeIfAudible3D(int32 nChannel, uint8 nFade, uint8 nVolume)
{
	if ( nChannelVolume[nChannel] )
	{
		AIL_set_3D_sample_volume(opened_samples[nChannel],
				nFade * nChannelVolume[nChannel] * nVolume >> 14);
	}
}
#endif

static void
SetVolumeIfAudible(int32 nChannel, uint8 nFade, uint8 nVolume)
{
	if ( nChannelVolume[nChannel] )
	{
		AIL_set_sample_volume(opened_2dsamples[nChannel],
				nFade * nChannelVolume[nChannel] * nVolume >> 14);
	}
}

#ifdef EXTERNAL_3D_SOUND
static void
UpdateVolume3D(cSampleManager *manager, int32 nChannel, const uint8 &nFade, const uint8 &nVolume)
{
	if ( !opened_samples[nChannel] )
		return;
	if ( !manager->GetChannelUsedFlag(nChannel) )
		return;
	SetVolumeIfAudible3D(nChannel, nFade, nVolume);
}
#endif

static void
UpdateVolume2D(cSampleManager *manager, int32 nChannel, const uint8 &nFade, const uint8 &nVolume)
{
	if ( !opened_2dsamples[nChannel] )
		return;
	if ( !manager->GetChannelUsedFlag(nChannel) )
		return;
	SetVolumeIfAudible(nChannel, nFade, nVolume);
}

void
cSampleManager::UpdateEffectsVolume(void) //[Y], cSampleManager::UpdateSoundBuffers ?
{
	if ( !_bSampmanInitialised )
		return;

	for ( int32 i = 0; i < MAXCHANNELS+MAX2DCHANNELS; i++ )
	{
#ifdef EXTERNAL_3D_SOUND
		if ( i < MAXCHANNELS )
		{
			UpdateVolume3D(this, i, m_nEffectsFadeVolume, m_nEffectsVolume);

		}
		else
#endif
		{
			UpdateVolume2D(this, i - MAXCHANNELS, m_nEffectsFadeVolume, m_nEffectsVolume);

		}
	}
}

void
cSampleManager::SetEffectsMasterVolume(uint8 nVolume)
{
	m_nEffectsVolume = nVolume;
	UpdateEffectsVolume();
}

void
cSampleManager::SetMusicMasterVolume(uint8 nVolume)
{
	m_nMusicVolume = nVolume;
}

void
cSampleManager::SetEffectsFadeVolume(uint8 nVolume)
{
	m_nEffectsFadeVolume = nVolume;
	UpdateEffectsVolume();
}

void
cSampleManager::SetMusicFadeVolume(uint8 nVolume)
{
	m_nMusicFadeVolume = nVolume;
}

void
cSampleManager::SetMonoMode(bool8 nMode)
{
	m_nMonoMode = nMode;
}

#endif
