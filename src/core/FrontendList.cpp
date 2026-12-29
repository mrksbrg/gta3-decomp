#define FORCE_PC_SCALING
#define WITHWINDOWS
#define WITHDINPUT
#include "common.h"
#include "harness.h"
#ifndef PS2_MENU
#include "crossplatform.h"
#include "platform.h"
#include "Frontend.h"
#include "Font.h"
#include "Pad.h"
#include "Text.h"
#include "main.h"
#include "RwHelper.h"
#include "Timer.h"
#include "Game.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "General.h"
#include "GenericGameStorage.h"
#include "Script.h"
#include "Camera.h"
#include "ControllerConfig.h"
#include "Vehicle.h"
#include "MBlur.h"
#include "PlayerSkin.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Renderer.h"
#include "CdStream.h"
#include "Radar.h"
#include "Stats.h"
#include "Messages.h"
#include "FileLoader.h"
#include "frontendoption.h"

extern bool holdingScrollBar;
extern int32 *pControlEdit;

#define TIDY_UP_PBP // ProcessButtonPresses
#define MAX_VISIBLE_LIST_ROW 30
#define SCROLLBAR_MAX_HEIGHT 263.0f // not in end result
#define SCROLLABLE_PAGES

#define hasNativeList(screen) (screen == MENUPAGE_MULTIPLAYER_FIND_GAME || screen == MENUPAGE_SKIN_SELECT \
		|| screen == MENUPAGE_KEYBOARD_CONTROLS)

#ifdef SCROLLABLE_PAGES
#define MAX_VISIBLE_OPTION 12
#define MAX_VISIBLE_OPTION_ON_SCREEN (hasNativeList(m_nCurrScreen) ? MAX_VISIBLE_LIST_ROW : MAX_VISIBLE_OPTION)
#else
#define MAX_VISIBLE_OPTION_ON_SCREEN MAX_VISIBLE_LIST_ROW
#endif

#ifdef TRIANGLE_BACK_BUTTON
#define GetBackJustDown GetTriangleJustDown
#elif defined(CIRCLE_BACK_BUTTON)
#define GetBackJustDown GetCircleJustDown
#else
#define GetBackJustDown GetSquareJustDown
#endif

// --- Functions not in the game/inlined starts

void
CMenuManager::ScrollUpListByOne() 
{
	if (m_nSelectedListRow == m_nFirstVisibleRowOnList) {
		if (m_nFirstVisibleRowOnList > 0) {
			m_nSelectedListRow--;
			m_nFirstVisibleRowOnList--;
			m_nScrollbarTopMargin -= SCROLLBAR_MAX_HEIGHT / m_nTotalListRow;
		}
	} else {
		m_nSelectedListRow--;
	}
}

void
CMenuManager::ScrollDownListByOne()
{
	if (m_nSelectedListRow == m_nFirstVisibleRowOnList + MAX_VISIBLE_OPTION_ON_SCREEN - 1) {
		if (m_nFirstVisibleRowOnList < m_nTotalListRow - MAX_VISIBLE_OPTION_ON_SCREEN) {
			m_nSelectedListRow++;
			m_nFirstVisibleRowOnList++;
			m_nScrollbarTopMargin += SCROLLBAR_MAX_HEIGHT / m_nTotalListRow;
		}
		return;
	}

	if (m_nSelectedListRow < m_nTotalListRow - 1) {
		m_nSelectedListRow++;
	}
}

void
CMenuManager::PageUpList(bool playSoundOnSuccess)
{
	if (m_nTotalListRow > MAX_VISIBLE_OPTION_ON_SCREEN) {
		if (m_nFirstVisibleRowOnList > 0) {
			if(playSoundOnSuccess)
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

			m_nFirstVisibleRowOnList = Max(0, m_nFirstVisibleRowOnList - MAX_VISIBLE_OPTION_ON_SCREEN);
			m_nSelectedListRow = Min(m_nSelectedListRow, m_nFirstVisibleRowOnList + MAX_VISIBLE_OPTION_ON_SCREEN - 1);
		} else {
			m_nFirstVisibleRowOnList = 0;
			m_nSelectedListRow = 0;
		}
		m_nScrollbarTopMargin = (SCROLLBAR_MAX_HEIGHT / m_nTotalListRow) * m_nFirstVisibleRowOnList;
	}
}

void
CMenuManager::PageDownList(bool playSoundOnSuccess)
{
	if (m_nTotalListRow > MAX_VISIBLE_OPTION_ON_SCREEN) {
		if (m_nFirstVisibleRowOnList < m_nTotalListRow - MAX_VISIBLE_OPTION_ON_SCREEN) {
			if(playSoundOnSuccess)
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

			m_nFirstVisibleRowOnList = Min(m_nFirstVisibleRowOnList + MAX_VISIBLE_OPTION_ON_SCREEN, m_nTotalListRow - MAX_VISIBLE_OPTION_ON_SCREEN);
			m_nSelectedListRow = Max(m_nSelectedListRow, m_nFirstVisibleRowOnList);
		} else {
			m_nFirstVisibleRowOnList = m_nTotalListRow - MAX_VISIBLE_OPTION_ON_SCREEN;
			m_nSelectedListRow = m_nTotalListRow - 1;
		}
		m_nScrollbarTopMargin = (SCROLLBAR_MAX_HEIGHT / m_nTotalListRow) * m_nFirstVisibleRowOnList;
	}
}

static bool
IsUpPressed(void)
{
	return CPad::GetPad(0)->GetUp() || CPad::GetPad(0)->GetAnaloguePadUp() || CPad::GetPad(0)->GetDPadUpJustDown();
}

static bool
IsDownPressed(void)
{
	return CPad::GetPad(0)->GetDown() || CPad::GetPad(0)->GetAnaloguePadDown() || CPad::GetPad(0)->GetDPadDownJustDown();
}

static bool
IsUseSkinSelected(int screen, int layer)
{
	return screen == MENUPAGE_SKIN_SELECT && layer == HOVEROPTION_USESKIN;
}

static bool
IsDeleteBindingPressed(CMenuManager *menu)
{
	return CPad::GetPad(0)->GetBackspaceJustDown() && menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS && !menu->field_535;
}

static void
ClickOnPage(CMenuManager *menuManager, bool &goBack)
{
	if (CPad::GetPad(0)->GetLeftMouseJustDown()) {
		switch (menuManager->m_nHoverOption) {
			case HOVEROPTION_BACK:
				goBack = true;
				break;
			case HOVEROPTION_PAGEUP:
				menuManager->PageUpList(true);
				break;
			case HOVEROPTION_PAGEDOWN:
				menuManager->PageDownList(true);
				break;
			case HOVEROPTION_USESKIN:
				if (menuManager->m_nSkinsTotal > 0) {
					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
					menuManager->m_pSelectedSkin = menuManager->m_pSkinListHead.nextSkin;
					strcpy(CMenuManager::m_PrefsSkinFile, menuManager->m_aSkinName);
					CWorld::Players[0].SetPlayerSkin(CMenuManager::m_PrefsSkinFile);
					menuManager->SaveSettings();
				}
		}
	}
}

static void
CountRows(CMenuManager *menuManager)
{
	if (menuManager->m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
		menuManager->m_nTotalListRow = menuManager->m_nSkinsTotal;
	}
	if (menuManager->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
		// GetNumOptionsCntrlConfigScreens would have been a better choice
		menuManager->m_nTotalListRow = CMenuManager::m_ControlMethod == CONTROL_CLASSIC ? 30 : 25;
		if (menuManager->m_nSelectedListRow > menuManager->m_nTotalListRow)
			menuManager->m_nSelectedListRow = menuManager->m_nTotalListRow - 1;
	}
}

static void
GoToNextLayer(CMenuManager *menuManager)
{
	switch (menuManager->m_nCurrExLayer) {
		case HOVEROPTION_BACK:
		default:
			menuManager->m_nCurrExLayer = HOVEROPTION_LIST;
			break;
		case HOVEROPTION_LIST:
			menuManager->m_nCurrExLayer = HOVEROPTION_USESKIN;
			break;
		case HOVEROPTION_USESKIN:
			menuManager->m_nCurrExLayer = HOVEROPTION_BACK;
	}
}

static void
SkipUseSkin(CMenuManager *menuManager)
{
	if (IsUseSkinSelected(menuManager->m_nCurrScreen, menuManager->m_nCurrExLayer) && strcmp(menuManager->m_aSkinName, CMenuManager::m_PrefsSkinFile) == 0) {
		menuManager->m_nCurrExLayer = HOVEROPTION_BACK;
	}
	if ((menuManager->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) && (menuManager->m_nCurrExLayer == HOVEROPTION_USESKIN)) {
		menuManager->m_nCurrExLayer = HOVEROPTION_BACK;
	}
}

static void
WaitForNewKeyInList(CMenuManager *menu)
{
	if (menu->m_nCurrExLayer == HOVEROPTION_LIST) {
		menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
		menu->m_bWaitingForNewKeyBind = true;
		menu->m_bStartWaitingForKeyBind = true;
		menu->m_bKeyChangeNotProcessed = true;
		pControlEdit = &menu->m_KeyPressedCode;
	}
}

static void
PressHoveredScrollButton(CMenuManager *menu)
{
	switch (menu->m_nHoverOption) {
		case HOVEROPTION_OVER_SCROLL_UP:
			menu->m_nHoverOption = HOVEROPTION_CLICKED_SCROLL_UP;
			break;
		case HOVEROPTION_OVER_SCROLL_DOWN:
			menu->m_nHoverOption = HOVEROPTION_CLICKED_SCROLL_DOWN;
			break;
		case HOVEROPTION_LIST:
			menu->m_nHoverOption = HOVEROPTION_SKIN;
	}
}

static void
ReleaseButtonsInTime(CMenuManager *menu, uint32 &lastTimeClickedScrollButton)
{
	if (CTimer::GetTimeInMillisecondsPauseMode() - lastTimeClickedScrollButton >= 200) {
		menu->m_bPressedPgUpOnList = false;
		menu->m_bPressedPgDnOnList = false;
		menu->m_bPressedUpOnList = false;
		menu->m_bPressedDownOnList = false;
		menu->m_bPressedScrollButton = false;
		lastTimeClickedScrollButton = CTimer::GetTimeInMillisecondsPauseMode();
	}
}

static void
LeaveMouseForList(CMenuManager *menu)
{
	menu->m_nCurrExLayer = HOVEROPTION_LIST;
	menu->m_bShowMouse = false;
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

static void
ScrollByHoveredButton(CMenuManager *menu, uint32 &lastTimeClickedScrollButton)
{
	switch (menu->m_nHoverOption) {
	case HOVEROPTION_OVER_SCROLL_UP:
	case HOVEROPTION_CLICKED_SCROLL_UP:
		if (!menu->m_bPressedScrollButton) {
			menu->m_bPressedScrollButton = true;
			lastTimeClickedScrollButton = CTimer::GetTimeInMillisecondsPauseMode();
			menu->ScrollUpListByOne();
		}
		break;
	case HOVEROPTION_OVER_SCROLL_DOWN:
	case HOVEROPTION_CLICKED_SCROLL_DOWN:
		if (!menu->m_bPressedScrollButton) {
			menu->m_bPressedScrollButton = true;
			lastTimeClickedScrollButton = CTimer::GetTimeInMillisecondsPauseMode();
			menu->ScrollDownListByOne();
		}
		break;
	default:
		menu->m_bPressedScrollButton = false;
	}
}

static bool
HasClickedScrollButton(CMenuManager *menu)
{
	return menu->m_nHoverOption == HOVEROPTION_CLICKED_SCROLL_UP || (menu->m_nHoverOption == HOVEROPTION_CLICKED_SCROLL_DOWN);
}

static void
GoToNextLayerByTab(CMenuManager *menu)
{
	if (CPad::GetPad(0)->GetTabJustDown()) {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
		menu->m_bShowMouse = false;
		GoToNextLayer(menu);
		SkipUseSkin(menu);
	}
}

static bool
IsDownKeyOrWheelPressed(CMenuManager *menu)
{
	bool pressed;
	pressed = false;
	if (IsDownPressed()) {
		menu->m_bShowMouse = false;
		pressed = true;
	} else if (CPad::GetPad(0)->GetMouseWheelDownJustDown()) {
		menu->m_bShowMouse = true;
		pressed = true;
	}
	return pressed;
}

static void
ScrollDownByKeys(CMenuManager *menu, uint32 &lastTimeClickedScrollButton)
{
	bool pressed = IsDownKeyOrWheelPressed(menu);

	// Down
	if (pressed) {
		menu->m_nCurrExLayer = HOVEROPTION_LIST;
		if (!menu->m_bPressedDownOnList) {
			menu->m_bPressedDownOnList = true;
			lastTimeClickedScrollButton = CTimer::GetTimeInMillisecondsPauseMode();
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			menu->ScrollDownListByOne();
		}
	} else {
		menu->m_bPressedDownOnList = false;
	}
}

static void
ScrollUpByKeys(CMenuManager *menu, uint32 &lastTimeClickedScrollButton)
{
	bool pressed = false;
	if (IsUpPressed()) {
		menu->m_bShowMouse = false;
		pressed = true;
	} else if (CPad::GetPad(0)->GetMouseWheelUpJustUp()) {
		menu->m_bShowMouse = true;
		pressed = true;
	}

	// Up
	if (pressed) {
		menu->m_nCurrExLayer = HOVEROPTION_LIST;
		if (!menu->m_bPressedUpOnList) {
			menu->m_bPressedUpOnList = true;
			lastTimeClickedScrollButton = CTimer::GetTimeInMillisecondsPauseMode();
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			menu->ScrollUpListByOne();
		}
	} else {
		menu->m_bPressedUpOnList = false;
	}
}

static void
StartTurningPage(CMenuManager *menu, bool &pressedOnList, uint32 &lastTimeClickedScrollButton)
{
	pressedOnList = true;
	lastTimeClickedScrollButton = CTimer::GetTimeInMillisecondsPauseMode();
	menu->m_bShowMouse = false;
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
}

static void
PageUpByKey(CMenuManager *menu, uint32 &lastTimeClickedScrollButton)
{
	if (!CPad::GetPad(0)->GetPageUp()) {
		menu->m_bPressedPgUpOnList = false;
	} else {
		menu->m_nCurrExLayer = HOVEROPTION_LIST;
		if (!menu->m_bPressedPgUpOnList) {
			StartTurningPage(menu, menu->m_bPressedPgUpOnList, lastTimeClickedScrollButton);
			menu->PageUpList(false);
		}
	}
}

static void
ClickScrollButtons(CMenuManager *menu)
{
	if (CPad::GetPad(0)->GetLeftMouseJustDown()) {
		PressHoveredScrollButton(menu);
	} else if ((CPad::GetPad(0)->GetLeftMouseJustUp())
		&& (HasClickedScrollButton(menu))) {
		menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
	}
}

static void
HoldScrollBar(CMenuManager *menu, uint32 &lastTimeClickedScrollButton)
{
	if (!CPad::GetPad(0)->GetLeftMouse()) {
		holdingScrollBar = false;
		return;
	}

	if ((menu->m_nHoverOption == HOVEROPTION_HOLDING_SCROLLBAR) || holdingScrollBar) {
		holdingScrollBar = true;
		// TODO: This part is a bit hard to reverse. Not much code tho
		assert(0 && "Holding scrollbar isn't done yet");
	} else {
		ScrollByHoveredButton(menu, lastTimeClickedScrollButton);
	}
}

static void
PageDownByKey(CMenuManager *menuManager, uint32 &lastTimeClickedScrollButton)
{
	if (!CPad::GetPad(0)->GetPageDown()) {
		menuManager->m_bPressedPgDnOnList = false;
	} else {
		menuManager->m_nCurrExLayer = HOVEROPTION_LIST;
		if (!menuManager->m_bPressedPgDnOnList) {
			menuManager->m_bPressedPgDnOnList = true;
			lastTimeClickedScrollButton = CTimer::GetTimeInMillisecondsPauseMode();
			menuManager->m_bShowMouse = false;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			menuManager->PageDownList(false);
		}
	}
}

void
CMenuManager::GoToFirstRowByKey(void)
{
	if (CPad::GetPad(0)->GetHome()) {
		LeaveMouseForList(this);
		if (m_nTotalListRow >= MAX_VISIBLE_OPTION_ON_SCREEN) {
			m_nFirstVisibleRowOnList = 0;
		}
		m_nSelectedListRow = 0;
		m_nScrollbarTopMargin = (SCROLLBAR_MAX_HEIGHT / m_nTotalListRow) * m_nFirstVisibleRowOnList;
	}
}

void
CMenuManager::GoToLastRowByKey(void)
{
	if (CPad::GetPad(0)->GetEnd()) {
		LeaveMouseForList(this);
		if (m_nTotalListRow >= MAX_VISIBLE_OPTION_ON_SCREEN) {
			m_nFirstVisibleRowOnList = m_nTotalListRow - MAX_VISIBLE_OPTION_ON_SCREEN;
		}
		m_nSelectedListRow = m_nTotalListRow - 1;
		m_nScrollbarTopMargin = (SCROLLBAR_MAX_HEIGHT / m_nTotalListRow) * m_nFirstVisibleRowOnList;
	}
}

void
CMenuManager::ProcessList(bool &goBack, bool &optionSelected)
{
	CountRows(this);

#ifndef TIDY_UP_PBP
	if (CPad::GetPad(0)->GetEnterJustDown() || CPad::GetPad(0)->GetCrossJustDown()) {
		m_bShowMouse = 0;
		optionSelected = true;
	}
#endif
	if (IsDeleteBindingPressed(this)) {
		WaitForNewKeyInList(this);
	} else {
		field_535 = false;
	}

	static uint32 lastTimeClickedScrollButton = 0;

	ReleaseButtonsInTime(this, lastTimeClickedScrollButton);

	GoToNextLayerByTab(this);

	ScrollUpByKeys(this, lastTimeClickedScrollButton);

	ScrollDownByKeys(this, lastTimeClickedScrollButton);

	if (m_nCurrScreen != MENUPAGE_KEYBOARD_CONTROLS) {
		PageUpByKey(this, lastTimeClickedScrollButton);
		PageDownByKey(this, lastTimeClickedScrollButton);
		GoToFirstRowByKey();
		GoToLastRowByKey();
	}

#ifndef TIDY_UP_PBP
	if (CPad::GetPad(0)->GetEscapeJustDown() || CPad::GetPad(0)->GetBackJustDown()) {
		m_bShowMouse = false;
		goBack = true;
	}
#endif

	ClickOnPage(this, goBack);

	ClickScrollButtons(this);

	HoldScrollBar(this, lastTimeClickedScrollButton);
}

// ------ Functions not in the game/inlined ends

void
CMenuManager::CentreMousePointer()
{
	if (SCREEN_WIDTH * 0.5f != 0.0f && 0.0f != SCREEN_HEIGHT * 0.5f) {
#if defined RW_D3D9 || defined RWLIBS
		tagPOINT Point;
		Point.x = SCREEN_WIDTH / 2;
		Point.y = SCREEN_HEIGHT / 2;
		ClientToScreen(PSGLOBAL(window), &Point);
		SetCursorPos(Point.x, Point.y);
#elif defined RW_GL3
		glfwSetCursorPos(PSGLOBAL(window), SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
#endif

		PSGLOBAL(lastMousePos.x) = SCREEN_WIDTH / 2;
		PSGLOBAL(lastMousePos.y) = SCREEN_HEIGHT / 2;
	}
}

#undef GetBackJustDown

#endif
