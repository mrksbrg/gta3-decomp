#if defined RW_GL3 && !defined LIBRW_SDL2

#ifdef _WIN32
#include <shlobj.h>
#include <basetsd.h>
#include <mmsystem.h>
#include <regstr.h>
#include <shellapi.h>
#include <windowsx.h>

#include "resource.h"
#else
#ifndef __SWITCH__
#ifndef __APPLE__
#include <sys/sysinfo.h>
#else
#include <mach/mach_host.h>
#include <sys/sysctl.h>
#endif
#endif
#include <errno.h>
#include <locale.h>
#include <signal.h>
#include <stddef.h>
#endif

#include "common.h"
#if (defined(_MSC_VER))
#include <tchar.h>
#endif /* (defined(_MSC_VER)) */
#include <stdio.h>
#include "rwcore.h"
#include "skeleton.h"
#include "platform.h"
#include "crossplatform.h"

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
#include "MemoryCard.h"
#include "Sprite2d.h"
#include "AnimViewer.h"
#include "Font.h"
#include "MemoryMgr.h"

// This is defined on project-level, via premake5 or cmake
#ifdef GET_KEYBOARD_INPUT_FROM_X11
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#define GLFW_EXPOSE_NATIVE_X11
#include <GLFW/glfw3native.h>
#endif

#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif

#include "glfwGameStates.h"


RwUInt32 gGameState;
#ifdef _WIN32
#pragma comment( lib, "Winmm.lib" ) // Needed for time
#else
#endif       
void
LoadSettingsFiles(void)
{
	CFileMgr::SetDirMyDocuments();

#ifdef LOAD_INI_SETTINGS
	// At this point InitDefaultControlConfigJoyPad must have set all bindings to default and ms_padButtonsInited to number of detected buttons.
	// We will load stored bindings below, but let's cache ms_padButtonsInited before LoadINIControllerSettings and LoadSettings clears it,
	// so we can add new joy bindings **on top of** stored bindings.
	int connectedPadButtons = ControlsManager.ms_padButtonsInited;
#endif

	int32 gta3set = CFileMgr::OpenFile("gta3.set", "r");

	if ( gta3set )
	{
		ControlsManager.LoadSettings(gta3set);
		CFileMgr::CloseFile(gta3set);
	}

	CFileMgr::SetDir("");

#ifdef LOAD_INI_SETTINGS
	LoadINIControllerSettings();
	if (connectedPadButtons != 0)
		ControlsManager.InitDefaultControlConfigJoyPad(connectedPadButtons); // add (connected-saved) amount of new button assignments on top of ours

	// these have 2 purposes: creating .ini at the start, and adding newly introduced settings to old .ini at the start
	SaveINISettings();
	SaveINIControllerSettings();
#endif
}

#ifdef PS2_MENU
static bool
IsMemoryCardUnusable(int32 r)
{
	return r == CMemoryCard::ERR_DIRNOENTRY  || r == CMemoryCard::ERR_NOFORMAT
		&& r != CMemoryCard::ERR_OPENNOENTRY && r != CMemoryCard::ERR_NONE;
}

void
CheckMemoryCardAtStartUp(void)
{
	int32 r = TheMemoryCard.CheckCardStateAtGameStartUp(CARD_ONE);
	if ( IsMemoryCardUnusable(r) )
	{
		LoadingScreen(nil, nil, "loadsc0");
		
		TheText.Unload();
		TheText.Load();
		
		CFont::Initialise();
		
		FrontEndMenuManager.DrawMemoryCardStartUpMenus();
	}
}
#endif
#ifndef MASTER
void
StartModelViewer(void)
{
	// This is TheModelViewer in LCS, but not compiled on III Mobile.
	LoadingScreen("Loading the ModelViewer", NULL, GetRandomSplashScreen());
	CAnimViewer::Initialise();
	CTimer::Update();
#ifndef PS2_MENU
	FrontEndMenuManager.m_bGameNotLoaded = false;
#endif
}
#endif
#ifdef PS2_MENU
static bool
IsFrenchOrGermanGame(void)
{
	return CGame::frenchGame || CGame::germanGame;
}
#endif

static void
InitialiseGameOnce(void)
{
	//CoUninitialize();

#ifdef PS2_MENU
	extern char version_name[64];
	if ( IsFrenchOrGermanGame() )
		LoadingScreen(NULL, version_name, "loadsc24");
	else
		LoadingScreen(NULL, version_name, "loadsc0");

	printf("Into TheGame!!!\n");
#else				
	LoadingScreen(nil, nil, "loadsc0");
#endif
	if ( !CGame::InitialiseOnceAfterRW() )
		RsGlobal.quit = TRUE;

#ifdef PS2_MENU
	gGameState = GS_INIT_PLAYING_GAME;
#else
	gGameState = GS_INIT_FRONTEND;
	TRACE("gGameState = GS_INIT_FRONTEND;");
#endif
}

#ifdef PS2_MENU
static bool
IsRecentSavedGameUsable(void)
{
	return TheMemoryCard.CheckCardInserted(CARD_ONE) == CMemoryCard::NO_ERR_SUCCESS
		&& TheMemoryCard.ChangeDirectory(CARD_ONE, TheMemoryCard.Cards[CARD_ONE].dir)
		&& TheMemoryCard.FindMostRecentFileName(CARD_ONE, TheMemoryCard.MostRecentFile) == true
		&& TheMemoryCard.CheckDataNotCorrupt(TheMemoryCard.MostRecentFile);
}
#endif

static void
StartPlayingGame(void)
{
#ifdef PS2_MENU
	CGame::Initialise("DATA\\GTA3.DAT");

	//LoadingScreen("Starting Game", NULL, GetRandomSplashScreen());
						
	if ( IsRecentSavedGameUsable() )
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
	gGameState = GS_PLAYING_GAME;
	TRACE("gGameState = GS_PLAYING_GAME;");
}

// The states before the game is set up
static void
PassMovies(void)
{
					switch ( gGameState )
					{
						case GS_START_UP:
						{
#ifdef NO_MOVIES
							gGameState = GS_INIT_ONCE;
#else
							gGameState = GS_INIT_LOGO_MPEG;
#endif
							TRACE("gGameState = GS_INIT_ONCE");
							break;
						}

					    case GS_INIT_LOGO_MPEG:
						{
						    //if (!startupDeactivate)
							//    PlayMovieInWindow(cmdShow, "movies\\Logo.mpg");
						    gGameState = GS_LOGO_MPEG;
						    TRACE("gGameState = GS_LOGO_MPEG;");
						    break;
					    }

					    case GS_LOGO_MPEG:
						{
	//					    CPad::UpdatePads();

	//					    if (startupDeactivate || ControlsManager.GetJoyButtonJustDown() != 0)
							    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetLeftMouseJustDown())
	//						    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetEnterJustDown())
	//						    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetCharJustDown(' '))
	//						    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetAltJustDown())
	//						    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetTabJustDown())
	//						    ++gGameState;

						    break;
					    }

					    case GS_INIT_INTRO_MPEG:
						{
	//#ifndef NO_MOVIES
	//					    CloseClip();
	//					    CoUninitialize();
	//#endif
	//
	//					    if (CMenuManager::OS_Language == LANG_FRENCH || CMenuManager::OS_Language == LANG_GERMAN)
	//						    PlayMovieInWindow(cmdShow, "movies\\GTAtitlesGER.mpg");
	//					    else
	//						    PlayMovieInWindow(cmdShow, "movies\\GTAtitles.mpg");

						    gGameState = GS_INTRO_MPEG;
						    TRACE("gGameState = GS_INTRO_MPEG;");
						    break;
					    }

					    case GS_INTRO_MPEG:
						{
	//					    CPad::UpdatePads();
	//
	//					    if (startupDeactivate || ControlsManager.GetJoyButtonJustDown() != 0)
							    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetLeftMouseJustDown())
	//						    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetEnterJustDown())
	//						    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetCharJustDown(' '))
	//						    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetAltJustDown())
	//						    ++gGameState;
	//					    else if (CPad::GetPad(0)->GetTabJustDown())
	//						    ++gGameState;

						    break;
					    }
					}
}

void
ProcessGameState(void)
{
					switch ( gGameState )
					{
						case GS_INIT_ONCE:
						{
							InitialiseGameOnce();
							break;
						}
						
#ifndef PS2_MENU
						case GS_INIT_FRONTEND:
						{
							RequestFrontend();
							break;
						}
						
						case GS_FRONTEND:
						{
							ProcessFrontend();
							break;
						}
#endif
						
						case GS_INIT_PLAYING_GAME:
						{
							StartPlayingGame();
							break;
						}
						
						case GS_PLAYING_GAME:
						{
							ProcessPlayingGame();
							break;
						}

						default:
							PassMovies();
							break;
					}
}

#ifndef PS2_MENU
void
RestartOrShutDownGame(void)
{
	if ( FrontEndMenuManager.m_bWantToLoad )
	{
		CGame::ShutDownForRestart();
		CGame::InitialiseWhenRestarting();
		DMAudio.ChangeMusicMode(MUSICMODE_GAME);
		LoadSplash(GetLevelSplashScreen(CGame::currLevel));
		FrontEndMenuManager.m_bWantToLoad = false;
	}
	else
	{
#ifndef MASTER
		if ( gbModelViewer )
			CAnimViewer::Shutdown();
		else
#endif
		if ( gGameState == GS_PLAYING_GAME )
			CGame::ShutDown();
		
		CTimer::Stop();
		
		if ( FrontEndMenuManager.m_bFirstTime == true )
		{
			gGameState = GS_INIT_FRONTEND;
			TRACE("gGameState = GS_INIT_FRONTEND;");
		}
		else
		{
			gGameState = GS_INIT_PLAYING_GAME;
			TRACE("gGameState = GS_INIT_PLAYING_GAME;");
		}
	}
}
#endif

#endif
