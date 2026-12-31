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
static void
FindRatioWithoutWidth(float normz, float &fRatio)
{
	if ( normz == 0.0f )
		fRatio = 0.3f;
	else
		fRatio = 0.5f;
}

struct tNearWalls
{
	float normx;
	float normy;
	float normz;
};

static float
GetReverbRatio(const tNearWalls &walls)
{
	float fRatio;
	
	if ( walls.normy == 0.0f )
	{
		if ( walls.normx == 0.0f )
		{
			FindRatioWithoutWidth(walls.normz, fRatio);
		}
		else
		{
			fRatio = 0.3f;
		}
	}
	else if ( walls.normx == 0.0f )
	{
		FindRatioWithoutWidth(walls.normz, fRatio);
	}
	else if ( walls.normz == 0.0f )
		fRatio = 0.3f;
	else
		fRatio = (walls.normy+walls.normx+walls.normz) / 3.0f;
	
	return fRatio;
}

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

static float
GetReverbRatioOfPlace(float x, float y, float z)
{
	float normy = norm(y, 5.0f, 40.0f);
	float normx = norm(x, 5.0f, 40.0f);
	float normz = norm(z, 5.0f, 40.0f);

	float fRatio;
	
	fRatio = GetReverbRatio({ normx, normy, normz });
	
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
SetReverbIf3D(uint32 nChannel, bool8 b2d, float fLevel)
{
	if ( !b2d )
		AIL_set_3D_sample_effects_level(opened_samples[nChannel], fLevel);
}

static void
SetReverbOfChannel(uint32 nChannel, bool8 nReverbFlag, bool8 b2d)
{
	if ( nReverbFlag != FALSE )
	{
		SetReverbIf3D(nChannel, b2d, _fEffectsLevel);
	}
	else
	{
		SetReverbIf3D(nChannel, b2d, 0.0f);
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
#endif
