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
static void
SetGicButton(CPad *pad, int32 button, int16 value)
{
	switch (button)
	{
	case 4:
		pad->PCTempJoyState.Square = value;
		break;
	case 3:
		pad->PCTempJoyState.Cross = value;
		break;
	case 2:
		pad->PCTempJoyState.Circle = value;
		break;
	case 1:
		pad->PCTempJoyState.Triangle = value;
		break;
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static void
SetFaceButton(CPad *pad, int32 button, int16 value)
{
	switch (button)
	{
	case 4:
		pad->PCTempJoyState.Triangle = value;
		break;
	case 3:
		pad->PCTempJoyState.Square = value;
		break;
	case 2:
		pad->PCTempJoyState.Cross = value;
		break;
	case 1:
		pad->PCTempJoyState.Circle = value;
		break;
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static void
PressPadButton(CPad *pad, int32 button)
{
	switch (button)
	{
	case 16:
		pad->PCTempJoyState.DPadLeft = 255;
		break;
	case 15:
		pad->PCTempJoyState.DPadDown = 255;
		break;
	case 14:
		pad->PCTempJoyState.DPadRight = 255;
		break;
	case 13:
		pad->PCTempJoyState.DPadUp = 255;
		break;
#ifdef REGISTER_START_BUTTON
	case 12:
		pad->PCTempJoyState.Start = 255;
		break;
#endif
	case 11:
		pad->PCTempJoyState.RightShock = 255;
		break;
	case 10:
		pad->PCTempJoyState.LeftShock = 255;
		break;
	case 9:
		pad->PCTempJoyState.Select = 255;
		break;
	case 8:
		pad->PCTempJoyState.RightShoulder1 = 255;
		break;
	case 7:
		pad->PCTempJoyState.LeftShoulder1 = 255;
		break;
	case 6:
		pad->PCTempJoyState.RightShoulder2 = 255;
		break;
	case 5:
		pad->PCTempJoyState.LeftShoulder2 = 255;
		break;
	}
}
#endif

#ifdef GTA_PC_CONTROLS
void CControllerConfigManager::UpdateJoyInConfigMenus_ButtonDown(int32 button, int32 padnumber)
{
	if (button != 0)
	{
		CPad *pad = CPad::GetPad(padnumber);
		if (pad != NULL)
		{
			PressPadButton(pad, button);

			// Now we use SDL Game Controller DB
#if defined RW_D3D9 || defined RWLIBS
			if (AllValidWinJoys.m_aJoys[JOYSTICK1].m_nVendorID == 0x3427
				&& AllValidWinJoys.m_aJoys[JOYSTICK1].m_nProductID == 0x1190)
#else
			if (0)
#endif
			{
				//GIC USB Joystick, PS2 Gamepad ?

				SetGicButton(pad, button, 255);
			}
			else
			{
				SetFaceButton(pad, button, 255);
			}
		}
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static void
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
#endif

#ifdef GTA_PC_CONTROLS
void CControllerConfigManager::UpdateJoyInConfigMenus_ButtonUp(int32 button, int32 padnumber)
{
	if (button!=0)
	{
		CPad *pad = CPad::GetPad(padnumber);

		if (pad != NULL)
		{
			ReleaseButton(pad, button);

			// Now we use SDL Game Controller DB
#if defined RW_D3D9 || defined RWLIBS
			if (AllValidWinJoys.m_aJoys[JOYSTICK1].m_nVendorID == 0x3427
				&& AllValidWinJoys.m_aJoys[JOYSTICK1].m_nProductID == 0x1190)
#else
			if (0)
#endif
			{
				//GIC USB Joystick, PS2 Gamepad ?

				SetGicButton(pad, button, 0);
			}
			else
			{
				SetFaceButton(pad, button, 0);
			}
		}
	}
}
#endif
