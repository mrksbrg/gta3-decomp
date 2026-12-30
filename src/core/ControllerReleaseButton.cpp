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
#include "ControllerReleaseButton.h"

#ifdef GTA_PC_CONTROLS
static void
ReleaseStickOrShoulder(CPad *pad, int32 button)
{
	switch (button)
	{
	case 11:
		pad->PCTempJoyState.RightShock = 0;
		break;
	case 10:
		pad->PCTempJoyState.LeftShock = 0;
		break;
	case 9:
		pad->PCTempJoyState.Select = 0;
		break;
	case 8:
		pad->PCTempJoyState.RightShoulder1 = 0;
		break;
	case 7:
		pad->PCTempJoyState.LeftShoulder1 = 0;
		break;
	case 6:
		pad->PCTempJoyState.RightShoulder2 = 0;
		break;
	case 5:
		pad->PCTempJoyState.LeftShoulder2 = 0;
		break;
	}
}

void
ReleaseButton(CPad *pad, int32 button)
{
	switch (button)
	{
	case 16:
		pad->PCTempJoyState.DPadLeft = 0;
		break;
	case 15:
		pad->PCTempJoyState.DPadDown = 0;
		break;
	case 14:
		pad->PCTempJoyState.DPadRight = 0;
		break;
	case 13:
		pad->PCTempJoyState.DPadUp = 0;
		break;
#ifdef REGISTER_START_BUTTON
	case 12:
		pad->PCTempJoyState.Start = 0;
		break;
#endif
	default:
		ReleaseStickOrShoulder(pad, button);
		break;
	}
}
#endif
