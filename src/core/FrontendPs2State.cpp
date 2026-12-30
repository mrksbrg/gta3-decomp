#define NO_SWITCHABLE_SCALING
#include "common.h"
#ifdef PS2_MENU
#include "platform.h"
#include "main.h"
#include "Timer.h"
#include "Pad.h"
#include "Sprite2d.h"
#include "Text.h"
#include "Font.h"
#include "Hud.h"
#include "MBlur.h"
#include "DMAudio.h"
#include "Streaming.h"
#include "Camera.h"
#include "Credits.h"
#include "General.h"
#include "TxdStore.h"
#include "FileMgr.h"
#include "Messages.h"
#include "Frontend_PS2.h"
#include "Stats.h"
#include "Game.h"
#include "World.h"
#include "PlayerInfo.h"
#include "FrontEndControls.h"
#include "MemoryCard.h"
#include "FrontendPs2Shared.h"

#ifdef GTA_PC
#define MENU_WIDTH  SCREEN_SCALE_X(float(DEFAULT_SCREEN_WIDTH))
#else
#define MENU_WIDTH  SCREEN_WIDTH
#endif
#define MENU_SLIDE_X 700.0f
#define MENU_SLIDE_Y 500.0f
#define Y_NTSC_TO_DEFAULT(x) (float(x)*(float(DEFAULT_SCREEN_HEIGHT)/float(SCREEN_HEIGHT_NTSC)))
#define Y(x) SCREEN_SCALE_Y(Y_NTSC_TO_DEFAULT(x))
#ifdef GTA_PC
#define CENTER_X(x) (float(SCREEN_WIDTH)/2-(float(x)/2))
#else
#define CENTER_X(x) 0.0f
#endif

extern CMenuPage *pActiveMenuPage;
extern CMenuPage *pMenuSave;
extern bool bMemoryCardSpecialZone;
extern bool bIgnoreTriangleButton;
extern bool gMusicPlaying;
extern CMenuPage MenuPage_SaveBasic;
extern CMenuPage MenuPageSaveZone_SaveGame;

static void
SlideUpOrDown(CMenuManager *menu)
{
	menu->m_nSlidingDir = CGeneral::GetRandomNumber() & (CMenuManager::SLIDE_MAX-1);

	switch ( menu->m_nSlidingDir ) //menu->m_nSlidingDir &= ~1;
	{
		case CMenuManager::SLIDE_TO_LEFT:  menu->m_nSlidingDir = CMenuManager::SLIDE_TO_TOP;    break;
		case CMenuManager::SLIDE_TO_RIGHT: menu->m_nSlidingDir = CMenuManager::SLIDE_TO_BOTTOM; break;
	}

	menu->m_position.y = Y(MENU_SLIDE_Y); // 571.428589f
}

static bool
IsOnPageThatSlides(CMenuManager *menu)
{
	return menu->m_currentPage == PAGE_CONTROLS || menu->m_currentPage == PAGE_BRIEFS || menu->m_currentPage == PAGE_LOAD;
}

static void
CloseMenu(CMenuManager *menu)
{
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_STARTING, 0);
	DMAudio.ChangeMusicMode(MUSICMODE_GAME);
	gMusicPlaying = false;
	bMemoryCardSpecialZone = false;
	bIgnoreTriangleButton = false;

	menu->m_bMenuActive = true;

	menu->m_nEndPauseTimer = CTimer::GetTimeInMillisecondsPauseMode() + 800;

	if ( IsOnPageThatSlides(menu) )
	{
		SlideUpOrDown(menu);
	}
}

static void
PlaceMenuForSliding(CMenuManager *menu)
{
	switch ( menu->m_nSlidingDir )
	{
		case CMenuManager::SLIDE_TO_RIGHT:  menu->m_position.y = Y(MENU_SLIDE_X - 87.5f); break;
		case CMenuManager::SLIDE_TO_LEFT:   menu->m_position.y = Y(MENU_SLIDE_X - 87.5f); break;
		case CMenuManager::SLIDE_TO_BOTTOM: menu->m_position.y = Y(MENU_SLIDE_Y);         break;
		case CMenuManager::SLIDE_TO_TOP:    menu->m_position.y = Y(MENU_SLIDE_Y);         break;
		default:              menu->m_position.y = Y(MENU_SLIDE_Y);         break;
	}
}

static void
OpenMenu(CMenuManager *menu)
{
	DMAudio.ChangeMusicMode(MUSICMODE_FRONTEND);

	if ( DMAudio.GetRadioInCar() < 9 )
		CMenuManager::m_PrefsRadioStation = DMAudio.GetRadioInCar();
	else
		CMenuManager::m_PrefsRadioStation = CGeneral::GetRandomNumber() % 9;

	CTimer::StartUserPause();
	CPad::StopPadsShaking();
	menu->m_nStartPauseTimer = CTimer::GetTimeInMillisecondsPauseMode() + 800;
	menu->m_nSlidingDir = CGeneral::GetRandomNumber() & (CMenuManager::SLIDE_MAX-1);

	PlaceMenuForSliding(menu);

	if ( menu->m_currentPage == PAGE_CONTROLS || menu->m_currentPage == PAGE_BRIEFS )
	{
		SlideUpOrDown(menu);
	}
}

static void
EndTimer(uint32 &timer)
{
	if ( timer != 0 && CTimer::GetTimeInMillisecondsPauseMode() >= timer )
		timer = 0;
}

static void
EnterSaveZone(CMenuManager *menu)
{
	menu->m_bSaveMenuActive = false;
	menu->m_bInSaveZone = true;
	menu->m_bRenderGameInMenu = true;
	menu->m_bMenuActive = true;
	CTimer::StartUserPause();
	pActiveMenuPage = &MenuPageSaveZone_SaveGame;
}

static void
EndMenu(CMenuManager *menu)
{
	menu->m_nEndPauseTimer = 0;
	menu->m_bMenuActive = false;
	menu->m_bMenuActive = false;
	menu->m_bInSaveZone = false;
	CTimer::EndUserPause();
}

static void
OpenOrCloseMenu(CMenuManager *menu)
{
	if ( menu->m_nStartPauseTimer == 0 && menu->m_nEndPauseTimer == 0 )
	{
		menu->m_bMenuActive = !menu->m_bMenuActive;

		if ( !menu->m_bMenuActive )
		{
			CloseMenu(menu);
		}
		else
		{
			OpenMenu(menu);
		}
#ifdef GTA_PC
		menu->m_position.x += CENTER_X(MENU_WIDTH);
#endif
	}
}

static void
StopMusicOnNormalPage(CMenuManager *menu)
{
	if ( menu->m_pageState == PAGESTATE_NORMAL && gMusicPlaying )
	{
		DMAudio.StopFrontEndTrack();
		gMusicPlaying = false;
	}
}

static void
ChangePageInTime(CMenuManager *menu)
{
	if ( menu->m_nChangePageTimer != 0 && CTimer::GetTimeInMillisecondsPauseMode() >= menu->m_nChangePageTimer )
	{
		menu->m_nChangePageTimer = 0;
		pMenuSave = &MenuPage_SaveBasic;
		menu->m_currentPage = menu->m_newPage;
	}
}

static bool
IsStartPressed(CMenuManager *menu)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetStartJustDown() || (menu->m_pageState == PAGESTATE_NORMAL && CPad::GetPad(0)->GetEscapeJustDown());
#else
	return CPad::GetPad(0)->GetStartJustDown();
#endif
}

static bool
HasToOpenOrCloseMenu(CMenuManager *menu, uint8 bExit)
{
	bool bIsStartPressed = IsStartPressed(menu);
	bool bIsCreditsOrDraw      = CCredits::AreCreditsDone() || menu->m_bMenuActive;
	bool bIsDemoOrDraw         = menu->m_bMenuActive || CGame::bDemoMode;

	return (bIsStartPressed && bIsCreditsOrDraw) || bExit || (!bIsDemoOrDraw && CPad::IsNoOrObsolete());
}

static bool
HasToEnterSaveZone(CMenuManager *menu)
{
	return menu->m_bSaveMenuActive && !menu->m_bInSaveZone && !TheMemoryCard._bunk2;
}

void
CMenuManager::WorkOutMenuState(uint8 bExit)
{
	if ( HasToOpenOrCloseMenu(this, bExit) )
	{
		OpenOrCloseMenu(this);
	}

	if ( HasToEnterSaveZone(this))
	{
		EnterSaveZone(this);
	}

	StopMusicOnNormalPage(this);

	ChangePageInTime(this);

	EndTimer(m_nPageLeftTimer);

	EndTimer(m_nPageRightTimer);

	EndTimer(m_nStartPauseTimer);

	if ( m_nEndPauseTimer != 0 && CTimer::GetTimeInMillisecondsPauseMode() >= m_nEndPauseTimer )
	{
		EndMenu(this);
	}
}

#endif
