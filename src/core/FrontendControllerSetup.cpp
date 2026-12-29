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
const CRGBA LIST_BACKGROUND_COLOR(200, 200, 50, 50);
const CRGBA LIST_OPTION_COLOR(155, 155, 155, 255);
const CRGBA CONTSETUP_HIGHLIGHTBG_COLOR(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, 210);
const CRGBA CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, 150);

extern float MENU_TEXT_SIZE_X;
extern float MENU_TEXT_SIZE_Y;
extern int32 *pControlEdit;
extern bool DisplayComboButtonErrMsg;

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

#define SET_FONT_FOR_HELPER_TEXT \
	CFont::SetCentreOn(); \
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE)); \
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));

#define SET_FONT_FOR_LIST_ITEM \
	CFont::SetRightJustifyOff(); \
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE)); \
	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));

void
CMenuManager::PrintSeparator(int &nextX, int yStart, int spacing)
{
	CFont::PrintString(nextX, MENU_Y(yStart), TheText.Get("FEC_IBT"));
	nextX = CFont::GetStringWidth(TheText.Get("FEC_IBT"), true) + spacing + nextX;
}

void
CMenuManager::PrintControlsOfAction(const CRowOfAction &row, int &nextX, int &numTextsPrinted)
{
	for (int j = 1; j < 5; j++) {
		wchar *text = ControlsManager.GetControllerSettingTextWithOrderNumber((e_ControllerAction)row.action, (eContSetOrder)j);
		if (text)
			++numTextsPrinted;

		if (text) {
			// Seperator
			if (numTextsPrinted > 1) {
				PrintSeparator(nextX, row.yStart, row.spacing);
			}
			CFont::PrintString(nextX, MENU_Y(row.yStart), text);
		}
		if (text)
			nextX = CFont::GetStringWidth(text, true) + row.spacing + nextX;
	}
}

void
CMenuManager::PrintComboError(int extraTextStart, int xStart, int yStart)
{
	wchar *error = nil;
	if (DisplayComboButtonErrMsg)
		error = ControlsManager.GetButtonComboText((e_ControllerAction)(m_nCurrOption + extraTextStart));

	if (error) {
		CFont::SetColor(CRGBA(233, 22, 159, 255));
		CFont::PrintString(xStart, MENU_Y(yStart + 10), error);
	}
}

void
CMenuManager::DrawControllerScreenExtraText(int yStart, int xStart, int lineHeight)
{
	int extraTextStart = GetStartOptionsCntrlConfigScreens();
	int numOpts = GetNumOptionsCntrlConfigScreens();
	int spacing = MENU_X(10.0f);
	for (int i = extraTextStart; i < extraTextStart + numOpts; i++) {
		int numTextsPrinted = 0;
		int nextX = xStart;
		PrintControlsOfAction({ i, yStart, spacing }, nextX, numTextsPrinted);
		if (m_nCurrOption == i - extraTextStart && m_bWaitingForNewKeyBind) {
			static bool waitingTextVisible = false;

			// Seperator
			if (numTextsPrinted > 0) {
				PrintSeparator(nextX, yStart, spacing);
			}
			static uint32 lastStateChange = 0;
			if (CTimer::GetTimeInMillisecondsPauseMode() - lastStateChange > 150) {
				waitingTextVisible = !waitingTextVisible;
				lastStateChange = CTimer::GetTimeInMillisecondsPauseMode();
			}
			if (waitingTextVisible) {
				CFont::SetColor(CRGBA(255, 255, 0, FadeIn(255)));
				CFont::PrintString(nextX, MENU_Y(yStart), TheText.Get("FEC_QUE"));
				CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, FadeIn(255)));
			}
		}
		yStart += lineHeight;
	}
	PrintComboError(extraTextStart, xStart, yStart);
}

static void
FindRowHeight(int32 controlMethod, float &rowHeight)
{
	switch (controlMethod) {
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

static void
FindSharedActionTexts(wchar *(&actionTexts)[31])
{
	actionTexts[0] = TheText.Get("FEC_FIR");
	actionTexts[1] = TheText.Get("FEC_NWE");
	actionTexts[2] = TheText.Get("FEC_PWE");
	actionTexts[3] = TheText.Get("FEC_FOR");
	actionTexts[4] = TheText.Get("FEC_BAC");
	actionTexts[5] = TheText.Get("FEC_LEF");
	actionTexts[6] = TheText.Get("FEC_RIG");
	actionTexts[7] = TheText.Get("FEC_ZIN");
	actionTexts[8] = TheText.Get("FEC_ZOT");
	actionTexts[9] = TheText.Get("FEC_EEX");
	actionTexts[10] = TheText.Get("FEC_RAD");
	actionTexts[11] = TheText.Get("FEC_HRN");
	actionTexts[12] = TheText.Get("FEC_SUB");
	actionTexts[13] = TheText.Get("FEC_CMR");
	actionTexts[14] = TheText.Get("FEC_JMP");
	actionTexts[15] = TheText.Get("FEC_SPN");
	actionTexts[16] = TheText.Get("FEC_HND");
	actionTexts[17] = TheText.Get("FEC_TAR");
}

static void
FindClassicActionTexts(wchar *(&actionTexts)[31])
{
	actionTexts[18] = TheText.Get("FEC_TFL");
	actionTexts[19] = TheText.Get("FEC_TFR");
	actionTexts[20] = TheText.Get("FEC_TFU");
	actionTexts[21] = TheText.Get("FEC_TFD");
	actionTexts[22] = TheText.Get("FEC_LBA");
	actionTexts[23] = TheText.Get("FEC_LOL");
	actionTexts[24] = TheText.Get("FEC_LOR");
	actionTexts[25] = TheText.Get("FEC_LUD");
	actionTexts[26] = TheText.Get("FEC_LDU");
	actionTexts[27] = TheText.Get("FEC_NTR");
	actionTexts[28] = TheText.Get("FEC_PTT");
	actionTexts[29] = TheText.Get("FEC_CEN");
	actionTexts[30] = nil;
}

static void
FindStandardActionTexts(wchar *(&actionTexts)[31])
{
	actionTexts[18] = TheText.Get("FEC_TFL");
	actionTexts[19] = TheText.Get("FEC_TFR");
	actionTexts[20] = TheText.Get("FEC_TFU");
	actionTexts[21] = TheText.Get("FEC_TFD");
	actionTexts[22] = TheText.Get("FEC_LBA");
	actionTexts[23] = TheText.Get("FEC_LOL");
	actionTexts[24] = TheText.Get("FEC_LOR");
	actionTexts[25] = nil;
}

static bool
IsLongGermanAction(int language, int action)
{
	return language == CMenuManager::LANGUAGE_GERMAN && (action == 20 || action == 21);
}

bool
CMenuManager::IsMouseOnControlsList()
{
	return m_nMousePosX > MENU_X_LEFT_ALIGNED(CONTSETUP_LIST_LEFT + 2.0f) && m_nMousePosX < MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_3_X + CONTSETUP_BOUND_COLUMN_WIDTH)
	       && m_nMousePosY > MENU_Y(CONTSETUP_LIST_TOP + CONTSETUP_LIST_HEADER_HEIGHT) && m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_LIST_BOTTOM + 5.0f);
}

static void
ClickAction(CMenuManager *menu, int i)
{
	if (menu->m_nHoverOption == HOVEROPTION_SKIN) {
		if (i == menu->m_nSelectedListRow) {
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			menu->m_bWaitingForNewKeyBind = true;
			menu->m_bStartWaitingForKeyBind = true;
			pControlEdit = &menu->m_KeyPressedCode;
		}
	} else
		menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
}

static void
SelectColumn(CMenuManager *menu, int column)
{
	if (menu->m_nSelectedContSetupColumn != column && menu->m_nCurrExLayer == HOVEROPTION_LIST)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

	menu->m_nSelectedContSetupColumn = column;
}

static bool
IsMouseBetween(CMenuManager *menu, float left, float right)
{
	return menu->m_nMousePosX > left && menu->m_nMousePosX < right;
}

void
CMenuManager::HoverColumn()
{
#ifdef FIX_BUGS
	if (IsMouseBetween(this, MENU_X_LEFT_ALIGNED(0.0f), MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_2_X + CONTSETUP_BOUND_COLUMN_WIDTH))) {
#else
	if (IsMouseBetween(this, MENU_X_LEFT_ALIGNED(0.0f), MENU_X_LEFT_ALIGNED(370.0f))) {
#endif
		SelectColumn(this, CONTSETUP_PED_COLUMN);
#ifdef FIX_BUGS
	} else if (IsMouseBetween(this, MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_2_X + CONTSETUP_BOUND_COLUMN_WIDTH), SCREEN_WIDTH)) {
#else
	} else if (IsMouseBetween(this, MENU_X_LEFT_ALIGNED(370.0f), SCREEN_WIDTH)) {
#endif
		SelectColumn(this, CONTSETUP_VEHICLE_COLUMN);
	}
}

static void
HoverAction(CMenuManager *menu, int i)
{
	if (menu->m_nOptionMouseHovering != i && menu->m_nCurrExLayer == HOVEROPTION_LIST)
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

	menu->m_nOptionMouseHovering = i;
	if (menu->m_nMouseOldPosX != menu->m_nMousePosX || menu->m_nMouseOldPosY != menu->m_nMousePosY) {
		menu->m_nCurrExLayer = HOVEROPTION_LIST;
		menu->m_nSelectedListRow = i;

		// why different number for 3rd column hovering X?? menu function is a mess
		menu->HoverColumn();
	}
	// what??
	ClickAction(menu, i);
}

void
CMenuManager::SetStyleOfAction(int i)
{
	if (m_nSelectedListRow != i)
		CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, FadeIn(255)));
	else if (m_nCurrExLayer == HOVEROPTION_LIST)
		CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, FadeIn(255)));

	CFont::SetRightJustifyOff();
	if (IsLongGermanAction(m_PrefsLanguage, i))
		CFont::SetScale(MENU_X(0.32f), MENU_Y(SMALLESTTEXT_Y_SCALE));
	else
		CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE));
}

void
CMenuManager::DrawActionsHeader()
{
	if (m_nCurrExLayer == HOVEROPTION_LIST)
		CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, FadeIn(255)));
	else
		CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, FadeIn(255)));

	// List header
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
	CFont::SetScale(MENU_X(MENUACTION_SCALE_MULT), MENU_Y(MENUACTION_SCALE_MULT));
	CFont::SetRightJustifyOff();
	CFont::PrintString(MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_1_X), MENU_Y(CONTSETUP_LIST_TOP), TheText.Get("FET_CAC"));
	CFont::PrintString(MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_2_X), MENU_Y(CONTSETUP_LIST_TOP), TheText.Get("FET_CFT"));
	CFont::PrintString(MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_3_X), MENU_Y(CONTSETUP_LIST_TOP), TheText.Get("FET_CCR"));
}

static bool
IsMouseOnControlsBackButton(CMenuManager *menu)
{
	return menu->m_nMousePosX > MENU_X_RIGHT_ALIGNED(CONTSETUP_BACK_RIGHT) - CFont::GetStringWidth(TheText.Get("FEDS_TB"), true)
		&& menu->m_nMousePosX < MENU_X_RIGHT_ALIGNED(CONTSETUP_BACK_RIGHT) && menu->m_nMousePosY > SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_BACK_BOTTOM)
		&& menu->m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_BACK_BOTTOM - CONTSETUP_BACK_HEIGHT);
}

static void
FindHoveredPart(CMenuManager *menu)
{
	if (IsMouseOnControlsBackButton(menu) || menu->m_nCurrExLayer == HOVEROPTION_BACK) {
		menu->m_nHoverOption = HOVEROPTION_BACK;

	} else if (menu->IsMouseOnControlsList()) {
		menu->m_nHoverOption = HOVEROPTION_LIST;

	} else {
		menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
	}
}

void
CMenuManager::StartPageWithName()
{
	RESET_FONT_FOR_NEW_PAGE

	SET_FONT_FOR_MENU_HEADER

	switch (m_ControlMethod) {
		case CONTROL_STANDARD:
			CFont::PrintString(PAGE_NAME_X(MENUHEADER_POS_X), SCREEN_SCALE_FROM_BOTTOM(MENUHEADER_POS_Y),
				TheText.Get(aScreens[m_nCurrScreen].m_ScreenName));
			break;
		case CONTROL_CLASSIC:
			CFont::PrintString(PAGE_NAME_X(MENUHEADER_POS_X), SCREEN_SCALE_FROM_BOTTOM(MENUHEADER_POS_Y),
				TheText.Get("FET_CTI"));
			break;
		default:
			break;
	}
}

static void
DrawShadedBackButton(CMenuManager *menu)
{
	CFont::SetColor(CRGBA(0, 0, 0, menu->FadeIn(90)));
	for (int i = 0; i < 2; i++) {
		CFont::PrintString(MENU_X_RIGHT_ALIGNED(CONTSETUP_BACK_RIGHT - 2.0f - i),
			SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_BACK_BOTTOM - 4.0f - i), TheText.Get("FEDS_TB"));

		if (menu->m_nHoverOption == HOVEROPTION_BACK)
			CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, menu->FadeIn(255)));
		else
			CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, menu->FadeIn(255)));
	}
}

static void
FindActionTexts(CMenuManager *menu, wchar *(&actionTexts)[31])
{
	FindSharedActionTexts(actionTexts);
	if (menu->m_ControlMethod == CONTROL_CLASSIC) {
		FindClassicActionTexts(actionTexts);
	} else {
		FindStandardActionTexts(actionTexts);
	}
}

static void
HoverActionInRow(CMenuManager *menu, int action, float top, float bottom)
{
	if (menu->m_nMousePosY > top && menu->m_nMousePosY < bottom) {
		HoverAction(menu, action);
	}
}

void
CMenuManager::DrawControllerSetupScreen()
{
	float rowHeight;
	FindRowHeight(m_ControlMethod, rowHeight);
	StartPageWithName();
	wchar *actionTexts[31];
	FindActionTexts(this, actionTexts);

	// Gray panel background
	CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(CONTSETUP_LIST_LEFT), MENU_Y(CONTSETUP_LIST_TOP),
		MENU_X_RIGHT_ALIGNED(CONTSETUP_LIST_RIGHT), SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_LIST_BOTTOM)),
		CRGBA(LIST_BACKGROUND_COLOR.r, LIST_BACKGROUND_COLOR.g, LIST_BACKGROUND_COLOR.b, FadeIn(LIST_BACKGROUND_COLOR.a)));

	DrawActionsHeader();
	SET_FONT_FOR_LIST_ITEM
	
	int yStart;
	if (m_ControlMethod == CONTROL_CLASSIC)
		yStart = CONTSETUP_LIST_TOP + CONTSETUP_LIST_HEADER_HEIGHT + 1;
	else
		yStart = CONTSETUP_LIST_TOP + CONTSETUP_LIST_HEADER_HEIGHT + 5;

	float optionYBottom = yStart + rowHeight;
	for (int i = 0; i < ARRAY_SIZE(actionTexts); ++i) {
		wchar *actionText = actionTexts[i];
		if (!actionText)
			break;

		if (m_nMousePosX > MENU_X_LEFT_ALIGNED(CONTSETUP_LIST_LEFT + 2.0f) &&
			m_nMousePosX < MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_3_X + CONTSETUP_BOUND_COLUMN_WIDTH)) {

			HoverActionInRow(this, i, MENU_Y(i * rowHeight + yStart), MENU_Y(i * rowHeight + optionYBottom));
		}
		SetStyleOfAction(i);

		CFont::PrintString(MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_1_X), MENU_Y(i * rowHeight + yStart), actionText);
	}
	DrawControllerBound(yStart, MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_2_X), rowHeight, CONTSETUP_PED_COLUMN);
	DrawControllerBound(yStart, MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_3_X), rowHeight, CONTSETUP_VEHICLE_COLUMN);
	CFont::SetScale(MENU_X(MENU_TEXT_SIZE_X), MENU_Y(MENU_TEXT_SIZE_Y));

	FindHoveredPart(this);

	// Back button and it's shadow
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
	CFont::SetScale(MENU_X(MENU_TEXT_SIZE_X), MENU_Y(MENU_TEXT_SIZE_Y));
	CFont::SetRightJustifyOn();
	DrawShadedBackButton(this);
}

int
CMenuManager::GetStartOptionsCntrlConfigScreens()
{
	int number = 0;
	switch (m_nCurrScreen) {
		case MENUPAGE_CONTROLLER_PC_OLD3:
			number = 34;
			break;
		case MENUPAGE_CONTROLLER_DEBUG:
			number = 35;
			break;
		case MENUPAGE_KEYBOARD_CONTROLS:
			number = 0;
			break;
		default:
			break;
	}
	return number;
}

#endif
