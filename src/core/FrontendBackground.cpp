#define FORCE_PC_SCALING
#define WITHWINDOWS
#define WITHDINPUT
#include "common.h"
#include "harness.h"
#ifndef PS2_MENU
#include "crossplatform.h"
#include "platform.h"
#include "ValueTable.h"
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

#ifdef PS2_LIKE_MENU
const CRGBA LABEL_COLOR(235, 170, 50, 255);
const CRGBA MENUOPTION_COLOR = LABEL_COLOR;
const CRGBA HEADER_COLOR(0, 0, 0, 255);
#endif

#ifdef PS2_LIKE_MENU
extern BottomBarOption bbNames[8];
extern int bbTabCount;
extern bool bottomBarActive;
extern int curBottomBarOption;
extern int hoveredBottomBarOption;
#endif

#define RED_DELETE_BACKGROUND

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

#ifndef PS2_LIKE_MENU
static void
OpenFirstPage(CMenuManager *menuManager)
{
	if (menuManager->m_nCurrScreen == MENUPAGE_NONE) {
		if (menuManager->m_bGameNotLoaded) {
			menuManager->m_nCurrScreen = MENUPAGE_START_MENU;
		} else {
			menuManager->m_nCurrScreen = MENUPAGE_PAUSE_MENU;
		}
	}
}
#endif

void
CMenuManager::DrawFrontEnd()
{
	CFont::SetAlphaFade(255.0f);

#ifdef PS2_LIKE_MENU
	#define setBbItem(a, b, c) strcpy(a.name, b); a.screenId = c;
	if (m_nCurrScreen == MENUPAGE_NONE) {
		if (m_bGameNotLoaded) {
			if (bbTabCount != 6) {
				setBbItem(bbNames[0], "FEB_SAV",MENUPAGE_NEW_GAME)
				setBbItem(bbNames[1], "FEB_CON",MENUPAGE_CONTROLLER_PC)
				setBbItem(bbNames[2], "FEB_AUD",MENUPAGE_SOUND_SETTINGS)
				setBbItem(bbNames[3], "FEB_DIS",MENUPAGE_DISPLAY_SETTINGS)
				setBbItem(bbNames[4], "FEB_LAN",MENUPAGE_LANGUAGE_SETTINGS)
				setBbItem(bbNames[5], "FESZ_QU",MENUPAGE_EXIT)
				bbTabCount = 6;
			}
		} else {
			if (bbTabCount != 8) {
				setBbItem(bbNames[0], "FEB_STA",MENUPAGE_STATS)
				setBbItem(bbNames[1], "FEB_SAV",MENUPAGE_NEW_GAME)
				setBbItem(bbNames[2], "FEB_BRI",MENUPAGE_BRIEFS)
				setBbItem(bbNames[3], "FEB_CON",MENUPAGE_CONTROLLER_PC)
				setBbItem(bbNames[4], "FEB_AUD",MENUPAGE_SOUND_SETTINGS)
				setBbItem(bbNames[5], "FEB_DIS",MENUPAGE_DISPLAY_SETTINGS)
				setBbItem(bbNames[6], "FEB_LAN",MENUPAGE_LANGUAGE_SETTINGS)
				setBbItem(bbNames[7], "FESZ_QU",MENUPAGE_EXIT)
				bbTabCount = 8;
			}
		}
		m_nCurrScreen = bbNames[0].screenId;
		bottomBarActive = true;
		curBottomBarOption = 0;
	}
	#undef setBbItem
#else
	OpenFirstPage(this);
#endif

	if (m_nCurrOption == 0 && aScreens[m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL)
		m_nCurrOption = 1;

#ifdef PS2_SAVE_DIALOG
	if(m_bRenderGameInMenu)
		DrawFrontEndSaveZone();
	else
#endif
		DrawFrontEndNormal();

	PrintErrorMessage();
}

#ifdef PS2_SAVE_DIALOG
void
CMenuManager::DrawFrontEndSaveZone()
{
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);

	// Not original dimensions, have been changed to fit PC screen & PC menu layout.
	CSprite2d::DrawRect(CRect(MENU_X_LEFT_ALIGNED(30.0f), MENU_Y(50.0f), MENU_X_RIGHT_ALIGNED(30.0f), SCREEN_SCALE_FROM_BOTTOM(50.0f)), CRGBA(0, 0, 0, 175));

	m_nMenuFadeAlpha = 255;
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	Draw();

	CFont::DrawFonts();

	// Draw mouse
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	if (m_bShowMouse) {
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

		CRect mouse(0.0f, 0.0f, MENU_X(75.0f), MENU_Y(75.0f));
		CRect shad(MENU_X(10.0f), MENU_Y(3.0f), MENU_X(85.0f), MENU_Y(78.0f));

		mouse.Translate(m_nMousePosX, m_nMousePosY);
		shad.Translate(m_nMousePosX, m_nMousePosY);
		if(field_518 == 4){
			m_aMenuSprites[MENUSPRITE_MOUSET].Draw(shad, CRGBA(100, 100, 100, 50));
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
			m_aMenuSprites[MENUSPRITE_MOUSET].Draw(mouse, CRGBA(255, 255, 255, 255));
		}else{
			m_aMenuSprites[MENUSPRITE_MOUSE].Draw(shad, CRGBA(100, 100, 100, 50));
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
			m_aMenuSprites[MENUSPRITE_MOUSE].Draw(mouse, CRGBA(255, 255, 255, 255));
		}
	}
}
#endif

#ifdef PS2_LIKE_MENU
static const ValueRow<int32, eFrontendSprites> IconsOfPages[] = {
	{ MENUPAGE_STATS, FE_ICONSTATS },
	{ MENUPAGE_START_MENU, FE_ICONSTATS },
	{ MENUPAGE_PAUSE_MENU, FE_ICONSTATS },
	{ MENUPAGE_EXIT, FE_ICONSTATS },
	{ MENUPAGE_LANGUAGE_SETTINGS, FE_ICONLANGUAGE },
	{ MENUPAGE_CHOOSE_LOAD_SLOT, FE_ICONSAVE },
	{ MENUPAGE_CHOOSE_DELETE_SLOT, FE_ICONSAVE },
	{ MENUPAGE_NEW_GAME_RELOAD, FE_ICONSAVE },
	{ MENUPAGE_LOAD_SLOT_CONFIRM, FE_ICONSAVE },
	{ MENUPAGE_DELETE_SLOT_CONFIRM, FE_ICONSAVE },
	{ MENUPAGE_DISPLAY_SETTINGS, FE_ICONDISPLAY },
	{ MENUPAGE_SOUND_SETTINGS, FE_ICONAUDIO },
	{ MENUPAGE_CONTROLLER_PC, FE_ICONCONTROLS },
	{ MENUPAGE_OPTIONS, FE_ICONCONTROLS },
	{ MENUPAGE_CONTROLLER_SETTINGS, FE_ICONCONTROLS },
	{ MENUPAGE_KEYBOARD_CONTROLS, FE_ICONCONTROLS },
	{ MENUPAGE_MOUSE_CONTROLS, FE_ICONCONTROLS },
};

static eFrontendSprites
GetIconOfPage(CMenuManager *menuManager)
{
	/*case MENUPAGE_NEW_GAME: */
	/*case MENUPAGE_BRIEFS: */
	return FindValue(IconsOfPages, menuManager->m_nCurrScreen, FE_ICONBRIEF);
}

void
CMenuManager::DrawHelpForButtons(void)
{
	CFont::PrintString(MENU_X_LEFT_ALIGNED(52.0f), MENU_Y(360.0f), TheText.Get("FEDS_SE"));
	CFont::PrintString(MENU_X_LEFT_ALIGNED(52.0f), MENU_Y(372.0f), TheText.Get("FEDS_BA"));
	if (!m_bGameNotLoaded)
		CFont::PrintString(MENU_X_LEFT_ALIGNED(52.0f), MENU_Y(384.0f), TheText.Get("FEDS_ST"));

	if (bottomBarActive)
		CFont::PrintString(MENU_X_LEFT_ALIGNED(242.0f), MENU_Y(372.0f), TheText.Get("FEDS_AM")); // <>-CHANGE MENU
	else if (m_nCurrScreen != MENUPAGE_STATS && m_nCurrScreen != MENUPAGE_BRIEFS) {
		CFont::PrintString(MENU_X_LEFT_ALIGNED(242.0f), MENU_Y(360.0f + 3.5f), TheText.Get("FEA_UP")); // ;
		CFont::PrintString(MENU_X_LEFT_ALIGNED(242.0f), MENU_Y(384.0f - 3.5f), TheText.Get("FEA_DO")); // =
		CFont::PrintString(MENU_X_LEFT_ALIGNED(242.0f - 10.0f), MENU_Y(372.0f), TheText.Get("FEA_LE")); // <
		CFont::PrintString(MENU_X_LEFT_ALIGNED(242.0f + 11.0f), MENU_Y(372.0f), TheText.Get("FEA_RI")); // >
		CFont::PrintString(MENU_X_LEFT_ALIGNED(242.0f + 20.0f), MENU_Y(372.0f), TheText.Get("FEDSAS3")); // - CHANGE SELECTION
	}
}

static void
SetColourOfTab(int tab)
{
	if (hoveredBottomBarOption == tab && hoveredBottomBarOption != curBottomBarOption)
		CFont::SetColor(CRGBA(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, 255));
	else {
		if(bottomBarActive || curBottomBarOption == tab)
			CFont::SetColor(CRGBA(HEADER_COLOR.r, HEADER_COLOR.g, HEADER_COLOR.b, 255));
		else
			CFont::SetColor(CRGBA(HEADER_COLOR.r, HEADER_COLOR.g, HEADER_COLOR.b, 110));
	}
}

void
CMenuManager::DrawBottomBar(void)
{
	#define optionWidth		MENU_X(66.0f)
	#define rawOptionHeight	22.0f
	#define optionBottom	SCREEN_SCALE_FROM_BOTTOM(20.0f)
	#define optionTop		SCREEN_SCALE_FROM_BOTTOM(20.0f + rawOptionHeight)
	#define leftPadding		MENU_X_LEFT_ALIGNED(90.0f)
	wchar *str;
	hoveredBottomBarOption = -1;
	if (curBottomBarOption != -1) {

		// This active tab sprite is needlessly big
		m_aFrontEndSprites[FE2_TABACTIVE].Draw(CRect(leftPadding - MENU_X(2.0f) + (optionWidth) * curBottomBarOption, optionTop,
			leftPadding - MENU_X(5.0f) + optionWidth * (curBottomBarOption + 2), optionBottom + MENU_Y(rawOptionHeight - 9.0f)),
			CRGBA(CRGBA(255, 255, 255, 255)));

		for (int i = 0; i < bbTabCount; i++) {
			float xStart = leftPadding + optionWidth * i;
			if (CheckHover(xStart, xStart + optionWidth, optionTop, optionBottom))
				hoveredBottomBarOption = i;

			CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
			CFont::SetScale(MENU_X(0.35f), MENU_Y(0.7f));
			CFont::SetRightJustifyOff();
			SetColourOfTab(i);

			str = TheText.Get(bbNames[i].name);
			
			CFont::PrintString(xStart + MENU_X(4.0f), SCREEN_SCALE_FROM_BOTTOM(39.0f), str);
			
		}
	}
	#undef optionBottom
	#undef optionTop
	#undef leftPadding
	#undef optionWidth
	#undef rawOptionHeight
}

static bool
IsOnOptionInUse(int hoverOption)
{
	return hoverOption == HOVEROPTION_3 || hoverOption == HOVEROPTION_4 ||
		hoverOption == HOVEROPTION_5 || hoverOption == HOVEROPTION_6 || hoverOption == HOVEROPTION_7;
}

static void
AdvanceFade(CMenuManager *menu)
{
	if (menu->m_nMenuFadeAlpha < 255) {
		menu->m_nMenuFadeAlpha += 20 * CTimer::GetLogicalFramesPassed();
	} else {
		// TODO: what is this? waiting mouse?
		if(menu->field_518 == 4){
			if(IsOnOptionInUse(menu->m_nHoverOption))

				menu->field_518 = 2;
			else
				menu->field_518 = 1;
		}
	}
}

static void
DrawPageOfScreen(CMenuManager *menu)
{
	switch (menu->m_nCurrScreen) {
		case MENUPAGE_SKIN_SELECT:
			menu->DrawPlayerSetupScreen();
			break;
		case MENUPAGE_KEYBOARD_CONTROLS:
			menu->DrawControllerSetupScreen();
			break;
		default:
			menu->Draw();
			break;
	}
}

void
CMenuManager::DrawFrontEndNormal()
{
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);

	if (!m_bGameNotLoaded) {
		CSprite2d *bg = LoadSplash(nil);
		bg->Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(48, 48, 48, 255));
	} else {
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(0, 0, 0, 255));
	}

	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	m_aFrontEndSprites[FE2_MAINPANEL_UL].Draw(CRect(MENU_X_LEFT_ALIGNED(0.0f), 0.0f, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2), CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[FE2_MAINPANEL_UR].Draw(CRect(SCREEN_WIDTH / 2, 0.0f, MENU_X_RIGHT_ALIGNED(0.0f), SCREEN_HEIGHT / 2), CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[FE2_MAINPANEL_DL].Draw(CRect(MENU_X_LEFT_ALIGNED(0.0f), SCREEN_HEIGHT / 2, SCREEN_WIDTH / 2, SCREEN_HEIGHT), CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[FE2_MAINPANEL_DR].Draw(CRect(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, MENU_X_RIGHT_ALIGNED(0.0f), SCREEN_HEIGHT), CRGBA(255, 255, 255, 255));

	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	eFrontendSprites currentSprite = GetIconOfPage(this);

	static float fadeAlpha = 0.0f;

	AdvanceFade(this);

	m_aFrontEndSprites[currentSprite].Draw(CRect(MENU_X_LEFT_ALIGNED(50.0f), MENU_Y(50.0f), MENU_X_RIGHT_ALIGNED(50.0f), SCREEN_SCALE_FROM_BOTTOM(95.0f)), CRGBA(255, 255, 255, m_nMenuFadeAlpha > 255 ? 255 : m_nMenuFadeAlpha));

	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	DrawPageOfScreen(this);

	// Positions/style from PS2 menu, credits to Fire_Head
	/* Draw controller buttons */
	CFont::SetFontStyle(FONT_BANK);
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.35f), SCREEN_SCALE_Y(0.64f));
	CFont::SetPropOn();
	CFont::SetCentreOff();
	CFont::SetJustifyOn();
	CFont::SetRightJustifyOff();
	CFont::SetBackGroundOnlyTextOn();
	CFont::SetWrapx(MENU_X_RIGHT_ALIGNED(MENU_X_MARGIN)); // 600.0f
	CFont::SetColor(CRGBA(16, 16, 16, 255));
	switch (m_nCurrScreen) {

		// Page names overlaps buttons on those.
		case MENUPAGE_MOUSE_CONTROLS:
		case MENUPAGE_KEYBOARD_CONTROLS:
			break;

		default:
		{
			DrawHelpForButtons();

			break;
		}
	}

	DrawBottomBar();

	CFont::DrawFonts();

	// Draw mouse
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	if (m_bShowMouse) {
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

		CRect mouse(0.0f, 0.0f, MENU_X(75.0f), MENU_Y(75.0f));
		CRect shad(MENU_X(10.0f), MENU_Y(3.0f), MENU_X(85.0f), MENU_Y(78.0f));

		mouse.Translate(m_nMousePosX, m_nMousePosY);
		shad.Translate(m_nMousePosX, m_nMousePosY);
		if(field_518 == 4){
			m_aMenuSprites[MENUSPRITE_MOUSET].Draw(shad, CRGBA(100, 100, 100, 50));
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
			m_aMenuSprites[MENUSPRITE_MOUSET].Draw(mouse, CRGBA(255, 255, 255, 255));
		}else{
			m_aMenuSprites[MENUSPRITE_MOUSE].Draw(shad, CRGBA(100, 100, 100, 50));
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
			m_aMenuSprites[MENUSPRITE_MOUSE].Draw(mouse, CRGBA(255, 255, 255, 255));
		}
	}
}
#else

static void
DrawCurrentScreen(CMenuManager *menuManager)
{
	switch (menuManager->m_nCurrScreen) {
		case MENUPAGE_SKIN_SELECT:
			menuManager->DrawPlayerSetupScreen();
			break;
		case MENUPAGE_KEYBOARD_CONTROLS:
			menuManager->DrawControllerSetupScreen();
			break;
		default:
			menuManager->Draw();
			break;
	}
}

static void
DrawMouseCursor(CMenuManager *menuManager, CRect &mouse, CRect &shad)
{
	mouse.Translate(menuManager->m_nMousePosX, menuManager->m_nMousePosY);
	shad.Translate(menuManager->m_nMousePosX, menuManager->m_nMousePosY);
	if(menuManager->field_518 == 4){
		menuManager->m_aMenuSprites[MENUSPRITE_MOUSET].Draw(shad, CRGBA(100, 100, 100, 50));
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
		menuManager->m_aMenuSprites[MENUSPRITE_MOUSET].Draw(mouse, CRGBA(255, 255, 255, 255));
	}else{
		menuManager->m_aMenuSprites[MENUSPRITE_MOUSE].Draw(shad, CRGBA(100, 100, 100, 50));
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
		menuManager->m_aMenuSprites[MENUSPRITE_MOUSE].Draw(mouse, CRGBA(255, 255, 255, 255));
	}
}

static bool
IsOnNumberedOption(int hoverOption)
{
	return hoverOption == HOVEROPTION_3 || hoverOption == HOVEROPTION_4 ||
		hoverOption == HOVEROPTION_5 || hoverOption == HOVEROPTION_6 || hoverOption == HOVEROPTION_7;
}

static bool
IsTamedGame(void)
{
	return CGame::frenchGame || CGame::germanGame || !CGame::nastyGame;
}

static void
DrawFadingPage(CMenuManager *menuManager, eMenuSprites currentSprite)
{
	if (menuManager->m_nMenuFadeAlpha > 255){
		menuManager->m_aMenuSprites[currentSprite].Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(255, 255, 255, 255));
	} else {
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
		menuManager->m_aMenuSprites[currentSprite].Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(255, 255, 255, menuManager->m_nMenuFadeAlpha));
	}
}

static void
ChooseMousePointer(CMenuManager *menuManager)
{
	if(menuManager->field_518 == 4){
		if(IsOnNumberedOption(menuManager->m_nHoverOption))

			menuManager->field_518 = 2;
		else
			menuManager->field_518 = 1;
	}
}

static void
AdvanceMenuFade(CMenuManager *menuManager)
{
#ifdef FIX_BUGS
	menuManager->m_nMenuFadeAlpha += 20 * CTimer::GetLogicalFramesPassed();
#else
	static uint32 LastFade = 0;

	if(CTimer::GetTimeInMillisecondsPauseMode() - LastFade > 10){
		menuManager->m_nMenuFadeAlpha += 20;
		LastFade = CTimer::GetTimeInMillisecondsPauseMode();
	}
#endif
}

#ifdef RED_DELETE_BACKGROUND
static void
DrawRedOnDeletePages(CMenuManager *menuManager)
{
	if (menuManager->m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT || menuManager->m_nCurrScreen == MENUPAGE_DELETE_SLOT_CONFIRM) {
		CSprite2d::Draw2DPolygon(0.0f, 0.0f,
				SCREEN_WIDTH, 0.0f,
				0.0f, SCREEN_HEIGHT,
				SCREEN_WIDTH, SCREEN_HEIGHT,
				CRGBA(150, 0, 0, 80));
	}
}
#endif

static void
DrawCurrentPage(CMenuManager *menuManager, eMenuSprites currentSprite)
{
	if (menuManager->m_nMenuFadeAlpha < 255) {

		// Famous transparent menu bug
		AdvanceMenuFade(menuManager);
		
		DrawFadingPage(menuManager, currentSprite);
	} else {
		menuManager->m_aMenuSprites[currentSprite].Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(255, 255, 255, 255));
		// TODO: what is this? waiting mouse?
		ChooseMousePointer(menuManager);
	}
}

struct tSpriteOfPage
{
	int32 page;
	eMenuSprites sprite;
};

static const tSpriteOfPage aSpritesOfPages[] = {
	{ MENUPAGE_STATS, MENUSPRITE_MAINMENU },
	{ MENUPAGE_START_MENU, MENUSPRITE_MAINMENU },
	{ MENUPAGE_PAUSE_MENU, MENUSPRITE_MAINMENU },
	{ MENUPAGE_NEW_GAME, MENUSPRITE_SINGLEPLAYER },
	{ MENUPAGE_CHOOSE_LOAD_SLOT, MENUSPRITE_SINGLEPLAYER },
	{ MENUPAGE_CHOOSE_DELETE_SLOT, MENUSPRITE_SINGLEPLAYER },
	{ MENUPAGE_NEW_GAME_RELOAD, MENUSPRITE_SINGLEPLAYER },
	{ MENUPAGE_LOAD_SLOT_CONFIRM, MENUSPRITE_SINGLEPLAYER },
	{ MENUPAGE_DELETE_SLOT_CONFIRM, MENUSPRITE_SINGLEPLAYER },
	{ MENUPAGE_EXIT, MENUSPRITE_SINGLEPLAYER },
	{ MENUPAGE_MULTIPLAYER_MAIN, MENUSPRITE_MULTIPLAYER },
	{ MENUPAGE_MULTIPLAYER_MAP, MENUSPRITE_FINDGAME },
	{ MENUPAGE_MULTIPLAYER_FIND_GAME, MENUSPRITE_FINDGAME },
	{ MENUPAGE_SKIN_SELECT, MENUSPRITE_FINDGAME },
	{ MENUPAGE_KEYBOARD_CONTROLS, MENUSPRITE_FINDGAME },
	{ MENUPAGE_MOUSE_CONTROLS, MENUSPRITE_FINDGAME },
	{ MENUPAGE_MULTIPLAYER_CONNECTION, MENUSPRITE_CONNECTION },
	{ MENUPAGE_MULTIPLAYER_MODE, MENUSPRITE_CONNECTION },
	{ MENUPAGE_MULTIPLAYER_CREATE, MENUSPRITE_HOSTGAME },
	{ MENUPAGE_SKIN_SELECT_OLD, MENUSPRITE_PLAYERSET },
	{ MENUPAGE_OPTIONS, MENUSPRITE_PLAYERSET },
};

static void
FindSpriteOfPageBefore(CMenuManager *menuManager, eMenuSprites &previousSprite)
{
	for (const tSpriteOfPage &row : aSpritesOfPages) {
		if (row.page == menuManager->m_nPrevScreen) {
			previousSprite = row.sprite;
			return;
		}
	}

#ifdef CUSTOM_FRONTEND_OPTIONS
	CCustomScreenLayout *custom = aScreens[menuManager->m_nPrevScreen].layout;
	if (custom) {
		previousSprite = custom->sprite;
		return;
	}
	if (!custom)
#endif
		previousSprite = MENUSPRITE_MAINMENU;
}

static void
DrawPageBefore(CMenuManager *menuManager, eMenuSprites &previousSprite)
{
	if (menuManager->m_nPrevScreen == menuManager->m_nCurrScreen)
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(0, 0, 0, 255 - menuManager->m_nMenuFadeAlpha));
	else
		menuManager->m_aMenuSprites[previousSprite].Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(255, 255, 255, 255 - menuManager->m_nMenuFadeAlpha));
}

static void
FindSpriteOfThisPage(CMenuManager *menuManager, eMenuSprites &currentSprite, eMenuSprites &previousSprite)
{
	switch (menuManager->m_nCurrScreen) {
		case MENUPAGE_STATS:
		case MENUPAGE_START_MENU:
		case MENUPAGE_PAUSE_MENU:
			currentSprite = MENUSPRITE_MAINMENU;
			break;
		case MENUPAGE_NEW_GAME:
		case MENUPAGE_CHOOSE_LOAD_SLOT:
		case MENUPAGE_CHOOSE_DELETE_SLOT:
		case MENUPAGE_NEW_GAME_RELOAD:
		case MENUPAGE_LOAD_SLOT_CONFIRM:
		case MENUPAGE_DELETE_SLOT_CONFIRM:
		case MENUPAGE_EXIT:
			currentSprite = MENUSPRITE_SINGLEPLAYER;
			break;
		case MENUPAGE_MULTIPLAYER_MAIN:
			currentSprite = MENUSPRITE_MULTIPLAYER;
			break;
		case MENUPAGE_MULTIPLAYER_MAP:
		case MENUPAGE_MULTIPLAYER_FIND_GAME:
		case MENUPAGE_SKIN_SELECT:
		case MENUPAGE_KEYBOARD_CONTROLS:
		case MENUPAGE_MOUSE_CONTROLS:
			currentSprite = MENUSPRITE_FINDGAME;
			break;
		case MENUPAGE_MULTIPLAYER_CONNECTION:
		case MENUPAGE_MULTIPLAYER_MODE:
			currentSprite = MENUSPRITE_CONNECTION;
			break;
		case MENUPAGE_MULTIPLAYER_CREATE:
			currentSprite = MENUSPRITE_HOSTGAME;
			break;
		case MENUPAGE_SKIN_SELECT_OLD:
		case MENUPAGE_OPTIONS:
			currentSprite = MENUSPRITE_PLAYERSET;
			break;
#ifdef CUSTOM_FRONTEND_OPTIONS
		default:
			CCustomScreenLayout *custom = aScreens[menuManager->m_nCurrScreen].layout;
			if (custom) {
				previousSprite = custom->sprite;
			}
			break;
#endif
	}
}

void
CMenuManager::DrawFrontEndNormal()
{
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);

	LoadSplash(nil);
	
	eMenuSprites previousSprite;
	if (m_nMenuFadeAlpha < 255) {
		FindSpriteOfPageBefore(this, previousSprite);
		DrawPageBefore(this, previousSprite);
	}

	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);

	eMenuSprites currentSprite = MENUSPRITE_MAINMENU; // actually uninitialized
	FindSpriteOfThisPage(this, currentSprite, previousSprite);

	DrawCurrentPage(this, currentSprite);

#ifdef RED_DELETE_BACKGROUND
	DrawRedOnDeletePages(this);
#endif

	// GTA LOGO
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	if (m_nCurrScreen == MENUPAGE_START_MENU || m_nCurrScreen == MENUPAGE_PAUSE_MENU) {
		if (IsTamedGame())
			m_aMenuSprites[MENUSPRITE_GTA3LOGO].Draw(CRect(MENU_X_LEFT_ALIGNED(205.0f), MENU_Y(70.0f), MENU_X_LEFT_ALIGNED(435.0f), MENU_Y(180.0f)), CRGBA(255, 255, 255, FadeIn(255)));
		else
			m_aMenuSprites[MENUSPRITE_GTALOGO].Draw(CRect(MENU_X_LEFT_ALIGNED(225.0f), MENU_Y(40.0f), MENU_X_LEFT_ALIGNED(415.0f), MENU_Y(210.0f)), CRGBA(255, 255, 255, FadeIn(255)));
	}

	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	DrawCurrentScreen(this);

	CFont::DrawFonts();

	// Draw mouse
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	if (m_bShowMouse) {
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

		CRect mouse(0.0f, 0.0f, MENU_X(75.0f), MENU_Y(75.0f));
		CRect shad(MENU_X(10.0f), MENU_Y(3.0f), MENU_X(85.0f), MENU_Y(78.0f));

		DrawMouseCursor(this, mouse, shad);
	}
}
#endif

#endif
