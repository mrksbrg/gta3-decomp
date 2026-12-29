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

void
GetNameOfControllerConfig(wchar *&rightText)
{
	switch (CPad::GetPad(0)->Mode) {
	case 0:
		rightText = TheText.Get("FEC_CF1");
		break;
	case 1:
		rightText = TheText.Get("FEC_CF2");
		break;
	case 2:
		rightText = TheText.Get("FEC_CF3");
		break;
	case 3:
		rightText = TheText.Get("FEC_CF4");
		break;
	}
}

void
GetNameOfSpeakers(CMenuManager *menu, wchar *&rightText)
{
	if (menu->m_nPrefsAudio3DProviderIndex == -1)
		rightText = TheText.Get("FEA_NAH");
	else {
		switch (CMenuManager::m_PrefsSpeakers) {
		case 0:
			rightText = TheText.Get("FEA_2SP");
			break;
		case 1:
			rightText = TheText.Get("FEA_EAR");
			break;
		case 2:
			rightText = TheText.Get("FEA_4SP");
			break;
		}
	}
}

void
GetTextsOfSavedGame(const int &i, wchar *&leftText, wchar *&rightText)
{
	CFont::SetRightJustifyOff();
	leftText = GetNameOfSavedGame(i - 1);

	if (Slots[i] != SLOT_EMPTY)
		rightText = GetSavedGameDateAndTime(i - 1);

	if (leftText[0] == '\0') {
		sprintf(gString, "FEM_SL%d", i);
		leftText = TheText.Get(gString);
	}
}

bool
HasText(int action, const char *name)
{
	return action != MENUACTION_LABEL && name[0] != '\0';
}

bool
IsSaveSlot(int saveSlot)
{
	return saveSlot >= SAVESLOT_1 && saveSlot <= SAVESLOT_8;
}

static void
FindNameOfMap(CMenuManager *menu, wchar *&rightText)
{
	switch (menu->m_SelectedMap) {
		case 0:
			rightText = TheText.Get("FEM_MA0");
			break;
		case 1:
			rightText = TheText.Get("FEM_MA1");
			break;
		case 2:
			rightText = TheText.Get("FEM_MA2");
			break;
		case 3:
			rightText = TheText.Get("FEM_MA3");
			break;
		case 4:
			rightText = TheText.Get("FEM_MA4");
			break;
		case 5:
			rightText = TheText.Get("FEM_MA5");
			break;
		case 6:
			rightText = TheText.Get("FEM_MA6");
			break;
		case 7:
			rightText = TheText.Get("FEM_MA7");
			break;
		default:
			break;
	}
}

static void
FindNameOfGameType(CMenuManager *menu, wchar *&rightText)
{
	switch (menu->m_SelectedGameType) {
		case 0:
			rightText = TheText.Get("FEN_TY0");
			break;
		case 1:
			rightText = TheText.Get("FEN_TY1");
			break;
		case 2:
			rightText = TheText.Get("FEN_TY2");
			break;
		case 3:
			rightText = TheText.Get("FEN_TY3");
			break;
		case 4:
			rightText = TheText.Get("FEN_TY4");
			break;
		case 5:
			rightText = TheText.Get("FEN_TY5");
			break;
		case 6:
			rightText = TheText.Get("FEN_TY6");
			break;
		case 7:
			rightText = TheText.Get("FEN_TY7");
			break;
		default:
			break;
	}
}

void
FindTextOfTargetMenu(CMenuManager *menu, int i, wchar *&rightText)
{
	switch (aScreens[menu->m_nCurrScreen].m_aEntries[i].m_TargetMenu) {
		case MENUPAGE_MULTIPLAYER_MAP:
			FindNameOfMap(menu, rightText);
			break;
		case MENUPAGE_MULTIPLAYER_MODE:
			FindNameOfGameType(menu, rightText);
			break;
		default:
			break;
	}
}

void
FindNameOfControlMethod(CMenuManager *menu, wchar *&leftText)
{
	switch (menu->m_ControlMethod) {
	case 0:
		leftText = TheText.Get("FET_SCN");
		break;
	case 1:
		leftText = TheText.Get("FET_CCN");
		break;
	}
}

#endif
