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
#include "FrontendPs2Held.h"

extern CMenuPage *pActiveMenuPage;

void
KeepGoingLeft(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoLeftStill();
			break;
		}
	}
}

void
KeepGoingRight(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoRightStill();
			break;
		}
	}
}

void
KeepGoingUp(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		{
			if ( menu->m_currentPage == PAGE_STATS )
			{
				if ( pActiveMenuPage )
					pActiveMenuPage->GoUpStill();
			}
			break;
		}

		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoUpStill();
			break;
		}
	}
}

void
KeepGoingDown(CMenuManager *menu)
{
	switch ( menu->m_pageState )
	{
		case PAGESTATE_NORMAL:
		{
			if ( menu->m_currentPage == PAGE_STATS )
			{
				if ( pActiveMenuPage )
					pActiveMenuPage->GoDownStill();
			}

			break;
		}
		case PAGESTATE_HIGHLIGHTED:
			break;

		case PAGESTATE_SELECTED:
		{
			if ( pActiveMenuPage )
				pActiveMenuPage->GoDownStill();
			break;
		}
	}
}

#endif
