//#define JUICY_OAL

#ifdef AUDIO_OAL
#include <time.h>

#include "eax.h"
#include "eax-util.h"

#ifdef _WIN32
#include <io.h>
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/alext.h>
#include <AL/efx.h>
#include <AL/efx-presets.h>

// for user MP3s
#include <direct.h>
#include <shlobj.h>
#include <shlguid.h>
#else
#define _getcwd getcwd
#endif

#if defined _MSC_VER && !defined CMAKE_NO_AUTOLINK
#pragma comment( lib, "OpenAL32.lib" )
#endif

#include "common.h"
#include "crossplatform.h"

#include "sampman.h"

#include "oal/oal_utils.h"
#include "oal/aldlist.h"
#include "oal/channel.h"

#include <utility>
#ifdef MULTITHREADED_AUDIO
#include <mutex>
#include <queue>
#include <condition_variable>
#endif
#include "oal/stream.h"

#include "AudioManager.h"
#include "MusicManager.h"
#include "Frontend.h"
#include "Timer.h"
#include "harness.h"
#ifdef AUDIO_OAL_USE_OPUS
#include <opusfile.h>
#endif
#include "SampleMp3.h"

//TODO: fix eax3 reverb

cSampleManager SampleManager;
bool8 _bSampmanInitialised = FALSE;

uint32 BankStartOffset[MAX_SFX_BANKS];

int           prevprovider=-1;
int           curprovider=-1;
int           usingEAX=0;
int           usingEAX3=0;
//int         speaker_type=0;
ALCdevice    *ALDevice = NULL;
ALCcontext   *ALContext = NULL;
unsigned int _maxSamples;
float        _fPrevEaxRatioDestination;
bool         _effectsSupported = false;
bool         _usingEFX;
float        _fEffectsLevel;
ALuint       ALEffect = AL_EFFECT_NULL;
ALuint       ALEffectSlot = AL_EFFECTSLOT_NULL;
int defaultProvider;


char SampleBankDescFilename[] = "audio/sfx.SDT";
char SampleBankDataFilename[] = "audio/sfx.RAW";

FILE *fpSampleDescHandle;
#ifdef OPUS_SFX
OggOpusFile *fpSampleDataHandle;
#else
FILE *fpSampleDataHandle;
#endif
int8  gBankLoaded                  [MAX_SFX_BANKS];
int32 nSampleBankDiscStartOffset   [MAX_SFX_BANKS];
int32 nSampleBankSize              [MAX_SFX_BANKS];
uintptr nSampleBankMemoryStartAddress[MAX_SFX_BANKS];
int32 _nSampleDataEndOffset;

int32 nPedSlotSfx    [MAX_PEDSFX];
int32 nPedSlotSfxAddr[MAX_PEDSFX];
uint8 nCurrentPedSlot;

CChannel aChannel[NUM_CHANNELS];
uint8 nChannelVolume[NUM_CHANNELS];

uint32 nStreamLength[TOTAL_STREAMED_SOUNDS];

#ifdef REPLAY_HARNESS
// Harness mode: whether a stream or a sample channel is still playing is
// decided by game time and the file length, not by the sound card, so mission script
// waits on audio give the same result on every run. Real playback is unchanged.
static uint8 harnessStreamFile[MAX_STREAMS];
static bool harnessStreamPlaying[MAX_STREAMS];
static uint32 harnessStreamEnd[MAX_STREAMS];
static uint32 harnessChanSfx[NUM_CHANNELS];
static uint32 harnessChanFreq[NUM_CHANNELS];
static uint32 harnessChanLoops[NUM_CHANNELS];
static bool harnessChanPlaying[NUM_CHANNELS];
static uint32 harnessChanEnd[NUM_CHANNELS];

static void
HarnessStartStream(uint8 nStream, uint8 nFile, uint32 nPos)
{
	uint32 len = nFile < TOTAL_STREAMED_SOUNDS ? nStreamLength[nFile] : 0;
	harnessStreamPlaying[nStream] = true;
	harnessStreamEnd[nStream] = CTimer::GetTimeInMilliseconds() + (len > nPos ? len - nPos : 0);
}

static bool
HarnessStillPlaying(bool playing, uint32 end)
{
	return playing && (int32)(end - CTimer::GetTimeInMilliseconds()) > 0;
}
#endif
ALuint ALStreamSources[MAX_STREAMS][2];
ALuint ALStreamBuffers[MAX_STREAMS][NUM_STREAMBUFFERS];

uint32 nNumMP3s;
tMP3Entry* _pMP3List;
char _mp3DirectoryPath[MAX_PATH]; 
CStream    *aStream[MAX_STREAMS];
uint8      nStreamPan   [MAX_STREAMS];
uint8      nStreamVolume[MAX_STREAMS];
uint32 _CurMP3Index;
int32 _CurMP3Pos;
bool8 _bIsMp3Active;
///////////////////////////////////////////////////////////////
//	Env		Size	Diffus	Room	RoomHF	RoomLF	DecTm	DcHF	DcLF	Refl	RefDel	Ref Pan				Revb	RevDel		Rev Pan				EchTm	EchDp	ModTm	ModDp	AirAbs	HFRef		LFRef	RRlOff	FLAGS
EAXLISTENERPROPERTIES StartEAX3 =
	{26,	1.7f,	0.8f,	-1000,	-1000,	-100,	4.42f,	0.14f,	1.00f,	429,	0.014f,	0.00f,0.00f,0.00f,	1023,	0.021f,		0.00f,0.00f,0.00f,	0.250f,	0.000f,	0.250f,	0.000f,	-5.0f,	2727.1f,	250.0f,	0.00f,	0x3f };

EAXLISTENERPROPERTIES FinishEAX3 =
	{26,	100.0f,	1.0f,	0,		-1000,	-2200,	20.0f,	1.39f,	1.00f,	1000,	0.069f,	0.00f,0.00f,0.00f,	400,	0.100f,		0.00f,0.00f,0.00f,	0.250f,	1.000f,	3.982f,	0.000f,	-18.0f,	3530.8f,	417.9f,	6.70f,	0x3f };

EAXLISTENERPROPERTIES EAX3Params;


static bool8
IsThisTrackAt16KHz(uint32 track)
{
	return track == STREAMED_SOUND_RADIO_CHAT;
}

static tMP3Entry *
_GetMP3EntryByIndex(uint32 idx)
{
	uint32 n = ( idx < nNumMP3s ) ? idx : 0;
	
	if ( _pMP3List != NULL )
	{
		tMP3Entry *e = _pMP3List;
		
		for ( uint32 i = 0; i < n; i++ )
			e = e->pNext;
		
		return e;
			
	}
	
	return NULL;
}

static inline bool8
_GetMP3PosFromStreamPos(uint32 *pPosition, tMP3Entry **pEntry)
{
	_CurMP3Index = 0;
	
	for ( *pEntry = _pMP3List; *pEntry != NULL; *pEntry = (*pEntry)->pNext )
	{
		if (   *pPosition >= (*pEntry)->nTrackStreamPos
			&& *pPosition <  (*pEntry)->nTrackLength + (*pEntry)->nTrackStreamPos )
		{
			*pPosition -= (*pEntry)->nTrackStreamPos;
			_CurMP3Pos = *pPosition;
			
			return TRUE;
		}
		
		_CurMP3Index++;
	}
				
	*pPosition = 0;
	*pEntry = _pMP3List;
	_CurMP3Pos = 0;
	_CurMP3Index = 0;
	
	return FALSE;
}

bool8
cSampleManager::IsMP3RadioChannelAvailable(void)
{
	return nNumMP3s != 0;
}


void cSampleManager::ReleaseDigitalHandle(void)
{
	// TODO? alcSuspendContext
}

void cSampleManager::ReacquireDigitalHandle(void)
{
	// TODO? alcProcessContext
}

bool8 cSampleManager::CheckForAnAudioFileOnCD(void)
{
	return TRUE;
}

char cSampleManager::GetCDAudioDriveLetter(void)
{
	return '\0';
}

void
cSampleManager::UpdateEffectsVolume(void)
{
	if (!_bSampmanInitialised)
		return;

	for ( int32 i = 0; i < NUM_CHANNELS; i++ )
	{
		if ( GetChannelUsedFlag(i) )
		{
			if ( nChannelVolume[i] != 0 )
				aChannel[i].SetVolume(m_nEffectsFadeVolume*nChannelVolume[i]*m_nEffectsVolume >> 14);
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
cSampleManager::SetMonoMode(uint8 nMode)
{
	m_nMonoMode = nMode;
}

static int32
FindPedSlot(int32 i)
{
	int32 slot = nCurrentPedSlot - i - 1;
#ifdef FIX_BUGS
	if (slot < 0)
		slot += ARRAY_SIZE(nPedSlotSfx);
#endif
	return slot;
}

static bool
IsPedSampleMissing(uint32 nSfx, uintptr &addr)
{
	int32 i;
	for ( i = 0; i < _TODOCONST(3); i++ )
	{
		int32 slot = FindPedSlot(i);
		if ( nSfx == nPedSlotSfx[slot] )
		{
			addr = (nSampleBankMemoryStartAddress[SFX_BANK_PED_COMMENTS] + PED_BLOCKSIZE * slot);
			break;
		}
	}

	if (i == _TODOCONST(3))
		return true;
	return false;
}

bool8
cSampleManager::InitialiseChannel(uint32 nChannel, uint32 nSfx, uint8 nBank)
{
	ASSERT( nChannel < NUM_CHANNELS );
	
#ifdef REPLAY_HARNESS
	harnessChanSfx[nChannel] = nSfx;
	harnessChanFreq[nChannel] = 0;
	harnessChanLoops[nChannel] = 1;
#endif
	uintptr addr;
	
	if ( nSfx < SAMPLEBANK_MAX )
	{
		if ( !IsSampleBankLoaded(nBank) )
			return FALSE;
		
		addr = nSampleBankMemoryStartAddress[nBank] + m_aSamples[nSfx].nOffset - m_aSamples[BankStartOffset[nBank]].nOffset;
	}
	else if ( IsPedSampleMissing(nSfx, addr) )
		return FALSE;
	
	if ( GetChannelUsedFlag(nChannel) )
	{
		TRACE("Stopping channel %d - really!!!", nChannel);
		StopChannel(nChannel);
	}
	
	aChannel[nChannel].Reset();
	if ( aChannel[nChannel].HasSource() )
	{	
		aChannel[nChannel].SetSampleData   ((void*)addr, m_aSamples[nSfx].nSize, m_aSamples[nSfx].nFrequency);
		aChannel[nChannel].SetLoopPoints   (0, -1);
		aChannel[nChannel].SetPitch        (1.0f);
		return TRUE;
	}
	
	return FALSE;
}

static bool
IsVolumeLoweredByCutscene(void)
{
	return MusicManager.GetMusicMode()    == MUSICMODE_CUTSCENE
		&& MusicManager.GetNextTrack() != STREAMED_SOUND_NEWS_INTRO
		&& MusicManager.GetNextTrack() != STREAMED_SOUND_CUTSCENE_SAL4_BDBD;
}

void
cSampleManager::SetChannelEmittingVolume(uint32 nChannel, uint32 nVolume)
{
	ASSERT( nChannel < MAXCHANNELS );
	
	uint32 vol = nVolume;
	if ( vol > MAX_VOLUME ) vol = MAX_VOLUME;
	
	nChannelVolume[nChannel] = vol;
	
	// reduce channel volume when JB.MP3 or S4_BDBD.MP3 playing
	if ( IsVolumeLoweredByCutscene() )
	{
		nChannelVolume[nChannel] = vol / 4;
	}

	// no idea, does this one looks like a bug or it's SetChannelVolume ?
	aChannel[nChannel].SetVolume(m_nEffectsFadeVolume*nChannelVolume[nChannel]*m_nEffectsVolume >> 14);
}

void
cSampleManager::SetChannel3DPosition(uint32 nChannel, float fX, float fY, float fZ)
{
	ASSERT( nChannel < MAXCHANNELS );
	
	aChannel[nChannel].SetPosition(-fX, fY, fZ);
}

void
cSampleManager::SetChannel3DDistances(uint32 nChannel, float fMax, float fMin)
{
	ASSERT( nChannel < MAXCHANNELS );
	aChannel[nChannel].SetDistances(fMax, fMin);
}

static bool
IsQuietCutscene()
{
	return MusicManager.GetMusicMode()    == MUSICMODE_CUTSCENE
		&& MusicManager.GetNextTrack() != STREAMED_SOUND_NEWS_INTRO
		&& MusicManager.GetNextTrack() != STREAMED_SOUND_CUTSCENE_SAL4_BDBD;
}

void
cSampleManager::SetChannelVolume(uint32 nChannel, uint32 nVolume)
{
	ASSERT( nChannel >= MAXCHANNELS );
	ASSERT( nChannel < NUM_CHANNELS );
	
	if ( nChannel == CHANNEL_POLICE_RADIO )
	{
		uint32 vol = nVolume;
		if ( vol > MAX_VOLUME ) vol = MAX_VOLUME;
		
		nChannelVolume[nChannel] = vol;
		
		// reduce the volume for JB.MP3 and S4_BDBD.MP3
		if ( IsQuietCutscene() )
		{
			nChannelVolume[nChannel] = vol / 4;
		}
			
		aChannel[nChannel].SetVolume(m_nEffectsFadeVolume*vol*m_nEffectsVolume >> 14);
	}
}

void
cSampleManager::SetChannelPan(uint32 nChannel, uint32 nPan)
{
	ASSERT( nChannel >= MAXCHANNELS );
	ASSERT( nChannel < NUM_CHANNELS );
	
	if ( nChannel == CHANNEL_POLICE_RADIO )
	{
		aChannel[nChannel].SetPan(nPan);
	}
}

void
cSampleManager::SetChannelFrequency(uint32 nChannel, uint32 nFreq)
{
	ASSERT( nChannel < NUM_CHANNELS );
	
	aChannel[nChannel].SetCurrentFreq(nFreq);
#ifdef REPLAY_HARNESS
	if ( nFreq != 0 && !harnessChanPlaying[nChannel] )
		harnessChanFreq[nChannel] = nFreq; // the rate at start decides the emulated length
#endif
}

void
cSampleManager::SetChannelLoopPoints(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
	ASSERT( nChannel < NUM_CHANNELS );
	
	aChannel[nChannel].SetLoopPoints(nLoopStart / (DIGITALBITS / 8), nLoopEnd / (DIGITALBITS / 8));
}

void
cSampleManager::SetChannelLoopCount(uint32 nChannel, uint32 nLoopCount)
{
	ASSERT( nChannel < NUM_CHANNELS );
	
	aChannel[nChannel].SetLoopCount(nLoopCount);
#ifdef REPLAY_HARNESS
	harnessChanLoops[nChannel] = nLoopCount;
#endif
}

bool8
cSampleManager::GetChannelUsedFlag(uint32 nChannel)
{
	ASSERT( nChannel < NUM_CHANNELS );
	
#ifdef REPLAY_HARNESS
	if ( CHarness::IsActive() )
	{
		if ( harnessChanPlaying[nChannel] && harnessChanLoops[nChannel] == 0 )
			return TRUE; // loops until stopped
		return HarnessStillPlaying(harnessChanPlaying[nChannel], harnessChanEnd[nChannel]);
	}
#endif
	return aChannel[nChannel].IsUsed();
}

void
cSampleManager::StartChannel(uint32 nChannel)
{
	ASSERT( nChannel < NUM_CHANNELS );
	
	aChannel[nChannel].Start();
#ifdef REPLAY_HARNESS
	if ( harnessChanSfx[nChannel] < TOTAL_AUDIO_SAMPLES )
	{
		uint32 sfx = harnessChanSfx[nChannel];
		uint32 freq = harnessChanFreq[nChannel] ? harnessChanFreq[nChannel] : GetSampleBaseFrequency(sfx);
		uint32 loops = harnessChanLoops[nChannel] ? harnessChanLoops[nChannel] : 1;
		harnessChanPlaying[nChannel] = true;
		harnessChanEnd[nChannel] = CTimer::GetTimeInMilliseconds() + (freq ? (uint32)((uint64)GetSampleLength(sfx) * 1000 * loops / freq) : 0);
	}
#endif
}

void
cSampleManager::StopChannel(uint32 nChannel)
{
	ASSERT( nChannel < NUM_CHANNELS );
	
	aChannel[nChannel].Stop();
#ifdef REPLAY_HARNESS
	harnessChanPlaying[nChannel] = false;
#endif
}

void
cSampleManager::PreloadStreamedFile(uint8 nFile, uint8 nStream)
{
	ASSERT( nStream < MAX_STREAMS );
#ifdef REPLAY_HARNESS
	harnessStreamFile[nStream] = nFile;
	harnessStreamPlaying[nStream] = false;
#endif

	if ( nFile < TOTAL_STREAMED_SOUNDS )
	{
		CStream *stream = aStream[nStream];

		stream->Close();

#ifdef PS2_AUDIO_PATHS
		if(!stream->Open(PS2StreamedNameTable[nFile], IsThisTrackAt16KHz(nFile) ? 16000 : 32000))
#endif
			stream->Open(StreamedNameTable[nFile], IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
		if ( !stream->Setup() )
		{
			stream->Close();
		}
	}
}

void
cSampleManager::PauseStream(bool8 nPauseFlag, uint8 nStream)
{
	ASSERT( nStream < MAX_STREAMS );
	
	CStream *stream = aStream[nStream];
	
	if ( stream->IsOpened() )
	{
		stream->SetPause(nPauseFlag != FALSE);
	}
}

void
cSampleManager::StartPreloadedStreamedFile(uint8 nStream)
{
	ASSERT( nStream < MAX_STREAMS );
	
	CStream *stream = aStream[nStream];
	
	if ( stream->IsOpened() )
	{
		stream->Start();
	}
#ifdef REPLAY_HARNESS
	HarnessStartStream(nStream, harnessStreamFile[nStream], 0);
#endif
}

static void
OpenSong(tMP3Entry *mp3, uint8 nFile, uint8 nStream, char *filename)
{
	if (mp3->pLinkPath != NULL)
		aStream[nStream]->Open(mp3->pLinkPath, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	else {
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, mp3->aFilename);
		aStream[nStream]->Open(filename, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	}
}

static void
OpenPreviousSong(tMP3Entry *e, uint8 nFile, uint8 nStream, char *filename)
{
	if (e->pLinkPath != NULL)
		aStream[nStream]->Open(e->pLinkPath, IsThisTrackAt16KHz(nFile) ? 16000 : 32000);
	else {
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, e->aFilename);

		aStream[nStream]->Open(filename);
	}
}

static void
StartStreamAt(uint8 nStream, uint32 position)
{
	if (position != 0)
		aStream[nStream]->SetPosMS(position);

	aStream[nStream]->Start();

	_bIsMp3Active = TRUE;
}

static void
StartFromPosition(CStream *stream, uint32 position)
{
	if (position != 0)
		stream->SetPosMS(position);

	stream->Start();
}

static void
MoveToNextMP3()
{
	if(++_CurMP3Index >= nNumMP3s) _CurMP3Index = 0;

	_CurMP3Pos = 0;
}

static bool
IsMp3PlayerJustStarted(uint32 i)
{
	return !_bIsMp3Active && i == 0;
}

static bool
HasNoSongAtPosition(uint32 &position, tMP3Entry *&e)
{
	return !_GetMP3PosFromStreamPos(&position, &e) && !e;
}

static bool8
OpenAndStartFromPosition(uint8 nFile, uint8 nStream, uint32 position)
{
	CStream *stream = aStream[nStream];
#ifdef PS2_AUDIO_PATHS
	if(!stream->Open(PS2StreamedNameTable[nFile], IsThisTrackAt16KHz(nFile) ? 16000 : 32000))
#endif
		stream->Open(StreamedNameTable[nFile], IsThisTrackAt16KHz(nFile) ? 16000 : 32000);

	if (stream->Setup()) {
		StartFromPosition(stream, position);


		return TRUE;
	} else {
		stream->Close();
	}
	return FALSE;
}

static bool
ResumeSong(uint8 nStream, uint32 position)
{
	if (aStream[nStream]->Setup()) {
		StartStreamAt(nStream, position);
		return true;
	} else {
		aStream[nStream]->Close();
	}
	return false;
}

static bool
PlaySongFromStart(uint8 nStream)
{
	if (aStream[nStream]->Setup()) {
		aStream[nStream]->Start();
#ifdef FIX_BUGS
		_bIsMp3Active = TRUE;
#endif
		return true;
	} else {
		aStream[nStream]->Close();
	}
	return false;
}

static bool
FindNextMP3(tMP3Entry *&mp3)
{
	MoveToNextMP3();

	mp3 = _GetMP3EntryByIndex(_CurMP3Index);
	if ( !mp3 )
	{
		mp3 = _pMP3List;
		if ( !_pMP3List )
			return false;
	}
	return true;
}

// What comes of a try to play a song
enum eSongResult
{
	SONG_PLAYS,
	SONG_FAILS,
	NO_SONG_LEFT,
};

// Try to continue from previous song, if already started
static eSongResult
TryPreviousSong(uint32 nPos, uint8 nStream, uint32 &position, uint8 &nFile)
{
	char filename[MAX_PATH];

	if ( nPos > nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] )
		position = 0;
	tMP3Entry *e = _pMP3List;

	if(HasNoSongAtPosition(position, e)) {
		nFile = 0;
		return NO_SONG_LEFT;
	}
	OpenPreviousSong(e, nFile, nStream, filename);

	return ResumeSong(nStream, position) ? SONG_PLAYS : SONG_FAILS;
}

static eSongResult
TryNextSong(uint8 nStream, uint8 &nFile)
{
	char filename[MAX_PATH];
	tMP3Entry *mp3;

	if ( !FindNextMP3(mp3) )
	{
		nFile = 0;
		_bIsMp3Active = FALSE;
		return NO_SONG_LEFT;
	}
	OpenSong(mp3, nFile, nStream, filename);

	return PlaySongFromStart(nStream) ? SONG_PLAYS : SONG_FAILS;
}

static bool
PlayMP3s(uint32 nPos, uint8 nStream, uint32 &position, uint8 &nFile)
{
	uint32 i = 0;

	do
	{
		// Switched to MP3 player just now
		eSongResult result = IsMp3PlayerJustStarted(i) ?
			TryPreviousSong(nPos, nStream, position, nFile) :
			TryNextSong(nStream, nFile);
		if ( result != SONG_FAILS )
			return result == SONG_PLAYS;
		// start playing from another song
		_bIsMp3Active = FALSE;
	}
	while ( ++i < nNumMP3s );
	position = 0;
	nFile = 0;
	return false;
}

bool8
cSampleManager::StartStreamedFile(uint8 nFile, uint32 nPos, uint8 nStream)
{
	uint32 position = nPos;

	if ( nFile >= TOTAL_STREAMED_SOUNDS )
		return FALSE;

#ifdef REPLAY_HARNESS
	harnessStreamFile[nStream] = nFile;
	HarnessStartStream(nStream, nFile, nPos);
#endif

	aStream[nStream]->Close();

	if ( nFile == STREAMED_SOUND_RADIO_MP3_PLAYER )
	{
		if (PlayMP3s(nPos, nStream, position, nFile))
			return TRUE;
	}
	return OpenAndStartFromPosition(nFile, nStream, position);
}

void
cSampleManager::StopStreamedFile(uint8 nStream)
{
	ASSERT( nStream < MAX_STREAMS );

	CStream *stream = aStream[nStream];
	
	stream->Close();

	if ( nStream == 0 )
		_bIsMp3Active = FALSE;
#ifdef REPLAY_HARNESS
	harnessStreamPlaying[nStream] = false;
#endif
}

int32
cSampleManager::GetStreamedFilePosition(uint8 nStream)
{
	ASSERT( nStream < MAX_STREAMS );
	
	CStream *stream = aStream[nStream];
	
	if ( stream->IsOpened() )
	{
		if ( _bIsMp3Active )
		{
			tMP3Entry *mp3 = _GetMP3EntryByIndex(_CurMP3Index);
			
			if ( mp3 != NULL )
			{
				return stream->GetPosMS() + mp3->nTrackStreamPos;
			}
			else
				return 0;
		}
		else
		{
			return stream->GetPosMS();
		}
	}
	
	return 0;
}

void
cSampleManager::SetStreamedVolumeAndPan(uint8 nVolume, uint8 nPan, uint8 nEffectFlag, uint8 nStream)
{
	ASSERT( nStream < MAX_STREAMS );
	
	if ( nVolume > MAX_VOLUME )
		nVolume = MAX_VOLUME;
	
	if ( nPan > MAX_VOLUME )
		nPan = MAX_VOLUME;
		
	nStreamVolume[nStream] = nVolume;
	nStreamPan   [nStream] = nPan;
	
	CStream *stream = aStream[nStream];
	
	if ( stream->IsOpened() )
	{
		if ( nEffectFlag )
			stream->SetVolume(m_nEffectsFadeVolume*nVolume*m_nEffectsVolume >> 14);
		else
			stream->SetVolume(m_nMusicFadeVolume*nVolume*m_nMusicVolume >> 14);
		
		stream->SetPan(nPan);
	}
}

int32
cSampleManager::GetStreamedFileLength(uint8 nStream)
{
	ASSERT( nStream < TOTAL_STREAMED_SOUNDS );

	return nStreamLength[nStream];
}

bool8
cSampleManager::IsStreamPlaying(uint8 nStream)
{
	ASSERT( nStream < MAX_STREAMS );
	
#ifdef REPLAY_HARNESS
	if ( CHarness::IsActive() )
		return HarnessStillPlaying(harnessStreamPlaying[nStream], harnessStreamEnd[nStream]);
#endif
	CStream *stream = aStream[nStream];
	
	if ( stream->IsOpened() )
	{
		if ( stream->IsPlaying() )
			return TRUE;
	}
	
	return FALSE;
}

static void
UpdateStreams()
{
	for ( int32 i = 0; i < MAX_STREAMS; i++ )
	{
		CStream *stream = aStream[i];
	
		if ( stream->IsOpened() )
			stream->Update();
	}
}

void
cSampleManager::Service(void)
{
	UpdateStreams();
	int refCount = CChannel::channelsThatNeedService;
	for ( int32 i = 0; refCount && i < NUM_CHANNELS; i++ )
	{
		if ( aChannel[i].Update() )
			refCount--;
	}
}
#endif
