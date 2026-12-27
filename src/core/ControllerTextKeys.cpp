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
#include "ControllerTextKeys.h"

#ifdef GTA_PC_CONTROLS
static void
AddComma(wchar *&text)
{
	uint16 pos1 = CMessages::GetWideStringLength(text);
	text[pos1 + 0] = ',';
	text[pos1 + 1] = ' ';
	text[pos1 + 2] = '\0';

	uint16 pos2 = CMessages::GetWideStringLength(text);
}

static void
AddSeparator(uint16 leight, int32 nums, wchar *&text, int32 &sets)
{
	if (++sets < nums)
	{
		if (sets == nums - 1)
		{
			// if last - text += ' or ';
			uint16 pos1 = CMessages::GetWideStringLength(text);
			text[pos1] = ' ';

			CMessages::WideStringCopy(&text[pos1 + 1],
				TheText.Get("FEC_ORR"),	// "or"
				leight - (pos1 + 1));
			
			uint16 pos2 = CMessages::GetWideStringLength(text);
			text[pos2 + 0] = ' ';
			text[pos2 + 1] = '\0';
		}
		else
		{
			// text += ', ';
			AddComma(text);
		}
	}
}

void
AppendKeysOfAction(CControllerConfigManager *self, uint16 action, wchar *text, uint16 leight)
{
	int32 nums = self->GetNumOfSettingsForAction((e_ControllerAction)action);

	int32 sets = 0;

	for (int32 i = SETORDER_1; i < MAX_SETORDERS; i++)
	{
		wchar *textorder = ControlsManager.GetControllerSettingTextWithOrderNumber((e_ControllerAction)action, (eContSetOrder)i);
		if (textorder != NULL)
		{
			uint16 len = CMessages::GetWideStringLength(text);
			CMessages::WideStringCopy(&text[len], textorder, leight - len);

			AddSeparator(leight, nums, text, sets);
		}
	}
}
#endif
