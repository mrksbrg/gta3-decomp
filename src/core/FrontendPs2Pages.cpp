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
#include "FrontendPs2Sounds.h"

extern CMenuPage *pActiveMenuPage;
extern bool bMemoryCardSpecialZone;
extern CMenuMultiChoiceTwoLinesTriggered MenuSaveLG_2;
extern CMenuMultiChoiceTwoLinesTriggered MenuSaveDG_2;
extern CMenuSliderTriggered MenuAudio_1;
extern CMenuSliderTriggered MenuAudio_2;
extern CMenuSlider MenuDisplay_1;
extern CMenuMultiChoiceTwoLinesTriggered MenuSaveZoneSSL_1;

template<class T> static void
PlaySoundOfOptions(T &menu)
{
	if ( menu.m_numOptions < 2 )
		;
	else
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

void
PlaySoundInSaveZone(void)
{
	if ( pActiveMenuPage->m_pCurrentControl == &MenuSaveZoneSSL_1 )
		PlaySoundOfOptions(MenuSaveZoneSSL_1);
	else
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

void
PlaySoundOnSavePages(void)
{
	if ( pActiveMenuPage->m_pCurrentControl == &MenuSaveDG_2 )
		PlaySoundOfOptions(MenuSaveDG_2);
	else if ( pActiveMenuPage->m_pCurrentControl == &MenuSaveLG_2 )
		PlaySoundOfOptions(MenuSaveLG_2);
	else
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

static void
PlaySoundOnAudioPage(void)
{
	if ( pActiveMenuPage->m_pCurrentControl == &MenuAudio_1 )
		;
	else if ( pActiveMenuPage->m_pCurrentControl == &MenuAudio_2 )
		;
	else
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

static void
PlaySoundOfPage(CMenuManager *menu)
{
	if ( menu->m_currentPage == PAGE_AUDIO)
	{
		PlaySoundOnAudioPage();
	}
	else if ( menu->m_currentPage == PAGE_DISPLAY)
	{
		if ( pActiveMenuPage->m_pCurrentControl == &MenuDisplay_1 )
			;
		else
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
	}
	else
	{
		PlaySoundOnSavePages();
	}
}

static void
OpenPreviousPage(CMenuManager *menu)
{
	if ( !bMemoryCardSpecialZone && !menu->m_bInSaveZone )
	{
		if ( menu->m_nChangePageTimer == 0 )
		{
			if ( --menu->m_newPage < PAGE_FIRST ) menu->m_newPage = PAGE_LAST;

			menu->m_nPageLeftTimer   = CTimer::GetTimeInMillisecondsPauseMode() + 300;
			menu->m_nPageRightTimer  = 0;
			menu->m_nChangePageTimer = CTimer::GetTimeInMillisecondsPauseMode() + 250;
			menu->field_18 = menu->m_newPage;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NEW_PAGE, 0);
		}
	}
}

static void
GoLeftOnPage(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		{
			OpenPreviousPage(menu);

			break;
		}

		case PAGESTATE_HIGHLIGHTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoLeftMenuOnPage();

			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

			break;
		}

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
			{
				pActiveMenuPage->GoLeft();

				PlaySoundOfPage(menu);
			}

			break;
		}
	}
}

void
CMenuManager::ProcessDPadLeftJustDown(void)
{
	if ( m_bInSaveZone )
	{
		if ( pActiveMenuPage )
		{
			pActiveMenuPage->GoLeft();

			PlaySoundInSaveZone();
		}
	}
	else
	{
		GoLeftOnPage(this);
	}
}

static void
OpenNextPage(CMenuManager *menu)
{
	if ( !bMemoryCardSpecialZone && !menu->m_bInSaveZone )
	{
		if ( menu->m_nChangePageTimer == 0 )
		{
			if ( ++menu->m_newPage > PAGE_LAST ) menu->m_newPage = PAGE_FIRST;

			menu->m_nPageLeftTimer   = 0;
			menu->m_nPageRightTimer  = CTimer::GetTimeInMillisecondsPauseMode() + 300;
			menu->m_nChangePageTimer = CTimer::GetTimeInMillisecondsPauseMode() + 250;
			menu->field_18 = menu->m_newPage;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NEW_PAGE, 0);
		}
	}
}

static void
GoRightOnPage(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		{
			OpenNextPage(menu);

			break;
		}

		case PAGESTATE_HIGHLIGHTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoRightMenuOnPage();

			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

			break;
		}

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
			{
				pActiveMenuPage->GoRight();

				PlaySoundOfPage(menu);
			}

			break;
		}
	}
}

void
CMenuManager::ProcessDPadRightJustDown(void)
{
	if ( m_bInSaveZone )
	{
		if ( pActiveMenuPage )
		{
			pActiveMenuPage->GoRight();

			PlaySoundInSaveZone();
		}
	}
	else
	{
		GoRightOnPage(this);
	}
}

#endif
