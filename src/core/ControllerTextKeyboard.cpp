#define WITHDINPUT
#include "common.h"
#include "platform.h"
#include "crossplatform.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "FileMgr.h"
#include "Text.h"
#include "Font.h"
#include "Messages.h"
#include "Frontend.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "World.h"
#include "ModelIndices.h"
#include "Camera.h"
#include "GenericGameStorage.h"

#ifdef GTA_PC_CONTROLS
static bool
IsKeyACharacter(CControllerConfigManager *self, const e_ControllerAction &action, eControllerType type)
{
	return self->GetControllerKeyAssociatedWithAction(action, type) >= 0
		&& self->GetControllerKeyAssociatedWithAction(action, type) <= 255;
}
#endif

#ifdef GTA_PC_CONTROLS
static wchar *
GetTextOfCharacter(char c, wchar *ActionText)
{
	ActionText[0] = CFont::character_code(c);
	if (ActionText[0] == '\0')
		ActionText[0] = CFont::character_code('#');
	ActionText[1] = '\0';
	return ActionText;
}
#endif

#ifdef GTA_PC_CONTROLS
static wchar *
GetTextOfSpecialKey(CControllerConfigManager *self, e_ControllerAction action, eControllerType type, int32 key, wchar *NewStringWithNumber)
{
	switch (key)
	{
		case rsF1:
		case rsF2:
		case rsF3:
		case rsF4:
		case rsF5:
		case rsF6:
		case rsF7:
		case rsF8:
		case rsF9:
		case rsF10:
		case rsF11:
		case rsF12:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_FNC"), // "F~1~"
				self->GetControllerKeyAssociatedWithAction(action, type) - rsESC,
				-1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsINS:
			return TheText.Get("FEC_IRT"); // "INS"
		case rsDEL:
			return TheText.Get("FEC_DLL"); // "DEL"
		case rsHOME:
			return TheText.Get("FEC_HME"); // "HOME"
		case rsEND:
			return TheText.Get("FEC_END"); // "END"
		case rsPGUP:
			return TheText.Get("FEC_PGU"); // "PGUP"
		case rsPGDN:
			return TheText.Get("FEC_PGD"); // "PGDN"
		case rsUP:
			return TheText.Get("FEC_UPA"); // "UP"
		case rsDOWN:
			return TheText.Get("FEC_DWA"); // "DOWN"
		case rsLEFT:
			return TheText.Get("FEC_LFA"); // "LEFT"
		case rsRIGHT:
			return TheText.Get("FEC_RFA"); // "RIGHT"
		case rsDIVIDE:
			return TheText.Get("FEC_FWS"); // "NUM /"
		case rsTIMES:
			return TheText.Get("FEC_STR"); // "NUM STAR"
		case rsPLUS:
			return TheText.Get("FEC_PLS"); // "NUM +"
		case rsMINUS:
			return TheText.Get("FEC_MIN"); // "NUM -"
		case rsPADDEL:
			return TheText.Get("FEC_DOT"); // "NUM ."
		case rsPADEND:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				1, -1, -1, -1, -1, -1, NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADDOWN:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				2, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADPGDN:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				3, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADLEFT:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				4, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPAD5:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				5, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsNUMLOCK:
			return TheText.Get("FEC_NLK"); // "NUMLOCK"
		case rsPADRIGHT:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				6, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADHOME:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				7, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADUP:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				8, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADPGUP:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				9, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADINS:
		{
			CMessages::InsertNumberInString(TheText.Get("FEC_NMN"), // "NUM~1~"
				0, -1, -1, -1, -1, -1,
				NewStringWithNumber);
			return NewStringWithNumber;
			break;
		}

		case rsPADENTER:
			return TheText.Get("FEC_ETR"); // "ENT"
		case rsSCROLL:
			return TheText.Get("FEC_SLK"); // "SCROLL LOCK"
		case rsPAUSE:
			return TheText.Get("FEC_PSB"); // "BREAK"
		case rsBACKSP:
			return TheText.Get("FEC_BSP"); // "BSPACE"
		case rsTAB:
			return TheText.Get("FEC_TAB"); // "TAB"
		case rsCAPSLK:
			return TheText.Get("FEC_CLK"); // "CAPSLOCK"
		case rsENTER:
			return TheText.Get("FEC_RTN"); // "RET"
		case rsLSHIFT:
			return TheText.Get("FEC_LSF"); // "LSHIFT"
		case rsRSHIFT:
			return TheText.Get("FEC_RSF"); // "RSHIFT"
		case rsLCTRL:
			return TheText.Get("FEC_LCT"); // "LCTRL"
		case rsRCTRL:
			return TheText.Get("FEC_RCT"); // "RCTRL"
		case rsLALT:
			return TheText.Get("FEC_LAL"); // "LALT"
		case rsRALT:
			return TheText.Get("FEC_RAL"); // "RALT"
		case rsLWIN:
			return TheText.Get("FEC_LWD"); // "LWIN"
		case rsRWIN:
			return TheText.Get("FEC_RWD"); // "RWIN"
		case rsAPPS:
			return TheText.Get("FEC_WRC"); // "WINCLICK"
		case rsSHIFT:
			return TheText.Get("FEC_SFT"); // "SHIFT"
		default: break;
	}

	return NULL;
}
#endif

#ifdef GTA_PC_CONTROLS
wchar *CControllerConfigManager::GetControllerSettingTextKeyBoard(e_ControllerAction action, eControllerType type)
{
	static wchar ActionText[50];
	static wchar NewStringWithNumber[30];

	for (int32 i = 0; i < ARRAY_SIZE(ActionText); i++)
		ActionText[i] = '\0';

	if (GetControllerKeyAssociatedWithAction(action, type) == rsNULL)
		return NULL;

	if (IsKeyACharacter(this, action, type))
	{
		char c = GetControllerKeyAssociatedWithAction(action, type);
		if (c == ' ')
			return TheText.Get("FEC_SPC"); // "SPC"
		else
		{
			return GetTextOfCharacter(c, ActionText);
		}
	}
	else
	{
		return GetTextOfSpecialKey(this, action, type, GetControllerKeyAssociatedWithAction(action, type), NewStringWithNumber);
	}

	return NULL;
}
#endif
