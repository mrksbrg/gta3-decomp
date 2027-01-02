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
#ifdef AUDIO_OAL_USE_OPUS
#include <opusfile.h>
#endif
#include "SampleMp3.h"

extern bool8 _bSampmanInitialised;

extern int           prevprovider;
extern int           curprovider;
extern int           usingEAX;
extern int           usingEAX3;
extern ALCdevice    *ALDevice;
extern ALCcontext   *ALContext;
extern unsigned int _maxSamples;
extern float        _fPrevEaxRatioDestination;
extern bool         _effectsSupported;
extern bool         _usingEFX;
extern float        _fEffectsLevel;
extern ALuint       ALEffect;
extern ALuint       ALEffectSlot;

struct
{
	const char *id;
	char name[256];
	int sources;
	bool bSupportsFx;
}providers[MAXPROVIDERS];

extern int defaultProvider;

extern FILE *fpSampleDescHandle;
#ifdef OPUS_SFX
extern OggOpusFile *fpSampleDataHandle;
#else
extern FILE *fpSampleDataHandle;
#endif
extern int8  gBankLoaded                  [MAX_SFX_BANKS];
extern int32 nSampleBankDiscStartOffset   [MAX_SFX_BANKS];
extern int32 nSampleBankSize              [MAX_SFX_BANKS];
extern uintptr nSampleBankMemoryStartAddress[MAX_SFX_BANKS];

extern int32 nPedSlotSfx    [MAX_PEDSFX];
extern int32 nPedSlotSfxAddr[MAX_PEDSFX];
extern uint8 nCurrentPedSlot;

extern CChannel aChannel[NUM_CHANNELS];
extern uint8 nChannelVolume[NUM_CHANNELS];

extern uint32 nStreamLength[TOTAL_STREAMED_SOUNDS];

extern ALuint ALStreamSources[MAX_STREAMS][2];
extern ALuint ALStreamBuffers[MAX_STREAMS][NUM_STREAMBUFFERS];

extern uint32 nNumMP3s;
extern tMP3Entry* _pMP3List;
extern char _mp3DirectoryPath[MAX_PATH];
extern CStream    *aStream[MAX_STREAMS];
extern uint8      nStreamPan   [MAX_STREAMS];
extern uint8      nStreamVolume[MAX_STREAMS];
extern uint32 _CurMP3Index;
extern int32 _CurMP3Pos;
extern bool8 _bIsMp3Active;

extern EAXLISTENERPROPERTIES FinishEAX3;

static bool8
IsThisTrackAt16KHz(uint32 track)
{
	return track == STREAMED_SOUND_RADIO_CHAT;
}

bool IsFXSupported()
{
	return _effectsSupported; // usingEAX || usingEAX3 || _usingEFX;
}

void EAX_SetAll(const EAXLISTENERPROPERTIES *allparameters)
{
	if ( usingEAX || usingEAX3 )
		EAX3_Set(ALEffect, allparameters);
	else
		EFX_Set(ALEffect, allparameters);
}

static void
AddProvider(ALDeviceList *pDeviceList, int i, int &n)
{
	if ( n < MAXPROVIDERS )
	{
		providers[n].id = pDeviceList->GetDeviceName(i);
		strcpy(providers[n].name, "OPENAL SOFT");
		providers[n].sources = pDeviceList->GetMaxNumSources(i);
		SampleManager.Set3DProviderName(n, providers[n].name);
		n++;
	}
}

static bool
HasEaxExtension(int i, ALDeviceList *pDeviceList)
{
	return alGetEnumValue("AL_EFFECT_EAXREVERB") != 0
		|| pDeviceList->IsExtensionSupported(i, ADEXT_EAX2)
		|| pDeviceList->IsExtensionSupported(i, ADEXT_EAX3) 
		|| pDeviceList->IsExtensionSupported(i, ADEXT_EAX4)
		|| pDeviceList->IsExtensionSupported(i, ADEXT_EAX5);
}

static void
add_providers()
{
	SampleManager.SetNum3DProvidersAvailable(0);
	
	static ALDeviceList DeviceList;
	ALDeviceList *pDeviceList = &DeviceList;

	if ((pDeviceList) && (pDeviceList->GetNumDevices()))
	{
		const int devNumber = Min(pDeviceList->GetNumDevices(), MAXPROVIDERS);
		int n = 0;
		
		//for (int i = 0; i < devNumber; i++) 
		int i = pDeviceList->GetDefaultDevice();
		{
			AddProvider(pDeviceList, i, n);

			if ( HasEaxExtension(i, pDeviceList) )
			{
				providers[n - 1].bSupportsFx = true;
				if ( n < MAXPROVIDERS )
				{
					providers[n].id = pDeviceList->GetDeviceName(i);
					strcpy(providers[n].name, "OPENAL SOFT EAX");
					providers[n].sources = pDeviceList->GetMaxNumSources(i);
					providers[n].bSupportsFx = true;
					SampleManager.Set3DProviderName(n, providers[n].name);
					n++;
				}
				
				if ( n < MAXPROVIDERS )
				{
					providers[n].id = pDeviceList->GetDeviceName(i);
					strcpy(providers[n].name, "OPENAL SOFT EAX3");
					providers[n].sources = pDeviceList->GetMaxNumSources(i);
					providers[n].bSupportsFx = true;
					SampleManager.Set3DProviderName(n, providers[n].name);
					n++;
				}
			}
		}
		SampleManager.SetNum3DProvidersAvailable(n);
	
		for(int j=n;j<MAXPROVIDERS;j++)
			SampleManager.Set3DProviderName(j, NULL);
		
		// devices are gone now
		//defaultProvider = pDeviceList->GetDefaultDevice();
		//if ( defaultProvider > MAXPROVIDERS )
		defaultProvider = 0;
	}
}

static void
release_existing()
{
	if ( IsFXSupported() )
	{
		if ( alIsEffect(ALEffect) )
		{
			alEffecti(ALEffect, AL_EFFECT_TYPE, AL_EFFECT_NULL);
		}
		
		if (alIsAuxiliaryEffectSlot(ALEffectSlot))
		{
			alAuxiliaryEffectSloti(ALEffectSlot, AL_EFFECTSLOT_EFFECT, AL_EFFECT_NULL);
		}
	}
	
	DEV("release_existing()\n");
}

static void
ChooseReverb(int index)
{
	if ( !strcmp(&providers[index].name[strlen(providers[index].name) - strlen(" EAX3")], " EAX3") 
			&& alcIsExtensionPresent(ALDevice, (ALCchar*)ALC_EXT_EFX_NAME) )
	{
	
		usingEAX = 1;
		usingEAX3 = 1;
		alAuxiliaryEffectSloti(ALEffectSlot, AL_EFFECTSLOT_EFFECT, ALEffect);
		EAX_SetAll(&FinishEAX3);

		DEV("EAX3\n");
	}
	else if ( alcIsExtensionPresent(ALDevice, (ALCchar*)ALC_EXT_EFX_NAME) )
	{
	
		if ( !strcmp(&providers[index].name[strlen(providers[index].name) - strlen(" EAX")], " EAX"))
		{
			usingEAX = 1;
			DEV("EAX1\n");
		}
		else
		{
			_usingEFX = true;
			DEV("EFX\n");
		}
		alAuxiliaryEffectSloti(ALEffectSlot, AL_EFFECTSLOT_EFFECT, ALEffect);
		EAX_SetAll(&EAX30_ORIGINAL_PRESETS[EAX_ENVIRONMENT_CAVE]);
	}
}

static bool8
set_new_provider(int index)
{
	if ( curprovider == index )
		return TRUE;
	
	curprovider = index;
	
	release_existing();
	
	if ( curprovider != -1 )
	{
		DEV("set_new_provider()\n");
		
		usingEAX = 0;
		usingEAX3 = 0;
		_usingEFX = false;
		
		ChooseReverb(index);
		
		//SampleManager.SetSpeakerConfig(speaker_type);

		if ( IsFXSupported() )
		{
			for ( int32 i = 0; i < MAXCHANNELS; i++ )
				aChannel[i].SetReverbMix(ALEffectSlot, 0.0f);
		}
		
		return TRUE;
	}
	
	return FALSE;
}

cSampleManager::cSampleManager(void)
{
	;
}

cSampleManager::~cSampleManager(void)
{
	
}

void cSampleManager::SetSpeakerConfig(int32 nConfig)
{

}

uint32 cSampleManager::GetMaximumSupportedChannels(void)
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

int8 cSampleManager::GetCurrent3DProviderIndex(void)
{
	return curprovider;
}

static bool
SwitchBackToProvider(int savedprovider, uint8 numProviders)
{
	return savedprovider != -1 && savedprovider < numProviders && set_new_provider(savedprovider);
}

int8 cSampleManager::SetCurrent3DProvider(uint8 nProvider)
{
	int savedprovider = curprovider;

	nProvider = Clamp(nProvider, 0, m_nNumberOfProviders - 1);

	if ( set_new_provider(nProvider) )
		return curprovider;
	else if ( SwitchBackToProvider(savedprovider, m_nNumberOfProviders) )
		return curprovider;
	else
		return curprovider;
}

#ifdef _WIN32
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
#endif

#ifndef _WIN32
static bool8
ReadTargetOfLink(char const *path, char *out)
{
	struct stat sb;

	if (lstat(path, &sb) == -1) {
		perror("lstat: ");
		return FALSE;
	}

	if (S_ISLNK(sb.st_mode)) {
		char* linkname = (char*)alloca(sb.st_size + 1);
		if (linkname == NULL) {
			fprintf(stderr, "insufficient memory\n");
			return FALSE;
		}

		if (readlink(path, linkname, sb.st_size + 1) < 0) {
			perror("readlink: ");
			return FALSE;
		}
		linkname[sb.st_size] = '\0';
		strcpy(out, linkname);
		return TRUE;
	} else {
		return FALSE;
	}
}
#endif

static bool8
_ResolveLink(char const *path, char *out)
{
#ifdef _WIN32
	size_t len = strlen(path);
	if (len < 4 || strcmp(&path[len - 4], ".lnk") != 0)
		return FALSE;
		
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
#else
	return ReadTargetOfLink(path, out);
#endif
}

static void
SetLinkPath(tMP3Entry *e, bool8 bShortcut, WIN32_FIND_DATA fd, char *filepath)
{
	if ( bShortcut )
	{
		e->pLinkPath = new char [MAX_PATH + sizeof(fd.cFileName)];
		strcpy(e->pLinkPath, filepath);
	}
	else
	{
		e->pLinkPath = NULL;
	}
}

static void
ResolveShortcut(bool8 &bShortcut, char *filepath)
{
	if ( _ResolveLink(filepath, filepath) )
	{
		OutputDebugString("Resolving Link");
		OutputDebugString(filepath);
		bShortcut = TRUE;
	}
	else
		bShortcut = FALSE;
}

static void
FillNewEntry(bool8 bShortcut, int total_ms, WIN32_FIND_DATA fd, char *filepath)
{
	_pMP3List->nTrackLength = total_ms;
	_pMP3List->pNext = NULL;

	if (bShortcut)
	{
		_pMP3List->pLinkPath = new char[MAX_PATH + sizeof(fd.cFileName)];
		strcpy(_pMP3List->pLinkPath, filepath);
	}
	else
	{
		_pMP3List->pLinkPath = NULL;
	}
}

static bool8
FindMP3Folder(char (&path)[MAX_PATH])
{
	if (getcwd(_mp3DirectoryPath, MAX_PATH) == NULL) {
		perror("getcwd: ");
		return FALSE;
	}

	if (strlen(_mp3DirectoryPath) + 1 > MAX_PATH - 10) {
		// This is not gonna end well
		printf("MP3 folder path is too long, no place left for file names. MP3 finding aborted.\n");
		return FALSE;
	}
	
	OutputDebugString("Finding MP3s...");
	strcpy(path, _mp3DirectoryPath);
	strcat(path, "\\MP3\\");

#if !defined(_WIN32)
	char *actualPath = casepath(path);
	if (actualPath) {
		strcpy(path, actualPath);
		free(actualPath);
	}
#endif
	
	strcpy(_mp3DirectoryPath, path);
	OutputDebugString(_mp3DirectoryPath);
	
	strcat(path, "*");
	return TRUE;
}

static bool
ResolveFirstLink(char *filepath, size_t filepathlen, bool8 &bShortcut)
{
	if (_ResolveLink(filepath, filepath))
	{
		OutputDebugString("Resolving Link");
		OutputDebugString(filepath);
		bShortcut = TRUE;
	}
	else
	{
		bShortcut = FALSE;
		if (filepathlen > MAX_PATH) {
			return false;
		}
	}
	return true;
}

static bool
MeasureMP3(char *filepath, int &total_ms)
{
	if (aStream[0] && aStream[0]->Open(filepath))
	{
		total_ms = aStream[0]->GetLengthMS();
		aStream[0]->Close();
		return true;
	}

	strcat(filepath, " - NOT A VALID MP3");
	OutputDebugString(filepath);
	return false;
}

static bool
StartMP3List(const WIN32_FIND_DATA &fd, char *filepath, int total_ms, bool8 bShortcut)
{
	OutputDebugString(fd.cFileName);

	_pMP3List = new tMP3Entry;

	if (_pMP3List == NULL)
		return false;

	nNumMP3s = 1;

	strcpy(_pMP3List->aFilename, fd.cFileName);

	FillNewEntry(bShortcut, total_ms, fd, filepath);
	return true;
}

static void
FillMP3(tMP3Entry *e, const WIN32_FIND_DATA &fd, int total_ms)
{
	strcpy(e->aFilename, fd.cFileName);
	e->nTrackLength = total_ms;
	e->pNext = NULL;
}

// A file in the folder of the MP3s, and what is found out about it
struct tFoundMP3File
{
	const WIN32_FIND_DATA *fd;
	char *filepath;
	size_t filepathlen;
	bool8 *bShortcut;
	int *total_ms;
};

static bool
AppendMP3(const tFoundMP3File &file, tMP3Entry *&pList)
{
	if ( !(file.filepathlen > 0) )
		return true;
	ResolveShortcut(*file.bShortcut, file.filepath);
	
	if ( !MeasureMP3(file.filepath, *file.total_ms) )
		return true;
	OutputDebugString(file.fd->cFileName);
	
	pList->pNext = new tMP3Entry;
	
	tMP3Entry *e = pList->pNext;
	
	if ( e == NULL )
		return false;
	
	pList = pList->pNext;
	
	FillMP3(e, *file.fd, *file.total_ms);
	
	SetLinkPath(e, *file.bShortcut, *file.fd, file.filepath);
	
	nNumMP3s++;
	
	OutputDebugString(file.fd->cFileName);
	return true;
}

static bool
BeginWithMP3(const tFoundMP3File &file, tMP3Entry *&pList, bool8 &bInitFirstEntry)
{
	if (!(file.filepathlen > 0))
		return false;
	if (!ResolveFirstLink(file.filepath, file.filepathlen, *file.bShortcut))
		return true;
	if ( !MeasureMP3(file.filepath, *file.total_ms) )
		return true;
	if ( !StartMP3List(*file.fd, file.filepath, *file.total_ms, *file.bShortcut) )
		return false;

	pList = _pMP3List;

	bInitFirstEntry = FALSE;
	return true;
}

static bool
AddMP3(const WIN32_FIND_DATA &fd, char *filepath, size_t filepathlen, bool8 &bShortcut, int &total_ms, tMP3Entry *&pList, bool8 &bInitFirstEntry)
{
	if ( bInitFirstEntry )
	{
		if ( !BeginWithMP3({ &fd, filepath, filepathlen, &bShortcut, &total_ms }, pList, bInitFirstEntry) )
			return false;
	}
	else
	{
		if ( !AppendMP3({ &fd, filepath, filepathlen, &bShortcut, &total_ms }, pList) )
			return false;
	}
	return true;
}

static void
_FindMP3s(void)
{
	tMP3Entry *pList;
	bool8 bShortcut;	
	bool8 bInitFirstEntry;	
	HANDLE hFind;
	char path[MAX_PATH];
	int total_ms;
	WIN32_FIND_DATA fd;
	char filepath[MAX_PATH + sizeof(fd.cFileName)];
	
	if (!FindMP3Folder(path))
		return;
	
	hFind = FindFirstFile(path, &fd);
	
	if ( hFind == INVALID_HANDLE_VALUE ) 
	{
		return;
	}

	bShortcut = FALSE;
	bInitFirstEntry = TRUE;

	do
	{	
		strcpy(filepath, _mp3DirectoryPath);
		strcat(filepath, fd.cFileName);
			
		if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, ".."))
			continue;

		size_t filepathlen = strlen(filepath);

		if ( !AddMP3(fd, filepath, filepathlen, bShortcut, total_ms, pList, bInitFirstEntry) )
			break;
	} while (FindNextFile(hFind, &fd));

	FindClose(hFind);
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
		
		if ( e->pLinkPath != NULL )
		{
#ifndef FIX_BUGS
			delete   e->pLinkPath; // BUG: should be delete []
#else
			delete[] e->pLinkPath;
#endif
			e->pLinkPath = NULL;
		}
		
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

static void
ResetSampleBanks()
{
	fpSampleDescHandle = NULL;
	fpSampleDataHandle = NULL;
	
	for ( int32 i = 0; i < MAX_SFX_BANKS; i++ )
	{
		gBankLoaded[i]                   = LOADING_STATUS_NOT_LOADED;
		nSampleBankDiscStartOffset[i]    = 0;
		nSampleBankSize[i]               = 0;
		nSampleBankMemoryStartAddress[i] = 0;
	}
}

static void
SetUpListener()
{
	alListenerf (AL_GAIN,     1.0f);
	alListener3f(AL_POSITION, 0.0f, 0.0f, 0.0f);
	alListener3f(AL_VELOCITY, 0.0f, 0.0f, 0.0f);
	ALfloat orientation[6] = { 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
	alListenerfv(AL_ORIENTATION, orientation);
	
	alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);
}

static void
SetUpStreamSources()
{
	alGenSources(MAX_STREAMS*2, ALStreamSources[0]);
	for ( int32 i = 0; i < MAX_STREAMS; i++ )
	{
		alGenBuffers(NUM_STREAMBUFFERS, ALStreamBuffers[i]); 
		alSourcei(ALStreamSources[i][0], AL_SOURCE_RELATIVE, AL_TRUE);
		alSource3f(ALStreamSources[i][0], AL_POSITION, 0.0f, 0.0f, 0.0f);
		alSourcef(ALStreamSources[i][0], AL_GAIN, 1.0f);
		alSourcei(ALStreamSources[i][1], AL_SOURCE_RELATIVE, AL_TRUE);
		alSource3f(ALStreamSources[i][1], AL_POSITION, 0.0f, 0.0f, 0.0f);
		alSourcef(ALStreamSources[i][1], AL_GAIN, 1.0f);
	}
}

static void
SetUpChannels()
{
	CChannel::InitChannels();

	for ( int32 i = 0; i < MAXCHANNELS; i++ )
		aChannel[i].Init(i);
	for ( int32 i = 0; i < MAX2DCHANNELS; i++ )
		aChannel[MAXCHANNELS+i].Init(MAXCHANNELS+i, true);
}

static void
ResetStreams()
{
	for ( int32 i = 0; i < MAX_STREAMS; i++ )
	{
		aStream[i]->Close();

		nStreamVolume[i] = 100;
		nStreamPan[i]    = 63;
	}
}

static void
ChooseFirstMP3()
{
	nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] = 0;
	
	for ( tMP3Entry *e = _pMP3List; e != NULL; e = e->pNext )
	{
		e->nTrackStreamPos = nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER];
		nStreamLength[STREAMED_SOUND_RADIO_MP3_PLAYER] += e->nTrackLength;
	}
	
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
	
	int32 randval;
	if ( bUseRandomTable )
		randval = AudioManager.m_anRandomTable[1];
	else
		randval = localtm->tm_sec * localtm->tm_min;
	
	_CurMP3Index = randval % nNumMP3s;
	
	tMP3Entry *randmp3 = _pMP3List;
	for ( int32 i = randval % nNumMP3s; i > 0; --i)
		randmp3 = randmp3->pNext;
	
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
InitialiseMP3s(void)
{
	nNumMP3s = 0;
	
	_pMP3List = NULL;
	
	_FindMP3s();
	
	if ( nNumMP3s != 0 )
	{
		ChooseFirstMP3();
	}
	else
		_CurMP3Pos = 0;
	
	_bIsMp3Active = FALSE;
}

static void
ResetProviders(void)
{
	curprovider = -1;
	prevprovider = -1;
		
	_usingEFX = false;
	usingEAX =0;
	usingEAX3=0;
		
	_fEffectsLevel = 0.0f;
		
	_maxSamples = 0;
	
	ALDevice = NULL;
	ALContext = NULL;
}

static void
ResetPedSlots(void)
{
	for ( int32 i = 0; i < MAX_PEDSFX; i++ )
	{
		nPedSlotSfx[i]     = NO_SAMPLE;
		nPedSlotSfxAddr[i] = 0;
	}
	
	nCurrentPedSlot = 0;
}

static void
ResetProvidersAndSamples()
{
	{
		ResetProviders();
	}

	{
		ResetSampleBanks();
	}

	{
		ResetPedSlots();
	}
}

static void
OpenDeviceAndContext(int index)
{
	ALCint attr[] = {ALC_FREQUENCY,MAX_FREQ,
					ALC_MONO_SOURCES, MAX_DIGITAL_MIXER_CHANNELS - MAX2DCHANNELS,
					ALC_STEREO_SOURCES, MAX2DCHANNELS,
					0,
					};

	ALDevice  = alcOpenDevice(providers[index].id);
	ASSERT(ALDevice != NULL);

	ALContext = alcCreateContext(ALDevice, attr);
	ASSERT(ALContext != NULL);

	alcMakeContextCurrent(ALContext);
}

static void
SetUpSources(int index)
{
	SetUpListener();

	if ( alcIsExtensionPresent(ALDevice, (ALCchar*)ALC_EXT_EFX_NAME) )
	{
		_effectsSupported = providers[index].bSupportsFx;
		alGenAuxiliaryEffectSlots(1, &ALEffectSlot);
		alGenEffects(1, &ALEffect);
	}

	SetUpStreamSources();

	SetUpChannels();
}

static void
SetUpReverb(void)
{
	if ( IsFXSupported() )
	{
		/**/
		alAuxiliaryEffectSloti(ALEffectSlot, AL_EFFECTSLOT_EFFECT, ALEffect);
		/**/
		
		for ( int32 i = 0; i < MAXCHANNELS; i++ )
			aChannel[i].SetReverbMix(ALEffectSlot, 0.0f);
	}
}

static void
ResetSamples(tSample *samples)
{
	for ( int32 i = 0; i < TOTAL_AUDIO_SAMPLES; i++ )
	{
		samples[i].nOffset    = 0;
		samples[i].nSize      = 0;
		samples[i].nFrequency = 22050;
		samples[i].nLoopStart = 0;
		samples[i].nLoopEnd   = -1;
	}
}

static bool
OpenStreamToMeasure(int32 i)
{
	return
#ifdef PS2_AUDIO_PATHS
		aStream[0]->Open(PS2StreamedNameTable[i], IsThisTrackAt16KHz(i) ? 16000 : 32000) || 
#endif
		aStream[0]->Open(StreamedNameTable[i], IsThisTrackAt16KHz(i) ? 16000 : 32000);
}

static void
MeasureStream(int32 i)
{
	if(aStream[0] && OpenStreamToMeasure(i))
	{
		uint32 tatalms = aStream[0]->GetLengthMS();
		aStream[0]->Close();
		nStreamLength[i] = tatalms;
	} else
		USERERROR("Can't open '%s'\n", StreamedNameTable[i]);
}

static void
FindStreamLengths(void)
{
#ifdef AUDIO_CACHE
	FILE *cacheFile = fcaseopen("audio\\sound.cache", "rb");
	if (cacheFile) {
		debug("Loadind audio cache (If game crashes around here, then your cache is corrupted, remove audio/sound.cache)\n");
		fread(nStreamLength, sizeof(uint32), TOTAL_STREAMED_SOUNDS, cacheFile);
		fclose(cacheFile);
	} else
	{
		debug("Cannot load audio cache\n");
#endif

		for ( int32 i = 0; i < TOTAL_STREAMED_SOUNDS; i++ )
		{	
			MeasureStream(i);
		}
#ifdef AUDIO_CACHE
		cacheFile = fcaseopen("audio\\sound.cache", "wb");
		if(cacheFile) {
			debug("Saving audio cache\n");
			fwrite(nStreamLength, sizeof(uint32), TOTAL_STREAMED_SOUNDS, cacheFile);
			fclose(cacheFile);
		} else {
			debug("Cannot save audio cache\n");
		}
	}
#endif
}

void
cSampleManager::SetStartValues(void)
{
	{
		ResetSamples(m_aSamples);
		
		m_nEffectsVolume     = MAX_VOLUME;
		m_nMusicVolume       = MAX_VOLUME;
		m_nEffectsFadeVolume = MAX_VOLUME;
		m_nMusicFadeVolume   = MAX_VOLUME;
	
		m_nMonoMode = 0;
	}
	
	ResetProvidersAndSamples();
	
	{
		for ( int32 i = 0; i < NUM_CHANNELS; i++ )
			nChannelVolume[i] = 0;
	}
}

static bool
HasDefaultProvider(uint8 numProviders)
{
	return defaultProvider >= 0 && defaultProvider < numProviders;
}

bool8
cSampleManager::Initialise(void)
{
	if ( _bSampmanInitialised )
		return TRUE;

	EFXInit();

	for(int i = 0; i < MAX_STREAMS; i++)
		aStream[i] = new CStream(ALStreamSources[i], ALStreamBuffers[i]);

	CStream::Initialise();

	SetStartValues();

	add_providers();

	{
		int index = 0;
		_maxSamples = Min(MAXCHANNELS, providers[index].sources);
		
		OpenDeviceAndContext(index);
	
		const char* ext=(const char*)alGetString(AL_EXTENSIONS);
		ASSERT(strstr(ext,"AL_SOFT_loop_points")!=NULL);
		if ( strstr(ext,"AL_SOFT_loop_points")==NULL )
		{
			Terminate();
			return FALSE;
		}
		
		SetUpSources(index);
		
		SetUpReverb();
	}
	
	{	
		for ( int32 i = 0; i < TOTAL_STREAMED_SOUNDS; i++ )
			nStreamLength[i] = 0;
	}

	FindStreamLengths();

	{
		if ( !InitialiseSampleBanks() )
		{
			Terminate();
			return FALSE;
		}
		
		nSampleBankMemoryStartAddress[SFX_BANK_0] = (uintptr)malloc(nSampleBankSize[SFX_BANK_0]);
		ASSERT(nSampleBankMemoryStartAddress[SFX_BANK_0] != 0);
		
		if ( nSampleBankMemoryStartAddress[SFX_BANK_0] == 0 )
		{
			Terminate();
			return FALSE;
		}
		
		nSampleBankMemoryStartAddress[SFX_BANK_PED_COMMENTS] = (uintptr)malloc(PED_BLOCKSIZE*MAX_PEDSFX);
		ASSERT(nSampleBankMemoryStartAddress[SFX_BANK_PED_COMMENTS] != 0);
	
		LoadSampleBank(SFX_BANK_0);
	}
	
	{
		ResetStreams();
	}

	{
		_bSampmanInitialised = TRUE;
		
		if ( HasDefaultProvider(m_nNumberOfProviders) )
		{
			set_new_provider(defaultProvider);
		}
		else
		{
			Terminate();
			return FALSE;
		}
	}

	{
		InitialiseMP3s();
	}
	
	return TRUE;
}

static void
DeleteEffects()
{
	if ( alIsEffect(ALEffect) )
	{
		alEffecti(ALEffect, AL_EFFECT_TYPE, AL_EFFECT_NULL);
		alDeleteEffects(1, &ALEffect);
		ALEffect = AL_EFFECT_NULL;
	}
	
	if (alIsAuxiliaryEffectSlot(ALEffectSlot))
	{
		alAuxiliaryEffectSloti(ALEffectSlot, AL_EFFECTSLOT_EFFECT, AL_EFFECT_NULL);
		
		alDeleteAuxiliaryEffectSlots(1, &ALEffectSlot);
		ALEffectSlot = AL_EFFECTSLOT_NULL;
	}
}

static void
FreeSampleBank(int32 nBank)
{
	if ( nSampleBankMemoryStartAddress[nBank] != 0 )
	{
		free((void *)nSampleBankMemoryStartAddress[nBank]);
		nSampleBankMemoryStartAddress[nBank] = 0;
	}
}

void
cSampleManager::Terminate(void)
{
	for (int32 i = 0; i < MAX_STREAMS; i++)
		aStream[i]->Close();

	for ( int32 i = 0; i < NUM_CHANNELS; i++ )
		aChannel[i].Term();
	
	if ( IsFXSupported() )
	{
		DeleteEffects();
	}
	
	for ( int32 i = 0; i < MAX_STREAMS; i++ )
	{
		alDeleteBuffers(NUM_STREAMBUFFERS, ALStreamBuffers[i]);
	}
	alDeleteSources(MAX_STREAMS*2, ALStreamSources[0]);
	
	CChannel::DestroyChannels();
	
	if ( ALContext )
	{
		alcMakeContextCurrent(NULL);
		alcSuspendContext(ALContext);
		alcDestroyContext(ALContext);
	}
	if ( ALDevice )
		alcCloseDevice(ALDevice);
	
	ALDevice = NULL;
	ALContext = NULL;
	
	_fPrevEaxRatioDestination = 0.0f;
	_usingEFX                 = false;
	_fEffectsLevel            = 0.0f;

	_DeleteMP3Entries();

	CStream::Terminate();

	for(int32 i = 0; i < MAX_STREAMS; i++)
		delete aStream[i];

	FreeSampleBank(SFX_BANK_0);

	FreeSampleBank(SFX_BANK_PED_COMMENTS);
	
	_bSampmanInitialised = FALSE;
}
#endif
