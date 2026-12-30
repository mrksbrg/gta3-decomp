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

const CRGBA LABEL_COLOR(235, 170, 50, 255);
const CRGBA MENUOPTION_COLOR = LABEL_COLOR;
const CRGBA SELECTEDMENUOPTION_COLOR(255, 217, 106, 255);
const CRGBA HEADER_COLOR(0, 0, 0, 255);
const CRGBA DARKMENUOPTION_COLOR(155, 117, 6, 255);
const CRGBA LIST_BACKGROUND_COLOR(200, 200, 50, 50);
const CRGBA LIST_OPTION_COLOR(155, 155, 155, 255);
const CRGBA SCROLLBAR_COLOR = LABEL_COLOR;

#define MAX_VISIBLE_LIST_ROW 30
#define SCROLLBAR_MAX_HEIGHT 263.0f // not in end result

#define MENU_X_RIGHT_ALIGNED(x) SCALE_AND_CENTER_X(DEFAULT_SCREEN_WIDTH - (x))

#ifdef ASPECT_RATIO_SCALE
#define MENU_X_LEFT_ALIGNED(x) SCALE_AND_CENTER_X(x)
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)
#else
#define MENU_X_LEFT_ALIGNED(x) StretchX(x)
#define MENU_X(x) StretchX(x)
#define MENU_Y(y) StretchY(y)
#endif

#ifdef PS2_LIKE_MENU
#define PAGE_NAME_X MENU_X_RIGHT_ALIGNED
#else
#define PAGE_NAME_X SCREEN_SCALE_FROM_RIGHT
#endif

// Seperate func. in VC

#define SET_FONT_FOR_MENU_HEADER \
	CFont::SetColor(CRGBA(HEADER_COLOR.r, HEADER_COLOR.g, HEADER_COLOR.b, FadeIn(255))); \
	CFont::SetRightJustifyOn(); \
	CFont::SetScale(MENU_X(MENUHEADER_WIDTH), MENU_Y(MENUHEADER_HEIGHT)); \
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));

#define RESET_FONT_FOR_NEW_PAGE \
	CFont::SetBackgroundOff(); \
	CFont::SetScale(MENU_X(MENUACTION_SCALE_MULT), MENU_Y(MENUACTION_SCALE_MULT)); \
	CFont::SetPropOn(); \
	CFont::SetCentreOff(); \
	CFont::SetJustifyOn(); \
	CFont::SetRightJustifyOff(); \
	CFont::SetBackGroundOnlyTextOn(); \
	CFont::SetWrapx(MENU_X_RIGHT_ALIGNED(MENU_X_MARGIN)); \
	CFont::SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(MENU_X_MARGIN - 2.0f));

#define SET_FONT_FOR_LIST_ITEM \
	CFont::SetRightJustifyOff(); \
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE)); \
	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));

static void
SetColorOfRow(CMenuManager *menu, int orderInVisibles)
{
	if (orderInVisibles == menu->m_nSelectedListRow - menu->m_nFirstVisibleRowOnList) {
		CFont::SetColor(CRGBA(255, 255, 255, menu->FadeIn(255)));
		static int lastSelectedSkin = -1;
		if (menu->m_nSelectedListRow != lastSelectedSkin) {
			strcpy(menu->m_aSkinName, menu->m_pSelectedSkin->skinNameOriginal);
			CWorld::Players[0].SetPlayerSkin(menu->m_aSkinName);
		}
		lastSelectedSkin = menu->m_nSelectedListRow;
	} else if (!strcmp(menu->m_PrefsSkinFile, menu->m_pSelectedSkin->skinNameOriginal)) {
		CFont::SetColor(CRGBA(255, 255, 155, menu->FadeIn(255)));
	} else {
		CFont::SetColor(CRGBA(LIST_OPTION_COLOR.r, LIST_OPTION_COLOR.g, LIST_OPTION_COLOR.b, menu->FadeIn(LIST_OPTION_COLOR.a)));
	}
}

static void
CapitalizeWords(char *name, char *nameTemp)
{
	for (int l = 0; name[l] != '\0'; ++l) {
		if (!strncmp(&name[l], " ", 1)) {
			if (name[l + 1]) {
				strncpy(nameTemp, &name[l + 1], 1);
				strupr(nameTemp);
				strncpy(&name[l + 1], nameTemp, 1);
			}
		}
	}
}

static void
DrawBackButton(CMenuManager *menu)
{
	for (int i = 0; i < 2; i++) {
		CFont::PrintString(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3 - i), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 5 - i), TheText.Get("FEDS_TB"));
		if (menu->m_nHoverOption == HOVEROPTION_BACK) {
			CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, menu->FadeIn(255)));
		} else {
			CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, menu->FadeIn(255)));
		}
	}
}

static void
AddSkin(CMenuManager *menu, WIN32_FIND_DATA &FindFileData, int &nextSkinId)
{
	SYSTEMTIME SystemTime;
	menu->m_pSelectedSkin->nextSkin = new tSkinInfo;
	menu->m_pSelectedSkin = menu->m_pSelectedSkin->nextSkin;
	menu->m_pSelectedSkin->skinId = nextSkinId;
	strcpy(menu->m_pSelectedSkin->skinNameOriginal, FindFileData.cFileName);
	strcpy(menu->m_pSelectedSkin->skinNameDisplayed, FindFileData.cFileName);
	FileTimeToSystemTime(&FindFileData.ftLastWriteTime, &SystemTime);
	GetDateFormat(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &SystemTime, 0, menu->m_pSelectedSkin->date, 255);
	++nextSkinId;
	menu->m_pSelectedSkin->nextSkin = nil;
}

static void
ClickRow(CMenuManager *menu, int rowIdx)
{
	if (rowIdx == menu->m_nSelectedListRow) {
		menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
		if (menu->m_nSkinsTotal > 0) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
			strcpy(menu->m_PrefsSkinFile, menu->m_aSkinName);
			CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
			menu->SaveSettings();
		}
	} else {
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
		menu->m_nCurrExLayer = HOVEROPTION_LIST;
		menu->m_nSelectedListRow = rowIdx;
		menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
	}
}

static bool
IsMouseOnBackButton(CMenuManager *menu)
{
	return menu->m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 1) - CFont::GetStringWidth(TheText.Get("FEDS_TB"), true)
	       && menu->m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 1)
	       && menu->m_nMousePosY > SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 3)
	       && menu->m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 26);
}

static bool
IsMouseInScrollBarColumn(CMenuManager *menu)
{
	return menu->m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2)
	       && menu->m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH - 2);
}

static bool
IsMouseOnArrowDown(CMenuManager *menu)
{
	return IsMouseInScrollBarColumn(menu)
	       && menu->m_nMousePosY > SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1)
	       && menu->m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM);
}

bool
CMenuManager::IsMouseOnUseSkin()
{
	return m_nMousePosX > MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT)
	    && m_nMousePosX < MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT) + CFont::GetStringWidth(TheText.Get("FES_SET"), true)
	    && m_nMousePosY > SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 3)
	    && m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 26);
}

bool
CMenuManager::IsMouseOnSkinList()
{
	return m_nMousePosX > MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT) && m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT)
	    && m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP + 1) && m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM);
}

static void
ReplaceSpecialCharacters(CMenuManager *menu)
{
#ifdef FIX_BUGS
	for (int k = 0; menu->m_pSelectedSkin->skinNameDisplayed[k] != '\0'; ++k) {
#else
	for (int k = 0; menu->m_pSelectedSkin->skinNameOriginal[k] != '\0'; ++k) {
#endif
		if (!strncmp(&menu->m_pSelectedSkin->skinNameDisplayed[k], "_", 1))
			strncpy(&menu->m_pSelectedSkin->skinNameDisplayed[k], " ", 1);
		if (!strncmp(&menu->m_pSelectedSkin->skinNameDisplayed[k], "@", 1))
			strncpy(&menu->m_pSelectedSkin->skinNameDisplayed[k], " ", 1);
		if (!strncmp(&menu->m_pSelectedSkin->skinNameDisplayed[k], "{", 1))
			strncpy(&menu->m_pSelectedSkin->skinNameDisplayed[k], "(", 1);
		if (!strncmp(&menu->m_pSelectedSkin->skinNameDisplayed[k], "}", 1))
			strncpy(&menu->m_pSelectedSkin->skinNameDisplayed[k], ")", 1);
		if (!strncmp(&menu->m_pSelectedSkin->skinNameDisplayed[k], "£", 1))
			strncpy(&menu->m_pSelectedSkin->skinNameDisplayed[k], "$", 1);
	}
}

static void
TidyUpSkinName(CMenuManager *menu, char *nameTemp)
{
	int oldLength = (int)strlen(menu->m_pSelectedSkin->skinNameDisplayed);
	menu->m_pSelectedSkin->skinNameDisplayed[oldLength - 4] = '\0';
	menu->m_pSelectedSkin->skinNameOriginal[oldLength - 4] = '\0';

	// Fill to 40 bytes-39 chars, idk why. This is done in sepearate function in game.
	strncpy(nameTemp, menu->m_pSelectedSkin->skinNameDisplayed, 39); // game doesn't do that, but in our day strncpy to same string is forbidden
	strncpy(menu->m_pSelectedSkin->skinNameDisplayed, nameTemp, 39);
	if (oldLength - 4 > 39)
		menu->m_pSelectedSkin->skinNameDisplayed[39] = '\0';

	// Make string lowercase, except first letter
	strlwr(menu->m_pSelectedSkin->skinNameDisplayed);
	strncpy(nameTemp, menu->m_pSelectedSkin->skinNameDisplayed, 1);
	strupr(nameTemp);
	strncpy(menu->m_pSelectedSkin->skinNameDisplayed, nameTemp, 1);

	// Change some chars
	ReplaceSpecialCharacters(menu);

	// Make letters after whitespace uppercase
	CapitalizeWords(menu->m_pSelectedSkin->skinNameDisplayed, nameTemp);
}

static void
FindSkinFiles(CMenuManager *menu)
{
	OutputDebugString("Enumerating skin filenames from skins...");
	menu->m_pSkinListHead.nextSkin = nil;
	menu->m_pSelectedSkin = &menu->m_pSkinListHead;
	menu->m_pSelectedSkin->nextSkin = new tSkinInfo;
	menu->m_pSelectedSkin = menu->m_pSelectedSkin->nextSkin;
	menu->m_pSelectedSkin->skinId = 0;
	strcpy(menu->m_pSelectedSkin->skinNameOriginal, DEFAULT_SKIN_NAME);
	strcpy(menu->m_pSelectedSkin->skinNameDisplayed, UnicodeToAscii(TheText.Get("FET_DSN")));
	int nextSkinId = 1;
	menu->m_pSelectedSkin->nextSkin = nil;

	WIN32_FIND_DATA FindFileData;
	HANDLE handle = FindFirstFile("skins\\*.bmp", &FindFileData);
	for (int i = 1; handle != INVALID_HANDLE_VALUE && i; i = FindNextFile(handle, &FindFileData)) {
		if (strcmp(FindFileData.cFileName, DEFAULT_SKIN_NAME) != 0) {
			AddSkin(menu, FindFileData, nextSkinId);
		}
	}
	FindClose(handle);
	menu->m_nSkinsTotal = nextSkinId;
	char nameTemp[256];
	for (menu->m_pSelectedSkin = menu->m_pSkinListHead.nextSkin; menu->m_pSelectedSkin; menu->m_pSelectedSkin = menu->m_pSelectedSkin->nextSkin) {
		// Drop extension
		TidyUpSkinName(menu, nameTemp);
	}
	OutputDebugString("Finished enumerating skin files.");
	menu->m_bSkinsEnumerated = true;
}

void
CMenuManager::DrawHeaderOfSkinList(void)
{
	if (m_nCurrExLayer == HOVEROPTION_LIST) {
		CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, FadeIn(255)));
	} else {
		CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, FadeIn(255)));
	}
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
	CFont::SetScale(MENU_X(MENUACTION_SCALE_MULT), MENU_Y(MENUACTION_SCALE_MULT));
	CFont::SetRightJustifyOn();
	CFont::PrintString(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_DATE_COLUMN_RIGHT), MENU_Y(PLAYERSETUP_LIST_TOP), TheText.Get("FES_DAT"));
	switch (m_PrefsLanguage) {
		case LANGUAGE_FRENCH:
		case LANGUAGE_SPANISH:
			CFont::SetScale(MENU_X(0.6f), MENU_Y(MENUACTION_SCALE_MULT));
			break;
		default:
			CFont::SetScale(MENU_X(MENUACTION_SCALE_MULT), MENU_Y(MENUACTION_SCALE_MULT));
			break;
	}
	CFont::SetRightJustifyOff();
	CFont::PrintString(MENU_X_LEFT_ALIGNED(PLAYERSETUP_SKIN_COLUMN_LEFT), MENU_Y(PLAYERSETUP_LIST_TOP), TheText.Get("FES_SKN"));
}

void
CMenuManager::CheckMouseOnRow(int rowIdx, int rowStartY, int rowEndY)
{
	if (m_nMousePosX > MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT) && m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT)) {
		if (m_nMousePosY > MENU_Y(rowStartY) && m_nMousePosY < MENU_Y(rowEndY)) {
			m_nOptionMouseHovering = rowIdx;
			if (m_nMouseOldPosX != m_nMousePosX || m_nMouseOldPosY != m_nMousePosY) {
				m_nCurrExLayer = HOVEROPTION_LIST;
			}
			if (m_nHoverOption == HOVEROPTION_SKIN) {
				ClickRow(this, rowIdx);
			}
		}
	}
}

void
CMenuManager::DrawRowOfSkinList(int rowIdx, int rowTextY)
{
	wchar unicodeTemp[80];
	AsciiToUnicode(m_pSelectedSkin->skinNameDisplayed, unicodeTemp);
	CFont::SetRightJustifyOff();
	CFont::PrintString(MENU_X_LEFT_ALIGNED(PLAYERSETUP_SKIN_COLUMN_LEFT), MENU_Y(rowTextY), unicodeTemp);

	// If not "Default skin" option
	if (rowIdx != 0) {
		char dateTemp[32];
		sprintf(dateTemp, "%s", m_pSelectedSkin->date);
		AsciiToUnicode(dateTemp, unicodeTemp);
		CFont::SetRightJustifyOn();
		CFont::PrintString(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_DATE_COLUMN_RIGHT), MENU_Y(rowTextY), unicodeTemp);
	}
}

void
CMenuManager::DrawScrollbarOfSkins(float scrollbarHeight)
{
	float scrollbarBottom, scrollbarTop;
	if (m_nSkinsTotal <= MAX_VISIBLE_LIST_ROW) {
		scrollbarBottom = SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 4.0f);
		scrollbarTop = MENU_Y(PLAYERSETUP_LIST_BODY_TOP);

		// Scrollbar shadow
		CSprite2d::DrawRect(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 4), scrollbarTop,
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 1 - PLAYERSETUP_SCROLLBAR_WIDTH), scrollbarBottom + MENU_Y(1.0f)), CRGBA(50, 50, 50, FadeIn(255)));
	} else {
#ifdef FIX_BUGS
		scrollbarBottom = MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 8 + m_nScrollbarTopMargin + scrollbarHeight);
		scrollbarTop = MENU_Y(PLAYERSETUP_LIST_BODY_TOP + m_nScrollbarTopMargin);
#else
		scrollbarBottom = MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 4 + m_nScrollbarTopMargin + scrollbarHeight - SCROLLBAR_MAX_HEIGHT / m_nSkinsTotal);
		scrollbarTop = MENU_Y(SCROLLBAR_MAX_HEIGHT / m_nSkinsTotal + PLAYERSETUP_LIST_BODY_TOP - 3 + m_nScrollbarTopMargin);
#endif
		// Scrollbar shadow
		CSprite2d::DrawRect(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 4), scrollbarTop,
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 1 - PLAYERSETUP_SCROLLBAR_WIDTH), scrollbarBottom + MENU_Y(1.0f)),
			CRGBA(50, 50, 50, FadeIn(255)));

	}
	// Scrollbar
	CSprite2d::DrawRect(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 4), scrollbarTop,
		MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH), scrollbarBottom),
		CRGBA(SCROLLBAR_COLOR.r, SCROLLBAR_COLOR.g, SCROLLBAR_COLOR.b, FadeIn(255)));
}

void
CMenuManager::DrawScrollUpButton(void)
{
	if (m_nHoverOption == HOVEROPTION_CLICKED_SCROLL_UP) {
#ifdef FIX_BUGS
		m_aMenuSprites[MENUSPRITE_UPON].Draw(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), MENU_Y(PLAYERSETUP_LIST_TOP),
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION), MENU_Y(PLAYERSETUP_LIST_TOP + PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION)),
			CRGBA(255, 255, 255, FadeIn(255)));
#else
		m_aMenuSprites[MENUSPRITE_UPON].Draw(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), MENU_Y(PLAYERSETUP_LIST_TOP),
			MENU_X_RIGHT_ALIGNED(-20.0f), MENU_Y(PLAYERSETUP_LIST_TOP + 58)),
			CRGBA(255, 255, 255, FadeIn(255)));
#endif
	} else {
#ifdef FIX_BUGS
		m_aMenuSprites[MENUSPRITE_UPOFF].Draw(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), MENU_Y(PLAYERSETUP_LIST_TOP),
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION), MENU_Y(PLAYERSETUP_LIST_TOP + PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION)),
			CRGBA(255, 255, 255, FadeIn(255)));
#else
		m_aMenuSprites[MENUSPRITE_UPOFF].Draw(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), MENU_Y(PLAYERSETUP_LIST_TOP),
			MENU_X_RIGHT_ALIGNED(-21.0f), MENU_Y(PLAYERSETUP_LIST_TOP + 58)),
			CRGBA(255, 255, 255, FadeIn(255)));
#endif
	}
}

void
CMenuManager::DrawApplyButton(void)
{
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
	switch (m_PrefsLanguage) {
		case LANGUAGE_FRENCH:
			CFont::SetScale(MENU_X(1.1f), MENU_Y(1.9f));
			break;
		case LANGUAGE_GERMAN:
			CFont::SetScale(MENU_X(0.85f), MENU_Y(1.9f));
			break;
		case LANGUAGE_ITALIAN:
		case LANGUAGE_SPANISH:
			CFont::SetScale(MENU_X(1.4f), MENU_Y(1.9f));
			break;
		default:
			CFont::SetScale(MENU_X(1.9f), MENU_Y(1.9f));
			break;
	}
	CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, FadeIn(120)));
	CFont::SetRightJustifyOff();
	CFont::PrintString(MENU_X_LEFT_ALIGNED(20.0f), MENU_Y(220.0f), TheText.Get("FET_APL"));
}

static void
HoverOverButton(CMenuManager *menu, int option)
{
	if (menu->m_nHoverOption != option)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

	menu->m_nHoverOption = option;
}

static void
HoverOverArrow(CMenuManager *menu, int option)
{
	if (menu->m_nHoverOption != HOVEROPTION_CLICKED_SCROLL_UP && menu->m_nHoverOption != HOVEROPTION_CLICKED_SCROLL_DOWN)
		menu->m_nHoverOption = option;
}

bool
CMenuManager::IsMouseOnArrowUp(void)
{
	return IsMouseInScrollBarColumn(this)
		&& m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_TOP)
		&& m_nMousePosY < MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 3);
}

bool
CMenuManager::IsMouseBelowScrollBar(float scrollbarHeight)
{
	return IsMouseInScrollBarColumn(this)
#ifdef FIX_BUGS
		&& m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 8 + m_nScrollbarTopMargin + scrollbarHeight)
#else
		&& m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 3 + m_nScrollbarTopMargin + scrollbarHeight - SCROLLBAR_MAX_HEIGHT / m_nTotalListRow)
#endif
		&& m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1);
}

bool
CMenuManager::IsMouseAboveScrollBar(void)
{
	return IsMouseInScrollBarColumn(this)
		&& m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 3)
#ifdef FIX_BUGS
		&& m_nMousePosY < MENU_Y(PLAYERSETUP_LIST_BODY_TOP + m_nScrollbarTopMargin);
#else
		&& m_nMousePosY < MENU_Y(SCROLLBAR_MAX_HEIGHT / m_nTotalListRow + PLAYERSETUP_LIST_BODY_TOP - 3 + m_nScrollbarTopMargin);
#endif
}

bool
CMenuManager::IsMouseOnScrollBar(float scrollbarHeight)
{
	return m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 4)
		&& m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH)
#ifdef FIX_BUGS
		&& m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP + m_nScrollbarTopMargin)
		&& m_nMousePosY < MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 8 + m_nScrollbarTopMargin + scrollbarHeight);
#else
		&& m_nMousePosY > MENU_Y(SCROLLBAR_MAX_HEIGHT / m_nTotalListRow + PLAYERSETUP_LIST_BODY_TOP - 3 + m_nScrollbarTopMargin)
		&& m_nMousePosY < MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 3 + m_nScrollbarTopMargin + scrollbarHeight - SCROLLBAR_MAX_HEIGHT / m_nTotalListRow);
#endif
}

static bool
IsUseSkinChosen(CMenuManager *menu)
{
	return (strcmp(menu->m_aSkinName, menu->m_PrefsSkinFile) != 0
		&& menu->IsMouseOnUseSkin())
		|| menu->m_nCurrExLayer == HOVEROPTION_USESKIN;
}

static void
FindHoverOptionOnList(CMenuManager *menu, float scrollbarHeight)
{
	if (menu->IsMouseAboveScrollBar()) {
		menu->m_nHoverOption = HOVEROPTION_PAGEUP;

	} else if (menu->IsMouseBelowScrollBar(scrollbarHeight)) {
		menu->m_nHoverOption = HOVEROPTION_PAGEDOWN;

	} else if (menu->IsMouseOnScrollBar(scrollbarHeight)) {
		menu->m_nHoverOption = HOVEROPTION_HOLDING_SCROLLBAR;

	} else if (menu->IsMouseOnSkinList()) {
		menu->m_nHoverOption = HOVEROPTION_LIST;

	} else {
		menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
	}
}

void
CMenuManager::FindHoverOption(float scrollbarHeight)
{
	if ((IsMouseOnBackButton(this))
		|| m_nCurrExLayer == HOVEROPTION_BACK) {
		HoverOverButton(this, HOVEROPTION_BACK);

	} else if (IsUseSkinChosen(this)) {
		HoverOverButton(this, HOVEROPTION_USESKIN);

	} else if (IsMouseOnArrowUp()) {
		HoverOverArrow(this, HOVEROPTION_OVER_SCROLL_UP);

	} else if (IsMouseOnArrowDown(this)) {
		HoverOverArrow(this, HOVEROPTION_OVER_SCROLL_DOWN);

	} else {
		FindHoverOptionOnList(this, scrollbarHeight);
	}
}

void
CMenuManager::DrawUseSkinButton(void)
{
	for (int i = 0; i < 2; i++) {
		CFont::PrintString(MENU_X_LEFT_ALIGNED(i + PLAYERSETUP_LIST_LEFT), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 5 - i), TheText.Get("FES_SET"));
		if (!strcmp(m_aSkinName, m_PrefsSkinFile)) {
			CFont::SetColor(CRGBA(DARKMENUOPTION_COLOR.r, DARKMENUOPTION_COLOR.g, DARKMENUOPTION_COLOR.b, FadeIn(255)));
		} else if (m_nHoverOption == HOVEROPTION_USESKIN) {
			CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, FadeIn(255)));
		} else {
			CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, FadeIn(255)));
		}
	}
}

static void
DrawScrollDownButton(CMenuManager *menu)
{
	if (menu->m_nHoverOption == HOVEROPTION_CLICKED_SCROLL_DOWN) {
#ifdef FIX_BUGS
		menu->m_aMenuSprites[MENUSPRITE_DOWNON].Draw(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1),
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION)),
			CRGBA(255, 255, 255, menu->FadeIn(255)));
#else
		menu->m_aMenuSprites[MENUSPRITE_DOWNON].Draw(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), SCREEN_SCALE_FROM_BOTTOM(141.0f),
				MENU_X_RIGHT_ALIGNED(-20.0f), SCREEN_SCALE_FROM_BOTTOM(83.0f)),
			CRGBA(255, 255, 255, menu->FadeIn(255)));
#endif
	} else {
#ifdef FIX_BUGS
		menu->m_aMenuSprites[MENUSPRITE_DOWNOFF].Draw(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1),
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION)),
			CRGBA(255, 255, 255, menu->FadeIn(255)));
#else
		menu->m_aMenuSprites[MENUSPRITE_DOWNOFF].Draw(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), SCREEN_SCALE_FROM_BOTTOM(141.0f),
			MENU_X_RIGHT_ALIGNED(-21.0f), SCREEN_SCALE_FROM_BOTTOM(83.0f)),
			CRGBA(255, 255, 255, menu->FadeIn(255)));
#endif

	}
}

void
CMenuManager::DrawPlayerSetupScreen()
{
	RESET_FONT_FOR_NEW_PAGE

	SET_FONT_FOR_MENU_HEADER

	CFont::PrintString(PAGE_NAME_X(MENUHEADER_POS_X), SCREEN_SCALE_FROM_BOTTOM(MENUHEADER_POS_Y), TheText.Get("FET_PS"));

	// lstrcpy's changed with strcpy

	if (!m_bSkinsEnumerated) {
		FindSkinFiles(this);
	}
	CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT), MENU_Y(PLAYERSETUP_LIST_TOP),
		MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM)),
		CRGBA(LIST_BACKGROUND_COLOR.r, LIST_BACKGROUND_COLOR.g, LIST_BACKGROUND_COLOR.b, FadeIn(LIST_BACKGROUND_COLOR.a)));

	// Header (Skin - Date)
	DrawHeaderOfSkinList();

	// Skin list
	SET_FONT_FOR_LIST_ITEM
	if (m_nSkinsTotal > 0) {
		for (m_pSelectedSkin = m_pSkinListHead.nextSkin; m_pSelectedSkin->skinId != m_nFirstVisibleRowOnList;
			m_pSelectedSkin = m_pSelectedSkin->nextSkin);

		int rowTextY = PLAYERSETUP_LIST_BODY_TOP - 1;
		int orderInVisibles = 0;
		int rowEndY = PLAYERSETUP_LIST_BODY_TOP + PLAYERSETUP_ROW_HEIGHT + 1;
		int rowStartY = PLAYERSETUP_LIST_BODY_TOP;
		for (int rowIdx = m_nFirstVisibleRowOnList; 
			rowIdx < m_nFirstVisibleRowOnList + MAX_VISIBLE_LIST_ROW && m_pSelectedSkin; ) {

			CheckMouseOnRow(rowIdx, rowStartY, rowEndY);

			// Preview skin/change color of row when we focused on another row.
			SetColorOfRow(this, orderInVisibles);
			DrawRowOfSkinList(rowIdx, rowTextY);
			++orderInVisibles;
			rowEndY += PLAYERSETUP_ROW_HEIGHT;
			rowStartY += PLAYERSETUP_ROW_HEIGHT;
			rowTextY += PLAYERSETUP_ROW_HEIGHT;
			++rowIdx;
			m_pSelectedSkin = m_pSelectedSkin->nextSkin;
		}
		// Scrollbar background
		CSprite2d::DrawRect(CRect(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), MENU_Y(PLAYERSETUP_LIST_TOP),
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2 - PLAYERSETUP_SCROLLBAR_WIDTH), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM)), CRGBA(100, 100, 66, FadeIn(205)));
		
		float scrollbarHeight = SCROLLBAR_MAX_HEIGHT / (m_nSkinsTotal / (float) MAX_VISIBLE_LIST_ROW);
		DrawScrollbarOfSkins(scrollbarHeight);

		// FIX: Scroll button dimensions are buggy, because:
		//		1 - stretches the original image
		//		2 - leaves gap between button and scrollbar
		DrawScrollUpButton();

		DrawScrollDownButton(this);
		CPlayerSkin::RenderFrontendSkinEdit();

		// Big apply button
		if (strcmp(m_aSkinName, m_PrefsSkinFile) != 0) {
			DrawApplyButton();
		}
		CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));

		CFont::SetScale(MENU_X(SMALLTEXT_X_SCALE), MENU_Y(SMALLTEXT_Y_SCALE));

		FindHoverOption(scrollbarHeight);
	}
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
	CFont::SetScale(MENU_X(SMALLTEXT_X_SCALE), MENU_Y(SMALLTEXT_Y_SCALE));
	CFont::SetRightJustifyOn();
	CFont::SetColor(CRGBA(0, 0, 0, FadeIn(90)));

	// Back button
	DrawBackButton(this);
	CFont::SetRightJustifyOff();
	CFont::SetColor(CRGBA(0, 0, 0, FadeIn(90)));

	// Use skin button
	DrawUseSkinButton();

}

#endif
