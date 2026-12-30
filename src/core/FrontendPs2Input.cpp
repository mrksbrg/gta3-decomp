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

extern uint32 TimeToStopPadShaking;
extern CMenuPage *pActiveMenuPage;
extern bool bMemoryCardSpecialZone;
extern bool bIgnoreTriangleButton;
extern bool gMusicPlaying;
extern CMenuMultiChoiceTwoLinesTriggered MenuSaveLG_2;
extern CMenuMultiChoiceTwoLinesTriggered MenuSaveDG_2;
extern CMenuSliderTriggered MenuAudio_1;
extern CMenuMultiChoiceTriggered MenuAudio_4;
extern CMenuSliderTriggered MenuAudio_2;
extern CMenuMultiChoicePicturedTriggeredAnyMove MenuAudio_3;
extern CMenuSlider MenuDisplay_1;
extern CMenuMultiChoiceTwoLinesTriggered MenuSaveZoneSSL_1;

static void
KeepGoingLeft(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoLeftStill();
			break;
		}
	}
}

static void
KeepGoingRight(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoRightStill();
			break;
		}
	}
}

static void
KeepGoingUp(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		{
			if ( menu->m_currentPage == PAGE_STATS )
			{
				if ( pActiveMenuPage )
					pActiveMenuPage->GoUpStill();
			}
			break;
		}

		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoUpStill();
			break;
		}
	}
}

static void
KeepGoingDown(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		{
			if ( menu->m_currentPage == PAGE_STATS )
			{
				if ( pActiveMenuPage )
					pActiveMenuPage->GoDownStill();
			}

			break;
		}
		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoDownStill();
			break;
		}
	}
}

static void
StopPadShakingInTime(void)
{
	if ( TimeToStopPadShaking != 0 && TimeToStopPadShaking < CTimer::GetTimeInMillisecondsPauseMode() )
	{
		CPad::StopPadsShaking();
		TimeToStopPadShaking = 0;
	}
}

static void
ReadLeftAndRightHeld(CMenuManager *menu)
{
#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetDPadLeft() || CPad::GetPad(0)->GetLeft() )
#else
	if ( CPad::GetPad(0)->GetDPadLeft() )
#endif
		KeepGoingLeft(menu);

#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetDPadRight() || CPad::GetPad(0)->GetRight() )
#else
	if ( CPad::GetPad(0)->GetDPadRight() )
#endif
		KeepGoingRight(menu);
}

static void
ReadLeftAndRightPressed(CMenuManager *menu)
{
#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetDPadLeftJustDown() || CPad::GetPad(0)->GetLeftJustDown() )
#else
	if ( CPad::GetPad(0)->GetDPadLeftJustDown() )
#endif
		menu->ProcessDPadLeftJustDown();

#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetDPadRightJustDown() || CPad::GetPad(0)->GetRightJustDown() )
#else
	if ( CPad::GetPad(0)->GetDPadRightJustDown() )
#endif
		menu->ProcessDPadRightJustDown();
}

static void
ReadUpAndDownHeld(CMenuManager *menu)
{
#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetDPadUp() || CPad::GetPad(0)->GetUp() )
#else
	if ( CPad::GetPad(0)->GetDPadUp() )
#endif
		KeepGoingUp(menu);

#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetDPadDown() || CPad::GetPad(0)->GetDown() )
#else
	if ( CPad::GetPad(0)->GetDPadDown() )
#endif
		KeepGoingDown(menu);
}

static void
ReadUpAndDownPressed(CMenuManager *menu)
{
#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetDPadUpJustDown() || CPad::GetPad(0)->GetUpJustDown() )
#else
	if ( CPad::GetPad(0)->GetDPadUpJustDown() )
#endif
		menu->ProcessDPadUpJustDown();

#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetDPadDownJustDown() || CPad::GetPad(0)->GetDownJustDown() )
#else
	if ( CPad::GetPad(0)->GetDPadDownJustDown() )
#endif
		menu->ProcessDPadDownJustDown();
}

static void
ReadLeftShoulder(CMenuManager *menu)
{
	if ( CPad::GetPad(0)->GetLeftShoulder1JustDown() )
	{
		switch ( menu->m_pageState )
		{
			case PAGESTATE_NORMAL:
				menu->ProcessDPadLeftJustDown();
				break;

			case PAGESTATE_HIGHLIGHTED:
			case PAGESTATE_SELECTED:
				break;
		}
	}
}

static void
ReadRightShoulder(CMenuManager *menu)
{
	if ( CPad::GetPad(0)->GetRightShoulder1JustDown() )
	{
		switch ( menu->m_pageState )
		{
			case PAGESTATE_NORMAL:
				menu->ProcessDPadRightJustDown();
				break;

			case PAGESTATE_HIGHLIGHTED:
			case PAGESTATE_SELECTED:
				break;
		}
	}
}

static void
ReadCross(CMenuManager *menu)
{
#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetCrossJustDown() || CPad::GetPad(0)->GetEnterJustDown() || CPad::GetPad(0)->GetRightMouseJustDown() )
#else
	if ( CPad::GetPad(0)->GetCrossJustDown() )
#endif
		menu->ProcessDPadCrossJustDown();
}

void
CMenuManager::ProcessControllerInput(void)
{
	StopPadShakingInTime();

	ReadLeftAndRightHeld(this);

	ReadLeftAndRightPressed(this);

	ReadUpAndDownHeld(this);

	ReadUpAndDownPressed(this);

	ReadLeftShoulder(this);

	ReadRightShoulder(this);

	ReadCross(this);

#ifdef GTA_PC
	if ( CPad::GetPad(0)->GetTriangleJustDown() || CPad::GetPad(0)->GetBackspaceJustDown() || (m_pageState != PAGESTATE_NORMAL && CPad::GetPad(0)->GetEscapeJustDown()) )
#else
	if ( CPad::GetPad(0)->GetTriangleJustDown() )
#endif
		ProcessDPadTriangleJustDown();
}


template<class T> static void
PlaySoundOfOptions(T &menu)
{
	if ( menu.m_numOptions < 2 )
		;
	else
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

static void
PlaySoundInSaveZone(void)
{
	if ( pActiveMenuPage->m_pCurrentControl == &MenuSaveZoneSSL_1 )
		PlaySoundOfOptions(MenuSaveZoneSSL_1);
	else
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

static void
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

static void
GoUpOnPage(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
			break;

		case PAGESTATE_HIGHLIGHTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoUpMenuOnPage();

			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			break;
		}

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
			{
				pActiveMenuPage->GoUp();

				PlaySoundOnSavePages();
			}

			break;
		}
	}
}

void
CMenuManager::ProcessDPadUpJustDown(void)
{
	if ( m_bInSaveZone )
	{
		if ( pActiveMenuPage )
		{
			pActiveMenuPage->GoUp();

			PlaySoundInSaveZone();
		}
	}
	else
	{
		GoUpOnPage(this);
	}
}

static void
GoDownOnPage(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
			break;

		case PAGESTATE_HIGHLIGHTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoDownMenuOnPage();

			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

			break;
		}

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
			{
				pActiveMenuPage->GoDown();

				PlaySoundOnSavePages();
			}
			break;
		}
	}
}

void
CMenuManager::ProcessDPadDownJustDown(void)
{
	if ( m_bInSaveZone )
	{
		if ( pActiveMenuPage )
		{
			pActiveMenuPage->GoDown();

			PlaySoundInSaveZone();
		}
	}
	else
	{
		GoDownOnPage(this);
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
			break;
		}
	}
}

static void
GoBackInMenu(CMenuManager *menu)
{
	if ( menu->m_bMenuActive || menu->m_bInSaveZone )
	{
		if ( bIgnoreTriangleButton )
		{
			if ( menu->m_bInSaveZone )
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_BACK, 0);
			else if ( pActiveMenuPage->m_pCurrentControl == &MenuSaveDG_2 || pActiveMenuPage->m_pCurrentControl == &MenuSaveLG_2 )
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_BACK, 0);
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

static void
PlayMusicOnAudioControls(void)
{
	if (   pActiveMenuPage->m_pCurrentControl == &MenuAudio_1
		|| pActiveMenuPage->m_pCurrentControl == &MenuAudio_2
		|| pActiveMenuPage->m_pCurrentControl == &MenuAudio_3
		|| pActiveMenuPage->m_pCurrentControl == &MenuAudio_4 )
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
SelectOption(CMenuManager *menu)
{
	if ( pActiveMenuPage )
	{
		pActiveMenuPage->SelectCurrentOptionUnderCursor();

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
		if ( m_currentPage != PAGE_STATS && m_currentPage != PAGE_BRIEFS)
		{
			switch ( m_pageState )
			{
				case PAGESTATE_NORMAL:
				{
					EnterPage(this);
					break;
				}

				case PAGESTATE_HIGHLIGHTED:
				{
					SelectControl(this);
					break
;
				}

				case PAGESTATE_SELECTED:
				{
					SelectOption(this);

					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
					break;
				}
			}
		}
	}
}

#endif
