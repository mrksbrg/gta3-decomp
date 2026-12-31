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

extern CMenuPage *pActiveMenuPage;
extern bool bIgnoreTriangleButton;
extern bool gMusicPlaying;
extern CMenuMultiChoiceTwoLinesTriggered MenuSaveLG_2;
extern CMenuMultiChoiceTwoLinesTriggered MenuSaveDG_2;
extern CMenuSliderTriggered MenuAudio_1;
extern CMenuMultiChoiceTriggered MenuAudio_4;
extern CMenuSliderTriggered MenuAudio_2;
extern CMenuMultiChoicePicturedTriggeredAnyMove MenuAudio_3;

static void
LeaveControls(CMenuManager *menu)
{
	if ( pActiveMenuPage )
	{
		if ( pActiveMenuPage->m_numControls == 1 )
		{
			menu->m_pageState = PAGESTATE_NORMAL;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NEW_PAGE, 0);
		}
		else
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_BACK, 0);
	}
}

static void
GoBack(CMenuManager *menu, uint8 bExit)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
			menu->WorkOutMenuState(bExit);
			break;

		case PAGESTATE_HIGHLIGHTED:
			menu->m_pageState = PAGESTATE_NORMAL;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NEW_PAGE, 0);
			break;

		case PAGESTATE_SELECTED:
		{
			menu->m_pageState = PAGESTATE_HIGHLIGHTED;
			LeaveControls(menu);
			break;
		}
	}
}

static void
PlaySoundOfIgnoredTriangle(CMenuManager *menu)
{
	if ( menu->m_bInSaveZone )
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_BACK, 0);
	else if ( pActiveMenuPage->m_pCurrentControl == &MenuSaveDG_2 || pActiveMenuPage->m_pCurrentControl == &MenuSaveLG_2 )
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_BACK, 0);
}

static void
GoBackInMenu(CMenuManager *menu)
{
	if ( menu->m_bMenuActive || menu->m_bInSaveZone )
	{
		if ( bIgnoreTriangleButton )
		{
			PlaySoundOfIgnoredTriangle(menu);
		}
		else if ( !bIgnoreTriangleButton )
		{
			GoBack(menu, true);
		}
	}
}

void
CMenuManager::ProcessDPadTriangleJustDown(void)
{
	if ( pActiveMenuPage )
	{
		pActiveMenuPage->SelectDefaultCancelAction();

		GoBackInMenu(this);
	}
	else
	{
		if ( !bIgnoreTriangleButton )
		{
			GoBack(this, false);
		}
	}
}

static bool
IsOnAudioControl(void)
{
	return pActiveMenuPage->m_pCurrentControl == &MenuAudio_1
		|| pActiveMenuPage->m_pCurrentControl == &MenuAudio_2
		|| pActiveMenuPage->m_pCurrentControl == &MenuAudio_3
		|| pActiveMenuPage->m_pCurrentControl == &MenuAudio_4;
}

static void
PlayMusicOnAudioControls(void)
{
	if (   IsOnAudioControl() )
	{
		if ( !gMusicPlaying )
		{
			DMAudio.PlayFrontEndTrack(CMenuManager::m_PrefsRadioStation, TRUE);
			gMusicPlaying = true;
		}
	}
	else
	{
		DMAudio.StopFrontEndTrack();
		gMusicPlaying = false;
	}
}

static void
EnterPage(CMenuManager *menu)
{
	menu->m_pageState = PAGESTATE_HIGHLIGHTED;
	if ( pActiveMenuPage )
	{
		if ( pActiveMenuPage->m_numControls == 1 )
			menu->m_pageState = PAGESTATE_SELECTED;
	}

	switch ( menu->m_currentPage )
	{
		case PAGE_AUDIO:
		{
			PlayMusicOnAudioControls();
			break;
		}
	}

	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
}

static void
SwitchTwoStateControl(CMenuManager *menu)
{
	if ( pActiveMenuPage )
	{
		if ( pActiveMenuPage->IsActiveMenuTwoState())
		{
			menu->m_pageState = PAGESTATE_HIGHLIGHTED;
			pActiveMenuPage->ActiveMenuTwoState_SelectNextPosition();
		}
	}
}

static void
SelectControl(CMenuManager *menu)
{
	menu->m_pageState = PAGESTATE_SELECTED;
	menu->DoHackingMenusAtPageBrowse();
	SwitchTwoStateControl(menu);

	switch ( menu->m_currentPage )
	{
		case PAGE_AUDIO:
		{
			if ( pActiveMenuPage->m_pCurrentControl != &MenuAudio_4 )
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);

			break;
		}

		default:
		{
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
			DMAudio.StopFrontEndTrack();
			gMusicPlaying = false;
			break;
		}
	}
}

static void
LeaveSelectedOption(CMenuManager *menu)
{
	switch ( menu->m_currentPage )
	{
		case PAGE_AUDIO:
		{
			if ( pActiveMenuPage->m_pCurrentControl != &MenuAudio_3 )
				menu->m_pageState = PAGESTATE_HIGHLIGHTED;
			break;
		}

		case PAGE_LOAD:
		case PAGE_LANGUAGE:
			break;

		default:
			menu->m_pageState = PAGESTATE_HIGHLIGHTED;
			break;
	}
}

static void
SelectOption(CMenuManager *menu)
{
	if ( pActiveMenuPage )
	{
		pActiveMenuPage->SelectCurrentOptionUnderCursor();

		LeaveSelectedOption(menu);
	}
}

static void
PressCrossOnPage(CMenuManager *menu)
{
	if ( menu->m_currentPage != PAGE_STATS && menu->m_currentPage != PAGE_BRIEFS)
	{
		switch ( menu->m_pageState )
		{
			case PAGESTATE_NORMAL:
			{
				EnterPage(menu);
				break;
			}

			case PAGESTATE_HIGHLIGHTED:
			{
				SelectControl(menu);
				break;
			}

			case PAGESTATE_SELECTED:
			{
				SelectOption(menu);

				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
				break;
			}
		}
	}
}

void
CMenuManager::ProcessDPadCrossJustDown(void)
{
	if ( m_bInSaveZone )
	{
		if ( pActiveMenuPage )
			pActiveMenuPage->SelectCurrentOptionUnderCursor();

		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	}
	else
	{
		PressCrossOnPage(this);
	}
}

#endif
