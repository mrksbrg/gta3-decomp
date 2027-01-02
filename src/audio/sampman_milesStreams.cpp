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

extern uint32 nStreamLength[TOTAL_STREAMED_SOUNDS];
extern uint32 nNumMP3s;
extern tMP3Entry *_pMP3List;
extern char _mp3DirectoryPath[MAX_PATH];
extern HSTREAM mp3Stream[MAX_STREAMS];
extern int8 nStreamPan[MAX_STREAMS];
extern int8 nStreamVolume[MAX_STREAMS];
extern uint32 _CurMP3Index;
extern int32 _CurMP3Pos;
extern bool8 _bIsMp3Active;
extern HDIGDRIVER DIG;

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

static void
CloseStream(uint8 nStream)
{
	if ( mp3Stream[nStream] )
	{
		AIL_pause_stream(mp3Stream[nStream], 1);
		AIL_close_stream(mp3Stream[nStream]);
	}
}

void
cSampleManager::PreloadStreamedFile(uint8 nFile, uint8 nStream)
{
	if ( m_bInitialised  )
	{
		if ( nFile < TOTAL_STREAMED_SOUNDS )
		{
			CloseStream(nStream);
			
			char filepath[MAX_PATH];
#ifdef PS2_AUDIO_PATHS
			strcpy(filepath, m_szCDRomRootPath);
			strcat(filepath, PS2StreamedNameTable[nFile]);

			mp3Stream[nStream] = AIL_open_stream(DIG, filepath, 0);
			if ( !mp3Stream[nStream] )
#endif
			{
				strcpy(filepath, m_szCDRomRootPath);
				strcat(filepath, StreamedNameTable[nFile]);

				mp3Stream[nStream] = AIL_open_stream(DIG, filepath, 0);
			}
	
			if ( mp3Stream[nStream] )
			{
				AIL_set_stream_loop_count(mp3Stream[nStream], 1);
				AIL_service_stream(mp3Stream[nStream], 1);
			}
			else
				OutputDebugString(AIL_last_error());
		}
	}
}

void
cSampleManager::PauseStream(bool8 nPauseFlag, uint8 nStream)
{
	if ( m_bInitialised )
	{
		if ( mp3Stream[nStream] )
			AIL_pause_stream(mp3Stream[nStream], nPauseFlag != FALSE);
	}
}

void
cSampleManager::StartPreloadedStreamedFile(uint8 nStream)
{
	if ( m_bInitialised )
	{
		if ( mp3Stream[nStream] )
			AIL_start_stream(mp3Stream[nStream]);
	}
}

static void
OpenMP3(char *filename, tMP3Entry *mp3, uint8 nStream)
{
	if ( mp3->pLinkPath != NULL )
		mp3Stream[nStream] = AIL_open_stream(DIG, mp3->pLinkPath, 0);
	else
	{
		strcpy(filename, _mp3DirectoryPath);
		strcat(filename, mp3->aFilename);

		mp3Stream[nStream] = AIL_open_stream(DIG, filename, 0);
	}
}

static void
GoToNextMP3(void)
{
	if(++_CurMP3Index >= nNumMP3s) _CurMP3Index = 0;

	_CurMP3Pos = 0;
}

static void
PlayStreamOnce(uint8 nStream, uint32 position)
{
	AIL_set_stream_loop_count(mp3Stream[nStream], 1);
	AIL_set_stream_ms_position(mp3Stream[nStream], position);
	AIL_pause_stream(mp3Stream[nStream], 0);
}

static void
OpenStreamedFile(char *filename, const char *rootPath, uint8 nFile, uint8 nStream)
{
#ifdef PS2_AUDIO_PATHS
	strcpy(filename, rootPath);
	strcat(filename, PS2StreamedNameTable[nFile]);

	mp3Stream[nStream] = AIL_open_stream(DIG, filename, 0);
	if ( !mp3Stream[nStream] )
#endif
	{
		strcpy(filename, rootPath);
		strcat(filename, StreamedNameTable[nFile]);

		mp3Stream[nStream] = AIL_open_stream(DIG, filename, 0);
	}
}

static bool8
PlayIfOpened(uint8 nStream, uint32 position)
{
	if ( mp3Stream[nStream] )
	{
		PlayStreamOnce(nStream, position);
		return TRUE;
	}
	return FALSE;
}

static bool8
ResumeMP3(char *filename, tMP3Entry *e, uint8 nStream, uint32 position)
{
	OpenMP3(filename, e, nStream);
						
	if ( mp3Stream[nStream] ) {
		PlayStreamOnce(nStream, position);
		
		_bIsMp3Active = TRUE;

		return TRUE;
	}
	return FALSE;
}

static bool8
PlayMP3FromStart(char *filename, tMP3Entry *mp3, uint8 nStream)
{
	OpenMP3(filename, mp3, nStream);

	if(mp3Stream[nStream]) {
		PlayStreamOnce(nStream, 0);
#ifdef FIX_BUGS
		_bIsMp3Active = TRUE;
#endif
		return TRUE;
	}
	return FALSE;
}

static bool8
FindNextMP3(tMP3Entry *&mp3)
{
	GoToNextMP3();

	mp3 = _GetMP3EntryByIndex(_CurMP3Index);
	if ( !mp3 )
	{
		mp3 = _pMP3List;
		if ( !_pMP3List )
			return FALSE;
	}
	return TRUE;
}

static bool8
FindCurrentMP3(uint32 nPos, uint32 &position, tMP3Entry *&e)
{
	if ( nPos > nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] )
		position = 0;
	e = _pMP3List;

	// Try to continue from previous song, if already started
	if(!_GetMP3PosFromStreamPos(&position, &e) && !e)
		return FALSE;
	return TRUE;
}

// Where the MP3s start, on which stream, and room for a path
struct StartOfMP3s
{
	char *filename;
	uint32 nPos;
	uint8 nStream;
};

// Both return FALSE if there is no song at all
static bool8
TryCurrentMP3(const StartOfMP3s &start, uint32 &position, bool8 &bPlays)
{
	tMP3Entry *e;
	if ( !FindCurrentMP3(start.nPos, position, e) )
		return FALSE;

	bPlays = ResumeMP3(start.filename, e, start.nStream, position);
	return TRUE;
}

static bool8
TryNextMP3(const StartOfMP3s &start, bool8 &bPlays)
{
	tMP3Entry *mp3;
	if ( !FindNextMP3(mp3) )
		return FALSE;

	bPlays = PlayMP3FromStart(start.filename, mp3, start.nStream);
	return TRUE;
}

static bool8
PlayMP3s(const StartOfMP3s &start, uint32 &position, uint8 &nFile)
{
	// Just switched to MP3 player: resume, and if that fails, start playing from another song
	bool8 bPlays = FALSE;
	bool8 bFound = _bIsMp3Active ? TryNextMP3(start, bPlays) : TryCurrentMP3(start, position, bPlays);

	for ( uint32 i = 1; bFound && !bPlays && i < nNumMP3s; i++ )
	{
		_bIsMp3Active = FALSE;
		bFound = TryNextMP3(start, bPlays);
	}
	if ( bPlays )
		return TRUE;

	_bIsMp3Active = FALSE;
	if ( bFound )
		position = 0;
	nFile = 0;
	return FALSE;
}

bool8
cSampleManager::StartStreamedFile(uint8 nFile, uint32 nPos, uint8 nStream)
{
	uint32 position = nPos;
	char filename[MAX_PATH];
	
	if ( !m_bInitialised || nFile >= TOTAL_STREAMED_SOUNDS )
		return FALSE;

	CloseStream(nStream);
	if ( nFile == STREAMED_SOUND_RADIO_MP3_PLAYER )
	{
		if ( PlayMP3s({ filename, nPos, nStream }, position, nFile) )
			return TRUE;
	}
	OpenStreamedFile(filename, m_szCDRomRootPath, nFile, nStream);
	return PlayIfOpened(nStream, position);
}

void
cSampleManager::StopStreamedFile(uint8 nStream)
{
	if ( m_bInitialised )
	{
		if ( mp3Stream[nStream] )
		{
			AIL_pause_stream(mp3Stream[nStream], 1);
			
			AIL_close_stream(mp3Stream[nStream]);
			mp3Stream[nStream] = NULL;
			
			if ( nStream == 0 )
				_bIsMp3Active = FALSE;
		}
	}
}

int32
cSampleManager::GetStreamedFilePosition(uint8 nStream)
{
	S32 currentms;
	
	if ( m_bInitialised && mp3Stream[nStream] )
	{
		if ( _bIsMp3Active )
		{
			tMP3Entry *mp3 = _GetMP3EntryByIndex(_CurMP3Index);
			
			if ( mp3 != NULL )
			{
				AIL_stream_ms_position(mp3Stream[nStream], NULL, &currentms);
				return currentms + mp3->nTrackStreamPos;
			}
			else
				return 0;
		}
		else
		{
			AIL_stream_ms_position(mp3Stream[nStream], NULL, &currentms);
			return currentms;
		}
	}
	
	return 0;
}

static void
LimitVolume(uint8 &vol)
{
	if ( vol > MAX_VOLUME ) vol = MAX_VOLUME;
	if ( vol > MAX_VOLUME ) vol = MAX_VOLUME;
		

}

void
cSampleManager::SetStreamedVolumeAndPan(uint8 nVolume, uint8 nPan, bool8 nEffectFlag, uint8 nStream)
{
	uint8 vol = nVolume;
	
	if ( m_bInitialised )
	{
		LimitVolume(vol);
		nStreamVolume[nStream] = vol;
		nStreamPan[nStream]    = nPan;
		
		if ( mp3Stream[nStream] )
		{
			if ( nEffectFlag )
				AIL_set_stream_volume(mp3Stream[nStream], m_nEffectsFadeVolume*vol*m_nEffectsVolume >> 14);
			else
				AIL_set_stream_volume(mp3Stream[nStream], m_nMusicFadeVolume*vol*m_nMusicVolume >> 14);
			
			AIL_set_stream_pan(mp3Stream[nStream], nPan);
		}
	}
}

int32
cSampleManager::GetStreamedFileLength(uint8 nStream)
{
	if ( m_bInitialised )
		return nStreamLength[nStream];
	
	return 0;
}

bool8
cSampleManager::IsStreamPlaying(uint8 nStream)
{
	if ( m_bInitialised )
	{
		if ( mp3Stream[nStream] )
		{
			if ( AIL_stream_status(mp3Stream[nStream]) == SMP_PLAYING )
				return TRUE;
			else
				return FALSE;
		}
	}
	
	return FALSE;
}

#endif
