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

static bool
IsLeftHeld(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetDPadLeft() || CPad::GetPad(0)->GetLeft();
#else
	return CPad::GetPad(0)->GetDPadLeft();
#endif
}

static bool
IsRightHeld(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetDPadRight() || CPad::GetPad(0)->GetRight();
#else
	return CPad::GetPad(0)->GetDPadRight();
#endif
}

static void
ReadLeftAndRightHeld(CMenuManager *menu)
{
	if ( IsLeftHeld() )
		KeepGoingLeft(menu);

	if ( IsRightHeld() )
		KeepGoingRight(menu);
}

static bool
IsLeftPressed(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetDPadLeftJustDown() || CPad::GetPad(0)->GetLeftJustDown();
#else
	return CPad::GetPad(0)->GetDPadLeftJustDown();
#endif
}

static bool
IsRightPressed(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetDPadRightJustDown() || CPad::GetPad(0)->GetRightJustDown();
#else
	return CPad::GetPad(0)->GetDPadRightJustDown();
#endif
}

static void
ReadLeftAndRightPressed(CMenuManager *menu)
{
	if ( IsLeftPressed() )
		menu->ProcessDPadLeftJustDown();

	if ( IsRightPressed() )
		menu->ProcessDPadRightJustDown();
}

static bool
IsUpHeld(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetDPadUp() || CPad::GetPad(0)->GetUp();
#else
	return CPad::GetPad(0)->GetDPadUp();
#endif
}

static bool
IsDownHeld(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetDPadDown() || CPad::GetPad(0)->GetDown();
#else
	return CPad::GetPad(0)->GetDPadDown();
#endif
}

static void
ReadUpAndDownHeld(CMenuManager *menu)
{
	if ( IsUpHeld() )
		KeepGoingUp(menu);

	if ( IsDownHeld() )
		KeepGoingDown(menu);
}

static bool
IsUpPressed(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetDPadUpJustDown() || CPad::GetPad(0)->GetUpJustDown();
#else
	return CPad::GetPad(0)->GetDPadUpJustDown();
#endif
}

static bool
IsDownPressed(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetDPadDownJustDown() || CPad::GetPad(0)->GetDownJustDown();
#else
	return CPad::GetPad(0)->GetDPadDownJustDown();
#endif
}

static void
ReadUpAndDownPressed(CMenuManager *menu)
{
	if ( IsUpPressed() )
		menu->ProcessDPadUpJustDown();

	if ( IsDownPressed() )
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

static bool
IsCrossPressed(void)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetCrossJustDown() || CPad::GetPad(0)->GetEnterJustDown() || CPad::GetPad(0)->GetRightMouseJustDown();
#else
	return CPad::GetPad(0)->GetCrossJustDown();
#endif
}

static void
ReadCross(CMenuManager *menu)
{
	if ( IsCrossPressed() )
		menu->ProcessDPadCrossJustDown();
}

static bool
IsTrianglePressed(CMenuManager *menu)
{
#ifdef GTA_PC
	return CPad::GetPad(0)->GetTriangleJustDown() || CPad::GetPad(0)->GetBackspaceJustDown() || (menu->m_pageState != PAGESTATE_NORMAL && CPad::GetPad(0)->GetEscapeJustDown());
#else
	return CPad::GetPad(0)->GetTriangleJustDown();
#endif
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

	if ( IsTrianglePressed(this) )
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

#endif
