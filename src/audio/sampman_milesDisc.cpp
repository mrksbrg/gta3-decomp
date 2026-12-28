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

#if GTA_VERSION >= GTA3_PC_11 || defined(NO_CDCHECK)
extern bool8 _bUseHDDAudio;
extern char _aHDDPath[MAX_PATH];
#endif

bool8
cSampleManager::CheckForAnAudioFileOnCD(void)
{
#if GTA_VERSION < GTA3_PC_STEAM && !defined(NO_CDCHECK)
	char filepath[MAX_PATH];
	FILE *f;
	
#ifdef PS2_AUDIO_PATHS
#if GTA_VERSION >= GTA3_PC_11
	if(_bUseHDDAudio)
		strcpy(filepath, _aHDDPath);
	else
		strcpy(filepath, m_szCDRomRootPath);
#else
	strcpy(filepath, m_szCDRomRootPath);
#endif // #if GTA_VERSION >= GTA3_PC_11

	strcat(filepath, PS2StreamedNameTable[AudioManager.m_anRandomTable[1] % TOTAL_STREAMED_SOUNDS]);

	f = fopen(filepath, "rb");
	if ( !f )
#endif // PS2_AUDIO_PATHS
	{
#if GTA_VERSION >= GTA3_PC_11
		if (_bUseHDDAudio)
			strcpy(filepath, _aHDDPath);
		else
			strcpy(filepath, m_szCDRomRootPath);
#else
		strcpy(filepath, m_szCDRomRootPath);
#endif // #if GTA_VERSION >= GTA3_PC_11

		strcat(filepath, StreamedNameTable[AudioManager.m_anRandomTable[1] % TOTAL_STREAMED_SOUNDS]);
	
		f = fopen(filepath, "rb");
	}
	if ( f )
	{
		fclose(f);

		return TRUE;
	}
	
	return FALSE;
	
#else
	return TRUE;
#endif // #if GTA_VERSION < GTA3_PC_STEAM && !defined(NO_CDCHECK)
}

#if GTA_VERSION >= GTA3_PC_11 || defined(NO_CDCHECK)
static char
GetDriveLetterOfPath(const char *path)
{
	if ( strlen(path) != 0 )
		return path[0];
	else
		return '\0';
}
#endif

char
cSampleManager::GetCDAudioDriveLetter(void)
{
#if GTA_VERSION >= GTA3_PC_11 || defined(NO_CDCHECK)
	if (_bUseHDDAudio)
	{
		return GetDriveLetterOfPath(_aHDDPath);
	}
	else
	{
		return GetDriveLetterOfPath(m_szCDRomRootPath);
	}
#else
	if ( strlen(m_szCDRomRootPath) != 0 )
		return m_szCDRomRootPath[0];
	else
		return '\0';
#endif
}

#endif
