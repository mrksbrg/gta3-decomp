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
#include "FrontendOptionTexts.h"

// Game has colors inlined in code.
// For easier modification we collect them here:
const CRGBA LABEL_COLOR(235, 170, 50, 255);
const CRGBA SELECTION_HIGHLIGHTBG_COLOR(100, 200, 50, 50);
const CRGBA MENUOPTION_COLOR = LABEL_COLOR;
const CRGBA SELECTEDMENUOPTION_COLOR(255, 217, 106, 255);
const CRGBA HEADER_COLOR(0, 0, 0, 255);
const CRGBA DARKMENUOPTION_COLOR(155, 117, 6, 255);
const CRGBA SLIDERON_COLOR = SELECTEDMENUOPTION_COLOR;
const CRGBA SLIDEROFF_COLOR(185, 120, 0, 255);
const CRGBA LIST_BACKGROUND_COLOR(200, 200, 50, 50);
const CRGBA LIST_OPTION_COLOR(155, 155, 155, 255);
const CRGBA INACTIVE_RADIO_COLOR(225, 0, 0, 170);
const CRGBA SCROLLBAR_COLOR = LABEL_COLOR;
const CRGBA CONTSETUP_HIGHLIGHTBG_COLOR(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, 210);
const CRGBA CONTSETUP_DISABLED_HIGHLIGHTBG_COLOR(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, 150);

// This is PS2 menu leftover, and variable name is original. They forgot it here and used in PrintBriefs once (but didn't use the output)
#if defined(FIX_BUGS) && !defined(PS2_LIKE_MENU)
const CRGBA TEXT_COLOR = LABEL_COLOR;
#else
const CRGBA TEXT_COLOR = CRGBA(150, 110, 30, 255); // PS2 option color
#endif

#define TIDY_UP_PBP // ProcessButtonPresses
#define MAX_VISIBLE_LIST_ROW 30
#define SCROLLBAR_MAX_HEIGHT 263.0f // not in end result
#define SCROLLABLE_PAGES
#define RED_DELETE_BACKGROUND

#ifdef SCROLLABLE_STATS_PAGE
#define isPlainTextScreen(screen) (screen == MENUPAGE_BRIEFS)
#else
#define isPlainTextScreen(screen) (screen == MENUPAGE_BRIEFS || screen == MENUPAGE_STATS)
#endif

#define hasNativeList(screen) (screen == MENUPAGE_MULTIPLAYER_FIND_GAME || screen == MENUPAGE_SKIN_SELECT \
		|| screen == MENUPAGE_KEYBOARD_CONTROLS)

#ifdef SCROLLABLE_PAGES
#define MAX_VISIBLE_OPTION 12
#define MAX_VISIBLE_OPTION_ON_SCREEN (hasNativeList(m_nCurrScreen) ? MAX_VISIBLE_LIST_ROW : MAX_VISIBLE_OPTION)
#define SCREEN_HAS_AUTO_SCROLLBAR (m_nTotalListRow > MAX_VISIBLE_OPTION && !hasNativeList(m_nCurrScreen))

int GetOptionCount(int screen)
{
	int i = 0;
	for (; i < NUM_MENUROWS && aScreens[screen].m_aEntries[i].m_Action != MENUACTION_NOTHING; i++);
	return i;
}

#define SETUP_SCROLLING(screen) \
		if (!hasNativeList(screen)) { \
			m_nTotalListRow = GetOptionCount(screen); \
			if (m_nTotalListRow > MAX_VISIBLE_OPTION) { \
				m_nSelectedListRow = 0; \
				m_nFirstVisibleRowOnList = 0; \
				m_nScrollbarTopMargin = 0; \
			} \
		}
#else
#define MAX_VISIBLE_OPTION_ON_SCREEN MAX_VISIBLE_LIST_ROW
#define SETUP_SCROLLING(screen)
#endif

#ifdef TRIANGLE_BACK_BUTTON
#define GetBackJustUp GetTriangleJustUp
#define GetBackJustDown GetTriangleJustDown
#elif defined(CIRCLE_BACK_BUTTON)
#define GetBackJustUp GetCircleJustUp
#define GetBackJustDown GetCircleJustDown
#else
#define GetBackJustUp GetSquareJustUp
#define GetBackJustDown GetSquareJustDown
#endif

#ifdef MENU_MAP
bool CMenuManager::bMenuMapActive = false;
float CMenuManager::fMapSize;
float CMenuManager::fMapCenterY;
float CMenuManager::fMapCenterX;
#endif

#ifdef PS2_LIKE_MENU
BottomBarOption bbNames[8];
int bbTabCount = 0;
bool bottomBarActive = false;
int pendingScreen = -1;
int pendingOption = -1;
int curBottomBarOption = -1;
int hoveredBottomBarOption = -1;
#endif

#ifdef CUTSCENE_BORDERS_SWITCH
bool CMenuManager::m_PrefsCutsceneBorders = true;
#endif

#ifdef MULTISAMPLING
int8 CMenuManager::m_nPrefsMSAALevel = 0;
int8 CMenuManager::m_nDisplayMSAALevel = 0;
#endif

#ifdef NO_ISLAND_LOADING
int8 CMenuManager::m_PrefsIslandLoading = ISLAND_LOADING_LOW;
#endif

#ifdef GAMEPAD_MENU
#ifdef __SWITCH__
int8 CMenuManager::m_PrefsControllerType = CONTROLLER_NINTENDO_SWITCH;
#else
int8 CMenuManager::m_PrefsControllerType = CONTROLLER_XBOXONE;
#endif
#endif

int32 CMenuManager::OS_Language = LANG_ENGLISH;
int8 CMenuManager::m_PrefsUseVibration;
int8 CMenuManager::m_DisplayControllerOnFoot;
int8 CMenuManager::m_PrefsVsync = 1;
int8 CMenuManager::m_PrefsVsyncDisp = 1;
int8 CMenuManager::m_PrefsFrameLimiter = 1;
int8 CMenuManager::m_PrefsShowSubtitles = 1;
int8 CMenuManager::m_PrefsSpeakers;
int32 CMenuManager::m_ControlMethod;
int8 CMenuManager::m_PrefsDMA = 1;
int32 CMenuManager::m_PrefsLanguage;
uint8 CMenuManager::m_PrefsStereoMono; // unused except restore settings

bool CMenuManager::m_PrefsAllowNastyGame = true;
bool CMenuManager::m_bStartUpFrontEndRequested;
bool CMenuManager::m_bShutDownFrontEndRequested;

#ifdef ASPECT_RATIO_SCALE
int8 CMenuManager::m_PrefsUseWideScreen = AR_AUTO;
#else
int8 CMenuManager::m_PrefsUseWideScreen;
#endif

int8 CMenuManager::m_PrefsRadioStation;
int32 CMenuManager::m_PrefsBrightness = 256;
float CMenuManager::m_PrefsLOD = CRenderer::ms_lodDistScale;
int8 CMenuManager::m_bFrontEnd_ReloadObrTxtGxt;
int32 CMenuManager::m_PrefsMusicVolume = 102;
int32 CMenuManager::m_PrefsSfxVolume = 102;

char CMenuManager::m_PrefsSkinFile[256] = DEFAULT_SKIN_NAME;

int32 CMenuManager::m_KeyPressedCode = -1;

float MENU_TEXT_SIZE_X = SMALLTEXT_X_SCALE;
float MENU_TEXT_SIZE_Y = SMALLTEXT_Y_SCALE;

bool holdingScrollBar; // *(bool*)0x628D59; // not original name
int32 CMenuManager::m_SelectedMap;
int32 CMenuManager::m_SelectedGameType;

// Used in a hidden menu
uint8 CMenuManager::m_PrefsPlayerRed = 255;
uint8 CMenuManager::m_PrefsPlayerGreen = 128;
uint8 CMenuManager::m_PrefsPlayerBlue; // why??

CMenuManager FrontEndMenuManager;

uint32 TimeToStopPadShaking;
char *pEditString;
int32 *pControlEdit;
bool DisplayComboButtonErrMsg;
int32 MouseButtonJustClicked;
int32 JoyButtonJustClicked;
//int32 *pControlTemp = 0;

#ifndef MASTER
bool CMenuManager::m_PrefsMarketing = false;
bool CMenuManager::m_PrefsDisableTutorials = false;
#endif // !MASTER

#ifdef MENU_MAP
CSprite2d CMenuManager::m_aMapSprites[NUM_MAP_SPRITES];
#endif

#define MENU_X_RIGHT_ALIGNED(x) SCALE_AND_CENTER_X(DEFAULT_SCREEN_WIDTH - (x))

#ifdef ASPECT_RATIO_SCALE
// All of the defines below replace the StretchX function. Otherwise use SCREEN_SCALE_X.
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
#define ChangeScreen(screen, option, updateDelay, clearAlpha) \
	do { \
		m_nPrevScreen = m_nCurrScreen; \
		int newOpt = option; \
		SETUP_SCROLLING(screen) \
		m_nCurrScreen = screen; \
		m_nCurrOption = newOpt; \
		if(updateDelay) \
			m_nScreenChangeDelayTimer = CTimer::GetTimeInMillisecondsPauseMode(); \
		if(clearAlpha) \
			m_nMenuFadeAlpha = 0; \
	} while(0)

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

// value must be between 0.0-1.0
#define ProcessSlider(value, increaseAction, decreaseAction, hoverStartX, hoverEndX) \
	do { \
		lastActiveBarX = DisplaySlider(MENU_X_RIGHT_ALIGNED(MENUSLIDER_X + columnWidth), MENU_Y(bitAboveNextItemY), MENU_Y(smallestSliderBar), MENU_Y(usableLineHeight), MENU_X(MENUSLIDER_UNK), value); \
		if (i != m_nCurrOption || !itemsAreSelectable) \
			break; \
		 \
		if (CheckHover(hoverStartX, lastActiveBarX - MENU_X(10.0f), MENU_Y(nextYToUse), MENU_Y(28.0f + nextYToUse))) \
			m_nHoverOption = decreaseAction; \
		 \
		if (!CheckHover(MENU_X(10.0f) + lastActiveBarX, hoverEndX, MENU_Y(nextYToUse), MENU_Y(28.0f + nextYToUse))) \
			break; \
		 \
		m_nHoverOption = increaseAction; \
		if (m_nMousePosX < MENU_X_RIGHT_ALIGNED(MENUSLIDER_X + columnWidth)) \
			m_nHoverOption = HOVEROPTION_NOT_HOVERING; \
	} while(0)

#define ProcessRadioIcon(sprite, x, y, radioId, hoverOpt) \
	do { \
		sprite.Draw(x, y, MENU_X(MENURADIO_ICON_SCALE), MENU_Y(MENURADIO_ICON_SCALE), radioId == m_PrefsRadioStation ? CRGBA(255, 255, 255, 255) : \
			CRGBA(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, INACTIVE_RADIO_COLOR.a)); \
			if (CheckHover(x, x + MENU_X(MENURADIO_ICON_SCALE), y, y + MENU_Y(MENURADIO_ICON_SCALE))) \
				m_nHoverOption = hoverOpt; \
	} while (0)

#ifdef CUSTOM_FRONTEND_OPTIONS
bool ScreenHasOption(int screen, const char* gxtKey)
{
	for (int i = 0; i < NUM_MENUROWS; i++) {
		if (strcmp(gxtKey, aScreens[screen].m_aEntries[i].m_EntryName) == 0)
			return true;
	}
	return false;
}
#endif

int
CMenuManager::DisplaySlider(float x, float y, float mostLeftBarSize, float mostRightBarSize, float rectSize, float progress) 
{
	CRGBA color;
	float maxBarHeight;

	int lastActiveBarX = 0;
	float curBarX = 0.0f;
	float spacing = SCREEN_SCALE_X(10.0f);
	for (int i = 0; i < MENUSLIDER_BARS; i++) {
		curBarX = i * rectSize/MENUSLIDER_BARS + x;

		if (i / (float)MENUSLIDER_BARS + 1 / (MENUSLIDER_BARS * 2.f) < progress) {
			color = CRGBA(SLIDERON_COLOR.r, SLIDERON_COLOR.g, SLIDERON_COLOR.b, FadeIn(255));
			lastActiveBarX = curBarX;
		} else
			color = CRGBA(SLIDEROFF_COLOR.r, SLIDEROFF_COLOR.g, SLIDEROFF_COLOR.b, FadeIn(255));

		maxBarHeight = Max(mostLeftBarSize, mostRightBarSize);

		float curBarFreeSpace = ((MENUSLIDER_BARS - i) * mostLeftBarSize + i * mostRightBarSize) / (float)MENUSLIDER_BARS;
		float left = curBarX;
		float top = y + maxBarHeight - curBarFreeSpace;
		float right = spacing + curBarX;
		float bottom = y + maxBarHeight;
		float shadowOffset = SCREEN_SCALE_X(2.0f);
		CSprite2d::DrawRect(CRect(left + shadowOffset, top + shadowOffset, right + shadowOffset, bottom + shadowOffset), CRGBA(0, 0, 0, FadeIn(200))); // Shadow
		CSprite2d::DrawRect(CRect(left, top, right, bottom), color);
	}
	return lastActiveBarX;
}

void
CMenuManager::DrawTextOfOldControlsPage(float nextYToUse, const int &lineHeight, bool &itemsAreSelectable)
{
	switch (m_nCurrScreen) {
		case MENUPAGE_CONTROLLER_PC_OLD1:
		case MENUPAGE_CONTROLLER_PC_OLD2:
		case MENUPAGE_CONTROLLER_PC_OLD3:
		case MENUPAGE_CONTROLLER_PC_OLD4:
		case MENUPAGE_CONTROLLER_DEBUG:
			if (m_bWaitingForNewKeyBind)
				itemsAreSelectable = false;

			DrawControllerScreenExtraText(nextYToUse - 8.0f, MENU_X_LEFT_ALIGNED(350), lineHeight);
			break;
		default:
			break;
	}
}

void
CMenuManager::DrawRadioIcons(const float &nextYToUse)
{
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO1], MENU_X_LEFT_ALIGNED(30.0f), MENU_Y(nextYToUse), 0, HOVEROPTION_RADIO_0);
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO2], MENU_X_LEFT_ALIGNED(90.0f), MENU_Y(nextYToUse), 1, HOVEROPTION_RADIO_1);
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO5], MENU_X_LEFT_ALIGNED(150.0f), MENU_Y(nextYToUse), 2, HOVEROPTION_RADIO_2);
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO7], MENU_X_LEFT_ALIGNED(210.0f), MENU_Y(nextYToUse), 3, HOVEROPTION_RADIO_3);
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO8], MENU_X_LEFT_ALIGNED(270.0f), MENU_Y(nextYToUse), 4, HOVEROPTION_RADIO_4);
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO3], MENU_X_LEFT_ALIGNED(320.0f), MENU_Y(nextYToUse), 5, HOVEROPTION_RADIO_5);
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO4], MENU_X_LEFT_ALIGNED(360.0f), MENU_Y(nextYToUse), 6, HOVEROPTION_RADIO_6);
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO6], MENU_X_LEFT_ALIGNED(420.0f), MENU_Y(nextYToUse), 7, HOVEROPTION_RADIO_7);
	ProcessRadioIcon(m_aFrontEndSprites[FE_RADIO9], MENU_X_LEFT_ALIGNED(480.0f), MENU_Y(nextYToUse), 8, HOVEROPTION_RADIO_8);

	if (DMAudio.IsMP3RadioChannelAvailable())
		ProcessRadioIcon(m_aMenuSprites[MENUSPRITE_MP3LOGO], MENU_X_LEFT_ALIGNED(540.0f), MENU_Y(nextYToUse), 9, HOVEROPTION_RADIO_9);
}

static bool
HasMouseMoved(CMenuManager *menu)
{
	return menu->m_nMouseOldPosX != menu->m_nMousePosX || menu->m_nMouseOldPosY != menu->m_nMousePosY;
}

static void
PrintSpecialPage(CMenuManager *menu)
{
	switch (menu->m_nCurrScreen) {
		case MENUPAGE_STATS:
			menu->PrintStats();
			break;
		case MENUPAGE_BRIEFS:
			menu->PrintBriefs();
			break;
#ifdef MENU_MAP
		case MENUPAGE_MAP:
			menu->PrintMap();
			break;
#endif
	}
}

static void
SetColorOfOption(CMenuManager *menu, int i, bool itemsAreSelectable)
{
	if (i == menu->m_nCurrOption && itemsAreSelectable){
		CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, menu->FadeIn(255)));
	} else {
		CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, menu->FadeIn(255)));
	}
}

static wchar*
GetTextOfSwitch(bool isOn)
{
	return TheText.Get(isOn ? "FEM_ON" : "FEM_OFF");
}

#ifdef ASPECT_RATIO_SCALE
static void
ShowAspectRatio(const char *name, char *asciiTemp, wchar *unicodeTemp, wchar *&rightText)
{
	sprintf(asciiTemp, name);
	AsciiToUnicode(asciiTemp, unicodeTemp);
	rightText = unicodeTemp;
}
#endif

void
CMenuManager::DrawBarOfOption(float nextItemY, float bitAboveNextItemY, float usableLineHeight)
{
#ifdef PS2_LIKE_MENU
	CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(29.0f), MENU_Y(bitAboveNextItemY),
								MENU_X_RIGHT_ALIGNED(29.0f), MENU_Y(usableLineHeight + nextItemY)),
								CRGBA(SELECTION_HIGHLIGHTBG_COLOR.r, SELECTION_HIGHLIGHTBG_COLOR.g, SELECTION_HIGHLIGHTBG_COLOR.b, FadeIn(SELECTION_HIGHLIGHTBG_COLOR.a)));
#else
	// We keep stretching, because we also stretch background image and we want that bar to be aligned with borders of background
	CSprite2d::DrawRect(CRect(StretchX(10.0f), MENU_Y(bitAboveNextItemY),
		SCREEN_STRETCH_FROM_RIGHT(11.0f), MENU_Y(usableLineHeight + nextItemY)),
		CRGBA(SELECTION_HIGHLIGHTBG_COLOR.r, SELECTION_HIGHLIGHTBG_COLOR.g, SELECTION_HIGHLIGHTBG_COLOR.b, FadeIn(SELECTION_HIGHLIGHTBG_COLOR.a)));
#endif
}

static bool
IsChosenOption(CMenuManager *menu, const char *name)
{
	return !strcmp(aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_EntryName, name);
}

static void
HideHelperTextOf(CMenuManager *menuManager, const char *option)
{
	if (IsChosenOption(menuManager, option) && menuManager->m_nHelperTextMsgId == 1)
		menuManager->ResetHelperText();
}

static void
ShowHelperTextOf(CMenuManager *menuManager, const char *option)
{
	if (IsChosenOption(menuManager, option))
		menuManager->SetHelperText(1);
}

static void
UpdateHelperTexts(CMenuManager *menuManager)
{
	if (menuManager->m_nPrefsAudio3DProviderIndex == DMAudio.GetCurrent3DProviderIndex()) {
		HideHelperTextOf(menuManager, "FEA_3DH");
	}
	if (menuManager->m_nDisplayVideoMode == menuManager->m_nPrefsVideoMode) {
		HideHelperTextOf(menuManager, "FED_RES");
	}
	if (menuManager->m_nPrefsAudio3DProviderIndex != DMAudio.GetCurrent3DProviderIndex()) {
		ShowHelperTextOf(menuManager, "FEA_3DH");
	}
	if (menuManager->m_nDisplayVideoMode != menuManager->m_nPrefsVideoMode) {
		ShowHelperTextOf(menuManager, "FED_RES");
	}
}

static bool
HasLeftAudioHardware(CMenuManager *menuManager)
{
	return strcmp(aScreens[menuManager->m_nCurrScreen].m_aEntries[menuManager->m_nCurrOption].m_EntryName, "FEA_3DH") != 0
		// To make assigning built-in actions to new custom options possible.
#ifdef CUSTOM_FRONTEND_OPTIONS
		&& ScreenHasOption(menuManager->m_nCurrScreen, "FEA_3DH")
#else
		&& menuManager->m_nCurrScreen == MENUPAGE_SOUND_SETTINGS
#endif
		&& menuManager->m_nPrefsAudio3DProviderIndex != -1;
}

static void
DropUnconfirmedAudioHardware(CMenuManager *menuManager)
{
	if (menuManager->m_nPrefsAudio3DProviderIndex != DMAudio.GetCurrent3DProviderIndex()) {
		if (HasLeftAudioHardware(menuManager)) {

			menuManager->m_nPrefsAudio3DProviderIndex = DMAudio.GetCurrent3DProviderIndex();
			menuManager->SetHelperText(3);
		}
	}
}

static bool
HasLeftResolution(CMenuManager *menuManager)
{
	return strcmp(aScreens[menuManager->m_nCurrScreen].m_aEntries[menuManager->m_nCurrOption].m_EntryName, "FED_RES") != 0
		// To make assigning built-in actions to new custom options possible.
#ifdef CUSTOM_FRONTEND_OPTIONS
		&& ScreenHasOption(menuManager->m_nCurrScreen, "FED_RES")
#else
		&& menuManager->m_nCurrScreen == MENUPAGE_DISPLAY_SETTINGS
#endif
		;
}

static void
DropUnconfirmedSettings(CMenuManager *menuManager)
{
	DropUnconfirmedAudioHardware(menuManager);
	if (menuManager->m_nDisplayVideoMode != menuManager->m_nPrefsVideoMode) {
		if (HasLeftResolution(menuManager)) {
			menuManager->m_nDisplayVideoMode = menuManager->m_nPrefsVideoMode;
			menuManager->SetHelperText(3);
		}
	}
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
DisplayHelperTextOfCustomPage(CMenuManager *menuManager)
{
	if (aScreens[menuManager->m_nCurrScreen].layout) {
		if (aScreens[menuManager->m_nCurrScreen].layout->showLeftRightHelper) {
			menuManager->DisplayHelperText();
		}
	}
}
#endif

static void
DisplayHelperTextOfPage(CMenuManager *menuManager)
{
	switch (menuManager->m_nCurrScreen) {
	case MENUPAGE_CONTROLLER_SETTINGS:
	case MENUPAGE_SOUND_SETTINGS:
	case MENUPAGE_DISPLAY_SETTINGS:
	case MENUPAGE_SKIN_SELECT:
	case MENUPAGE_CONTROLLER_PC:
	case MENUPAGE_MOUSE_CONTROLS:
		menuManager->DisplayHelperText();
		break;
#ifdef CUSTOM_FRONTEND_OPTIONS
	default:
		DisplayHelperTextOfCustomPage(menuManager);
		break;
#endif
	}
}

static void
FindTextOfLabel(CMenuManager *menuManager, wchar *&str)
{
	switch (menuManager->m_nCurrScreen) {
	case MENUPAGE_LOAD_SLOT_CONFIRM:
		if (menuManager->m_bGameNotLoaded)
			str = TheText.Get("FES_LCG");
		else
			str = TheText.Get(aScreens[menuManager->m_nCurrScreen].m_aEntries[0].m_EntryName);
		break;
	case MENUPAGE_SAVE_OVERWRITE_CONFIRM:
		if (Slots[menuManager->m_nCurrSaveSlot + 1] == SLOT_EMPTY)
			str = TheText.Get("FESZ_QZ");
		else
			str = TheText.Get(aScreens[menuManager->m_nCurrScreen].m_aEntries[0].m_EntryName);
		break;
	case MENUPAGE_EXIT:
		if (menuManager->m_bGameNotLoaded)
			str = TheText.Get("FEQ_SRW");
		else
			str = TheText.Get(aScreens[menuManager->m_nCurrScreen].m_aEntries[0].m_EntryName);
		break;
	default:
		str = TheText.Get(aScreens[menuManager->m_nCurrScreen].m_aEntries[0].m_EntryName);
		break;
	}
}

void
CMenuManager::PrintLabel(void)
{
	wchar *str;
	if (aScreens[m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL) {
		FindTextOfLabel(this, str);

#ifdef FIX_BUGS
		// Label is wrapped from right by StretchX(40)px, but wrapped from left by 40px. And this is only place R* didn't use StretchX in here.
		CFont::PrintString(MENU_X_LEFT_ALIGNED(MENU_X_MARGIN), MENU_Y(MENUACTION_POS_Y), str);
#else
		CFont::PrintString(MENU_X_MARGIN, MENUACTION_POS_Y, str);
#endif
	}
}

static void
HoverOverOption(CMenuManager *menuManager, int rowToCheck)
{
	static int oldOption = -99;
	static int oldScreen = menuManager->m_nCurrScreen;

	menuManager->m_nOptionMouseHovering = rowToCheck;
	if (HasMouseMoved(menuManager)) {
		menuManager->m_nCurrOption = rowToCheck;
		menuManager->m_bShowMouse = true;
	}
	if (oldOption != menuManager->m_nCurrOption) {
		if (oldScreen == menuManager->m_nCurrScreen && menuManager->m_bShowMouse)
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

		oldOption = menuManager->m_nCurrOption;
		oldScreen = menuManager->m_nCurrScreen;
	}
	if (oldScreen == menuManager->m_nPrevScreen)
		oldScreen = menuManager->m_nCurrScreen;

	menuManager->m_nHoverOption = HOVEROPTION_RANDOM_ITEM;
}

static void
FindTextsOfRow(CMenuManager *menuManager, int i, wchar *&leftText, wchar *&rightText)
{
	if (IsSaveSlot(aScreens[menuManager->m_nCurrScreen].m_aEntries[i].m_SaveSlot)) {
		GetTextsOfSavedGame(i, leftText, rightText);
	} else {
		leftText = TheText.Get(aScreens[menuManager->m_nCurrScreen].m_aEntries[i].m_EntryName);
	}
}

static void
DrawRadioIconsOfRow(CMenuManager *menuManager, int i, float &nextYToUse)
{
	if (aScreens[menuManager->m_nCurrScreen].m_aEntries[i].m_Action == MENUACTION_RADIO) {
		menuManager->DrawRadioIcons(nextYToUse);

		nextYToUse += 70.0f;
	}
}

static void
FindTextOfVibration(CMenuManager *menuManager, wchar *&rightText)
{
	if (menuManager->m_PrefsUseVibration)
		rightText = TheText.Get("FEM_ON");
	else
		rightText = TheText.Get("FEM_OFF");
}

static void
FindNameOfShownControls(CMenuManager *menuManager, wchar *&rightText)
{
	if (menuManager->m_DisplayControllerOnFoot)
		rightText = TheText.Get("FEC_ONF");
	else
		rightText = TheText.Get("FEC_INC");
}

static void
FindNameOfStation(CMenuManager *menuManager, wchar *&rightText)
{
	if (menuManager->m_PrefsRadioStation > USERTRACK)
		return;

	sprintf(gString, "FEA_FM%d", menuManager->m_PrefsRadioStation);
	rightText = TheText.Get(gString);
}

static bool
IsLockedResolution(CMenuManager *menuManager, const int &i)
{
	return !strcmp(aScreens[menuManager->m_nCurrScreen].m_aEntries[i].m_EntryName, "FED_RES") && !menuManager->m_bGameNotLoaded;
}

bool
CMenuManager::IsMouseOnRow(const int &nextYToCheck, const float &usableLineHeight)
{
	return
#ifdef FIX_BUGS
		m_nMousePosY > MENU_Y(nextYToCheck) &&
#else
		m_nMousePosY > MENU_Y(nextYToCheck - 2) &&
#endif
		m_nMousePosY < MENU_Y((nextYToCheck + 2) + usableLineHeight);
}

void
CMenuManager::DrawNameOfPage(float &nextYToUse)
{
	if (aScreens[m_nCurrScreen].m_ScreenName[0] != '\0') {
		
		SET_FONT_FOR_MENU_HEADER
		CFont::PrintString(PAGE_NAME_X(MENUHEADER_POS_X), SCREEN_SCALE_FROM_BOTTOM(MENUHEADER_POS_Y), TheText.Get(aScreens[m_nCurrScreen].m_ScreenName));

		// Weird place to put that.
		nextYToUse += 24.0f + 10.0f;
	}
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
TellOfLostFocus(CMenuManager *menuManager, CMenuScreenCustom::CMenuEntry &option, int i, const int &lastSelectedOpt)
{
	if (menuManager->m_nCurrOption != lastSelectedOpt && lastSelectedOpt == i) {
		if(option.m_CFODynamic->buttonPressFunc)
			option.m_CFODynamic->buttonPressFunc(FEOPTION_ACTION_FOCUSLOSS);
	}
}
#endif

void
CMenuManager::DrawScrollbar(void)
{
#ifdef SCROLLABLE_PAGES
	#define SCROLLBAR_BOTTOM_Y 125.0f // only for background, scrollbar's itself is calculated
	#define SCROLLBAR_RIGHT_X 36.0f
	#define SCROLLBAR_WIDTH 9.5f
	#define SCROLLBAR_TOP_Y 64

	if (SCREEN_HAS_AUTO_SCROLLBAR) {
		// Scrollbar background
		CSprite2d::DrawRect(CRect(MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 2), MENU_Y(SCROLLBAR_TOP_Y),
			MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 2 - SCROLLBAR_WIDTH), SCREEN_SCALE_FROM_BOTTOM(SCROLLBAR_BOTTOM_Y)), CRGBA(100, 100, 66, FadeIn(205)));
		
		float scrollbarHeight = SCROLLBAR_MAX_HEIGHT / (m_nTotalListRow / (float) MAX_VISIBLE_OPTION);
		float scrollbarBottom, scrollbarTop;

		scrollbarBottom = MENU_Y(SCROLLBAR_TOP_Y - 8 + m_nScrollbarTopMargin + scrollbarHeight);
		scrollbarTop = MENU_Y(SCROLLBAR_TOP_Y + m_nScrollbarTopMargin);
		// Scrollbar shadow
		CSprite2d::DrawRect(CRect(MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 4), scrollbarTop,
			MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 1 - SCROLLBAR_WIDTH), scrollbarBottom + MENU_Y(1.0f)),
			CRGBA(50, 50, 50, FadeIn(255)));

		// Scrollbar
		CSprite2d::DrawRect(CRect(MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 4), scrollbarTop,
			MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - SCROLLBAR_WIDTH), scrollbarBottom),
			CRGBA(SCROLLBAR_COLOR.r, SCROLLBAR_COLOR.g, SCROLLBAR_COLOR.b, FadeIn(255)));
			
	}
#endif
}

#ifdef CUSTOM_FRONTEND_OPTIONS
static void
ReturnToSavedValue(CMenuManager *menuManager, CMenuScreenCustom::CMenuEntry &option)
{
	if (option.m_CFOSelect->displayedValue != option.m_CFOSelect->lastSavedValue)
		menuManager->SetHelperText(3); // Restored original value
	// If that was previously selected option, restore it to default value.
	// if (menuManager->m_nCurrOption != lastSelectedOpt && lastSelectedOpt == i)
		option.m_CFOSelect->displayedValue = option.m_CFOSelect->lastSavedValue = *(int8*)option.m_CFO->value;
}

static void
KeepValueUntilEntered(CMenuManager *menuManager, CMenuScreenCustom::CMenuEntry &option, int i)
{
	if (menuManager->m_nCurrOption != i) {
		ReturnToSavedValue(menuManager, option);
	} else {
		if (option.m_CFOSelect->displayedValue != *(int8*)option.m_CFO->value)
			menuManager->SetHelperText(1); // Enter to apply
		else if (menuManager->m_nHelperTextMsgId == 1)
			menuManager->ResetHelperText(); // Applied
	}
}

static void
FindTextOfSelectOption(CMenuManager *menuManager, CMenuScreenCustom::CMenuEntry &option, int i, wchar *&rightText)
{
	if (option.m_CFOSelect->onlyApplyOnEnter){
		KeepValueUntilEntered(menuManager, option, i);
	}


	// To whom manipulate option.m_CFO->value of select options externally (like RestoreDef functions)
	if (*(int8*)option.m_CFO->value != option.m_CFOSelect->lastSavedValue)
		option.m_CFOSelect->displayedValue = option.m_CFOSelect->lastSavedValue = *(int8*)option.m_CFO->value;

	if (option.m_CFOSelect->displayedValue >= option.m_CFOSelect->numRightTexts || option.m_CFOSelect->displayedValue < 0)
		option.m_CFOSelect->displayedValue = 0;

	rightText = TheText.Get(option.m_CFOSelect->rightTexts[option.m_CFOSelect->displayedValue]);
}

// A row with an own option, and the row that was selected before
struct RowOfOwnOption
{
	CMenuManager *menuManager;
	int i;
	int lastSelectedOpt;
};

static void
FindTextOfOwnOption(const RowOfOwnOption &row, wchar *&rightText, bool &isOptionDisabled)
{
	CMenuScreenCustom::CMenuEntry &option = aScreens[row.menuManager->m_nCurrScreen].m_aEntries[row.i];
	if (option.m_Action == MENUACTION_CFO_SELECT) {

		isOptionDisabled = option.m_CFOSelect->disableIfGameLoaded && !row.menuManager->m_bGameNotLoaded;
		FindTextOfSelectOption(row.menuManager, option, row.i, rightText);

	} else if (option.m_Action == MENUACTION_CFO_DYNAMIC) {
		TellOfLostFocus(row.menuManager, option, row.i, row.lastSelectedOpt);

		if (option.m_CFODynamic->drawFunc) {
			rightText = option.m_CFODynamic->drawFunc(&isOptionDisabled, row.menuManager->m_nCurrOption == row.i);
		}
	}
}
#endif

void
CMenuManager::PrintVersionOfMenu(void)
{
#if GTA_VERSION >= GTA3_PC_11 && defined(DRAW_MENU_VERSION_TEXT)
	CFont::SetColor(CRGBA(LABEL_COLOR.r, LABEL_COLOR.g, LABEL_COLOR.b, FadeIn(255)));
	CFont::SetRightJustifyOn();
	CFont::SetFontStyle(FONT_HEADING);
	CFont::SetScale(MENU_X(0.7f), MENU_Y(0.5f));
	CFont::SetWrapx(SCREEN_WIDTH);
	CFont::SetRightJustifyWrap(0.0f);
	strcpy(gString, "V1.1");
	AsciiToUnicode(gString, gUString);
	CFont::PrintString(SCREEN_WIDTH / 10, SCREEN_HEIGHT / 45, gUString);
#endif
}

static void
SetCentreSizeOfMenu(void)
{
#ifdef ASPECT_RATIO_SCALE
	CFont::SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH));
#else
	CFont::SetCentreSize(SCREEN_WIDTH);
#endif
}

void
CMenuManager::DrawPictureOfPage()
{
	if (m_nCurrScreen == MENUPAGE_CONTROLLER_SETTINGS)
		PrintController();
	else if (m_nCurrScreen == MENUPAGE_SKIN_SELECT_OLD) {
		CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(180), MENU_Y(98), MENU_X_LEFT_ALIGNED(230), MENU_Y(123)), CRGBA(255, 255, 255, FadeIn(255)));
		CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(181), MENU_Y(99), MENU_X_LEFT_ALIGNED(229), MENU_Y(122)), CRGBA(m_PrefsPlayerRed, m_PrefsPlayerGreen, m_PrefsPlayerBlue, FadeIn(255)));
	}
}

void
CMenuManager::StartTextsOfMenu()
{
	CFont::SetBackgroundOff();
	CFont::SetPropOn();
	CFont::SetCentreOff();
	CFont::SetJustifyOn();
	CFont::SetBackGroundOnlyTextOn();
	PrintVersionOfMenu();
	CFont::SetWrapx(MENU_X_RIGHT_ALIGNED(MENU_X_MARGIN));
	CFont::SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(MENU_X_MARGIN - 2.0f));
}

// The shape of the rows of a page
struct ShapeOfRows
{
	int columnWidth;
	float usableLineHeight;
	float smallestSliderBar;
	bool itemsAreSelectable;
};

void
CMenuManager::DrawSliderOfRow(const int &i, const ShapeOfRows &shape, float bitAboveNextItemY, float nextYToUse)
{
	// ProcessSlider needs these names
	int columnWidth = shape.columnWidth;
	float usableLineHeight = shape.usableLineHeight;
	float smallestSliderBar = shape.smallestSliderBar;
	bool itemsAreSelectable = shape.itemsAreSelectable;

	int lastActiveBarX;
	switch (aScreens[m_nCurrScreen].m_aEntries[i].m_Action) {
		case MENUACTION_BRIGHTNESS:
			ProcessSlider(m_PrefsBrightness / 512.0f, HOVEROPTION_INCREASE_BRIGHTNESS, HOVEROPTION_DECREASE_BRIGHTNESS, MENU_X_LEFT_ALIGNED(170.0f), SCREEN_WIDTH);
			break;
		case MENUACTION_DRAWDIST:
			ProcessSlider((m_PrefsLOD - 0.8f) * 1.0f, HOVEROPTION_INCREASE_DRAWDIST, HOVEROPTION_DECREASE_DRAWDIST, MENU_X_LEFT_ALIGNED(170.0f), SCREEN_WIDTH);
			break;
		case MENUACTION_MUSICVOLUME:
			ProcessSlider(m_PrefsMusicVolume / 128.0f, HOVEROPTION_INCREASE_MUSICVOLUME, HOVEROPTION_DECREASE_MUSICVOLUME, MENU_X_LEFT_ALIGNED(170.0f), SCREEN_WIDTH);
			break;
		case MENUACTION_SFXVOLUME:
			ProcessSlider(m_PrefsSfxVolume / 128.0f, HOVEROPTION_INCREASE_SFXVOLUME, HOVEROPTION_DECREASE_SFXVOLUME, MENU_X_LEFT_ALIGNED(170.0f), SCREEN_WIDTH);
			break;
		case MENUACTION_MOUSESENS:
			ProcessSlider(TheCamera.m_fMouseAccelHorzntl * 200.0f, HOVEROPTION_INCREASE_MOUSESENS, HOVEROPTION_DECREASE_MOUSESENS, MENU_X_LEFT_ALIGNED(200.0f), SCREEN_WIDTH);
			break;
#ifdef CUSTOM_FRONTEND_OPTIONS
		case MENUACTION_CFO_SLIDER:
			CMenuScreenCustom::CMenuEntry &option = aScreens[m_nCurrScreen].m_aEntries[i];
			ProcessSlider((*(float*)option.m_CFOSlider->value - option.m_CFOSlider->min) / (option.m_CFOSlider->max - option.m_CFOSlider->min), HOVEROPTION_INCREASE_CFO_SLIDER, HOVEROPTION_DECREASE_CFO_SLIDER, MENU_X_LEFT_ALIGNED(170.0f), SCREEN_WIDTH);
			break;
#endif
	}
}

// The texts of a row and where they stand
struct TextsOfRow
{
	wchar *leftText;
	wchar *rightText;
	float nextItemY;
	int columnWidth;
	bool itemsAreSelectable;
#ifdef CUSTOM_FRONTEND_OPTIONS
	bool isOptionDisabled;
#endif
};

static void
DimLockedOption(CMenuManager *menuManager, const int &i, const TextsOfRow &texts, int textLayer)
{
	if(textLayer == 1)
		if (IsLockedResolution(menuManager, i)
#ifdef CUSTOM_FRONTEND_OPTIONS
			|| texts.isOptionDisabled
#endif
			)
			CFont::SetColor(CRGBA(DARKMENUOPTION_COLOR.r, DARKMENUOPTION_COLOR.g, DARKMENUOPTION_COLOR.b, menuManager->FadeIn(255)));
}

void
CMenuManager::PrintTextsOfRow(int i, int textLayer, const TextsOfRow &texts)
{
	if (!CFont::Details.centre)
		CFont::SetRightJustifyOff();

	float itemY = MENU_Y(textLayer + texts.nextItemY);
	float itemX = MENU_X_LEFT_ALIGNED(textLayer + texts.columnWidth);
	CFont::PrintString(itemX, itemY, texts.leftText);
	if (texts.rightText) {
		if (!CFont::Details.centre)
			CFont::SetRightJustifyOn();
		
		DimLockedOption(this, i, texts, textLayer);

		CFont::PrintString(MENU_X_RIGHT_ALIGNED(texts.columnWidth - textLayer), itemY, texts.rightText);
	}
	SetColorOfOption(this, i, texts.itemsAreSelectable);
}

int
CMenuManager::CountLinesOfText(float nextYToUse, wchar *leftText)
{
	// 60.0 is silly
	return CFont::GetNumberLines(MENU_X_LEFT_ALIGNED(60.0f), MENU_Y(nextYToUse), leftText);
}

// A page and where its rows stand
struct RowsOfPage
{
	int i;
	int lineHeight;
	int headerHeight;
	int columnWidth;
	float usableLineHeight;
	float smallestSliderBar;
	bool itemsAreSelectable;
#ifdef SCROLLABLE_PAGES
	int firstOption;
#endif
#ifdef CUSTOM_FRONTEND_OPTIONS
	int lastSelectedOpt;
#endif
};

static void
FindNameOfAudioHardware(CMenuManager *menuManager, wchar *unicodeTemp, wchar *&rightText)
{
	if (menuManager->m_nPrefsAudio3DProviderIndex == -1)
		rightText = TheText.Get("FEA_NAH");
	else {
		char *provider = DMAudio.Get3DProviderName(menuManager->m_nPrefsAudio3DProviderIndex);

		if (!strcmp(strupr(provider), "DIRECTSOUND3D HARDWARE SUPPORT")) {
			strcpy(provider, "DSOUND3D HARDWARE SUPPORT");
		} else if (!strcmp(strupr(provider), "DIRECTSOUND3D SOFTWARE EMULATION")) {
			strcpy(provider, "DSOUND3D SOFTWARE EMULATION");
		}
		AsciiToUnicode(provider, unicodeTemp);
		rightText = unicodeTemp;
	}
}

static int
FindExtraOffset(CMenuManager *menuManager, int row)
{
	int extraOffset = 0;
	if (aScreens[menuManager->m_nCurrScreen].m_aEntries[row].m_Action == MENUACTION_RADIO)
		extraOffset = MENURADIO_ICON_SCALE;
	return extraOffset;
}

#ifdef PS2_LIKE_MENU
static bool
IsHiddenBackButton(CMenuManager *menuManager, int row)
{
	return (row == NUM_MENUROWS - 1 || aScreens[menuManager->m_nCurrScreen].m_aEntries[row+1].m_EntryName[0] == '\0') && strcmp(aScreens[menuManager->m_nCurrScreen].m_aEntries[row].m_EntryName, "FEDS_TB") == 0;
}
#endif

static void
FindRowUnderMouse(CMenuManager *menuManager, const RowsOfPage &page, int nextYToCheck, bool &foundTheHoveringItem)
{
	if (foundTheHoveringItem)
		return;

#ifdef SCROLLABLE_PAGES
	for (int rowToCheck = page.firstOption + (aScreens[menuManager->m_nCurrScreen].m_aEntries[page.firstOption].m_Action == MENUACTION_LABEL); rowToCheck < page.firstOption + MAX_VISIBLE_OPTION && rowToCheck < NUM_MENUROWS; ++rowToCheck) {
#else
	for (int rowToCheck = aScreens[menuManager->m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL; rowToCheck < NUM_MENUROWS; ++rowToCheck) {
#endif
		if(aScreens[menuManager->m_nCurrScreen].m_aEntries[rowToCheck].m_Action == MENUACTION_NOTHING)
			break;
			
		// Hide back button
#ifdef PS2_LIKE_MENU
		if (IsHiddenBackButton(menuManager, rowToCheck))
			break;
#endif

		int extraOffset = FindExtraOffset(menuManager, rowToCheck);

		// There were many unused codes in here to calculate how much space will texts gonna take.

		// FIX: nextYToCheck already starts with Y - 2, let's sync it with green bar bounds.
		if (menuManager->IsMouseOnRow(nextYToCheck, page.usableLineHeight)) {

			HoverOverOption(menuManager, rowToCheck);
			foundTheHoveringItem = true;
			break;
		}
		menuManager->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
		nextYToCheck += extraOffset + page.lineHeight;
	}
}

static void
DrawBarBehindRow(CMenuManager *menuManager, const RowsOfPage &page, float nextItemY, float bitAboveNextItemY)
{
	if (page.i == menuManager->m_nCurrOption && page.itemsAreSelectable) {
		menuManager->DrawBarOfOption(nextItemY, bitAboveNextItemY, page.usableLineHeight);
	}
}

static void
FindNameOfSetting(CMenuManager *menuManager, const RowsOfPage &page, wchar *&rightText)
{
	switch (aScreens[menuManager->m_nCurrScreen].m_aEntries[page.i].m_Action) {
	case MENUACTION_CHANGEMENU: {
		FindTextOfTargetMenu(menuManager, page.i, rightText);
		break;
	}
	case MENUACTION_CTRLVIBRATION:
		FindTextOfVibration(menuManager, rightText);
		break;
	case MENUACTION_CTRLCONFIG:
		GetNameOfControllerConfig(rightText);
		break;
	case MENUACTION_CTRLDISPLAY:
		FindNameOfShownControls(menuManager, rightText);
		break;
	case MENUACTION_RADIO:
		FindNameOfStation(menuManager, rightText);
		break;
	case MENUACTION_SPEAKERCONF: {
		GetNameOfSpeakers(menuManager, rightText);
		break;
	}
	}
}

static void
FindStateOfMouseSwitch(CMenuManager *menuManager, const RowsOfPage &page, wchar *&rightText)
{
	switch (aScreens[menuManager->m_nCurrScreen].m_aEntries[page.i].m_Action) {
	case MENUACTION_INVVERT:
		rightText = TheText.Get(MousePointerStateHelper.bInvertVertically ? "FEM_OFF" : "FEM_ON");
		break;
	case MENUACTION_MOUSESTEER:
		rightText = TheText.Get(CVehicle::m_bDisableMouseSteering ? "FEM_OFF" : "FEM_ON");
		break;
	default:
		FindNameOfSetting(menuManager, page, rightText);
		break;
	}
}

static void
FindStateOfDebugSwitch(CMenuManager *menuManager, const RowsOfPage &page, wchar *&rightText)
{
	switch (aScreens[menuManager->m_nCurrScreen].m_aEntries[page.i].m_Action) {
	case MENUACTION_SETDBGFLAG:
		rightText = GetTextOfSwitch(CTheScripts::IsDebugOn());
		break;
	case MENUACTION_SWITCHBIGWHITEDEBUGLIGHT:
		rightText = GetTextOfSwitch(gbBigWhiteDebugLightSwitchedOn);
		break;
	case MENUACTION_PEDROADGROUPS:
		rightText = GetTextOfSwitch(gbShowPedRoadGroups);
		break;
	case MENUACTION_CARROADGROUPS:
		rightText = GetTextOfSwitch(gbShowCarRoadGroups);
		break;
	case MENUACTION_COLLISIONPOLYS:
		rightText = GetTextOfSwitch(gbShowCollisionPolys);
		break;
	case MENUACTION_SHOWCULL:
		rightText = GetTextOfSwitch(gbShowCullZoneDebugStuff);
		break;
	default:
		FindStateOfMouseSwitch(menuManager, page, rightText);
		break;
	}
}

static void
FindStateOfSwitch(CMenuManager *menuManager, const RowsOfPage &page, wchar *&rightText)
{
	switch (aScreens[menuManager->m_nCurrScreen].m_aEntries[page.i].m_Action) {
	case MENUACTION_FRAMESYNC:
		rightText = GetTextOfSwitch(menuManager->m_PrefsVsyncDisp);
		break;
	case MENUACTION_FRAMELIMIT:
		rightText = GetTextOfSwitch(menuManager->m_PrefsFrameLimiter);
		break;
	case MENUACTION_TRAILS:
		rightText = GetTextOfSwitch(CMBlur::BlurOn);
		break;
	case MENUACTION_SUBTITLES:
		rightText = GetTextOfSwitch(menuManager->m_PrefsShowSubtitles);
		break;
	case MENUACTION_SHOWHEADBOB:
		rightText = GetTextOfSwitch(TheCamera.m_bHeadBob);
		break;
	case MENUACTION_DYNAMICACOUSTIC:
		rightText = GetTextOfSwitch(menuManager->m_PrefsDMA);
		break;
	default:
		FindStateOfDebugSwitch(menuManager, page, rightText);
		break;
	}
}

static void
FindNameOfWideScreen(CMenuManager *menuManager, wchar *unicodeTemp, wchar *&rightText)
{
#ifdef ASPECT_RATIO_SCALE
	char asciiTemp[32];
#endif
#ifndef ASPECT_RATIO_SCALE
	rightText = TheText.Get(menuManager->m_PrefsUseWideScreen ? "FEM_ON" : "FEM_OFF");
#else
	switch (menuManager->m_PrefsUseWideScreen) {
	case AR_AUTO:
		rightText = TheText.Get("FEM_AUT");
		break;
	case AR_4_3:
		ShowAspectRatio("4:3", asciiTemp, unicodeTemp, rightText);
		break;
	case AR_5_4:
		ShowAspectRatio("5:4", asciiTemp, unicodeTemp, rightText);
		break;
	case AR_16_10:
		ShowAspectRatio("16:10", asciiTemp, unicodeTemp, rightText);
		break;
	case AR_16_9:
		ShowAspectRatio("16:9", asciiTemp, unicodeTemp, rightText);
		break;
	case AR_21_9:
		ShowAspectRatio("21:9", asciiTemp, unicodeTemp, rightText);
		break;
	}
#endif
}

#ifdef FIX_BUGS
static void
StopRightJustify(void)
{
	if (!CFont::Details.centre)
		CFont::SetRightJustifyOff();
}
#endif

static void
FindNameOfControls(CMenuManager *menuManager, const RowsOfPage &page, wchar *&leftText, wchar *&rightText)
{
	switch (aScreens[menuManager->m_nCurrScreen].m_aEntries[page.i].m_Action) {
	case MENUACTION_CTRLMETHOD: {
		FindNameOfControlMethod(menuManager, leftText);
		break;
	}
	default:
		FindStateOfSwitch(menuManager, page, rightText);
		break;
	}
}

static void
MarkCurrentRow(CMenuManager *menuManager, const RowsOfPage &page, float nextItemY, float bitAboveNextItemY)
{
#ifdef PS2_SAVE_DIALOG
	if (!menuManager->m_bRenderGameInMenu)
#endif
		DrawBarBehindRow(menuManager, page, nextItemY, bitAboveNextItemY);
}

static void
PrintRowWithShadow(CMenuManager *menuManager, const RowsOfPage &page, const TextsOfRow &texts)
{
	for(int textLayer = 0; textLayer < 2; textLayer++) {
		menuManager->PrintTextsOfRow(page.i, textLayer, texts);
	}
}

static void
DrawRow(CMenuManager *menuManager, const RowsOfPage &page, float &nextYToUse, bool &foundTheHoveringItem)
{
	wchar unicodeTemp[64];
#ifdef CUSTOM_FRONTEND_OPTIONS
	bool isOptionDisabled = false;
#endif
	if (!HasText(aScreens[menuManager->m_nCurrScreen].m_aEntries[page.i].m_Action, aScreens[menuManager->m_nCurrScreen].m_aEntries[page.i].m_EntryName))
		return;

	wchar *rightText = nil;
	wchar *leftText;

	FindTextsOfRow(menuManager, page.i, leftText, rightText);

	switch (aScreens[menuManager->m_nCurrScreen].m_aEntries[page.i].m_Action) {
	case MENUACTION_WIDESCREEN:
		FindNameOfWideScreen(menuManager, unicodeTemp, rightText);
		break;
	case MENUACTION_SCREENRES:
		AsciiToUnicode(_psGetVideoModeList()[menuManager->m_nDisplayVideoMode], unicodeTemp);
		rightText = unicodeTemp;
		break;
	case MENUACTION_AUDIOHW:
		FindNameOfAudioHardware(menuManager, unicodeTemp, rightText);
		break;
#ifdef CUSTOM_FRONTEND_OPTIONS
	case MENUACTION_CFO_DYNAMIC:
	case MENUACTION_CFO_SELECT:
		FindTextOfOwnOption({ menuManager, page.i, page.lastSelectedOpt }, rightText, isOptionDisabled);
		break;
#endif
	default:
		FindNameOfControls(menuManager, page, leftText, rightText);
		break;
	}

	float nextItemY = page.headerHeight + nextYToUse;
	float bitAboveNextItemY = nextItemY - 2.0f;
	int nextYToCheck = bitAboveNextItemY;
	
	FindRowUnderMouse(menuManager, page, nextYToCheck, foundTheHoveringItem);

	// Green bar behind selected option
	MarkCurrentRow(menuManager, page, nextItemY, bitAboveNextItemY);

	CFont::SetColor(CRGBA(0, 0, 0, menuManager->FadeIn(90)));

	// Button and it's shadow
	PrintRowWithShadow(menuManager, page, { leftText, rightText, nextItemY, page.columnWidth, page.itemsAreSelectable
#ifdef CUSTOM_FRONTEND_OPTIONS
		, isOptionDisabled
#endif
	});

	UpdateHelperTexts(menuManager);
	DropUnconfirmedSettings(menuManager);

	// Sliders
	menuManager->DrawSliderOfRow(page.i, { page.columnWidth, page.usableLineHeight, page.smallestSliderBar, page.itemsAreSelectable }, bitAboveNextItemY, nextYToUse);

	// Needed after the bug fix in Font.cpp
#ifdef FIX_BUGS
	StopRightJustify();
#endif

	nextYToUse += page.lineHeight * menuManager->CountLinesOfText(nextYToUse, leftText);

	// Radio icons
	DrawRadioIconsOfRow(menuManager, page.i, nextYToUse);
}

void
CMenuManager::Draw()
{
	StartTextsOfMenu();

	PrintSpecialPage(this);

	// Header height isn't accounted, we will add that later.
	float nextYToUse = 40.0f;

	// Page name
#ifdef PS2_SAVE_DIALOG
	if(!m_bRenderGameInMenu)
#endif
	DrawNameOfPage(nextYToUse);

	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
	CFont::SetScale(MENU_X(MENUACTION_SCALE_MULT * MENU_TEXT_SIZE_X), MENU_Y(MENUACTION_SCALE_MULT * MENU_TEXT_SIZE_Y));
	CFont::SetRightJustifyOff();
	CFont::SetColor(CRGBA(LABEL_COLOR.r, LABEL_COLOR.g, LABEL_COLOR.b, FadeIn(255)));

	// Label
	PrintLabel();

	// Not a bug, we just want HFoV+ on menu
	SetCentreSizeOfMenu();

#ifdef PS2_LIKE_MENU
	bool itemsAreSelectable = !bottomBarActive;
#else
	bool itemsAreSelectable = true;
#endif
	int lineHeight;
	int headerHeight;
	int columnWidth;
	SetLayoutOfPage(columnWidth, headerHeight, lineHeight);

#ifdef PS2_LIKE_MENU
	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
#endif

	DrawTextOfOldControlsPage(nextYToUse, lineHeight, itemsAreSelectable);

	float usableLineHeight = lineHeight * 0.9f; // also height of biggest bar in slider
	float smallestSliderBar = lineHeight * 0.1f;
	bool foundTheHoveringItem = false;

#ifdef MENU_MAP
	if (m_nCurrScreen == MENUPAGE_MAP) {
		DrawBackButtonOfMap();
		return;
	}
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
	// Thanks R*, for checking mouse hovering in Draw().
	static int lastSelectedOpt = m_nCurrOption;
#endif

#ifdef SCROLLABLE_PAGES
	int firstOption = SCREEN_HAS_AUTO_SCROLLBAR ? m_nFirstVisibleRowOnList : 0;
	for (int i = firstOption; i < firstOption + MAX_VISIBLE_OPTION && i < NUM_MENUROWS; ++i) {
#else
	for (int i = 0; i < NUM_MENUROWS; ++i) {
#endif

		// Hide back button
#ifdef PS2_LIKE_MENU
		if (IsHiddenBackButton(this, i))
			break;
#endif
		DrawRow(this, { i, lineHeight, headerHeight, columnWidth, usableLineHeight, smallestSliderBar, itemsAreSelectable
#ifdef SCROLLABLE_PAGES
			, firstOption
#endif
#ifdef CUSTOM_FRONTEND_OPTIONS
			, lastSelectedOpt
#endif
		}, nextYToUse, foundTheHoveringItem);
	}

#ifdef CUSTOM_FRONTEND_OPTIONS
	lastSelectedOpt = m_nCurrOption;
#endif

	DrawScrollbar();

	DisplayHelperTextOfPage(this);

	DrawPictureOfPage();

}

static bool
IsProgressScreen(int screen)
{
	return screen == MENUPAGE_LOADING_IN_PROGRESS ||
	       screen == MENUPAGE_SAVING_IN_PROGRESS ||
	       screen == MENUPAGE_DELETING;
}

int
CMenuManager::FadeIn(int alpha)
{
	if (IsProgressScreen(m_nCurrScreen))
		return alpha;

	return Min(m_nMenuFadeAlpha, alpha);
}

bool DoRWStuffStartOfFrame(int16 TopRed, int16 TopGreen, int16 TopBlue, int16 BottomRed, int16 BottomGreen, int16 BottomBlue, int16 Alpha);
void DoRWStuffEndOfFrame(void);

static void
DrawSplashScreen(CSprite2d *splash)
{
	CSprite2d::SetRecipNearClip();
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	DefinedState();

	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	splash->Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(255, 255, 255, 255));
}

static void
SetFontOfMessage(CMenuManager *menuManager)
{
	CFont::SetBackgroundOff();
	CFont::SetPropOn();
	CFont::SetJustifyOn();
	CFont::SetBackGroundOnlyTextOn();
	CFont::SetWrapx(SCREEN_WIDTH - menuManager->StretchX(170.0f)); // unused
	CFont::SetRightJustifyWrap(SCREEN_WIDTH - menuManager->StretchX(170.0f)); // unused
}

void
CMenuManager::MessageScreen(const char *text)
{
	CSprite2d *splash = LoadSplash(nil);
	if (!DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255))
		return;

	DrawSplashScreen(splash);

	SetFontOfMessage(this);
	CSprite2d::DrawRect(CRect(StretchX(120.0f), StretchY(150.0f), SCREEN_WIDTH - StretchX(120.0f), SCREEN_HEIGHT - StretchY(220.0f)), CRGBA(50, 50, 50, 210));
	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
	CFont::SetCentreSize(SCREEN_SCALE_X(380.0f));
	CFont::SetCentreOn();
	CFont::SetColor(CRGBA(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, 255));
	CFont::SetScale(SCREEN_SCALE_X(SMALLTEXT_X_SCALE), SCREEN_SCALE_Y(SMALLTEXT_Y_SCALE));
	CFont::PrintString(StretchX(320.0f), StretchY(170.0f), TheText.Get(text));
	CFont::DrawFonts();
	DoRWStuffEndOfFrame();
}

float
CMenuManager::StretchX(float x)
{
	if (SCREEN_WIDTH == DEFAULT_SCREEN_WIDTH)
		return x;
	else
		// We won't make this SCREEN_SCALE, because many cases relies on stretching and we want the code to be portable.
		// Instead we will use MENU_X_LEFT_ALIGNED or SCREEN_SCALE_X when needed.
		return SCREEN_STRETCH_X(x);
}

float CMenuManager::StretchY(float y)
{
	if (SCREEN_HEIGHT == DEFAULT_SCREEN_HEIGHT)
		return y;
	else
		return SCREEN_STRETCH_Y(y);
}

#ifdef MENU_MAP
void
CMenuManager::DrawBackButtonOfMap(void)
{
	// Back button
	wchar *backTx = TheText.Get("FEDS_TB");
	CFont::SetDropShadowPosition(1);
	CFont::SetDropColor(CRGBA(0, 0, 0, FadeIn(255)));
	CFont::PrintString(MENU_X(60.0f), SCREEN_SCALE_FROM_BOTTOM(120.0f), backTx);
	CFont::SetDropShadowPosition(0);
	if (!CheckHover(MENU_X(30.0f), MENU_X(30.0f) + CFont::GetStringWidth(backTx), SCREEN_SCALE_FROM_BOTTOM(125.0f), SCREEN_SCALE_FROM_BOTTOM(105.0f))) {
		m_nHoverOption = HOVEROPTION_NOT_HOVERING;
		m_nCurrOption = m_nOptionMouseHovering = 0;
	} else {
		m_nHoverOption = HOVEROPTION_RANDOM_ITEM;
		m_nCurrOption = m_nOptionMouseHovering = 1;
	}
}

#define ZOOM(x, y, in) \
	do { \
		if(fMapSize > SCREEN_HEIGHT * 3.0f && in) \
			break; \
		float z2 = in? 1.1f : 1.f/1.1f; \
		fMapCenterX += (x - fMapCenterX) * (1.0f - z2); \
		fMapCenterY += (y - fMapCenterY) * (1.0f - z2); \
		\
		if (fMapSize < SCREEN_HEIGHT / 2 && !in) \
			break; \
		\
		fMapSize *= z2; \
	} while(0) \

#undef ZOOM
#endif

#undef GetBackJustUp
#undef GetBackJustDown
#undef ChangeScreen
#endif
