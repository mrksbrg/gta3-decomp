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

extern uint32 nStreamLength[TOTAL_STREAMED_SOUNDS];
extern uint32 nNumMP3s;
extern tMP3Entry *_pMP3List;
extern char _mp3DirectoryPath[MAX_PATH];
extern HSTREAM mp3Stream[MAX_STREAMS];
extern uint32 _CurMP3Index;
extern int32 _CurMP3Pos;
extern bool8 _bIsMp3Active;
extern HDIGDRIVER DIG;

static bool8
ReadPathOfLink(IShellLink *psl, IPersistFile *ppf, char const *path, char *out)
{
	WIN32_FIND_DATA fd;
	char filepath[MAX_PATH];
	WCHAR wpath[MAX_PATH];
	
	MultiByteToWideChar(CP_ACP, 0, path, -1, wpath, MAX_PATH);
	
	if (SUCCEEDED(ppf->Load(wpath, STGM_READ)))
	{
		/* Resolve the link */
		if (SUCCEEDED(psl->Resolve(NULL, SLR_ANY_MATCH|SLR_NO_UI|SLR_NOSEARCH)))
		{
			strcpy(filepath, path);
			
			if (SUCCEEDED(psl->GetPath(filepath, MAX_PATH, &fd, SLGP_UNCPRIORITY)))
			{
				OutputDebugString(fd.cFileName);
				
				strcpy(out, filepath);
				// FIX: Release the objects. Taken from SA.
#ifdef FIX_BUGS
				ppf->Release();
				psl->Release();
#endif
				return TRUE;
			}
		}
	}
	
	return FALSE;
}

static bool8
_ResolveLink(char const *path, char *out)
{
	IShellLink* psl;
	
	CoInitialize(NULL);
									   
	if (SUCCEEDED( CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLink, (LPVOID*)&psl ) ))
	{
		IPersistFile *ppf;

		if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (LPVOID*)&ppf)))
		{
			if (ReadPathOfLink(psl, ppf, path, out))
				return TRUE;
			
			ppf->Release();
		}
		psl->Release();
	}
	
	return FALSE;
}

void
MeasureTrack(S32 *total_ms)
{
	AIL_stream_ms_position(mp3Stream[0], total_ms, NULL);
	
	AIL_close_stream(mp3Stream[0]);
	mp3Stream[0] = NULL;
}

static void
ReportValidMP3(FILE *f)
{
	if ( f ) fprintf(f, " - OK\n");
}

static void
ReportName(FILE *f, const WIN32_FIND_DATA &fd)
{
	if ( f ) fprintf(f, "\"%s\"", fd.cFileName);
}

static void
ReportInvalidMP3(char *filepath, FILE *f)
{
	strcat(filepath, " - NOT A VALID MP3");
	OutputDebugString(filepath);
	
	if ( f ) fprintf(f, " - not an MP3 or supported MP3 type\n");
}

static void
StartReport(FILE *f, const char *filename)
{
	if ( f )
	{
		fprintf(f, "MP3 Report File\n\n");
		fprintf(f, "\"%s\"", filename);
	}
}

static void
FinishReport(FILE *f)
{
	if ( f )
	{
		fprintf(f, "\nTOTAL SUPPORTED MP3s: %d\n", nNumMP3s);
		fclose(f);
	}
}

static void
ReportShortcut(const char *filepath, FILE *f)
{
	if ( f ) fprintf(f, " - shortcut to \"%s\"", filepath);
}

static void
FollowShortcut(char *filepath, FILE *f)
{
	if ( _ResolveLink(filepath, filepath) )
	{
		OutputDebugString("Resolving Link");
		OutputDebugString(filepath);

		ReportShortcut(filepath, f);
	}
	else
	{
		if ( f ) fprintf(f, " - couldn't resolve shortcut");
	}
}

static void
CheckShortcut(char *filepath, int32 filepathlen, bool8 &bShortcut, FILE *f)
{
	if ( !strcmp(&filepath[filepathlen - 4], ".lnk") )
	{
		FollowShortcut(filepath, f);
		
		bShortcut = TRUE;
	}
	else
		bShortcut = FALSE;
}

static void
BeginMP3List(const WIN32_FIND_DATA &fd, const S32 &total_ms)
{
	nNumMP3s = 1;
	
	strcpy(_pMP3List->aFilename, fd.cFileName);
	
	_pMP3List->nTrackLength = total_ms;
	_pMP3List->pNext = NULL;
}

static void
KeepLinkOfFirstMP3(const bool8 &bShortcut, const char *filepath)
{
	if ( bShortcut )
	{
		_pMP3List->pLinkPath = new char[MAX_PATH*2];
		strcpy(_pMP3List->pLinkPath, filepath);
	}
	else
	{
		_pMP3List->pLinkPath = NULL;
	}
}

static void
KeepLinkPath(tMP3Entry *e, const bool8 &bShortcut, const char *filepath)
{
	if ( bShortcut )
	{
		e->pLinkPath = new char [MAX_PATH*2];
		strcpy(e->pLinkPath, filepath);
	}
	else
	{
		e->pLinkPath = NULL;
	}
}

static void
FillMP3(tMP3Entry *e, const WIN32_FIND_DATA &fd, const S32 &total_ms)
{
	strcpy(e->aFilename, fd.cFileName);
	e->nTrackLength = total_ms;
	e->pNext = NULL;
}

static void
ReportTooLongPath(const char *filepath, FILE *f)
{
	if ( f ) fprintf(f, " - Filename and path too long - %s - IGNORED)\n", filepath);
}

static bool8
CheckShortcutOrLength(char *filepath, int32 filepathlen, bool8 &bShortcut, FILE *f)
{
	if ( filepathlen <= 4 )
		return TRUE;

	if ( !strcmp(&filepath[filepathlen - 4], ".lnk") )
	{
		FollowShortcut(filepath, f);
					
		bShortcut = TRUE;
	}
	else
	{
		bShortcut = FALSE;
					
		if ( filepathlen > MAX_PATH )
		{
			ReportTooLongPath(filepath, f);
						
			return FALSE;
		}
	}
	
	return TRUE;
}

static void
MakeSearchPath(char *path)
{
	OutputDebugString("Finding MP3s...");
	strcpy(path, _mp3DirectoryPath);
	strcat(path, "\\MP3\\");
	
	strcpy(_mp3DirectoryPath, path);
	OutputDebugString(_mp3DirectoryPath);
	
	strcat(path, "*");
}

static void
CheckShortcutOfLongPath(char *filepath, int32 filepathlen, bool8 &bShortcut, FILE *f)
{
	if ( filepathlen > 4 )
	{
		CheckShortcut(filepath, filepathlen, bShortcut, f);
	}
}

static bool8
StartSearch(char *path, HANDLE &hFind, WIN32_FIND_DATA &fd)
{
	if ( GetCurrentDirectory(MAX_PATH, _mp3DirectoryPath) == 0 )
	{
		GetLastError();
		return FALSE;
	}
	
	MakeSearchPath(path);
	
	hFind = FindFirstFile(path, &fd);
	
	if ( hFind == INVALID_HANDLE_VALUE ) 
	{
		GetLastError();
		return FALSE;
	}
	return TRUE;
}

static void
StopSearch(HANDLE hFind, FILE *f)
{
	FindClose(hFind);
	
	if ( f )
		fclose(f);
}

static int32
MakeMP3Path(char *filepath, const WIN32_FIND_DATA &fd)
{
	strcpy(filepath, _mp3DirectoryPath);
	strcat(filepath, fd.cFileName);
	
	return strlen(filepath);
}

static bool8
StartMP3List(const WIN32_FIND_DATA &fd, const S32 &total_ms)
{
	OutputDebugString(fd.cFileName);
	
	_pMP3List = new tMP3Entry;
	
	if ( _pMP3List  == NULL)
		return FALSE;
	
	BeginMP3List(fd, total_ms);
	return TRUE;
}

static bool8
MeasureMP3(char *filepath, FILE *f, S32 &total_ms)
{
	mp3Stream[0] = AIL_open_stream(DIG, filepath, 0);
	if ( !mp3Stream[0] )
	{
		ReportInvalidMP3(filepath, f);
		return FALSE;
	}

	MeasureTrack(&total_ms);
	return TRUE;
}

static bool8
PrepareFirstMP3(char *filepath, const WIN32_FIND_DATA &fd, bool8 &bShortcut, FILE *f)
{
	int32 filepathlen = MakeMP3Path(filepath, fd);
	
	ReportName(f, fd);
	
	if ( filepathlen <= 0 )
		return FALSE;

	if ( !CheckShortcutOrLength(filepath, filepathlen, bShortcut, f) )
		return FALSE;
	return TRUE;
}

struct FoundFile
{
	const WIN32_FIND_DATA *fd;
	char *filepath;
	FILE *f;
	bool8 *bShortcut;
	S32 *total_ms;
};

static bool
AppendMP3(const FoundFile &file, tMP3Entry *&pList)
{
	int32 filepathlen = MakeMP3Path(file.filepath, *file.fd);
	
	if ( filepathlen <= 0 )
		return true;

	ReportName(file.f, *file.fd);

	CheckShortcutOfLongPath(file.filepath, filepathlen, *file.bShortcut, file.f);
	
	if ( !MeasureMP3(file.filepath, file.f, *file.total_ms) )
		return true;
	
	pList->pNext = new tMP3Entry;
	
	tMP3Entry *e = pList->pNext;
	
	if ( e == NULL )
		return false;
	
	pList = pList->pNext;
	
	FillMP3(e, *file.fd, *file.total_ms);
	
	KeepLinkPath(e, *file.bShortcut, file.filepath);
	
	nNumMP3s++;
	
	OutputDebugString(file.fd->cFileName);
	
	ReportValidMP3(file.f);
	return true;
}

static bool
BeginWithMP3(const FoundFile &file, tMP3Entry *&pList, bool8 &bInitFirstEntry)
{
	if ( !PrepareFirstMP3(file.filepath, *file.fd, *file.bShortcut, file.f) )
		return true;

	
	if ( !MeasureMP3(file.filepath, file.f, *file.total_ms) )
		return true;
	
	if ( !StartMP3List(*file.fd, *file.total_ms) )
		return false;
	
	KeepLinkOfFirstMP3(*file.bShortcut, file.filepath);
	
	pList = _pMP3List;
	
	ReportValidMP3(file.f);
	
	bInitFirstEntry = FALSE;
	return true;
}

static bool
AddMP3(const FoundFile &file, tMP3Entry *&pList, bool8 &bInitFirstEntry)
{
	if ( bInitFirstEntry )
		return BeginWithMP3(file, pList, bInitFirstEntry);
	return AppendMP3(file, pList);
}

static void
_FindMP3s(void)
{
	tMP3Entry *pList;
	bool8 bShortcut;	
	bool8 bInitFirstEntry;	
	HANDLE hFind;
	char path[MAX_PATH];
	char filepath[MAX_PATH*2];
	S32 total_ms;
	WIN32_FIND_DATA fd;
	
	
	if ( !StartSearch(path, hFind, fd) )
		return;
	
	int32 filepathlen = MakeMP3Path(filepath, fd);
	
	if ( filepathlen <= 0)
	{
		FindClose(hFind);
		return;
	}
	
	FILE *f = fopen("MP3\\MP3Report.txt", "w");
	
	StartReport(f, fd.cFileName);
	

	CheckShortcutOfLongPath(filepath, filepathlen, bShortcut, f);
	
	if ( MeasureMP3(filepath, f, total_ms) )
	{
		if ( !StartMP3List(fd, total_ms) )
		{
			StopSearch(hFind, f);
			
			return;
		}
		
		pList = _pMP3List;
		
		KeepLinkOfFirstMP3(bShortcut, filepath);
		
		ReportValidMP3(f);
		
		bInitFirstEntry = FALSE;
	}
	else
	{
		bInitFirstEntry = TRUE;
	}
	
	while ( FindNextFile(hFind, &fd) )
	{
		if ( !AddMP3({ &fd, filepath, f, &bShortcut, &total_ms }, pList, bInitFirstEntry) )
			break;
	}
	
	FinishReport(f);
	
	FindClose(hFind);
}

static void
PlaceMP3sInStream(void)
{
	for ( tMP3Entry *e = _pMP3List; e != NULL; e = e->pNext )
	{
		e->nTrackStreamPos = nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER];
		nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] += e->nTrackLength;
	}
}

static int32
ChooseRandomNumber(const bool8 &bUseRandomTable, tm *const &localtm)
{
	int32 randval;
	if ( bUseRandomTable )
		randval = AudioManager.m_anRandomTable[1];
	else
		randval = localtm->tm_sec * localtm->tm_min;
	
	return randval;
}

static tMP3Entry *
GetMP3AfterSteps(int32 randval)
{
	tMP3Entry *randmp3 = _pMP3List;
	for ( int32 i = randval % nNumMP3s; i > 0; --i)
		randmp3 = randmp3->pNext;
	
	return randmp3;
}

static void
ChooseMP3Position(const bool8 &bUseRandomTable, tm *const &localtm, tMP3Entry *randmp3)
{
	if ( bUseRandomTable )
		_CurMP3Pos = AudioManager.m_anRandomTable[0]     % randmp3->nTrackLength;
	else
	{
		if ( localtm->tm_sec > 0 )
		{
			int32 s = localtm->tm_sec;
			_CurMP3Pos = s*s*s*s*s*s*s*s                 % randmp3->nTrackLength;
		}
		else
			_CurMP3Pos = AudioManager.m_anRandomTable[0] % randmp3->nTrackLength;
	}
}

void
StartMP3Player(void)
{
	nNumMP3s = 0;
		
	_pMP3List = NULL;
		
	_FindMP3s();
		
	if ( nNumMP3s != 0 )
	{
		nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] = 0;
			
		PlaceMP3sInStream();
			
		time_t t = time(NULL);
		tm *localtm;
		bool8 bUseRandomTable;
			
		if ( t == -1 )
			bUseRandomTable = TRUE;
		else
		{
			bUseRandomTable = FALSE;
			localtm = localtime(&t);
		}
			
		int32 randval = ChooseRandomNumber(bUseRandomTable, localtm);
			
		_CurMP3Index = randval % nNumMP3s;
			
		tMP3Entry *randmp3 = GetMP3AfterSteps(randval);
			
		ChooseMP3Position(bUseRandomTable, localtm, randmp3);
	}
	else
		_CurMP3Pos = 0;
		
	_bIsMp3Active = FALSE;
}

#endif
