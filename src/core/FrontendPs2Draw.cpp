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

#define CRect_SZ(x, y, w, h) CRect(x, y, x+w, y+h)
#ifdef GTA_PC
#define MENU_WIDTH  SCREEN_SCALE_X(float(DEFAULT_SCREEN_WIDTH))
#define MENU_HEIGHT SCREEN_SCALE_Y(float(DEFAULT_SCREEN_HEIGHT))
#else
#define MENU_WIDTH  SCREEN_WIDTH
#define MENU_HEIGHT SCREEN_HEIGHT
#endif
#define MENU_SLIDE_X 700.0f
#define MENU_SLIDE_Y 500.0f
#define Y_NTSC_TO_DEFAULT(x) (float(x)*(float(DEFAULT_SCREEN_HEIGHT)/float(SCREEN_HEIGHT_NTSC)))
#define X(x) SCREEN_SCALE_X(x)
#define Y(x) SCREEN_SCALE_Y(Y_NTSC_TO_DEFAULT(x))
#ifdef GTA_PC
#define CENTER_X(x) (float(SCREEN_WIDTH)/2-(float(x)/2))
#define FR(x) (CENTER_X(MENU_WIDTH) + MENU_WIDTH - SCREEN_SCALE_X((x)))
#else
#define CENTER_X(x) 0.0f
#define FR(x) SCREEN_SCALE_FROM_RIGHT(x)
#endif

extern float BUTTONTAB_TEXT_SIZE_X;
extern float BUTTONTAB_TEXT_SIZE_Y;
extern float PANEL_TEXT_SIZE_X;
extern float PANEL_TEXT_SIZE_Y;
extern CRGBA BACKGROUND_SPLASH_COLOR;
extern CRGBA MENU_SELECTED_COLOR;
extern CRGBA rgbaATC;
extern float BUTTONTAB_TEXT_X_SCALES[NUM_PAGES];
extern float PANEL_TEXT_X_SCALES[NUM_PAGES];
extern CMenuPage *pActiveMenuPage;
extern CMenuPage *pMenuSave;
extern CMenuPage MenuPage_Stats;
extern CMenuPage MenuPage_Briefs;
extern CMenuPage MenuPage_Controls;
extern CMenuPageAnyMove MenuPage_Audio;
extern CMenuPage MenuPage_Display;
extern CMenuPage MenuPage_Language;

static void
MoveMenuIn(CMenuManager *menu, float slide)
{
	switch ( menu->m_nSlidingDir )
	{
		case CMenuManager::SLIDE_TO_RIGHT:  menu->m_position.x =   slide * X(MENU_SLIDE_X);  break;
		case CMenuManager::SLIDE_TO_TOP:    menu->m_position.y = -(slide * Y(MENU_SLIDE_Y)); break;
		case CMenuManager::SLIDE_TO_LEFT:   menu->m_position.x = -(slide * X(MENU_SLIDE_X)); break;
		case CMenuManager::SLIDE_TO_BOTTOM: menu->m_position.y =   slide * Y(MENU_SLIDE_Y);  break;
		default:              menu->m_position.y =   slide * Y(MENU_SLIDE_Y);  break;
	}
}

void
SlideIn(CMenuManager *menu)
{
	if ( menu->m_nStartPauseTimer != 0 && menu->m_nStartPauseTimer >= CTimer::GetTimeInMillisecondsPauseMode() )
	{
		float slide = float(menu->m_nStartPauseTimer - CTimer::GetTimeInMillisecondsPauseMode()) / 800.0f;
		float alpha = 1.0f;

		if ((menu->m_nStartPauseTimer - CTimer::GetTimeInMillisecondsPauseMode()) <= 1600)
			alpha = float(menu->m_nStartPauseTimer - CTimer::GetTimeInMillisecondsPauseMode()) / 400.0f;

		menu->m_someAlpha = 255 - Clamp(alpha, 0.0f, 1.0f) * 255.0f;

		MoveMenuIn(menu, slide);
	}
}

void
SlideOut(CMenuManager *menu)
{
	if ( menu->m_nEndPauseTimer != 0 && menu->m_nEndPauseTimer >= CTimer::GetTimeInMillisecondsPauseMode() )
	{
		float slide = float(menu->m_nEndPauseTimer - CTimer::GetTimeInMillisecondsPauseMode()) / 800.0f;
		float alpha = float((int32)(menu->m_nEndPauseTimer - CTimer::GetTimeInMillisecondsPauseMode()) + -266) / 533.0f;

		menu->m_someAlpha = Clamp(alpha, 0.0f, 1.0f) * 255.0f;

		switch ( menu->m_nSlidingDir )
		{
			case CMenuManager::SLIDE_TO_TOP:    menu->m_position.y =   (1.0f - slide) * Y(MENU_SLIDE_Y);  break;
			case CMenuManager::SLIDE_TO_RIGHT:  menu->m_position.x =   (1.0f - slide) * X(MENU_SLIDE_X);  break;
			case CMenuManager::SLIDE_TO_LEFT:   menu->m_position.x =   (1.0f - slide) * X(MENU_SLIDE_X);  break;
			case CMenuManager::SLIDE_TO_BOTTOM: menu->m_position.y = -((1.0f - slide) * Y(MENU_SLIDE_Y)); break;
			default:              menu->m_position.y = -((1.0f - slide) * Y(MENU_SLIDE_Y)); break;
		}
	}
}

void
DrawSplash(void)
{
	/* Draw splash */
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	CSprite2d *splash = LoadSplash(nil);
	if(splash)
		splash->Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), BACKGROUND_SPLASH_COLOR);
	else
		// doesn't exist!!
		CHud::Sprites[19].Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), BACKGROUND_SPLASH_COLOR);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERMIPNEAREST);
}

void
DrawMainPanel(CMenuManager *menu)
{
	/* Draw main panel */
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	CRGBA panelColor(255, 255, 255, menu->m_someAlpha);
	menu->m_sprites[FE2_MAINPANEL_UL].Draw(
		CRect(menu->m_position.x, menu->m_position.y, menu->m_position.x+MENU_WIDTH/2.0f, menu->m_position.y+MENU_HEIGHT/2.0f),
		panelColor);
	menu->m_sprites[FE2_MAINPANEL_UR].Draw(
		CRect(menu->m_position.x+MENU_WIDTH/2.0f, menu->m_position.y, menu->m_position.x+MENU_WIDTH, menu->m_position.y+MENU_HEIGHT/2.0f),
		panelColor);
	menu->m_sprites[FE2_MAINPANEL_DL].Draw(
		CRect(menu->m_position.x, menu->m_position.y+MENU_HEIGHT/2.0f, menu->m_position.x+MENU_WIDTH/2.0f, menu->m_position.y+MENU_HEIGHT),
		panelColor);
	menu->m_sprites[FE2_MAINPANEL_DR].Draw(
		CRect(menu->m_position.x+MENU_WIDTH/2.0f, menu->m_position.y+MENU_HEIGHT/2.0f, menu->m_position.x+MENU_WIDTH, menu->m_position.y+MENU_HEIGHT),
		panelColor);
}

void
DrawOverwrittenTabs(CMenuManager *menu)
{
	/* Overwrite tab buttons if entered page */
	bool bOverwriteTab = false;

	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
			bOverwriteTab = true;
			break;
	}

	if( bOverwriteTab )
	{
		CRGBA shadow(41, 101, 102, menu->m_someAlpha);
		CRGBA green(40, 48, 57, menu->m_someAlpha);
		CSprite2d::DrawRect(
			CRect_SZ(menu->m_position.x+X(82.0f), menu->m_position.y+Y(408.0f), X(476.0f), Y(18.0f)),
			shadow);
		CSprite2d::DrawRect(
			CRect_SZ(menu->m_position.x+X(82.0f), menu->m_position.y+Y(408.0f), X(476.0f), Y(5.0f)),
			green);
	}
}

void
DrawPanelShadows(CMenuManager *menu)
{
	/* Shadow of panel on top of tab buttons */
	CRGBA panelShadow(96, 96, 96, menu->m_someAlpha*0.375f);
	CSprite2d::DrawRect(CRect_SZ(menu->m_position.x+X(87.0f), menu->m_position.y+Y(408.0f), X(464.0f), Y(3.0f)), panelShadow);
	/* Draw second shadow - seems unused */
	if ( menu->m_nChangePageTimer != 0 && CTimer::GetTimeInMillisecondsPauseMode() < menu->m_nChangePageTimer )
	{
		float posX = 0.0f;
		switch(menu->field_18)
		{
		case PAGE_STATS: posX = 88.0f; break;
		case PAGE_LOAD: posX = 286.0f; break;	// actually controls
		case PAGE_BRIEFS: posX = 154.0f; break;	// actually load
		case PAGE_CONTROLS: posX = 220.0f; break;	// actually briefs
		case PAGE_AUDIO: posX = 352.0f; break;
		case PAGE_DISPLAY: posX = 418.0f; break;
		case PAGE_LANGUAGE: posX = 484.0f; break;
		}
		CSprite2d::DrawRect(CRect_SZ(menu->m_position.x+X(posX), menu->m_position.y+Y(411.0f), X(65.0f), Y(3.0f)), panelShadow);
	}
}

void
DrawActiveTab(CMenuManager *menu)
{
	/* Active tab */
	float posX = 0.0f;
	switch(menu->m_currentPage)
	{
	case PAGE_STATS: posX = 88.0f; break;
	case PAGE_LOAD: posX = 154.0f; break;
	case PAGE_BRIEFS: posX = 220.0f; break;
	case PAGE_CONTROLS: posX = 286.0f; break;
	case PAGE_AUDIO: posX = 352.0f; break;
	case PAGE_DISPLAY: posX = 418.0f; break;
	case PAGE_LANGUAGE: posX = 484.0f; break;
	}
	// PAL has 465 for 407 here - and actually 406 seems right
	menu->m_sprites[FE2_TABACTIVE].Draw(CRect_SZ(menu->m_position.x+X(posX), menu->m_position.y+Y(407.0f)/*YF(465.0f)*/, X(128.0f), Y(32.0f)), CRGBA(255, 255, 255, menu->m_someAlpha));
}

void
DrawPageTitle(CMenuManager *menu)
{
	/* Draw page title */
	float posX = menu->m_position.x + X(592.0f);
	float posY = menu->m_position.y + Y(376.0f);
	CRGBA fontCol1(255, 193, 71, menu->m_someAlpha);
	CRGBA fontCol2(0, 0, 0, menu->m_someAlpha);
	CFont::SetFontStyle(FONT_HEADING);
	CFont::SetBackgroundOff();
	CFont::SetScale(X(PANEL_TEXT_SIZE_X), Y(PANEL_TEXT_SIZE_Y));
	CFont::SetPropOn();
	CFont::SetCentreOff();
	CFont::SetJustifyOn();
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetRightJustifyOn();
	CFont::SetBackGroundOnlyTextOn();
	CFont::SetWrapx(FR(40.0f)); // 600.0f
	const char *key = nil;
	switch(menu->m_currentPage)
	{
	case PAGE_STATS:    key = "FEP_STA"; break;
	case PAGE_LOAD:     key = "FEP_SAV"; break;
	case PAGE_BRIEFS:   key = "FEP_BRI"; break;
	case PAGE_CONTROLS: key = "FEP_CON"; break;
	case PAGE_AUDIO:    key = "FEP_AUD"; break;
	case PAGE_DISPLAY:  key = "FEP_DIS"; break;
	case PAGE_LANGUAGE: key = "FEP_LAN"; break;
	}
	CFont::SetScale(X(PANEL_TEXT_SIZE_X*PANEL_TEXT_X_SCALES[menu->m_currentPage]), Y(PANEL_TEXT_SIZE_Y));
	CFont::SetColor(fontCol1);
	CFont::PrintString(posX, posY, TheText.Get(key));
	CFont::SetColor(fontCol2);
	CFont::PrintString(posX-X(1.0f), posY-Y(1.0f), TheText.Get(key));
	CFont::DrawFonts();
}

static void
DrawButtonsOfPage(CMenuManager *menu)
{
	CFont::PrintString(menu->m_position.x+X(52.0f), menu->m_position.y+Y(360.0f), TheText.Get("FEDS_SE"));
	CFont::PrintString(menu->m_position.x+X(52.0f), menu->m_position.y+Y(372.0f), TheText.Get("FEDS_BA"));
	CFont::PrintString(menu->m_position.x+X(52.0f), menu->m_position.y+Y(384.0f), TheText.Get("FEDS_ST"));

	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
			CFont::PrintString(menu->m_position.x+X(242.0f), menu->m_position.y+Y(372.0f), TheText.Get("FEDS_AM")); // <>-CHANGE MENU
			break;

		case PAGESTATE_HIGHLIGHTED:
		case PAGESTATE_SELECTED:
		{
			CFont::PrintString(menu->m_position.x+X(242.0f), menu->m_position.y+Y(360.0f+3.5f), TheText.Get("FEA_UP")); // ;
			CFont::PrintString(menu->m_position.x+X(242.0f), menu->m_position.y+Y(384.0f-3.5f), TheText.Get("FEA_DO")); // =
			CFont::PrintString(menu->m_position.x+X(242.0f-10.0f), menu->m_position.y+Y(372.0f), TheText.Get("FEA_LE")); // <
			CFont::PrintString(menu->m_position.x+X(242.0f+11.0f), menu->m_position.y+Y(372.0f), TheText.Get("FEA_RI")); // >
			CFont::PrintString(menu->m_position.x+X(242.0f+20.0f), menu->m_position.y+Y(372.0f), TheText.Get("FEDSAS3")); // - CHANGE SELECTION

			break;
		}
	}
}

void
DrawControllerButtons(CMenuManager *menu)
{
	/* Draw controller buttons */
	CFont::SetFontStyle(FONT_BANK);
	CFont::SetBackgroundOff();
	CFont::SetScale(X(0.35f), Y(0.64f));
	CFont::SetPropOn();
	CFont::SetCentreOff();
	CFont::SetJustifyOn();
	CFont::SetRightJustifyOff();
	CFont::SetBackGroundOnlyTextOn();
	CFont::SetWrapx(FR(40.0f)); // 600.0f
	CFont::SetColor(CRGBA(16, 16, 16, menu->m_someAlpha));
	switch(menu->m_currentPage)
	{
		case PAGE_STATS:
			CFont::PrintString(menu->m_position.x+X(52.0f), menu->m_position.y+Y(360.0f), TheText.Get("FEDS_ST"));
			CFont::PrintString(menu->m_position.x+X(52.0f), menu->m_position.y+Y(372.0f), TheText.Get("FEDS_AM"));
			CFont::PrintString(menu->m_position.x+X(242.0f), menu->m_position.y+Y(360.0f), TheText.Get("FEDSSC1"));
			CFont::PrintString(menu->m_position.x+X(242.0f), menu->m_position.y+Y(372.0f), TheText.Get("FEDSSC2"));
			break;

		case PAGE_BRIEFS:
			CFont::PrintString(menu->m_position.x+X(52.0f), menu->m_position.y+Y(360.0f), TheText.Get("FEDS_ST"));
			CFont::PrintString(menu->m_position.x+X(52.0f), menu->m_position.y+Y(372.0f), TheText.Get("FEDS_AM"));
			break;

		case PAGE_LOAD:
		case PAGE_CONTROLS:
		case PAGE_AUDIO:
		case PAGE_DISPLAY:
		case PAGE_LANGUAGE:
		{
			DrawButtonsOfPage(menu);

			break;
		}
	}

	CFont::DrawFonts();
}

static void
DrawAllTabTexts(CMenuManager *menu)
{
	CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_STATS]), Y(BUTTONTAB_TEXT_SIZE_Y));
	CFont::PrintString(menu->m_position.x+X(92.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_STA"));
	CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_LOAD]), Y(BUTTONTAB_TEXT_SIZE_Y));
	CFont::PrintString(menu->m_position.x+X(158.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_SAV"));
	CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_BRIEFS]), Y(BUTTONTAB_TEXT_SIZE_Y));
	CFont::PrintString(menu->m_position.x+X(224.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_BRI"));
	CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_CONTROLS]), Y(BUTTONTAB_TEXT_SIZE_Y));
	CFont::PrintString(menu->m_position.x+X(290.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_CON"));
	CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_AUDIO]), Y(BUTTONTAB_TEXT_SIZE_Y));
	CFont::PrintString(menu->m_position.x+X(356.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_AUD"));
	CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_DISPLAY]), Y(BUTTONTAB_TEXT_SIZE_Y));
	CFont::PrintString(menu->m_position.x+X(422.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_DIS"));
	CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_LANGUAGE]), Y(BUTTONTAB_TEXT_SIZE_Y));
	CFont::PrintString(menu->m_position.x+X(488.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_LAN"));
}

static void
DrawCurrentTabText(CMenuManager *menu)
{
	switch(menu->m_currentPage)
	{
	// PAL has 466 for 408...probably rounded?
	case PAGE_STATS:
		CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_STATS]), Y(BUTTONTAB_TEXT_SIZE_Y));
		CFont::PrintString(menu->m_position.x+X(92.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_STA"));
		break;
	case PAGE_LOAD:
		CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_LOAD]), Y(BUTTONTAB_TEXT_SIZE_Y));
		CFont::PrintString(menu->m_position.x+X(158.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_SAV"));
		break;
	case PAGE_BRIEFS:
		CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_BRIEFS]), Y(BUTTONTAB_TEXT_SIZE_Y));
		CFont::PrintString(menu->m_position.x+X(224.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_BRI"));
		break;
	case PAGE_CONTROLS:
		CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_CONTROLS]), Y(BUTTONTAB_TEXT_SIZE_Y));
		CFont::PrintString(menu->m_position.x+X(290.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_CON"));
		break;
	case PAGE_AUDIO:
		CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_AUDIO]), Y(BUTTONTAB_TEXT_SIZE_Y));
		CFont::PrintString(menu->m_position.x+X(356.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_AUD"));
		break;
	case PAGE_DISPLAY:
		CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_DISPLAY]), Y(BUTTONTAB_TEXT_SIZE_Y));
		CFont::PrintString(menu->m_position.x+X(422.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_DIS"));
		break;
	case PAGE_LANGUAGE:
		CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X*BUTTONTAB_TEXT_X_SCALES[PAGE_LANGUAGE]), Y(BUTTONTAB_TEXT_SIZE_Y));
		CFont::PrintString(menu->m_position.x+X(488.0f), menu->m_position.y+Y(408.0f), TheText.Get("FEB_LAN"));
		break;
	}
}

void
DrawTabTexts(CMenuManager *menu)
{
	/* Draw tab button texts */
	CFont::SetFontStyle(FONT_BANK);
	CFont::SetBackgroundOff();
	CFont::SetScale(X(BUTTONTAB_TEXT_SIZE_X), Y(BUTTONTAB_TEXT_SIZE_Y));
	CFont::SetPropOn();
	CFont::SetCentreOn();
	CFont::SetRightJustifyOff();
	CFont::SetBackGroundOnlyTextOn();
	CFont::SetWrapx(FR(40.0f)); // 600.0f

	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		{
			CFont::SetColor(CRGBA(16, 16, 16, menu->m_someAlpha));
			DrawAllTabTexts(menu);

			break;
		}

		case PAGESTATE_HIGHLIGHTED:
		case PAGESTATE_SELECTED:
		{
			CFont::SetColor(CRGBA(16, 16, 16, menu->m_someAlpha));
			DrawCurrentTabText(menu);

			break;
		}
	}

	CFont::DrawFonts();
}

void
ChooseActivePage(CMenuManager *menu)
{
	pActiveMenuPage = nil;
	switch(menu->m_currentPage)
	{
		case PAGE_STATS:	pActiveMenuPage = &MenuPage_Stats; break;
		case PAGE_LOAD:	    pActiveMenuPage = pMenuSave; break;
		case PAGE_BRIEFS:	pActiveMenuPage = &MenuPage_Briefs; break;
		case PAGE_CONTROLS:	pActiveMenuPage = &MenuPage_Controls; break;
		case PAGE_AUDIO:	pActiveMenuPage = &MenuPage_Audio; break;
		case PAGE_DISPLAY:	pActiveMenuPage = &MenuPage_Display; break;
		case PAGE_LANGUAGE:	pActiveMenuPage = &MenuPage_Language; break;
	}
}

void
DrawActivePage(CMenuManager *menu)
{
	if(pActiveMenuPage)
	{
		pActiveMenuPage->SetAlpha(menu->m_fade);

		switch ( menu->m_pageState )
		{
			case PAGESTATE_NORMAL:
				pActiveMenuPage->DrawNormal(menu->m_position.x, menu->m_position.y);
				break;

			case PAGESTATE_HIGHLIGHTED:
				pActiveMenuPage->DrawHighlighted(CRGBA(rgbaATC.r, rgbaATC.g, rgbaATC.b, menu->m_fade), menu->m_position.x, menu->m_position.y);
				break;

			case PAGESTATE_SELECTED:
				pActiveMenuPage->Draw(CRGBA(rgbaATC.r, rgbaATC.g, rgbaATC.b, menu->m_fade), CRGBA(MENU_SELECTED_COLOR.r, MENU_SELECTED_COLOR.g, MENU_SELECTED_COLOR.b, menu->m_fade), menu->m_position.x, menu->m_position.y);
				break;
		}
	}
}

void
SetWrapWhileClosing(CMenuManager *menu)
{
	if ( menu->m_nEndPauseTimer != 0 )
	{
		switch ( menu->m_currentPage )
		{
			case PAGE_LOAD:
			case PAGE_BRIEFS:
			case PAGE_CONTROLS:
				break;

			default:
				//CFont::SetWrapx(X(1200.0f)); // -560 ?
				CFont::SetWrapx(FR(-560.0f)); // -560 ?
				break;
		}
	}
}

void
DrawIconBackdrop(CMenuManager *menu)
{
	/* Draw icon backdrop */
	CRGBA iconColor(255, 255, 255, menu->m_fade*0.75f);
	float iconX = 48.0f;
	float iconY = 54.0f;
	float iconWidth = 540.0f;
	float iconHeight = 296.0f;
	int32 sprite = FE_ICONBRIEF;

#ifdef PS2_MENU_USEALLPAGEICONS
	switch(menu->m_currentPage)
	{
	case PAGE_STATS:
		sprite = FE_ICONSTATS;
		break;
	case PAGE_LOAD:
		sprite = FE_ICONSAVE;
		break;
	case PAGE_CONTROLS:
		sprite = FE_ICONCONTROLS;
		break;
	case PAGE_BRIEFS:
		sprite = FE_ICONBRIEF;
		break;
	case PAGE_AUDIO:
		sprite = FE_ICONAUDIO;
		break;
	case PAGE_DISPLAY:
		sprite = FE_ICONDISPLAY;
		break;
	case PAGE_LANGUAGE:
		sprite = FE_ICONLANGUAGE;
		break;
	}
#else
	switch(menu->m_currentPage)
	{
	case PAGE_STATS:
	case PAGE_LOAD:
	case PAGE_CONTROLS:
#ifdef GTA_PS2
		sprite = FE_ICONSTATS;	// PS2 has the same texture for stats and brief
#else
		sprite = FE_ICONBRIEF;
#endif
		break;
	case PAGE_BRIEFS:
		sprite = FE_ICONBRIEF;
		break;
	case PAGE_AUDIO:
		sprite = FE_ICONAUDIO;
		break;
	case PAGE_DISPLAY:
		sprite = FE_ICONDISPLAY;
		break;
	case PAGE_LANGUAGE:
		sprite = FE_ICONLANGUAGE;
		break;
	}
#endif
	menu->m_sprites[sprite].Draw(
		CRect_SZ(menu->m_position.x+X(iconX), menu->m_position.y+Y(iconY), X(iconWidth), Y(iconHeight)),
		iconColor);
}

#endif
