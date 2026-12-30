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
#include "FrontendPs2Sounds.h"
#include "FrontendPs2PageSounds.h"

extern CMenuPage *pActiveMenuPage;
extern bool bMemoryCardSpecialZone;

static void
OpenNextPage(CMenuManager *menu)
{
	if ( !bMemoryCardSpecialZone && !menu->m_bInSaveZone )
	{
		if ( menu->m_nChangePageTimer == 0 )
		{
			if ( ++menu->m_newPage > PAGE_LAST ) menu->m_newPage = PAGE_FIRST;

			menu->m_nPageLeftTimer   = 0;
			menu->m_nPageRightTimer  = CTimer::GetTimeInMillisecondsPauseMode() + 300;
			menu->m_nChangePageTimer = CTimer::GetTimeInMillisecondsPauseMode() + 250;
			menu->field_18 = menu->m_newPage;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NEW_PAGE, 0);
		}
	}
}

static void
GoRightOnPage(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		{
			OpenNextPage(menu);

			break;
		}

		case PAGESTATE_HIGHLIGHTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoRightMenuOnPage();

			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

			break;
		}

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
			{
				pActiveMenuPage->GoRight();

				PlaySoundOfPage(menu);
			}

			break;
		}
	}
}

void
CMenuManager::ProcessDPadRightJustDown(void)
{
	if ( m_bInSaveZone )
	{
		if ( pActiveMenuPage )
		{
			pActiveMenuPage->GoRight();

			PlaySoundInSaveZone();
		}
	}
	else
	{
		GoRightOnPage(this);
	}
}

#endif
