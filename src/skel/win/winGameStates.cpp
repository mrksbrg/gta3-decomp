#if defined RW_D3D9 || defined RWLIBS || defined __MWERKS__

#define _WIN32_WINDOWS 0x0500
#define WINVER 0x0500

#include <winerror.h>
#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>

#include <windowsx.h>
#include <basetsd.h>

#include <regstr.h>
#include <shlobj.h>

#include <dbt.h>

#pragma warning( push )
#pragma warning( disable : 4005)

#ifdef __MWERKS__
#define MAPVK_VK_TO_CHAR (2) // this is missing from codewarrior win32 headers - but it gets used ... how?
#endif

#include <ddraw.h>
#include <DShow.h>
#pragma warning( pop )

#define WITHD3D
#define WITHDINPUT
#include "common.h"
#include "harness.h"
#if (defined(_MSC_VER))
#include <tchar.h>
#endif /* (defined(_MSC_VER)) */
#include <stdio.h>
#include "rwcore.h"
#include "resource.h"
#include "skeleton.h"
#include "platform.h"
#include "crossplatform.h"
#include "winShared.h"

#define PSGLOBAL(var) (((psGlobalType *)(RsGlobal.ps))->var)

#include "main.h"
#include "FileMgr.h"
#include "Text.h"
#include "Pad.h"
#include "Timer.h"
#include "DMAudio.h"
#include "ControllerConfig.h"
#include "Frontend.h"
#include "Game.h"
#include "PCSave.h"
#include "AnimViewer.h"
#include "MemoryMgr.h"

#ifdef PS2_MENU
#include "MemoryCard.h"
#include "Font.h"
#endif
#include "winGameStates.h"

extern RwUInt32 gGameState;

extern void PlayMovieInWindow(int cmdShow, const char* szFile);
extern void CloseClip(void);

void
PlayGameFrame(void)
{
	float ms = (float)CTimer::GetCurrentTimeInCycles() / (float)CTimer::GetCyclesPerMillisecond();
	if ( RwInitialised )
	{
		if (!CMenuManager::m_PrefsFrameLimiter || (1000.0f / (float)RsGlobal.maxFPS) < ms)
			RsEventHandler(rsIDLE, (void *)TRUE);
	}
}

void
SetDefaultResolution(void)
{
	if ( defaultFullscreenRes )
	{
		defaultFullscreenRes = FALSE;
		FrontEndMenuManager.m_nPrefsVideoMode = GcurSelVM;
		FrontEndMenuManager.m_nDisplayVideoMode = GcurSelVM;
	}
}

static void
PlayTitles(int cmdShow)
{
	if ( CMenuManager::OS_Language == LANG_FRENCH || CMenuManager::OS_Language == LANG_GERMAN )
		PlayMovieInWindow(cmdShow, "movies\\GTAtitlesGER.mpg");
	else
		PlayMovieInWindow(cmdShow, "movies\\GTAtitles.mpg");
}

void
StartGameEngine(void)
{
#ifdef NO_MOVIES
	if (!gbNoMovies)
#endif
	CloseClip();
#ifndef FIX_BUGS
	CoUninitialize();
#endif
	
#ifdef FIX_BUGS
	// draw one frame because otherwise we'll end up looking at black screen for a while if vsync is on
	RsCameraShowRaster(Scene.camera);
#endif

#ifdef PS2_MENU
	extern char version_name[64];
	if ( CGame::frenchGame || CGame::germanGame )
		LoadingScreen(NULL, version_name, "loadsc24");
	else
		LoadingScreen(NULL, version_name, "loadsc0");
	
	printf("Into TheGame!!!\n");
#else				
	LoadingScreen(nil, nil, "loadsc0");
#endif
	if ( !CGame::InitialiseOnceAfterRW() )
		RsGlobal.quit = TRUE;
}

#ifdef PS2_MENU
static bool
IsThereARecentSavedGame(void)
{
	return TheMemoryCard.CheckCardInserted(CARD_ONE) == CMemoryCard::NO_ERR_SUCCESS
		&& TheMemoryCard.ChangeDirectory(CARD_ONE, TheMemoryCard.Cards[CARD_ONE].dir)
		&& TheMemoryCard.FindMostRecentFileName(CARD_ONE, TheMemoryCard.MostRecentFile) == true
		&& TheMemoryCard.CheckDataNotCorrupt(TheMemoryCard.MostRecentFile);
}
#endif

void
InitPlayingGame(void)
{
#ifdef PS2_MENU
	CGame::Initialise("DATA\\GTA3.DAT");
	
	//LoadingScreen("Starting Game", NULL, GetRandomSplashScreen());

	if (IsThereARecentSavedGame())
	{
		strcpy(TheMemoryCard.LoadFileName, TheMemoryCard.MostRecentFile);
		TheMemoryCard.b_FoundRecentSavedGameWantToLoad = true;

		if (CMenuManager::m_PrefsLanguage != TheMemoryCard.GetLanguageToLoad())
		{
			CMenuManager::m_PrefsLanguage = TheMemoryCard.GetLanguageToLoad();
			TheText.Unload();
			TheText.Load();
		}

		CGame::currLevel = (eLevelName)TheMemoryCard.GetLevelToLoad();
	}
#else
	InitialiseGame();

	FrontEndMenuManager.m_bGameNotLoaded = false;
#endif
}

void
StartIntroMovie(int cmdShow)
{
#ifdef NO_MOVIES
	if (!gbNoMovies)
#endif
	CloseClip();
#ifndef FIX_BUGS
	CoUninitialize();
#endif
	
	PlayTitles(cmdShow);
}

void
StartLogoMovie(int cmdShow)
{
	if ( !startupDeactivate )
		PlayMovieInWindow(cmdShow, "movies\\Logo.mpg");
	gGameState = GS_LOGO_MPEG;
	TRACE("gGameState = GS_LOGO_MPEG;");
}

#endif
