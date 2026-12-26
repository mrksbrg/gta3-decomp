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


#pragma comment( lib, "mss32.lib" )

cSampleManager SampleManager;
uint32 BankStartOffset[MAX_SFX_BANKS];
///////////////////////////////////////////////////////////////

char SampleBankDescFilename[] = "AUDIO\\SFX.SDT";
char SampleBankDataFilename[] = "AUDIO\\SFX.RAW";

FILE *fpSampleDescHandle;
FILE *fpSampleDataHandle;
int8  gBankLoaded                  [MAX_SFX_BANKS];
int32 nSampleBankDiscStartOffset   [MAX_SFX_BANKS];
int32 nSampleBankSize              [MAX_SFX_BANKS];
int32 nSampleBankMemoryStartAddress[MAX_SFX_BANKS];
int32 _nSampleDataEndOffset;

int32 nPedSlotSfx    [MAX_PEDSFX];
int32 nPedSlotSfxAddr[MAX_PEDSFX];
uint8 nCurrentPedSlot;

uint8 nChannelVolume[MAXCHANNELS+MAX2DCHANNELS];

uint32 nStreamLength[TOTAL_STREAMED_SOUNDS];

///////////////////////////////////////////////////////////////

uint32 nNumMP3s;
tMP3Entry *_pMP3List;
char _mp3DirectoryPath[MAX_PATH];
HSTREAM mp3Stream [MAX_STREAMS];
int8 nStreamPan   [MAX_STREAMS];
int8 nStreamVolume[MAX_STREAMS];
uint32 _CurMP3Index;
int32 _CurMP3Pos;
bool8 _bIsMp3Active;

#if GTA_VERSION >= GTA3_PC_11 || defined(NO_CDCHECK)
bool8 _bUseHDDAudio;
char _aHDDPath[MAX_PATH];
#endif
///////////////////////////////////////////////////////////////


bool8 _bSampmanInitialised = FALSE;
#ifdef EXTERNAL_3D_SOUND
//
// Miscellaneous globals / defines

//	Env		Size	Diffus	Room	RoomHF	RoomLF	DecTm	DcHF	DcLF	Refl	RefDel	Ref Pan				Revb	RevDel		Rev Pan				EchTm	EchDp	ModTm	ModDp	AirAbs	HFRef		LFRef	RRlOff	FLAGS

EAXLISTENERPROPERTIES StartEAX3 =
	{26,	1.7f,	0.8f,	-1000,	-1000,	-100,	4.42f,	0.14f,	1.00f,	429,	0.014f,	0.00f,0.00f,0.00f,	1023,	0.021f,		0.00f,0.00f,0.00f,	0.250f,	0.000f,	0.250f,	0.000f,	-5.0f,	2727.1f,	250.0f,	0.00f,	0x3f };

EAXLISTENERPROPERTIES FinishEAX3 =
	{26,	100.0f,	1.0f,	0,		-1000,	-2200,	20.0f,	1.39f,	1.00f,	1000,	0.069f,	0.00f,0.00f,0.00f,	400,	0.100f,		0.00f,0.00f,0.00f,	0.250f,	1.000f,	3.982f,	0.000f,	-18.0f,	3530.8f,	417.9f,	6.70f,	0x3f };

EAXLISTENERPROPERTIES EAX3Params;

S32         prevprovider=-1;
S32         curprovider=-1;
S32         usingEAX=0;
S32         usingEAX3=0;
HPROVIDER   opened_provider=0;
H3DSAMPLE   opened_samples[MAXCHANNELS] = {0};
#endif
HSAMPLE     opened_2dsamples[MAX2DCHANNELS] = {0};
HDIGDRIVER  DIG;
#ifdef EXTERNAL_3D_SOUND
S32         speaker_type=0;
U32 _maxSamples;
float _fPrevEaxRatioDestination;
bool8 _usingMilesFast2D;
float _fEffectsLevel;


struct
{
	HPROVIDER id;
	char name[80];
}providers[MAXPROVIDERS];

typedef struct provider_stuff
{
  char* name;
  HPROVIDER id;
} provider_stuff;


static int __cdecl comp(const provider_stuff*s1,const provider_stuff*s2)
{
  return( _stricmp(s1->name,s2->name) );
}

static void
KeepProviders(const provider_stuff *pi, U32 n)
{
	for(U32 i=0;i<n;i++)
	{
		providers[i].id=pi[i].id;
		strcpy(providers[i].name, pi[i].name);
		SampleManager.Set3DProviderName(i, providers[i].name);
	}
}

static void
add_providers()
{
	provider_stuff pi[MAXPROVIDERS];
	U32   n,i,j;
	
	SampleManager.SetNum3DProvidersAvailable(0);
	
	HPROENUM next = HPROENUM_FIRST;
	
	n=0;
	while (AIL_enumerate_3D_providers(&next, &pi[n].id, &pi[n].name) && (n<MAXPROVIDERS))
	{
		++n;
	}
	
	qsort(pi,n,sizeof(pi[0]), (int(__cdecl*)(void const*, void const*))comp);
	
	KeepProviders(pi, n);
	
	SampleManager.SetNum3DProvidersAvailable(n);
	
	for(j=n;j<MAXPROVIDERS;j++)
		SampleManager.Set3DProviderName(j, NULL);
}

static void
ReleaseSamples3D(void)
{
	for ( U32 i = 0; i < _maxSamples; i++ )
	{
		if ( opened_samples[i] )
		{
			AIL_release_3D_sample_handle(opened_samples[i]);
			opened_samples[i] = NULL;
		}
	}
}

static void
release_existing()
{
	ReleaseSamples3D();

	if ( opened_provider )
	{
		AIL_close_3D_provider(opened_provider);
		opened_provider = NULL;
	}

	_fPrevEaxRatioDestination = 0.0f;
	_usingMilesFast2D = FALSE;
	_fEffectsLevel = 0.0f;
}

static void
AllocateSamples3D(void)
{
	//obtain a 3D sample handles
	for ( U32 i = 0; i < _maxSamples; ++i )
	{
		opened_samples[i] = AIL_allocate_3D_sample_handle(opened_provider);
		if ( opened_samples[i] != NULL )
			AIL_set_3D_sample_effects_level(opened_samples[i], 0.0f);
	}
}

static void
LimitSamples3D(S32 index)
{
	if ( !strcmp(providers[index].name, "Dolby Surround") )
		_maxSamples = MAXCHANNELS_SURROUND;
	else
		_maxSamples = MAXCHANNELS;
}

static void
PrepareProviderEffects(S32 index)
{
	if ( usingEAX3 )
	{
		OutputDebugString("DOING SPECIAL EAX 3 STUFF!");
		AIL_set_3D_provider_preference(opened_provider, "EAX all parameters", &FinishEAX3);
	}
	else if ( usingEAX )
	{
		AIL_set_3D_room_type(opened_provider, ENVIRONMENT_CAVE);
				
		if ( !strcmp(providers[index].name, "Miles Fast 2D Positional Audio") )
			_usingMilesFast2D = TRUE;
	}
}

static void
DetectEAX(S32 index, DWORD &result)
{
	if ( !strcmp(providers[index].name, "Creative Labs EAX 3 (TM)") )
	{
		usingEAX = 1;
		usingEAX3 = 1;
	}
	else
	{
		usingEAX3 = 0;

		result=AIL_3D_room_type(opened_provider);
		usingEAX=(((S32)result)!=-1)?1:0; // will be something other than -1 on EAX				
	}
}

static void
ReadSampleLimit(void)
{
	AIL_3D_provider_attribute(opened_provider, "Maximum supported samples", &_maxSamples);
			
	if ( _maxSamples > MAXCHANNELS )
		_maxSamples = MAXCHANNELS;
}

static bool8
set_new_provider(S32 index)
{
	DWORD result;
	
	if ( curprovider == index )
		return TRUE;

	//close the already opened provider
	curprovider = index;
	
	release_existing();
	
	if ( curprovider != -1 )
	{
		LimitSamples3D(index);
		
		AIL_set_3D_provider_preference(providers[index].id, "Maximum supported samples", &_maxSamples);
		
		//load the new provider
		result = AIL_open_3D_provider(providers[index].id);
		
		if (result != M3D_NOERR) 
		{
			curprovider=-1;
			
			OutputDebugStringA(AIL_last_error());
			
			release_existing();
			
			return FALSE;
		}
		else
		{
			opened_provider=providers[index].id;
			
			//see if we're running under an EAX compatible provider
			
			DetectEAX(index, result);
			
			PrepareProviderEffects(index);
			
			ReadSampleLimit();
			
			SampleManager.SetSpeakerConfig(speaker_type);
			
			AllocateSamples3D();
			
			return TRUE;
		}	
	}
	
	return FALSE;
}
#endif

cSampleManager::cSampleManager(void) : 
	m_nNumberOfProviders(0)
{
	;
}

cSampleManager::~cSampleManager(void)
{
	
}

#ifdef EXTERNAL_3D_SOUND
void
cSampleManager::SetSpeakerConfig(int32 which)
{
	switch ( which )
	{
		case 1:
			speaker_type=AIL_3D_2_SPEAKER;
			break;
		
		case 2:
			speaker_type=AIL_3D_HEADPHONE;
			break;
		
		case 3:
			speaker_type=AIL_3D_4_SPEAKER;
			break;
			
		default:
			return;
			break;
	}
	
	if (opened_provider)
		AIL_set_3D_speaker_type(opened_provider, speaker_type);
}

uint32
cSampleManager::GetMaximumSupportedChannels(void)
{
	if ( _maxSamples > MAXCHANNELS )
		return MAXCHANNELS;
	
	return _maxSamples;
}

uint32 cSampleManager::GetNum3DProvidersAvailable()
{
	return m_nNumberOfProviders;
}

void cSampleManager::SetNum3DProvidersAvailable(uint32 num)
{
	m_nNumberOfProviders = num;
}
	
char *cSampleManager::Get3DProviderName(uint8 id)
{
	return m_aAudioProviders[id];
}

void cSampleManager::Set3DProviderName(uint8 id, char *name)
{
	m_aAudioProviders[id] = name;
}

int8
cSampleManager::GetCurrent3DProviderIndex(void)
{
	return curprovider;
}

int8
cSampleManager::SetCurrent3DProvider(uint8 nProvider)
{
	S32 savedprovider = curprovider;
	
	if ( nProvider < m_nNumberOfProviders )
	{
		if ( set_new_provider(nProvider) )
			return curprovider;
		else if ( savedprovider != -1 && savedprovider < m_nNumberOfProviders && set_new_provider(savedprovider) )
			return curprovider;
		else
			return -1;
	}
	else
		return curprovider;
}
#endif

static bool8
_ResolveLink(char const *path, char *out)
{
	IShellLink* psl;
	WIN32_FIND_DATA fd;
	char filepath[MAX_PATH];
	
	CoInitialize(NULL);
									   
	if (SUCCEEDED( CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLink, (LPVOID*)&psl ) ))
	{
		IPersistFile *ppf;

		if (SUCCEEDED(psl->QueryInterface(IID_IPersistFile, (LPVOID*)&ppf)))
		{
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
			
			ppf->Release();
		}
		psl->Release();
	}
	
	return FALSE;
}

static void
MeasureTrack(S32 *total_ms)
{
	AIL_stream_ms_position(mp3Stream[0], total_ms, NULL);
	
	AIL_close_stream(mp3Stream[0]);
	mp3Stream[0] = NULL;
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
CheckShortcut(char *filepath, int32 filepathlen, bool8 &bShortcut, FILE *f)
{
	if ( !strcmp(&filepath[filepathlen - 4], ".lnk") )
	{
		if ( _ResolveLink(filepath, filepath) )
		{
			OutputDebugString("Resolving Link");
			OutputDebugString(filepath);
			
			if ( f ) fprintf(f, " - shortcut to \"%s\"", filepath);
		}
		else
		{
			if ( f ) fprintf(f, " - couldn't resolve shortcut");
		}
		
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

static bool8
CheckShortcutOrLength(char *filepath, int32 filepathlen, bool8 &bShortcut, FILE *f)
{
	if ( filepathlen > 4 )
	{
		if ( !strcmp(&filepath[filepathlen - 4], ".lnk") )
		{
			if ( _ResolveLink(filepath, filepath) )
			{
				OutputDebugString("Resolving Link");
				OutputDebugString(filepath);
							
				if ( f ) fprintf(f, " - shortcut to \"%s\"", filepath);
			}
			else
			{
				if ( f ) fprintf(f, " - couldn't resolve shortcut");
			}
						
			bShortcut = TRUE;
		}
		else
		{
			bShortcut = FALSE;
						
			if ( filepathlen > MAX_PATH )
			{
				if ( f ) fprintf(f, " - Filename and path too long - %s - IGNORED)\n", filepath);
							
				return FALSE;
			}
		}
	}
	
	return TRUE;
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
	
	
	if ( GetCurrentDirectory(MAX_PATH, _mp3DirectoryPath) == 0 )
	{
		GetLastError();
		return;
	}
	
	OutputDebugString("Finding MP3s...");
	strcpy(path, _mp3DirectoryPath);
	strcat(path, "\\MP3\\");
	
	strcpy(_mp3DirectoryPath, path);
	OutputDebugString(_mp3DirectoryPath);
	
	strcat(path, "*");
	
	hFind = FindFirstFile(path, &fd);
	
	if ( hFind == INVALID_HANDLE_VALUE ) 
	{
		GetLastError();
		return;
	}
	
	strcpy(filepath, _mp3DirectoryPath);
	strcat(filepath, fd.cFileName);
	
	int32 filepathlen = strlen(filepath);
	
	if ( filepathlen <= 0)
	{
		FindClose(hFind);
		return;
	}
	
	FILE *f = fopen("MP3\\MP3Report.txt", "w");
	
	StartReport(f, fd.cFileName);
	

	if ( filepathlen > 4 )
	{
		CheckShortcut(filepath, filepathlen, bShortcut, f);
	}
	
	mp3Stream[0] = AIL_open_stream(DIG, filepath, 0);
	if ( mp3Stream[0] )
	{
		MeasureTrack(&total_ms);
		
		OutputDebugString(fd.cFileName);
		
		_pMP3List = new tMP3Entry;
		
		if ( _pMP3List == NULL )
		{
			FindClose(hFind);
			
			if ( f )
				fclose(f);
			
			return;
		}
		
		BeginMP3List(fd, total_ms);
		
		pList = _pMP3List;
		
		KeepLinkOfFirstMP3(bShortcut, filepath);
		
		if ( f ) fprintf(f, " - OK\n");
		
		bInitFirstEntry = FALSE;
	}
	else
	{
		ReportInvalidMP3(filepath, f);
		
		bInitFirstEntry = TRUE;
	}
	
	while ( TRUE )
	{
		if ( !FindNextFile(hFind, &fd) )
			break;
		
		if ( bInitFirstEntry )
		{
			strcpy(filepath, _mp3DirectoryPath);
			strcat(filepath, fd.cFileName);
			
			int32 filepathlen = strlen(filepath);
			
			if ( f ) fprintf(f, "\"%s\"", fd.cFileName);
			
			if ( filepathlen > 0 )
			{
				if ( !CheckShortcutOrLength(filepath, filepathlen, bShortcut, f) )
					continue;

				
				mp3Stream[0] = AIL_open_stream(DIG, filepath, 0);
				if ( mp3Stream[0] )
				{
					MeasureTrack(&total_ms);
					
					OutputDebugString(fd.cFileName);
					
					_pMP3List = new tMP3Entry;
					
					if ( _pMP3List  == NULL)
						break;
					
					BeginMP3List(fd, total_ms);
					
					KeepLinkOfFirstMP3(bShortcut, filepath);
					
					pList = _pMP3List;
					
					if ( f ) fprintf(f, " - OK\n");
					
					bInitFirstEntry = FALSE;
				}
				else
				{
					ReportInvalidMP3(filepath, f);
				}
			}
		}
		else
		{
			strcpy(filepath, _mp3DirectoryPath);
			strcat(filepath, fd.cFileName);
			
			int32 filepathlen = strlen(filepath);
			
			if ( filepathlen > 0 )
			{
				if ( f ) fprintf(f, "\"%s\"", fd.cFileName);
			
				if ( filepathlen > 4 )
				{
					CheckShortcut(filepath, filepathlen, bShortcut, f);
				}
				
				mp3Stream[0] = AIL_open_stream(DIG, filepath, 0);
				if ( mp3Stream[0] )
				{
					MeasureTrack(&total_ms);
					
					pList->pNext = new tMP3Entry;
					
					tMP3Entry *e = pList->pNext;
					
					if ( e == NULL )
						break;
					
					pList = pList->pNext;
					
					FillMP3(e, fd, total_ms);
					
					KeepLinkPath(e, bShortcut, filepath);
					
					nNumMP3s++;
					
					OutputDebugString(fd.cFileName);
					
					if ( f ) fprintf(f, " - OK\n");
				}
				else
				{
					ReportInvalidMP3(filepath, f);
				}
			}
		}
	}
	
	FinishReport(f);
	
	FindClose(hFind);
}

static void
DeleteLinkPath(tMP3Entry *e)
{
	if ( e->pLinkPath != NULL )
	{
#ifndef FIX_BUGS
		delete   e->pLinkPath; // BUG: should be delete []
#else
		delete[] e->pLinkPath;
#endif
		e->pLinkPath = NULL;
	}
}

static void
_DeleteMP3Entries(void)
{
	tMP3Entry *e = _pMP3List;

	while ( e != NULL )
	{
		tMP3Entry *next = e->pNext;
		
		if ( next == NULL )
			next = NULL;
		
		DeleteLinkPath(e);
		
		delete e;
		
		if ( next )
			e = next;
		else
			e = NULL;
		
		nNumMP3s--;
	}
	
	
	if ( nNumMP3s != 0 )
	{
		OutputDebugString("Not all MP3 entries were deleted");
		nNumMP3s = 0;
	}
	
	_pMP3List = NULL;
}


bool8
cSampleManager::IsMP3RadioChannelAvailable(void)
{
	return nNumMP3s != 0;
}

void
cSampleManager::ReleaseDigitalHandle(void)
{
	if ( DIG )
	{
#ifdef EXTERNAL_3D_SOUND
		prevprovider = curprovider;
		release_existing();
		curprovider = -1;
#endif
		AIL_digital_handle_release(DIG);
	}
}

void
cSampleManager::ReacquireDigitalHandle(void)
{
	if ( DIG )
	{
		AIL_digital_handle_reacquire(DIG);
#ifdef EXTERNAL_3D_SOUND
		if ( prevprovider != -1 )
			set_new_provider(prevprovider);
#endif
	}
}

static void
ResetStreams(void)
{
	for ( int32 i = 0; i < MAX_STREAMS; i++ )
	{
		mp3Stream    [i] = NULL;
		nStreamPan   [i] = 63;
		nStreamVolume[i] = 100;
	}
}

static void
AllocateSamples2D(void)
{
	for ( int32 i = 0; i < MAX2DCHANNELS; i++ )
	{
		opened_2dsamples[i] = AIL_allocate_sample_handle(DIG);
		if ( opened_2dsamples[i] )
		{
			AIL_init_sample(opened_2dsamples[i]);
			AIL_set_sample_type(opened_2dsamples[i], DIG_F_MONO_16, DIG_PCM_SIGN);
		}
	}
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

static void
MakeRootPath(char *rootPath, int32 drive)
{
	char latter[2];
				
	latter[0] = drive;
	latter[1] = '\0';
				
	strcpy(rootPath, latter);
	strcat(rootPath, ":\\");
}

#ifdef EXTERNAL_3D_SOUND
static void
StartFast2DProvider(U32 &n, const uint8 &nNumberOfProviders)
{
	n = 0;
		
	while ( n < nNumberOfProviders )
	{
		if ( !strcmp(providers[n].name, "Miles Fast 2D Positional Audio") )
		{
			set_new_provider(n);
			break;
		}
		n++;
	}
}
#endif

#if GTA_VERSION >= GTA3_PC_11 || defined(NO_CDCHECK)
static void
KeepStreamLengths(const int32 *streamLength)
{
	for ( int32 i = 0; i < TOTAL_STREAMED_SOUNDS; i++ )
		nStreamLength[i] = streamLength[i];
}
#endif

#ifdef EXTERNAL_3D_SOUND
static void
ForgetProviders(void)
{
	curprovider = -1;
	prevprovider = -1;
	
	_usingMilesFast2D = FALSE;
	usingEAX=0;
	usingEAX3=0;
	
	_fEffectsLevel = 0.0f;
	
	_maxSamples = 0;

	opened_provider = NULL;
	DIG = NULL;
	
	for ( int32 i = 0; i < MAXCHANNELS; i++ )
		opened_samples[i] = NULL;
}
#endif

static void
ForgetSampleBanks(void)
{
	fpSampleDescHandle = NULL;
	fpSampleDataHandle = NULL;
	
	_nSampleDataEndOffset = 0;
	
	for ( int32 i = 0; i < MAX_SFX_BANKS; i++ )
	{
		gBankLoaded[i]                   = LOADING_STATUS_NOT_LOADED;
		nSampleBankDiscStartOffset[i]    = 0;
		nSampleBankSize[i]               = 0;
		nSampleBankMemoryStartAddress[i] = 0;
	}
}

static void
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

bool8
cSampleManager::Initialise(void)
{
	TRACE("start");
	
	if ( _bSampmanInitialised )
		return TRUE;

	{
		for ( int32 i = 0; i < TOTAL_AUDIO_SAMPLES; i++ )
		{
			m_aSamples[i].nOffset    = 0;
			m_aSamples[i].nSize      = 0;
			m_aSamples[i].nFrequency = 22050;
			m_aSamples[i].nLoopStart = 0;
			m_aSamples[i].nLoopEnd   = -1;
		}
		
		m_nEffectsVolume     = MAX_VOLUME;
		m_nMusicVolume       = MAX_VOLUME;
		m_nEffectsFadeVolume = MAX_VOLUME;
		m_nMusicFadeVolume   = MAX_VOLUME;
		
		m_nMonoMode = 0;
	}

#ifdef EXTERNAL_3D_SOUND
	// miles 
	TRACE("MILES");
	{
		ForgetProviders();
	}
#endif
	
	// banks
	TRACE("banks");
	{
		ForgetSampleBanks();
	}
	
	// pedsfx
	TRACE("pedsfx");
	{
		for ( int32 i = 0; i < MAX_PEDSFX; i++ )
		{
			nPedSlotSfx[i]     = NO_SAMPLE;
			nPedSlotSfxAddr[i] = 0;
		}
		
		nCurrentPedSlot = 0;
	}
	
	// channel volume
	TRACE("vol");
	{
		for ( int32 i = 0; i < MAXCHANNELS+MAX2DCHANNELS; i++ )
			nChannelVolume[i] = 0;
	}
	
	TRACE("mss");
	{
		AIL_set_redist_directory( "mss" );
		
		AIL_startup();
		
		AIL_set_preference(DIG_MIXER_CHANNELS, MAX_DIGITAL_MIXER_CHANNELS);
		
		DIG = AIL_open_digital_driver(DIGITALRATE, DIGITALBITS, DIGITALCHANNELS, 0);
		if ( DIG == NULL )
		{
			OutputDebugString(AIL_last_error());
			Terminate();
			return FALSE;
		}

#ifdef EXTERNAL_3D_SOUND
		add_providers();
#endif
		
		if ( !InitialiseSampleBanks() )
		{
			Terminate();
			return FALSE;
		}
		
		nSampleBankMemoryStartAddress[SFX_BANK_0] = (int32)AIL_mem_alloc_lock(nSampleBankSize[SFX_BANK_0]);
		if ( !nSampleBankMemoryStartAddress[SFX_BANK_0] )
		{
			Terminate();
			return FALSE;
		}

		nSampleBankMemoryStartAddress[SFX_BANK_PED_COMMENTS] = (int32)AIL_mem_alloc_lock(PED_BLOCKSIZE*MAX_PEDSFX);
		
	}
	
#ifdef AUDIO_CACHE
	TRACE("cache");
	FILE *cacheFile = fopen("audio\\sound.cache", "rb");
	if (cacheFile) {
		fread(nStreamLength, sizeof(uint32), TOTAL_STREAMED_SOUNDS, cacheFile);
		fclose(cacheFile);
		m_bInitialised = TRUE;
	}else {
#endif
	TRACE("cdrom");
	
	S32 tatalms;
	char filepath[MAX_PATH];

	{
		m_bInitialised = FALSE;
		
		while (TRUE)
		{
			int32 drive = 'C';
			
			do
			{
				MakeRootPath(m_szCDRomRootPath, drive);
				
				if ( GetDriveType(m_szCDRomRootPath) == DRIVE_CDROM )
				{
					FILE *f;
#ifdef PS2_AUDIO_PATHS
					strcpy(filepath, m_szCDRomRootPath);
					strcat(filepath, PS2StreamedNameTable[0]);
					f = fopen(filepath, "rb");

					if ( !f )
#endif
					{
						strcpy(filepath, m_szCDRomRootPath);
						strcat(filepath, StreamedNameTable[0]);
					
						f = fopen(filepath, "rb");
					}
					if ( f )
					{
						fclose(f);
						
						bool8 bFileNotFound = FALSE;

						for ( int32 i = 0; i < TOTAL_STREAMED_SOUNDS; i++ )
						{
#ifdef PS2_AUDIO_PATHS
							strcpy(filepath, m_szCDRomRootPath);
							strcat(filepath, PS2StreamedNameTable[i]);

							mp3Stream[0] = AIL_open_stream(DIG, filepath, 0);
							if ( !mp3Stream[0] )
#endif
							{
								strcpy(filepath, m_szCDRomRootPath);
								strcat(filepath, StreamedNameTable[i]);

								mp3Stream[0] = AIL_open_stream(DIG, filepath, 0);
							}

							if ( mp3Stream[0] )
							{
								MeasureTrack(&tatalms);
								
								nStreamLength[i] = tatalms;
							}
							else
							{
								bFileNotFound = TRUE;
								break;
							}
						}
						
						if ( !bFileNotFound )
						{
							m_bInitialised = TRUE;
							break;
						}
						else
						{
							m_bInitialised = FALSE;
							continue;
						}
					}
				}
				
			} while ( ++drive <= 'Z' );
					
			if ( !m_bInitialised )
			{
#if GTA_VERSION < GTA3_PC_STEAM && !defined(NO_CDCHECK)
				FrontEndMenuManager.WaitForUserCD();
				if ( FrontEndMenuManager.m_bQuitGameNoCD )
				{
					Terminate();
					return FALSE;
				}
				continue;
#else
				m_bInitialised = TRUE;
#endif
			}
			
			break;
		}
	}

#if GTA_VERSION >= GTA3_PC_11 || defined(NO_CDCHECK)
	// hddaudio
	/**
		Option for user to play audio files directly from hard disk.
		Copy the contents of the PLAY discs Audio directory into your installed Grand Theft Auto III Audio directory.
		Grand Theft Auto III still requires the presence of the PLAY disc when started.
		This may give better performance on some machines (though worse on others).
	**/
	TRACE("hddaudio 1.1 patch");
	{
		int32 streamLength[TOTAL_STREAMED_SOUNDS];
		
		bool8 bFileNotFound = FALSE;
		char rootpath[MAX_PATH];
		
		strcpy(_aHDDPath, m_szCDRomRootPath);
		rootpath[0] = '\0';
		
		FILE *f;

#ifdef PS2_AUDIO_PATHS
		f = fopen(PS2StreamedNameTable[0], "rb");
		if (!f)
#endif

			f = fopen(StreamedNameTable[0], "rb");
		
		if ( f )
		{
			fclose(f);
			
			for ( int32 i = 0; i < TOTAL_STREAMED_SOUNDS; i++ )
			{
#ifdef PS2_AUDIO_PATHS
				strcpy(filepath, rootpath);
				strcat(filepath, PS2StreamedNameTable[i]);

				mp3Stream[0] = AIL_open_stream(DIG, filepath, 0);
				if ( !mp3Stream[0] )
#endif
				{
					strcpy(filepath, rootpath);
					strcat(filepath, StreamedNameTable[i]);

					mp3Stream[0] = AIL_open_stream(DIG, filepath, 0);
				}

				if ( mp3Stream[0] )
				{
					MeasureTrack(&tatalms);
					
					streamLength[i] = tatalms;
				}
				else
				{
					bFileNotFound = TRUE;
					break;
				}
			}
								
		}
		else
			bFileNotFound = TRUE;
		
		if ( !bFileNotFound )
		{
			strcpy(m_szCDRomRootPath, rootpath);
			
			KeepStreamLengths(streamLength);
			
			_bUseHDDAudio = TRUE;
		}
		else
			_bUseHDDAudio = FALSE;
	}
#endif
#ifdef AUDIO_CACHE
	cacheFile = fopen("audio\\sound.cache", "wb");
	fwrite(nStreamLength, sizeof(uint32), TOTAL_STREAMED_SOUNDS, cacheFile);
	fclose(cacheFile);
	}
#endif

	TRACE("stream");
	{
		ResetStreams();
	}
	
	AllocateSamples2D();
	
	TRACE("providerset");
	{
		_bSampmanInitialised = TRUE;

#ifdef EXTERNAL_3D_SOUND
		U32 n;
		StartFast2DProvider(n, m_nNumberOfProviders);
		
		if ( n == m_nNumberOfProviders )
		{
			Terminate();
			return FALSE;
		}
#endif
	}
	
	TRACE("bank");
	
	LoadSampleBank(SFX_BANK_0);
	
	// mp3
	TRACE("mp3");
	{
		StartMP3Player();
	}
	
	TRACE("end");
	
	return TRUE;
}

static void
CloseStreams(void)
{
	for ( int32 i = 0; i < MAX_STREAMS; i++ )
	{
		if ( mp3Stream[i] )
		{
			AIL_pause_stream(mp3Stream[i], 1);
			AIL_close_stream(mp3Stream[i]);
			mp3Stream[i] = NULL;
		}
	}
}

static void
ReleaseSamples2D(void)
{
	for ( int32 i = 0; i < MAX2DCHANNELS; i++ )
	{
		if ( opened_2dsamples[i] )
		{
			AIL_release_sample_handle(opened_2dsamples[i]);
			opened_2dsamples[i] = NULL;
		}
	}
}

void
cSampleManager::Terminate(void)
{
	CloseStreams();
	
	ReleaseSamples2D();

#ifdef EXTERNAL_3D_SOUND
	release_existing();
#endif
	
	_DeleteMP3Entries();
	
	if ( nSampleBankMemoryStartAddress[SFX_BANK_0] != 0 )
	{
		AIL_mem_free_lock((void *)nSampleBankMemoryStartAddress[SFX_BANK_0]);
		nSampleBankMemoryStartAddress[SFX_BANK_0] = 0;
	}

	if ( nSampleBankMemoryStartAddress[SFX_BANK_PED_COMMENTS] != 0 )
	{
		AIL_mem_free_lock((void *)nSampleBankMemoryStartAddress[SFX_BANK_PED_COMMENTS]);
		nSampleBankMemoryStartAddress[SFX_BANK_PED_COMMENTS] = 0;
	}
	
	if ( DIG )
	{
		AIL_close_digital_driver(DIG);
		DIG = NULL;
	}
	
	AIL_shutdown();
	
	_bSampmanInitialised = FALSE;
}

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

char
cSampleManager::GetCDAudioDriveLetter(void)
{
#if GTA_VERSION >= GTA3_PC_11 || defined(NO_CDCHECK)
	if (_bUseHDDAudio)
	{
		if ( strlen(_aHDDPath) != 0 )
			return _aHDDPath[0];
		else
			return '\0';
	}
	else
	{
		if ( strlen(m_szCDRomRootPath) != 0 )
			return m_szCDRomRootPath[0];
		else
			return '\0';
	}
#else
	if ( strlen(m_szCDRomRootPath) != 0 )
		return m_szCDRomRootPath[0];
	else
		return '\0';
#endif
}

void
cSampleManager::UpdateEffectsVolume(void) //[Y], cSampleManager::UpdateSoundBuffers ?
{
	if ( _bSampmanInitialised )
	{
		for ( int32 i = 0; i < MAXCHANNELS+MAX2DCHANNELS; i++ )
		{
#ifdef EXTERNAL_3D_SOUND
			if ( i < MAXCHANNELS )
			{
				if ( opened_samples[i] && GetChannelUsedFlag(i) )
				{
					if ( nChannelVolume[i] )
					{
						AIL_set_3D_sample_volume(opened_samples[i],
								m_nEffectsFadeVolume * nChannelVolume[i] * m_nEffectsVolume >> 14);
					}
				}
			}
			else
#endif
			{
				if ( opened_2dsamples[i - MAXCHANNELS] )
				{
					if ( GetChannelUsedFlag(i - MAXCHANNELS) )
					{
						if ( nChannelVolume[i - MAXCHANNELS] )
						{
							AIL_set_sample_volume(opened_2dsamples[i - MAXCHANNELS],
									m_nEffectsFadeVolume * nChannelVolume[i - MAXCHANNELS] * m_nEffectsVolume >> 14);
						}
					}
				}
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
