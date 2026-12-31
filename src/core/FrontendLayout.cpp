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

void
CMenuManager::SetLayoutOfPage(int &columnWidth, int &headerHeight, int &lineHeight)
{
	switch (m_nCurrScreen) {
		case MENUPAGE_STATS:
		case MENUPAGE_BRIEFS:
			columnWidth = 320;
			headerHeight = 240;
			lineHeight = 24;
			SetFontOfBigText();
			break;
#ifdef FIX_BUGS
		case MENUPAGE_CONTROLLER_SETTINGS:
			columnWidth = 50;
			headerHeight = -50;
			lineHeight = 20;
			SetFontOfSettings();
			break;
#endif
		case MENUPAGE_SOUND_SETTINGS:
		case MENUPAGE_DISPLAY_SETTINGS:
		case MENUPAGE_MULTIPLAYER_CREATE:
		case MENUPAGE_SKIN_SELECT_OLD:
		case MENUPAGE_CONTROLLER_PC_OLD1:
		case MENUPAGE_CONTROLLER_PC_OLD2:
		case MENUPAGE_CONTROLLER_PC_OLD3:
		case MENUPAGE_CONTROLLER_PC_OLD4:
		case MENUPAGE_CONTROLLER_DEBUG:
	    case MENUPAGE_MOUSE_CONTROLS:
			columnWidth = 50;
			headerHeight = 0;
			lineHeight = 20;
			SetFontOfSettings();
			break;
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
		case MENUPAGE_NEW_GAME_RELOAD:
		case MENUPAGE_LOAD_SLOT_CONFIRM:
		case MENUPAGE_DELETE_SLOT_CONFIRM:
		case MENUPAGE_SAVE_OVERWRITE_CONFIRM:
		case MENUPAGE_EXIT:
			columnWidth = 320;
			headerHeight = 60;
			lineHeight = 24;
			SetFontOfBigText();
			break;
		case MENUPAGE_START_MENU:
			columnWidth = 320;
			headerHeight = 140;
			lineHeight = 24;
			SetFontOfBigText();
			break;
		case MENUPAGE_PAUSE_MENU:
			columnWidth = 320;
			headerHeight = 117;
			lineHeight = 24;
			SetFontOfBigText();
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

#endif
