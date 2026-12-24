#include "common.h"

#ifdef AUDIO_OAL
#include "eax.h"
#include "eax-util.h"

#ifdef _WIN32
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/alext.h>
#include <AL/efx.h>
#endif

#include "sampman.h"

#include "oal/oal_utils.h"
#include "oal/channel.h"

#include "AudioManager.h"

extern int           usingEAX;
extern int           usingEAX3;
extern float        _fPrevEaxRatioDestination;
extern bool         _usingEFX;
extern float        _fEffectsLevel;
extern ALuint       ALEffect;
extern ALuint       ALEffectSlot;

extern CChannel aChannel[NUM_CHANNELS];

extern EAXLISTENERPROPERTIES StartEAX3;
extern EAXLISTENERPROPERTIES FinishEAX3;
extern EAXLISTENERPROPERTIES EAX3Params;

extern bool IsFXSupported();
extern void EAX_SetAll(const EAXLISTENERPROPERTIES *allparameters);

static void
SetEffectsLevel(float fRatio)
{
	if ( _usingEFX )
		_fEffectsLevel = (1.0f - fRatio) * 0.4f;
	else
		_fEffectsLevel = (1.0f - fRatio) * 0.7f;
}

static void
BlendReverb(float fRatio)
{
	if ( EAX3ListenerInterpolate(&StartEAX3, &FinishEAX3, fRatio, &EAX3Params, false) )
	{
		EAX_SetAll(&EAX3Params);
	
		/*
		if ( IsFXSupported() )
		{
			alAuxiliaryEffectSloti(ALEffectSlot, AL_EFFECTSLOT_EFFECT, ALEffect);
	
			for ( int32 i = 0; i < MAXCHANNELS; i++ )
				aChannel[i].UpdateReverb(ALEffectSlot);
		}
		*/
	
		_fEffectsLevel = 1.0f - fRatio * 0.5f;
	}
}

static float
FindReverbRatio(float x, float y, float z)
{
	float normy = norm(y, 5.0f, 40.0f);
	float normx = norm(x, 5.0f, 40.0f);
	float normz = norm(z, 5.0f, 40.0f);
	
	#define ZR(v, a, b) (((v)==0)?(a):(b))
	#define CALCRATIO(x,y,z,min,max,val) (ZR(y, ZR(x, ZR(z, min, max), min), ZR(x, ZR(z, min, max), ZR(z, min, val))))
	
	float fRatio = CALCRATIO(normx, normy, normz, 0.3f, 0.5f, (normy+normx+normz)/3.0f);
	
	#undef CALCRATIO
	#undef ZR
	
	fRatio = Clamp(fRatio, usingEAX3==1 ? 0.0f : 0.30f, 1.0f);

	return fRatio;
}

bool8 cSampleManager::UpdateReverb(void)
{
	if ( !usingEAX && !_usingEFX )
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
	
	float fRatio = FindReverbRatio(x, y, z);
	
	if ( fRatio == _fPrevEaxRatioDestination )
		return FALSE;
	
#ifdef JUICY_OAL
	if ( usingEAX3 || _usingEFX )
#else
	if ( usingEAX3 )
#endif
	{
		BlendReverb(fRatio);
	}
	else
	{
		SetEffectsLevel(fRatio);
	}

	_fPrevEaxRatioDestination = fRatio;
	
	return TRUE;
}

void
cSampleManager::SetChannelReverbFlag(uint32 nChannel, bool8 nReverbFlag)
{
	ASSERT( nChannel < NUM_CHANNELS );
	
	if ( usingEAX || _usingEFX )
	{
		if ( IsFXSupported() )
		{
			alAuxiliaryEffectSloti(ALEffectSlot, AL_EFFECTSLOT_EFFECT, ALEffect);
			
			if ( nReverbFlag != FALSE )
				aChannel[nChannel].SetReverbMix(ALEffectSlot, _fEffectsLevel);
			else
				aChannel[nChannel].SetReverbMix(ALEffectSlot, 0.0f);
		}
	}
}
#endif
