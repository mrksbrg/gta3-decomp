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
		{
			return TheText.Get("FEC_IRT"); // "INS"
			break;
		}

		case rsDEL:
		{
			return TheText.Get("FEC_DLL"); // "DEL"
			break;
		}

		case rsHOME:
		{
			return TheText.Get("FEC_HME"); // "HOME"
			break;
		}

		case rsEND:
		{
			return TheText.Get("FEC_END"); // "END"
			break;
		}

		case rsPGUP:
		{
			return TheText.Get("FEC_PGU"); // "PGUP"
			break;
		}

		case rsPGDN:
		{
			return TheText.Get("FEC_PGD"); // "PGDN"
			break;
		}

		case rsUP:
		{
			return TheText.Get("FEC_UPA"); // "UP"
			break;
		}

		case rsDOWN:
		{
			return TheText.Get("FEC_DWA"); // "DOWN"
			break;
		}

		case rsLEFT:
		{
			return TheText.Get("FEC_LFA"); // "LEFT"
			break;
		}

		case rsRIGHT:
		{
			return TheText.Get("FEC_RFA"); // "RIGHT"
			break;
		}

		case rsDIVIDE:
		{
			return TheText.Get("FEC_FWS"); // "NUM /"
			break;
		}

		case rsTIMES:
		{
			return TheText.Get("FEC_STR"); // "NUM STAR"
			break;
		}

		case rsPLUS:
		{
			return TheText.Get("FEC_PLS"); // "NUM +"
			break;
		}

		case rsMINUS:
		{
			return TheText.Get("FEC_MIN"); // "NUM -"
			break;
		}

		case rsPADDEL:
		{
			return TheText.Get("FEC_DOT"); // "NUM ."
			break;
		}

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
		{
			return TheText.Get("FEC_NLK"); // "NUMLOCK"
			break;
		}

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
		{
			return TheText.Get("FEC_ETR"); // "ENT"
			break;
		}

		case rsSCROLL:
		{
			return TheText.Get("FEC_SLK"); // "SCROLL LOCK"
			break;
		}

		case rsPAUSE:
		{
			return TheText.Get("FEC_PSB"); // "BREAK"
			break;
		}

		case rsBACKSP:
		{
			return TheText.Get("FEC_BSP"); // "BSPACE"
			break;
		}

		case rsTAB:
		{
			return TheText.Get("FEC_TAB"); // "TAB"
			break;
		}

		case rsCAPSLK:
		{
			return TheText.Get("FEC_CLK"); // "CAPSLOCK"
			break;
		}

		case rsENTER:
		{
			return TheText.Get("FEC_RTN"); // "RET"
			break;
		}

		case rsLSHIFT:
		{
			return TheText.Get("FEC_LSF"); // "LSHIFT"
			break;
		}

		case rsRSHIFT:
		{
			return TheText.Get("FEC_RSF"); // "RSHIFT"
			break;
		}

		case rsLCTRL:
		{
			return TheText.Get("FEC_LCT"); // "LCTRL"
			break;
		}

		case rsRCTRL:
		{
			return TheText.Get("FEC_RCT"); // "RCTRL"
			break;
		}

		case rsLALT:
		{
			return TheText.Get("FEC_LAL"); // "LALT"
			break;
		}

		case rsRALT:
		{
			return TheText.Get("FEC_RAL"); // "RALT"
			break;
		}

		case rsLWIN:
		{
			return TheText.Get("FEC_LWD"); // "LWIN"
			break;
		}

		case rsRWIN:
		{
			return TheText.Get("FEC_RWD"); // "RWIN"
			break;
		}

		case rsAPPS:
		{
			return TheText.Get("FEC_WRC"); // "WINCLICK"
			break;
		}

		case rsSHIFT:
		{
			return TheText.Get("FEC_SFT"); // "SHIFT"
			break;
		}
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
