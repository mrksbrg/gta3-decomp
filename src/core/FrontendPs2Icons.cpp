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
#include "ValueTable.h"

#define CRect_SZ(x, y, w, h) CRect(x, y, x+w, y+h)
#define Y_NTSC_TO_DEFAULT(x) (float(x)*(float(DEFAULT_SCREEN_HEIGHT)/float(SCREEN_HEIGHT_NTSC)))
#define X(x) SCREEN_SCALE_X(x)
#define Y(x) SCREEN_SCALE_Y(Y_NTSC_TO_DEFAULT(x))

#ifdef PS2_MENU_USEALLPAGEICONS
static const ValueRow<int32, int32> IconsOfAllPages[] = {
	{ PAGE_STATS, FE_ICONSTATS },
	{ PAGE_LOAD, FE_ICONSAVE },
	{ PAGE_CONTROLS, FE_ICONCONTROLS },
	{ PAGE_BRIEFS, FE_ICONBRIEF },
	{ PAGE_AUDIO, FE_ICONAUDIO },
	{ PAGE_DISPLAY, FE_ICONDISPLAY },
	{ PAGE_LANGUAGE, FE_ICONLANGUAGE },
};
#else
static const ValueRow<int32, int32> IconsOfPages[] = {
#ifdef GTA_PS2
	{ PAGE_STATS, FE_ICONSTATS },	// PS2 has the same texture for stats and brief
	{ PAGE_LOAD, FE_ICONSTATS },
	{ PAGE_CONTROLS, FE_ICONSTATS },
#else
	{ PAGE_STATS, FE_ICONBRIEF },
	{ PAGE_LOAD, FE_ICONBRIEF },
	{ PAGE_CONTROLS, FE_ICONBRIEF },
#endif
	{ PAGE_BRIEFS, FE_ICONBRIEF },
	{ PAGE_AUDIO, FE_ICONAUDIO },
	{ PAGE_DISPLAY, FE_ICONDISPLAY },
	{ PAGE_LANGUAGE, FE_ICONLANGUAGE },
};
#endif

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
	sprite = FindValue<int32, int32>(IconsOfAllPages, menu->m_currentPage, sprite);
#else
	sprite = FindValue<int32, int32>(IconsOfPages, menu->m_currentPage, sprite);
#endif
	menu->m_sprites[sprite].Draw(
		CRect_SZ(menu->m_position.x+X(iconX), menu->m_position.y+Y(iconY), X(iconWidth), Y(iconHeight)),
		iconColor);
}

#endif
