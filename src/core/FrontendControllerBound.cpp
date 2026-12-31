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
#include "ValueTable.h"

const CRGBA LABEL_COLOR(235, 170, 50, 255);
const CRGBA MENUOPTION_COLOR = LABEL_COLOR;
const CRGBA SELECTEDMENUOPTION_COLOR(255, 217, 106, 255);
const CRGBA LIST_OPTION_COLOR(155, 155, 155, 255);
const CRGBA CONTSETUP_HIGHLIGHTBG_COLOR(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, 210);
const CRGBA CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, 150);

#ifdef ASPECT_RATIO_SCALE
#define MENU_X_LEFT_ALIGNED(x) SCALE_AND_CENTER_X(x)
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)
#else
#define MENU_X_LEFT_ALIGNED(x) StretchX(x)
#define MENU_X(x) StretchX(x)
#define MENU_Y(y) StretchY(y)
#endif

#define SET_FONT_FOR_HELPER_TEXT \
	CFont::SetCentreOn(); \
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE)); \
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));

#define SET_FONT_FOR_LIST_ITEM \
	CFont::SetRightJustifyOff(); \
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE)); \
	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));

int
CMenuManager::GetNumOptionsCntrlConfigScreens(void)
{
	int number = 0;
	switch (m_nCurrScreen) {
		case MENUPAGE_CONTROLLER_PC_OLD3:
			number = 2;
			break;
		case MENUPAGE_CONTROLLER_DEBUG:
			number = 4;
			break;
		case MENUPAGE_KEYBOARD_CONTROLS:
			switch (m_ControlMethod) {
				case CONTROL_STANDARD:
					number = 25;
					break;
				case CONTROL_CLASSIC:
					number = 30;
					break;
			}
			break;
	}
	return number;
}

static bool
IsSelectedColumn(CMenuManager *menu, int8 column)
{
	return column == CONTSETUP_PED_COLUMN && menu->m_nSelectedContSetupColumn == CONTSETUP_PED_COLUMN ||
		column == CONTSETUP_VEHICLE_COLUMN && menu->m_nSelectedContSetupColumn == CONTSETUP_VEHICLE_COLUMN;
}

static const ValueRow<int, int> ActionsOnFoot[] = {
	{ 0, PED_FIREWEAPON },
	{ 1, PED_CYCLE_WEAPON_RIGHT },
	{ 2, PED_CYCLE_WEAPON_LEFT },
	{ 3, GO_FORWARD },
	{ 4, GO_BACK },
	{ 5, GO_LEFT },
	{ 6, GO_RIGHT },
	{ 7, PED_SNIPER_ZOOM_IN },
	{ 8, PED_SNIPER_ZOOM_OUT },
	{ 9, VEHICLE_ENTER_EXIT },
	{ 10, -1 },
	{ 11, -1 },
	{ 12, -1 },
	{ 16, -1 },
	{ 18, -1 },
	{ 19, -1 },
	{ 20, -1 },
	{ 21, -1 },
	{ 13, CAMERA_CHANGE_VIEW_ALL_SITUATIONS },
	{ 14, PED_JUMPING },
	{ 15, PED_SPRINT },
	{ 17, PED_LOCK_TARGET },
	{ 22, PED_LOOKBEHIND },
	{ 25, PED_1RST_PERSON_LOOK_UP },
	{ 26, PED_1RST_PERSON_LOOK_DOWN },
	{ 27, PED_CYCLE_TARGET_LEFT },
	{ 28, PED_CYCLE_TARGET_RIGHT },
	{ 29, PED_CENTER_CAMERA_BEHIND_PLAYER },
};

static int
FindFixedActionOnFoot(int optionIdx, int &controllerAction)
{
	controllerAction = FindValue<int, int>(ActionsOnFoot, optionIdx, controllerAction);
	return controllerAction;
}

static int
FindActionOnFoot(int optionIdx, int controllerAction)
{
	switch (optionIdx) {
		case 23:
			if (CMenuManager::m_ControlMethod == CONTROL_STANDARD)
				controllerAction = -1;
			else
				controllerAction = PED_1RST_PERSON_LOOK_LEFT;
			break;
		case 24:
			if (CMenuManager::m_ControlMethod == CONTROL_STANDARD)
				controllerAction = -1;
			else
				controllerAction = PED_1RST_PERSON_LOOK_RIGHT;
			break;
		default:
			return FindFixedActionOnFoot(optionIdx, controllerAction);
	}
	return controllerAction;
}

static const ValueRow<int, int> ActionsInVehicle[] = {
#ifdef BIND_VEHICLE_FIREWEAPON
	{ 0, VEHICLE_FIREWEAPON },
#else
	{ 0, PED_FIREWEAPON },
#endif
	{ 1, -1 },
	{ 2, -1 },
	{ 7, -1 },
	{ 8, -1 },
	{ 14, -1 },
	{ 15, -1 },
	{ 17, -1 },
	{ 25, -1 },
	{ 26, -1 },
	{ 27, -1 },
	{ 28, -1 },
	{ 29, -1 },
	{ 3, VEHICLE_ACCELERATE },
	{ 4, VEHICLE_BRAKE },
	{ 5, GO_LEFT },
	{ 6, GO_RIGHT },
	{ 9, VEHICLE_ENTER_EXIT },
	{ 10, VEHICLE_CHANGE_RADIO_STATION },
	{ 11, VEHICLE_HORN },
	{ 12, TOGGLE_SUBMISSIONS },
	{ 13, CAMERA_CHANGE_VIEW_ALL_SITUATIONS },
	{ 16, VEHICLE_HANDBRAKE },
	{ 18, VEHICLE_TURRETLEFT },
	{ 19, VEHICLE_TURRETRIGHT },
	{ 20, VEHICLE_TURRETUP },
	{ 21, VEHICLE_TURRETDOWN },
	{ 22, -2 },
	{ 23, VEHICLE_LOOKLEFT },
	{ 24, VEHICLE_LOOKRIGHT },
};

struct tActionOfOption
{
	int optionIdx;
	int controllerAction;
};

static int
FindActionInVehicle(const tActionOfOption &option)
{
	return FindValue<int, int>(ActionsInVehicle, option.optionIdx, option.controllerAction);
}

static bool
CanBeChanged(int controllerAction)
{
	return controllerAction != -1 && controllerAction != -2;
}

static int
FindActionOfRow(int8 column, int optionIdx, int controllerAction)
{
	int action = controllerAction;
	if (column == CONTSETUP_PED_COLUMN) {
		action = FindActionOnFoot(optionIdx, controllerAction);
	} else if (column == CONTSETUP_VEHICLE_COLUMN) {
		action = FindActionInVehicle({ optionIdx, controllerAction });
	}
	return action;
}

struct tPlaceOfBinding
{
	int nextX;
	int nextY;
};

static void
PrintInGrey(CMenuManager *menu, const tPlaceOfBinding &place, const char *key)
{
	CFont::SetColor(CRGBA(20, 20, 20, menu->FadeIn(80)));
	CFont::PrintString(place.nextX, place.nextY, TheText.Get(key));
}

static void
PrintUnboundInWhite(CMenuManager *menu, const tPlaceOfBinding &place)
{
	CFont::SetColor(CRGBA(255, 255, 255, menu->FadeIn(255)));
	CFont::PrintString(place.nextX, place.nextY, TheText.Get("FEC_UNB")); // unbound
}

struct tBindingRow
{
	int optionIdx;
	int x;
	int y;
};

static void
PrintUnboundInChosenRow(CMenuManager *menu, int8 column, const tBindingRow &row)
{
	if (column != menu->m_nSelectedContSetupColumn) {
		CFont::SetColor(CRGBA(255, 255, 255, menu->FadeIn(255)));
	}
	CFont::PrintString(row.x, row.y, TheText.Get("FEC_UNB")); // unbound
}

static void
PrintUnbound(CMenuManager *menu, int8 column, const tBindingRow &row)
{
	if (menu->m_nSelectedListRow != row.optionIdx) {
		PrintUnboundInWhite(menu, { row.x, row.y });
	} else if (menu->m_bWaitingForNewKeyBind) {
		if (column != menu->m_nSelectedContSetupColumn) {
			PrintUnboundInWhite(menu, { row.x, row.y });
		}
	} else {
		PrintUnboundInChosenRow(menu, column, row);
	}
}

struct tWaitingTextPlace
{
	int y;
	int margin;
	int bindingsBefore;
};

static void
FlashWaitingText(CMenuManager *menu, int &nextX, const tWaitingTextPlace &place)
{
	static bool showWaitingText = false;
	if (place.bindingsBefore > 0) {
		wchar *seperator = TheText.Get("FEC_IBT");
		CFont::PrintString(nextX, place.y, seperator);
		nextX += CFont::GetStringWidth(seperator, true) + place.margin;
	}
	static uint32 lastWaitingTextFlash = 0;
	if (CTimer::GetTimeInMillisecondsPauseMode() - lastWaitingTextFlash > 150) {
		showWaitingText = !showWaitingText;
		lastWaitingTextFlash = CTimer::GetTimeInMillisecondsPauseMode();
	}
	if (showWaitingText) {
		CFont::SetColor(CRGBA(55, 55, 55, menu->FadeIn(255)));
		CFont::PrintString(nextX, place.y, TheText.Get("FEC_QUE")); // "???"
	}
}

static void
MoveBehindKey(wchar *settingText, int bindingMargin, int &nextX)
{
#ifdef MORE_LANGUAGES
	if (CFont::IsJapanese())
		nextX += CFont::GetStringWidth_Jap(settingText) + bindingMargin;
	else
#endif
		nextX += CFont::GetStringWidth(settingText, true) + bindingMargin;
}

struct tMissingBinding
{
	int optionIdx;
	int action;
	int x;
	int y;
	int numBindings;
};

static void
PrintMissingBinding(CMenuManager *menu, int8 column, const tMissingBinding &state)
{
	if (state.action == -1) {
		PrintInGrey(menu, { state.x, state.y }, "FEC_NUS"); // not used
	} else if (state.action == -2) {
		PrintInGrey(menu, { state.x, state.y }, "FEC_CMP"); // combo: l+r
	} else if (state.numBindings == 0) {
		PrintUnbound(menu, column, { state.optionIdx, state.x, state.y });
	}
}

void
CMenuManager::HighlightOnFoot(const tHighlightOfAction &highlight)
{
#ifdef FIX_BUGS
	if (highlight.controllerAction == -1) {
		CSprite2d::DrawRect(CRect(highlight.nextX, MENU_Y(highlight.bgY), highlight.nextX + MENU_X(CONTSETUP_BOUND_COLUMN_WIDTH),
			MENU_Y(highlight.bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)), CRGBA(CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.r, CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.g, CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.b, FadeIn(CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.a)));
	} else {
		CSprite2d::DrawRect(CRect(highlight.nextX, MENU_Y(highlight.bgY), highlight.nextX + MENU_X(CONTSETUP_BOUND_COLUMN_WIDTH),
			MENU_Y(highlight.bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)), CRGBA(CONTSETUP_HIGHLIGHTBG_COLOR.r, CONTSETUP_HIGHLIGHTBG_COLOR.g, CONTSETUP_HIGHLIGHTBG_COLOR.b, FadeIn(CONTSETUP_HIGHLIGHTBG_COLOR.a)));
	}
#else
	if (highlight.controllerAction == -1) {
		CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(210.0f), MENU_Y(highlight.bgY),
			MENU_X_LEFT_ALIGNED(400.0f), MENU_Y(highlight.bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)), CRGBA(CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.r, CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.g, CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.b, FadeIn(CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.a)));
	} else {
		CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(210.0f), MENU_Y(highlight.bgY),
			MENU_X_LEFT_ALIGNED(400.0f), MENU_Y(highlight.bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)), CRGBA(CONTSETUP_HIGHLIGHTBG_COLOR.r, CONTSETUP_HIGHLIGHTBG_COLOR.g, CONTSETUP_HIGHLIGHTBG_COLOR.b, FadeIn(CONTSETUP_HIGHLIGHTBG_COLOR.a)));
	}
#endif
}

void
CMenuManager::HighlightInVehicle(const tHighlightOfAction &highlight)
{
#ifdef FIX_BUGS
	if (highlight.controllerAction == -1) {
		CSprite2d::DrawRect(CRect(highlight.nextX, MENU_Y(highlight.bgY), highlight.nextX + MENU_X(CONTSETUP_BOUND_COLUMN_WIDTH),
			MENU_Y(highlight.bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)), CRGBA(CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.r, CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.g, CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.b, FadeIn(CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.a)));
	} else {
		CSprite2d::DrawRect(CRect(highlight.nextX, MENU_Y(highlight.bgY), highlight.nextX + MENU_X(CONTSETUP_BOUND_COLUMN_WIDTH),
			MENU_Y(highlight.bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)), CRGBA(CONTSETUP_HIGHLIGHTBG_COLOR.r, CONTSETUP_HIGHLIGHTBG_COLOR.g, CONTSETUP_HIGHLIGHTBG_COLOR.b, FadeIn(CONTSETUP_HIGHLIGHTBG_COLOR.a)));
	}
#else
	if (highlight.controllerAction == -1) {
		CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(410.0f), MENU_Y(highlight.bgY), MENU_X_LEFT_ALIGNED(600.0f), MENU_Y(highlight.bgY + 10)), CRGBA(CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.r, CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.g, CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.b, FadeIn(CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR.a)));
	} else {
		CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(410.0f), MENU_Y(highlight.bgY), MENU_X_LEFT_ALIGNED(600.0f), MENU_Y(highlight.bgY + 10)), CRGBA(CONTSETUP_HIGHLIGHTBG_COLOR.r, CONTSETUP_HIGHLIGHTBG_COLOR.g, CONTSETUP_HIGHLIGHTBG_COLOR.b, FadeIn(CONTSETUP_HIGHLIGHTBG_COLOR.a)));
	}
#endif
}

void
CMenuManager::AskForNewKey(void)
{
	SET_FONT_FOR_HELPER_TEXT
	CFont::SetColor(CRGBA(255, 255, 255, FadeIn(255)));
	if (m_bKeyChangeNotProcessed) {
		CFont::PrintString(MENU_X_LEFT_ALIGNED(275.0f), SCREEN_SCALE_FROM_BOTTOM(114.0f), TheText.Get("FET_CIG")); // BACKSPACE TO CLEAR - LMB,RETURN TO CHANGE
	} else {
		CFont::PrintString(MENU_X_LEFT_ALIGNED(275.0f), SCREEN_SCALE_FROM_BOTTOM(114.0f), TheText.Get("FET_RIG")); // SELECT A NEW CONTROL FOR THIS ACTION OR ESC TO CANCEL
	}
	
	SET_FONT_FOR_LIST_ITEM
	if (!m_bKeyIsOK)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);

	m_bKeyIsOK = true;
}

void
CMenuManager::ExplainHowToChange(void)
{
	SET_FONT_FOR_HELPER_TEXT
	CFont::SetColor(CRGBA(255, 255, 255, FadeIn(255)));
	CFont::PrintString(MENU_X_LEFT_ALIGNED(275.0f), SCREEN_SCALE_FROM_BOTTOM(114.0f), TheText.Get("FET_CIG")); // BACKSPACE TO CLEAR - LMB,RETURN TO CHANGE
	SET_FONT_FOR_LIST_ITEM
	m_bKeyIsOK = false;
	m_bKeyChangeNotProcessed = false;
}

void
CMenuManager::ExplainFixedAction(void)
{
	SET_FONT_FOR_HELPER_TEXT
	CFont::SetColor(CRGBA(55, 55, 55, FadeIn(255)));
	CFont::PrintString(MENU_X_LEFT_ALIGNED(275.0f), SCREEN_SCALE_FROM_BOTTOM(114.0f), TheText.Get("FET_EIG")); // CANNOT SET A CONTROL FOR THIS ACTION
	SET_FONT_FOR_LIST_ITEM
}

struct tBindingHelp
{
	int optionIdx;
	int action;
	int y;
	int margin;
	int numBindings;
};

static void
ShowBindingHelp(CMenuManager *menu, const tBindingHelp &state, int &nextX)
{
	if (state.optionIdx == menu->m_nSelectedListRow && CanBeChanged(state.action)) {
		menu->m_CurrCntrlAction = state.action; 
		if (menu->m_bWaitingForNewKeyBind) {
			FlashWaitingText(menu, nextX, { state.y, state.margin, state.numBindings });
			menu->AskForNewKey();
		} else {
			menu->ExplainHowToChange();
		}
	} else if (state.optionIdx == menu->m_nSelectedListRow) {
		menu->ExplainFixedAction();
	}
}

struct tHighlightedRow
{
	int8 column;
	int controllerAction;
	int nextX;
	int bgY;
};

static void
HighlightRow(CMenuManager *menu, const tHighlightedRow &row, int &bindingWhite)
{
	if (menu->m_nCurrExLayer == HOVEROPTION_LIST) {

		if (row.column == CONTSETUP_PED_COLUMN && menu->m_nSelectedContSetupColumn == CONTSETUP_PED_COLUMN) {
			menu->HighlightOnFoot({ row.controllerAction, row.nextX, row.bgY });
			CFont::SetColor(CRGBA(0, 0, 0, menu->FadeIn(255)));
			bindingWhite = 0;

		} else if (row.column == CONTSETUP_VEHICLE_COLUMN && menu->m_nSelectedContSetupColumn == CONTSETUP_VEHICLE_COLUMN) {
			menu->HighlightInVehicle({ row.controllerAction, row.nextX, row.bgY });
			CFont::SetColor(CRGBA(0, 0, 0, menu->FadeIn(255)));
			bindingWhite = 0;
		}
	}
}

static void
FindHeightOfRow(CMenuManager *menu, float &rowHeight)
{
	switch (menu->m_ControlMethod) {
		case CONTROL_STANDARD:
			rowHeight = CONTSETUP_STANDARD_ROW_HEIGHT;
			break;
		case CONTROL_CLASSIC:
			rowHeight = CONTSETUP_CLASSIC_ROW_HEIGHT;
			break;
		default:
			break;
	}
}

struct tPrintedBinding
{
	wchar *settingText;
	int nextY;
	int bindingMargin;
	int bindingWhite;
};

static void
PrintKeyOfRow(CMenuManager *menu, const tPrintedBinding &binding, int &nextX, int &bindingsForThisOpt)
{
	if (binding.settingText) {
		++bindingsForThisOpt;
		if (bindingsForThisOpt > 1) {
			wchar *seperator = TheText.Get("FEC_IBT");
			CFont::SetColor(CRGBA(20, 20, 20, menu->FadeIn(80)));
			CFont::PrintString(nextX, binding.nextY, seperator);
			CFont::SetColor(CRGBA(binding.bindingWhite, binding.bindingWhite, binding.bindingWhite, menu->FadeIn(255)));
			nextX += CFont::GetStringWidth(seperator, true) + binding.bindingMargin;
		}
		CFont::PrintString(nextX, binding.nextY, binding.settingText);
		MoveBehindKey(binding.settingText, binding.bindingMargin, nextX);
	}
}

void
CMenuManager::DrawControllerBound(int32 yStart, int32 xStart, int32 unused, int8 column)
{
	int controllerAction = PED_FIREWEAPON;
	// GetStartOptionsCntrlConfigScreens();
	int numOptions = GetNumOptionsCntrlConfigScreens();
	int nextY = MENU_Y(yStart);
	int bindingMargin = MENU_X(3.0f);
	float rowHeight;
	FindHeightOfRow(this, rowHeight);

	// MENU_Y(rowHeight * 0.0f + yStart);
	for (int optionIdx = 0; optionIdx < numOptions; nextY = MENU_Y(++optionIdx * rowHeight + yStart)) {
		int nextX = xStart;
		int bindingsForThisOpt = 0;
		int contSetOrder = SETORDER_1;
		CFont::SetColor(CRGBA(LIST_OPTION_COLOR.r, LIST_OPTION_COLOR.g, LIST_OPTION_COLOR.b, FadeIn(LIST_OPTION_COLOR.a)));

		controllerAction = FindActionOfRow(column, optionIdx, controllerAction);
		int bindingWhite = 155;

		// Highlight selected column(and make its text black)
		if (m_nSelectedListRow == optionIdx) {
			int bgY = m_nSelectedListRow * rowHeight + yStart + 1.0f;
			HighlightRow(this, { column, controllerAction, nextX, bgY }, bindingWhite);
		}

		// Print bindings, including seperator (-) between them
		CFont::SetScale(MENU_X(0.25f), MENU_Y(SMALLESTTEXT_Y_SCALE));
#ifdef FIX_BUGS
		for (; contSetOrder < MAX_SETORDERS && controllerAction >= 0; contSetOrder++) {
#else
		for (; contSetOrder < MAX_SETORDERS && controllerAction != -1; contSetOrder++) {
#endif
			wchar *settingText = ControlsManager.GetControllerSettingTextWithOrderNumber((e_ControllerAction)controllerAction, (eContSetOrder)contSetOrder);
			PrintKeyOfRow(this, { settingText, nextY, bindingMargin, bindingWhite }, nextX, bindingsForThisOpt);
		}
		PrintMissingBinding(this, column, { optionIdx, controllerAction, nextX, nextY, bindingsForThisOpt });

		if (IsSelectedColumn(this, column)) {

			ShowBindingHelp(this, { optionIdx, controllerAction, nextY, bindingMargin, bindingsForThisOpt }, nextX);
		}
	}
}

#endif
