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
UpdateVolumeOf3DChannel(cSampleManager *manager, int32 i, uint8 nFadeVolume, uint8 nMasterVolume)
{
	if ( opened_samples[i] && manager->GetChannelUsedFlag(i) )
	{
		if ( nChannelVolume[i] )
		{
			AIL_set_3D_sample_volume(opened_samples[i],
					nFadeVolume * nChannelVolume[i] * nMasterVolume >> 14);
		}
	}
}
#endif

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
			UpdateVolumeOf3DChannel(this, i, m_nEffectsFadeVolume, m_nEffectsVolume);
		}
		else
#endif
		{
			if ( !opened_2dsamples[i - MAXCHANNELS] )
				continue;
			if ( !GetChannelUsedFlag(i - MAXCHANNELS) )
				continue;
			if ( nChannelVolume[i - MAXCHANNELS] )
			{
				AIL_set_sample_volume(opened_2dsamples[i - MAXCHANNELS],
						m_nEffectsFadeVolume * nChannelVolume[i - MAXCHANNELS] * m_nEffectsVolume >> 14);
			}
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
