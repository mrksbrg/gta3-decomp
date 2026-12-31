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

extern float MENU_TEXT_SIZE_X;
extern float MENU_TEXT_SIZE_Y;

#ifdef ASPECT_RATIO_SCALE
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)
#else
#define MENU_X(x) StretchX(x)
#define MENU_Y(y) StretchY(y)
#endif

void
CMenuManager::SetFontOfBigText(void)
{
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
	CFont::SetScale(MENU_X(MENU_TEXT_SIZE_X = BIGTEXT_X_SCALE), MENU_Y(MENU_TEXT_SIZE_Y = BIGTEXT_Y_SCALE));
	CFont::SetCentreOn();
}

void
CMenuManager::SetFontOfSettings(void)
{
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
	CFont::SetScale(MENU_X(MENU_TEXT_SIZE_X = MEDIUMTEXT_X_SCALE), MENU_Y(MENU_TEXT_SIZE_Y = MEDIUMTEXT_Y_SCALE));
	CFont::SetRightJustifyOff();
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
AlignTextOfCustomScreen(CCustomScreenLayout *custom)
{
	if (custom->alignment == FESCREEN_LEFT_ALIGN) {
		CFont::SetCentreOff();
		CFont::SetRightJustifyOff();
	} else if (custom->alignment == FESCREEN_RIGHT_ALIGN) {
		CFont::SetCentreOff();
		CFont::SetRightJustifyOn();
	} else {
		CFont::SetRightJustifyOff();
		CFont::SetCentreOn();
	}
}
#endif

typedef void (CMenuManager::*SetFontFunction)(void);

// Pages with big text or with the text of the settings, and where their rows stand
struct tLayoutOfPage
{
	int32 screen;
	int columnWidth;
	int headerHeight;
	int lineHeight;
	SetFontFunction setFont;
};

static const tLayoutOfPage aLayoutsOfPages[] = {
	{ MENUPAGE_STATS, 320, 240, 24, &CMenuManager::SetFontOfBigText },
	{ MENUPAGE_BRIEFS, 320, 240, 24, &CMenuManager::SetFontOfBigText },
#ifdef FIX_BUGS
	{ MENUPAGE_CONTROLLER_SETTINGS, 50, -50, 20, &CMenuManager::SetFontOfSettings },
#endif
	{ MENUPAGE_SOUND_SETTINGS, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_DISPLAY_SETTINGS, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_MULTIPLAYER_CREATE, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_SKIN_SELECT_OLD, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_CONTROLLER_PC_OLD1, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_CONTROLLER_PC_OLD2, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_CONTROLLER_PC_OLD3, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_CONTROLLER_PC_OLD4, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_CONTROLLER_DEBUG, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_MOUSE_CONTROLS, 50, 0, 20, &CMenuManager::SetFontOfSettings },
	{ MENUPAGE_NEW_GAME_RELOAD, 320, 60, 24, &CMenuManager::SetFontOfBigText },
	{ MENUPAGE_LOAD_SLOT_CONFIRM, 320, 60, 24, &CMenuManager::SetFontOfBigText },
	{ MENUPAGE_DELETE_SLOT_CONFIRM, 320, 60, 24, &CMenuManager::SetFontOfBigText },
	{ MENUPAGE_SAVE_OVERWRITE_CONFIRM, 320, 60, 24, &CMenuManager::SetFontOfBigText },
	{ MENUPAGE_EXIT, 320, 60, 24, &CMenuManager::SetFontOfBigText },
	{ MENUPAGE_START_MENU, 320, 140, 24, &CMenuManager::SetFontOfBigText },
	{ MENUPAGE_PAUSE_MENU, 320, 117, 24, &CMenuManager::SetFontOfBigText },
};

void
CMenuManager::SetLayoutOfOtherPage(int &columnWidth, int &headerHeight, int &lineHeight)
{
	switch (m_nCurrScreen) {
		case MENUPAGE_CHOOSE_LOAD_SLOT:
		case MENUPAGE_CHOOSE_DELETE_SLOT:
		case MENUPAGE_CHOOSE_SAVE_SLOT:
			columnWidth = 120;
			headerHeight = 38;
			lineHeight = 20;
			CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
			CFont::SetScale(MENU_X(MENU_TEXT_SIZE_X = SMALLTEXT_X_SCALE), MENU_Y(MENU_TEXT_SIZE_Y = SMALLTEXT_Y_SCALE));
			CFont::SetRightJustifyOff();
			break;
#ifdef PS2_SAVE_DIALOG
		case MENUPAGE_SAVE:
			columnWidth = 180;
			headerHeight = 60;
			lineHeight = 24;
			CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
			CFont::SetScale(MENU_X(MENU_TEXT_SIZE_X = BIGTEXT_X_SCALE), MENU_Y(MENU_TEXT_SIZE_Y = BIGTEXT_Y_SCALE));
			break;
#endif
		default:
#ifdef CUSTOM_FRONTEND_OPTIONS
			CCustomScreenLayout *custom = aScreens[m_nCurrScreen].layout;
			if (custom) {
				columnWidth = custom->columnWidth;
				headerHeight = custom->headerHeight;
				lineHeight = custom->lineHeight;
				CFont::SetFontStyle(FONT_LOCALE(custom->font));
				CFont::SetScale(MENU_X(MENU_TEXT_SIZE_X = custom->fontScaleX), MENU_Y(MENU_TEXT_SIZE_Y = custom->fontScaleY));
				AlignTextOfCustomScreen(custom);
			} else
#endif
			{
				columnWidth = 320;
				headerHeight = 40;
				lineHeight = 24;
				SetFontOfBigText();
			}
			break;
	}
}

void
CMenuManager::SetLayoutOfPage(int &columnWidth, int &headerHeight, int &lineHeight)
{
	for (const tLayoutOfPage &page : aLayoutsOfPages)
		if (page.screen == m_nCurrScreen) {
			columnWidth = page.columnWidth;
			headerHeight = page.headerHeight;
			lineHeight = page.lineHeight;
			(this->*page.setFont)();
			return;
		}

	SetLayoutOfOtherPage(columnWidth, headerHeight, lineHeight);
}

#endif
