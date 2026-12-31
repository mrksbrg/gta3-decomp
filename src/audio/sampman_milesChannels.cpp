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
static bool8
IsPoliceRadioChannel(uint32 nChannel)
{
	return nChannel == CHANNEL_POLICE_RADIO;
}
#endif

static bool8
FindAddressOfPedSample(uint32 nSfx, int32 &addr)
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
	return TRUE;
}

bool8
cSampleManager::FindAddressOfSample(uint32 nSfx, uint8 nBank, int32 &addr)
{
	if ( nSfx < SAMPLEBANK_MAX )
	{
		if ( !IsSampleBankLoaded(nBank) )
			return FALSE;
		
		addr = nSampleBankMemoryStartAddress[nBank] + m_aSamples[nSfx].nOffset - m_aSamples[BankStartOffset[nBank]].nOffset;
		
		return TRUE;
	}
	
	if ( !FindAddressOfPedSample(nSfx, addr) )
		return FALSE;
	
	return TRUE;
}

static bool8
Initialise2DChannel(uint32 nChannel, tSample &sample, int32 addr)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
	{
		AIL_set_sample_address(opened_2dsamples[nChannel - MAXCHANNELS], (void *)addr, sample.nSize);
		return TRUE;
	}
	else
		return FALSE;
}

#ifdef EXTERNAL_3D_SOUND
static bool8
Initialise3DChannel(uint32 nChannel, tSample &sample, int32 addr)
{
	AILSOUNDINFO info;
	
	info.format   = WAVE_FORMAT_PCM;
	info.data_ptr = (void *)addr;
	info.channels = 1;
	info.data_len = sample.nSize;
	info.rate     = sample.nFrequency;
	info.bits     = 16;

	if ( AIL_set_3D_sample_info(opened_samples[nChannel], &info) == 0 )
	{
		OutputDebugString(AIL_last_error());
		return FALSE;
	}
	
	return TRUE;
}
#endif

bool8
cSampleManager::InitialiseChannel(uint32 nChannel, uint32 nSfx, uint8 nBank)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
#endif
	
	int32 addr;
	
	if ( !FindAddressOfSample(nSfx, nBank, addr) )
		return FALSE;

#ifdef EXTERNAL_3D_SOUND
	if ( b2d )
	{
#endif
		return Initialise2DChannel(nChannel, m_aSamples[nSfx], addr);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		return Initialise3DChannel(nChannel, m_aSamples[nSfx], addr);
	}
#endif
}
#endif
