#include "common.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "Frontend.h"
#include "Camera.h"

#include "rwcore.h"
#include "skeleton.h"
#include "events.h"


static void
PressLeftStickKeys(RwInt32 c, CPad *pad1)
{
	if ( c == 'D' ) pad1->PCTempKeyState.LeftStickX = 128;
	if ( c == 'A' ) pad1->PCTempKeyState.LeftStickX = -128;
	if ( c == 'W' ) pad1->PCTempKeyState.LeftStickY = 128;
	if ( c == 'S' ) pad1->PCTempKeyState.LeftStickY = -128;
}

static void
PressStickKeys(RwInt32 c, CPad *pad1)
{
	PressLeftStickKeys(c, pad1);
	if ( c == 'J' ) pad1->PCTempKeyState.RightStickX = 128;
	if ( c == 'G' ) pad1->PCTempKeyState.RightStickX = -128;
	if ( c == 'Y' ) pad1->PCTempKeyState.RightStickY = 128;
	if ( c == 'H' ) pad1->PCTempKeyState.RightStickY = -128;
}

static void
PressShoulderKeys(RwInt32 c, CPad *pad1)
{
	if ( c == 'Z' ) pad1->PCTempKeyState.LeftShoulder1 = 255;
	if ( c == 'X' ) pad1->PCTempKeyState.LeftShoulder2 = 255;
	if ( c == 'C' ) pad1->PCTempKeyState.RightShoulder1 = 255;
	if ( c == 'V' ) pad1->PCTempKeyState.RightShoulder2 = 255;
}

static void
PressDPadKeys(RwInt32 c, CPad *pad1)
{
	if ( c == 'O' ) pad1->PCTempKeyState.DPadUp = 255;
	if ( c == 'L' ) pad1->PCTempKeyState.DPadDown = 255;
	if ( c == 'K' ) pad1->PCTempKeyState.DPadLeft = 255;
	if ( c == ';' ) pad1->PCTempKeyState.DPadRight = 255;
}

static void
SetButtonKeys(RwInt32 c, CPad *pad1, int16 value)
{
	if ( c == 'B' ) pad1->PCTempKeyState.Start = value;
	if ( c == 'N' ) pad1->PCTempKeyState.Select = value;
	if ( c == 'M' ) pad1->PCTempKeyState.Square = value;
	if ( c == ',' ) pad1->PCTempKeyState.Triangle = value;
	if ( c == '.' ) pad1->PCTempKeyState.Cross = value;
	if ( c == '/' ) pad1->PCTempKeyState.Circle = value;
}

/*
 *****************************************************************************
 */
static void
PressShockKeys(RwInt32 c, CPad *pad1)
{
	if ( c == rsRSHIFT ) pad1->PCTempKeyState.LeftShock = 255;
	if ( c == rsRCTRL ) pad1->PCTempKeyState.RightShock = 255;
}

struct tKeyState
{
	RwInt32 key;
	int16 *state;
};

static const tKeyState aKeyStates[] = {
	{ rsESC, &CPad::TempKeyState.ESC },
	{ rsINS, &CPad::TempKeyState.INS },
	{ rsDEL, &CPad::TempKeyState.DEL },
	{ rsHOME, &CPad::TempKeyState.HOME },
	{ rsEND, &CPad::TempKeyState.END },
	{ rsPGUP, &CPad::TempKeyState.PGUP },
	{ rsPGDN, &CPad::TempKeyState.PGDN },
	{ rsUP, &CPad::TempKeyState.UP },
	{ rsDOWN, &CPad::TempKeyState.DOWN },
	{ rsLEFT, &CPad::TempKeyState.LEFT },
	{ rsRIGHT, &CPad::TempKeyState.RIGHT },
	{ rsNUMLOCK, &CPad::TempKeyState.NUMLOCK },
	{ rsPADDEL, &CPad::TempKeyState.DECIMAL },
	{ rsPADEND, &CPad::TempKeyState.NUM1 },
	{ rsPADDOWN, &CPad::TempKeyState.NUM2 },
	{ rsPADPGDN, &CPad::TempKeyState.NUM3 },
	{ rsPADLEFT, &CPad::TempKeyState.NUM4 },
	{ rsPAD5, &CPad::TempKeyState.NUM5 },
	{ rsPADRIGHT, &CPad::TempKeyState.NUM6 },
	{ rsPADHOME, &CPad::TempKeyState.NUM7 },
	{ rsPADUP, &CPad::TempKeyState.NUM8 },
	{ rsPADPGUP, &CPad::TempKeyState.NUM9 },
	{ rsPADINS, &CPad::TempKeyState.NUM0 },
	{ rsDIVIDE, &CPad::TempKeyState.DIV },
	{ rsTIMES, &CPad::TempKeyState.MUL },
	{ rsMINUS, &CPad::TempKeyState.SUB },
	{ rsPADENTER, &CPad::TempKeyState.ENTER },
	{ rsPLUS, &CPad::TempKeyState.ADD },
	{ rsENTER, &CPad::TempKeyState.EXTENTER },
	{ rsSCROLL, &CPad::TempKeyState.SCROLLLOCK },
	{ rsPAUSE, &CPad::TempKeyState.PAUSE },
	{ rsBACKSP, &CPad::TempKeyState.BACKSP },
	{ rsTAB, &CPad::TempKeyState.TAB },
	{ rsCAPSLK, &CPad::TempKeyState.CAPSLOCK },
	{ rsLSHIFT, &CPad::TempKeyState.LSHIFT },
	{ rsSHIFT, &CPad::TempKeyState.SHIFT },
	{ rsRSHIFT, &CPad::TempKeyState.RSHIFT },
	{ rsLCTRL, &CPad::TempKeyState.LCTRL },
	{ rsRCTRL, &CPad::TempKeyState.RCTRL },
	{ rsLALT, &CPad::TempKeyState.LALT },
	{ rsRALT, &CPad::TempKeyState.RALT },
	{ rsLWIN, &CPad::TempKeyState.LWIN },
	{ rsRWIN, &CPad::TempKeyState.RWIN },
	{ rsAPPS, &CPad::TempKeyState.APPS },
};

struct tFunctionKey
{
	RwInt32 key;
};

static const tFunctionKey aFunctionKeys[] = {
	{ rsF1 },
	{ rsF2 },
	{ rsF3 },
	{ rsF4 },
	{ rsF5 },
	{ rsF6 },
	{ rsF7 },
	{ rsF8 },
	{ rsF9 },
	{ rsF10 },
	{ rsF11 },
	{ rsF12 },
};

static bool
SetFunctionKey(RwInt32 c, int16 value)
{
	for (const tFunctionKey &function : aFunctionKeys) {
		if (function.key == c) {
			CPad::TempKeyState.F[c - rsF1] = value;
			return true;
		}
	}

	return false;
}

static bool
SetNamedKey(RwInt32 c, int16 value)
{
	for (const tKeyState &row : aKeyStates) {
		if (row.key == c) {
			*row.state = value;
			return true;
		}
	}

	return SetFunctionKey(c, value);
}

static RsEventStatus 
HandleKeyDown(RsKeyStatus *keyStatus)
{
	CPad *pad0 = CPad::GetPad(0);
	CPad *pad1 = CPad::GetPad(1);
	
	RwInt32 c = keyStatus->keyCharCode;
	
	if ( c != rsNULL )
	{
		if ( !SetNamedKey(c, 255) )
		{
			if ( c < 255 )
			{
				CPad::TempKeyState.VK_KEYS[c] = 255;
				pad0->AddToPCCheatString(c);
			}
		}

		
		if ( CPad::m_bMapPadOneToPadTwo )
		{
			PressStickKeys(c, pad1);
			PressShoulderKeys(c, pad1);
			PressDPadKeys(c, pad1);
			SetButtonKeys(c, pad1, 255);
			PressShockKeys(c, pad1);
		}
	}
	
	return rsEVENTPROCESSED;
}


static void
ReleaseLeftStickKeys(RwInt32 c, CPad *pad1)
{
	if ( c == 'D' ) pad1->PCTempKeyState.LeftStickX = 0;
	if ( c == 'A' ) pad1->PCTempKeyState.LeftStickX = 0;
	if ( c == 'W' ) pad1->PCTempKeyState.LeftStickY = 0;
	if ( c == 'S' ) pad1->PCTempKeyState.LeftStickY = 0;
}

static void
ReleaseStickKeys(RwInt32 c, CPad *pad1)
{
	ReleaseLeftStickKeys(c, pad1);
	if ( c == 'J' ) pad1->PCTempKeyState.RightStickX = 0;
	if ( c == 'G' ) pad1->PCTempKeyState.RightStickX = 0;
	if ( c == 'Y' ) pad1->PCTempKeyState.RightStickY = 0;
	if ( c == 'H' ) pad1->PCTempKeyState.RightStickY = 0;
}

static void
ReleaseShoulderKeys(RwInt32 c, CPad *pad1)
{
	if ( c == 'Z' ) pad1->PCTempKeyState.LeftShoulder1 = 0;
	if ( c == 'X' ) pad1->PCTempKeyState.LeftShoulder2 = 0;
	if ( c == 'C' ) pad1->PCTempKeyState.RightShoulder1 = 0;
	if ( c == 'V' ) pad1->PCTempKeyState.RightShoulder2 = 0;
}

static void
ReleaseDPadKeys(RwInt32 c, CPad *pad1)
{
	if ( c == 'O' ) pad1->PCTempKeyState.DPadUp = 0;
	if ( c == 'L' ) pad1->PCTempKeyState.DPadDown = 0;
	if ( c == 'K' ) pad1->PCTempKeyState.DPadLeft = 0;
	if ( c == ';' ) pad1->PCTempKeyState.DPadRight = 0;
}

static void
ReleaseShockKeys(RwInt32 c, CPad *pad1)
{
	if ( c == rsRSHIFT ) pad1->PCTempKeyState.LeftShock = 0;
	if ( c == rsRCTRL ) pad1->PCTempKeyState.RightShock = 0;
}

static RsEventStatus 
HandleKeyUp(RsKeyStatus *keyStatus)
{
	CPad *pad0 = CPad::GetPad(0);
	CPad *pad1 = CPad::GetPad(1);
	
	RwInt32 c = keyStatus->keyCharCode;
	
	if ( c != rsNULL )
	{
		if ( !SetNamedKey(c, 0) )
		{
			if ( c < 255 )
				CPad::TempKeyState.VK_KEYS[c] = 0;
		}

		
		if ( CPad::m_bMapPadOneToPadTwo )
		{
			ReleaseStickKeys(c, pad1);
			ReleaseShoulderKeys(c, pad1);
			ReleaseDPadKeys(c, pad1);
			SetButtonKeys(c, pad1, 0);
			ReleaseShockKeys(c, pad1);
		}
	}
	
	return rsEVENTPROCESSED;
}


/*
 *****************************************************************************
 */
static RsEventStatus 
KeyboardHandler(RsEvent event, void *param)
{
	/*
	 * ...then the application events, if necessary...
	 */
	switch( event )
	{
		case rsKEYDOWN:
		{
			return HandleKeyDown((RsKeyStatus *)param);
		}

		case rsKEYUP:
		{
			return HandleKeyUp((RsKeyStatus *)param);
		}

		default:
		{
			return rsEVENTNOTPROCESSED;
		}
	}
}

static int32
FindPadNumber(RsPadButtonStatus *padButtonStatus, bool &bPadTwo)
{
	int32 padNumber = padButtonStatus->padID;
	
	CPad *pad = CPad::GetPad(padNumber);
	
	if ( CPad::m_bMapPadOneToPadTwo )
		padNumber = 1;
	
	if ( padNumber == 1 )
		bPadTwo = true;
	return padNumber;
}

/*
 *****************************************************************************
 */
static RsEventStatus
HandlePadButtonDown(RsPadButtonStatus *padButtonStatus)
{
	bool bPadTwo = false;
	int32 padNumber = FindPadNumber(padButtonStatus, bPadTwo);
	
	ControlsManager.UpdateJoyButtonState(padNumber);
	
	for ( int32 i = 0; i < _TODOCONST(16); i++ )
	{
		RsPadButtons btn = rsPADNULL;
		if ( ControlsManager.m_aButtonStates[i] == TRUE )
			btn = (RsPadButtons)(i + 1);

		if ( FrontEndMenuManager.m_bMenuActive || bPadTwo )
			ControlsManager.UpdateJoyInConfigMenus_ButtonDown(btn, padNumber);
		else
			ControlsManager.AffectControllerStateOn_ButtonDown(btn, JOYSTICK);
	}
	
	return rsEVENTPROCESSED;
}


/*
 *****************************************************************************
 */
static bool
IsButtonForMenus(bool bPadTwo, bool bCam)
{
	return FrontEndMenuManager.m_bMenuActive || bPadTwo || bCam;
}

static RsEventStatus
HandlePadButtonUp(RsPadButtonStatus *padButtonStatus)
{
	bool bPadTwo = false;
	int32 padNumber = FindPadNumber(padButtonStatus, bPadTwo);
	
	bool bCam = false;
	int16 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
	if ( mode == CCam::MODE_FLYBY || mode == CCam::MODE_FIXED )
		bCam = true;
	
	ControlsManager.UpdateJoyButtonState(padNumber);
	
	for ( int32 i = 1; i < _TODOCONST(16); i++ )
	{
		RsPadButtons btn = rsPADNULL;
		if ( ControlsManager.m_aButtonStates[i] == FALSE )
			btn = (RsPadButtons)(i + 1); // bug ?, cycle begins from 1(not zero), 1+1==2==rsPADBUTTON2, so we skip rsPADBUTTON1, right ?
		
		if (IsButtonForMenus(bPadTwo, bCam))
			ControlsManager.UpdateJoyInConfigMenus_ButtonUp(btn, padNumber);
		else
			ControlsManager.AffectControllerStateOn_ButtonUp(btn, JOYSTICK);
	}

	return rsEVENTPROCESSED;
}

/*
 *****************************************************************************
 */
static RsEventStatus 
PadHandler(RsEvent event, void *param)
{
	switch( event )
	{
		case rsPADBUTTONDOWN:
		{
			return HandlePadButtonDown((RsPadButtonStatus *)param);
		}

		case rsPADBUTTONUP:
		{
			return HandlePadButtonUp((RsPadButtonStatus *)param);
		}

		default:
		{
			return rsEVENTNOTPROCESSED;
		}
	}
}


/*
 *****************************************************************************
 */
RwBool
AttachInputDevices(void)
{
#ifndef IGNORE_MOUSE_KEYBOARD
	RsInputDeviceAttach(rsKEYBOARD, KeyboardHandler);
#endif

	RsInputDeviceAttach(rsPAD, PadHandler);

	return TRUE;
}
