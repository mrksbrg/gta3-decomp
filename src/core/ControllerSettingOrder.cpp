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
IsOrderUsed(const e_ControllerAction &action, int32 i, CControllerConfigManager *self)
{
	bool isexist = false;
	for (int32 j = 0; j < MAX_CONTROLLERTYPES; j++)
	{
		if (self->m_aSettings[action][j].m_ContSetOrder == i)
			isexist = true;
	}
	return isexist;
}
#endif

#ifdef GTA_PC_CONTROLS
struct COrderOfSetting
{
	e_ControllerAction action;
	int32 k;
	int32 setorder;
};

static void
ChooseNextSetting(CControllerConfigManager *self, const COrderOfSetting &setting, bool &init, int32 &conttype)
{
	if (init)
	{
		if (setting.setorder < self->m_aSettings[setting.action][conttype].m_ContSetOrder)
			conttype = setting.k;
	}
	else
	{
		init = true;
		conttype = setting.k;
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static int32
FillSettingOrder(CControllerConfigManager *self, const e_ControllerAction &action, int32 i, int32 conttype)
{
	bool isexist = IsOrderUsed(action, i, self);

	bool init = false;

	if (!isexist)
	{
		for (int32 k = 0; k < MAX_CONTROLLERTYPES; k++)
		{
			int32 setorder = self->m_aSettings[action][k].m_ContSetOrder;
			if (setorder > i && setorder != 0)
			{
				ChooseNextSetting(self, { action, k, setorder }, init, conttype);
			}
		}

		if (init)
			self->m_aSettings[action][conttype].m_ContSetOrder = i;
	}
	return conttype;
}
#endif

#ifdef GTA_PC_CONTROLS
void CControllerConfigManager::ResetSettingOrder(e_ControllerAction action)
{
	int32 conttype = KEYBOARD;

	for (int32 i = SETORDER_1; i < MAX_SETORDERS; i++)
	{
		conttype = FillSettingOrder(this, action, i, conttype);
	}
}
#endif
