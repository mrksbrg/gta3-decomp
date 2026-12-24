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

extern uint32 BankStartOffset[MAX_SFX_BANKS];
extern int32 nSampleBankMemoryStartAddress[MAX_SFX_BANKS];
extern int32 nPedSlotSfx[MAX_PEDSFX];
extern int32 nPedSlotSfxAddr[MAX_PEDSFX];
extern uint8 nCurrentPedSlot;
extern uint8 nChannelVolume[MAXCHANNELS+MAX2DCHANNELS];
extern HSAMPLE opened_2dsamples[MAX2DCHANNELS];
#ifdef EXTERNAL_3D_SOUND
extern EAXLISTENERPROPERTIES StartEAX3;
extern EAXLISTENERPROPERTIES FinishEAX3;
extern EAXLISTENERPROPERTIES EAX3Params;
extern S32 usingEAX;
extern S32 usingEAX3;
extern HPROVIDER opened_provider;
extern H3DSAMPLE opened_samples[MAXCHANNELS];
extern float _fPrevEaxRatioDestination;
extern bool8 _usingMilesFast2D;
extern float _fEffectsLevel;
#endif

#ifdef EXTERNAL_3D_SOUND
static float
GetReverbRatio(float normx, float normy, float normz)
{
	float fRatio;
	
	if ( normy == 0.0f )
	{
		if ( normx == 0.0f )
		{
			if ( normz == 0.0f )
				fRatio = 0.3f;
			else
				fRatio = 0.5f;
		}
		else
		{
			fRatio = 0.3f;
		}
	}
	else
	{
		if ( normx == 0.0f )
		{
			if ( normz == 0.0f )
				fRatio = 0.3f;
			else
				fRatio = 0.5f;
		}
		else
		{
			if ( normz == 0.0f )
				fRatio = 0.3f;
			else
				fRatio = (normy+normx+normz) / 3.0f;
		}
	}
	
	return fRatio;
}
#endif

#ifdef EXTERNAL_3D_SOUND
static void
SetReverbEAX3(float fRatio)
{
	if ( EAX3ListenerInterpolate(&StartEAX3, &FinishEAX3, fRatio, &EAX3Params, false) )
	{
		AIL_set_3D_provider_preference(opened_provider, "EAX all parameters", &EAX3Params);
		_fEffectsLevel = 1.0f - fRatio * 0.5f;
	}
}

static void
SetReverbLevel(float fRatio)
{
	if ( usingEAX3 )
	{
		SetReverbEAX3(fRatio);
	}
	else
	{
		if ( _usingMilesFast2D )
			_fEffectsLevel = (1.0f - fRatio) * 0.4f;
		else
			_fEffectsLevel = (1.0f - fRatio) * 0.7f;
	}
}
#endif

#ifdef EXTERNAL_3D_SOUND
static float
GetReverbRatioOfPlace(float x, float y, float z)
{
	float normy = norm(y, 5.0f, 40.0f);
	float normx = norm(x, 5.0f, 40.0f);
	float normz = norm(z, 5.0f, 40.0f);

	float fRatio;
	
	fRatio = GetReverbRatio(normx, normy, normz);
	
	return fRatio;
}
#endif

bool8
cSampleManager::UpdateReverb(void)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !usingEAX )
		return FALSE;
	
	if ( AudioManager.m_FrameCounter & 15 )
		return FALSE;

#ifdef AUDIO_REFLECTIONS
	float y = AudioManager.m_afReflectionsDistances[REFLECTION_TOP]  + AudioManager.m_afReflectionsDistances[REFLECTION_BOTTOM];
	float x = AudioManager.m_afReflectionsDistances[REFLECTION_LEFT] + AudioManager.m_afReflectionsDistances[REFLECTION_RIGHT];
	float z = AudioManager.m_afReflectionsDistances[REFLECTION_UP];
#else
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
#endif
	
	float fRatio = GetReverbRatioOfPlace(x, y, z);
	
	fRatio = Clamp(fRatio, usingEAX3==1 ? 0.0f : 0.30f, 1.0f);
	
	if ( fRatio == _fPrevEaxRatioDestination )
		return FALSE;
	
	SetReverbLevel(fRatio);

	_fPrevEaxRatioDestination = fRatio;
	
	return TRUE;
#endif
	return FALSE;
}

#ifdef EXTERNAL_3D_SOUND
static bool8
IsPoliceRadioChannel(uint32 nChannel)
{
	return nChannel == CHANNEL_POLICE_RADIO;
}
#endif

#ifdef EXTERNAL_3D_SOUND
static void
SetReverbOfChannel(uint32 nChannel, bool8 nReverbFlag, bool8 b2d)
{
	if ( nReverbFlag != FALSE )
	{
		if ( !b2d )
			AIL_set_3D_sample_effects_level(opened_samples[nChannel], _fEffectsLevel);
	}
	else
	{
		if ( !b2d )
			AIL_set_3D_sample_effects_level(opened_samples[nChannel], 0.0f);
	}
}
#endif

void
cSampleManager::SetChannelReverbFlag(uint32 nChannel, bool8 nReverbFlag)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( usingEAX )
	{
		SetReverbOfChannel(nChannel, nReverbFlag, b2d);
	}
#endif
}

bool8
cSampleManager::InitialiseChannel(uint32 nChannel, uint32 nSfx, uint8 nBank)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
#endif
	
	int32 addr;
	
	if ( nSfx < SAMPLEBANK_MAX )
	{
		if ( !IsSampleBankLoaded(nBank) )
			return FALSE;
		
		addr = nSampleBankMemoryStartAddress[nBank] + m_aSamples[nSfx].nOffset - m_aSamples[BankStartOffset[nBank]].nOffset;
	}
	else
	{	
		int32 i;
		for ( i = 0; i < _TODOCONST(3); i++ )
		{
			int32 slot = nCurrentPedSlot - i - 1;
#ifdef FIX_BUGS
			if (slot < 0)
				slot += ARRAY_SIZE(nPedSlotSfx);
#endif
			if ( nSfx == nPedSlotSfx[slot] )
			{
				addr = nPedSlotSfxAddr[slot];
				break;
			}
		}

		if (i == _TODOCONST(3))
			return FALSE;
	}

#ifdef EXTERNAL_3D_SOUND
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		{
			AIL_set_sample_address(opened_2dsamples[nChannel - MAXCHANNELS], (void *)addr, m_aSamples[nSfx].nSize);
			return TRUE;
		}
		else
			return FALSE;
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		AILSOUNDINFO info;
		
		info.format   = WAVE_FORMAT_PCM;
		info.data_ptr = (void *)addr;
		info.channels = 1;
		info.data_len = m_aSamples[nSfx].nSize;
		info.rate     = m_aSamples[nSfx].nFrequency;
		info.bits     = 16;
	
		if ( AIL_set_3D_sample_info(opened_samples[nChannel], &info) == 0 )
		{
			OutputDebugString(AIL_last_error());
			return FALSE;
		}
		
		return TRUE;
	}
#endif
}

#ifdef EXTERNAL_3D_SOUND
void
cSampleManager::SetChannelEmittingVolume(uint32 nChannel, uint32 nVolume)
{
	uint32 vol = nVolume;
	if ( vol > MAX_VOLUME ) vol = MAX_VOLUME;
	
	nChannelVolume[nChannel] = vol;
	
	// increase the volume for JB.MP3 and S4_BDBD.MP3
	if (   MusicManager.GetMusicMode()    == MUSICMODE_CUTSCENE
		&& MusicManager.GetNextTrack() != STREAMED_SOUND_NEWS_INTRO
		&& MusicManager.GetNextTrack() != STREAMED_SOUND_CUTSCENE_SAL4_BDBD )
	{
		nChannelVolume[nChannel] >>= 2;
	}

	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_volume(opened_samples[nChannel], m_nEffectsFadeVolume*nChannelVolume[nChannel]*m_nEffectsVolume >> 14);

}

void
cSampleManager::SetChannel3DPosition(uint32 nChannel, float fX, float fY, float fZ)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_position(opened_samples[nChannel], -fX, fY, fZ);
}

void
cSampleManager::SetChannel3DDistances(uint32 nChannel, float fMax, float fMin)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_distances(opened_samples[nChannel], fMax, fMin);
}
#endif

void
cSampleManager::SetChannelVolume(uint32 nChannel, uint32 nVolume)
{
	uint32 vol = nVolume;
	if ( vol > MAX_VOLUME ) vol = MAX_VOLUME;

#ifdef EXTERNAL_3D_SOUND
	switch ( nChannel )
	{
		case CHANNEL_POLICE_RADIO:
		{
#endif
			nChannelVolume[nChannel] = vol;
			
			// increase the volume for JB.MP3 and S4_BDBD.MP3
			if (   MusicManager.GetMusicMode()    == MUSICMODE_CUTSCENE
				&& MusicManager.GetNextTrack() != STREAMED_SOUND_NEWS_INTRO
				&& MusicManager.GetNextTrack() != STREAMED_SOUND_CUTSCENE_SAL4_BDBD )
			{
				nChannelVolume[nChannel] >>= 2;
			}

			if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			{
				AIL_set_sample_volume(opened_2dsamples[nChannel - MAXCHANNELS],
						m_nEffectsFadeVolume*vol*m_nEffectsVolume >> 14);
			}

#ifdef EXTERNAL_3D_SOUND
			break;
		}
	}
#endif
}

void
cSampleManager::SetChannelPan(uint32 nChannel, uint32 nPan)
{
#ifdef EXTERNAL_3D_SOUND
	switch ( nChannel )
	{
		case CHANNEL_POLICE_RADIO:
		{
#endif
#if !defined(FIX_BUGS) && defined(EXTERNAL_3D_SOUND)
			if ( opened_samples[nChannel - MAXCHANNELS] ) // BUG
#else
			if ( opened_2dsamples[nChannel - MAXCHANNELS] )
#endif
				AIL_set_sample_pan(opened_2dsamples[nChannel - MAXCHANNELS], nPan);

#ifdef EXTERNAL_3D_SOUND
			break;
		}
	}
#endif
}

void
cSampleManager::SetChannelFrequency(uint32 nChannel, uint32 nFreq)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);

	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_set_sample_playback_rate(opened_2dsamples[nChannel - MAXCHANNELS], nFreq);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		if ( opened_samples[nChannel] )
			AIL_set_3D_sample_playback_rate(opened_samples[nChannel], nFreq);
	}
#endif
}

void
cSampleManager::SetChannelLoopPoints(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_set_sample_loop_block(opened_2dsamples[nChannel - MAXCHANNELS], nLoopStart, nLoopEnd);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		if ( opened_samples[nChannel] )
			AIL_set_3D_sample_loop_block(opened_samples[nChannel], nLoopStart, nLoopEnd);
	}
#endif
}

void
cSampleManager::SetChannelLoopCount(uint32 nChannel, uint32 nLoopCount)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_set_sample_loop_count(opened_2dsamples[nChannel - MAXCHANNELS], nLoopCount);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		if ( opened_samples[nChannel] )
			AIL_set_3D_sample_loop_count(opened_samples[nChannel], nLoopCount);
	}
#endif
}

bool8
cSampleManager::GetChannelUsedFlag(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			return AIL_sample_status(opened_2dsamples[nChannel - MAXCHANNELS]) == SMP_PLAYING;
		else
			return FALSE;
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		if ( opened_samples[nChannel] )
			return AIL_3D_sample_status(opened_samples[nChannel]) == SMP_PLAYING;
		else
			return FALSE;
	}
#endif
	
}

void
cSampleManager::StartChannel(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);

	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_start_sample(opened_2dsamples[nChannel - MAXCHANNELS]);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		if ( opened_samples[nChannel] )
			AIL_start_3D_sample(opened_samples[nChannel]);
	}
#endif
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

void
cSampleManager::StopChannel(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_end_sample(opened_2dsamples[nChannel - MAXCHANNELS]);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		StopSample3D(nChannel);
	}
#endif
}

#endif
