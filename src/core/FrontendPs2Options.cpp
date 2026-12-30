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

extern CMenuPage *pActiveMenuPage;

static void
GoUpOnPage(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
			break;

		case PAGESTATE_HIGHLIGHTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoUpMenuOnPage();

			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);
			break;
		}

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
			{
				pActiveMenuPage->GoUp();

				PlaySoundOnSavePages();
			}

			break;
		}
	}
}

void
CMenuManager::ProcessDPadUpJustDown(void)
{
	if ( m_bInSaveZone )
	{
		if ( pActiveMenuPage )
		{
			pActiveMenuPage->GoUp();

			PlaySoundInSaveZone();
		}
	}
	else
	{
		GoUpOnPage(this);
	}
}

static void
GoDownOnPage(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
			break;

		case PAGESTATE_HIGHLIGHTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoDownMenuOnPage();

			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_NAVIGATION, 0);

			break;
		}

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
			{
				pActiveMenuPage->GoDown();

				PlaySoundOnSavePages();
			}
			break;
		}
	}
}

void
CMenuManager::ProcessDPadDownJustDown(void)
{
	if ( m_bInSaveZone )
	{
		if ( pActiveMenuPage )
		{
			pActiveMenuPage->GoDown();

			PlaySoundInSaveZone();
		}
	}
	else
	{
		GoDownOnPage(this);
	}
}

#endif
