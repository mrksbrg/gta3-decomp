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

#ifdef GTA_PC
#define MENU_WIDTH  SCREEN_SCALE_X(float(DEFAULT_SCREEN_WIDTH))
#else
#define MENU_WIDTH  SCREEN_WIDTH
#endif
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
extern float BUTTONTAB_TEXT_X_SCALES[NUM_PAGES];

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

#endif
