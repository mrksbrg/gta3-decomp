#define WITHDINPUT
#include "common.h"
#include "harness.h"
#include "crossplatform.h"
#include "platform.h"
#ifdef XINPUT
#include <xinput.h>
#if !defined(PSAPI_VERSION) || (PSAPI_VERSION > 1)
#pragma comment( lib, "Xinput9_1_0.lib" )
#else
#pragma comment( lib, "Xinput.lib" )
#endif
#endif

#include "Pad.h"
#include "ControllerConfig.h"
#include "Timer.h"
#include "Frontend.h"
#include "Camera.h"
#include "Game.h"
#include "CutsceneMgr.h"
#include "Font.h"
#include "Hud.h"
#include "Text.h"
#include "Timer.h"
#include "Record.h"
#include "World.h"
#include "Vehicle.h"
#include "Ped.h"
#include "Population.h"
#include "Record.h"
#include "Replay.h"
#include "Weather.h"
#include "Streaming.h"
#include "PathFind.h"
#include "Wanted.h"
#include "General.h"

#ifdef GTA_PS2
#include "eetypes.h"
#include "libpad.h"
#endif

#ifdef FIX_BUGS
// FIX: fixes from VC for the bug of double switching the controller setup
bool CPad::GetAnaloguePadUp(void)
{
	static int16 oldfStickY = 0;

	int16 leftStickY = CPad::GetPad(0)->GetLeftStickY();

	if ( leftStickY < -15 && oldfStickY >= -5 )
	{
		oldfStickY = leftStickY;
		return true;
	}
	else
	{
		oldfStickY = leftStickY;
		return false;
	}
}

bool CPad::GetAnaloguePadDown(void)
{
	static int16 oldfStickY = 0;

	int16 leftStickY = CPad::GetPad(0)->GetLeftStickY();

	if ( leftStickY > 15 && oldfStickY <= 5 )
	{
		oldfStickY = leftStickY;
		return true;
	}
	else
	{
		oldfStickY = leftStickY;
		return false;
	}
}

bool CPad::GetAnaloguePadLeft(void)
{
	static int16 oldfStickX = 0;

	int16 leftStickX = CPad::GetPad(0)->GetLeftStickX();

	if ( leftStickX < -15 && oldfStickX >= -5 )
	{
		oldfStickX = leftStickX;
		return true;
	}
	else
	{
		oldfStickX = leftStickX;
		return false;
	}
}

bool CPad::GetAnaloguePadRight(void)
{
	static int16 oldfStickX = 0;

	int16 leftStickX = CPad::GetPad(0)->GetLeftStickX();

	if ( leftStickX > 15 && oldfStickX <= 5 )
	{
		oldfStickX = leftStickX;
		return true;
	}
	else
	{
		oldfStickX = leftStickX;
		return false;
	}
}

bool CPad::GetAnaloguePadLeftJustUp(void)
{
	static int16 oldfStickX = 0;

	int16 X = GetPad(0)->GetPedWalkLeftRight();

	if ( X == 0 && oldfStickX < 0 )
	{
		oldfStickX = 0;

		return true;
	}
	else
	{
		oldfStickX = X;

		return false;
	}
}

bool CPad::GetAnaloguePadRightJustUp(void)
{
	static int16 oldfStickX = 0;

	int16 X = GetPad(0)->GetPedWalkLeftRight();

	if ( X == 0 && oldfStickX > 0 )
	{
		oldfStickX = 0;

		return true;
	}
	else
	{
		oldfStickX = X;

		return false;
	}
}
#else

bool CPad::GetAnaloguePadUp(void)
{
	static int16 oldfStickY = 0;

	int16 Y = CPad::GetPad(0)->GetAnalogueUpDown();

	if ( Y < 0 && oldfStickY >= 0 )
	{
		oldfStickY = Y;
		return true;
	}
	else
	{
		oldfStickY = Y;
		return false;
	}
}

bool CPad::GetAnaloguePadDown(void)
{
	static int16 oldfStickY = 0;

	int16 Y = CPad::GetPad(0)->GetAnalogueUpDown();

	if ( Y > 0 && oldfStickY <= 0 )
	{
		oldfStickY = Y;
		return true;
	}
	else
	{
		oldfStickY = Y;
		return false;
	}
}

bool CPad::GetAnaloguePadLeft(void)
{
	static int16 oldfStickX = 0;

	int16 X = CPad::GetPad(0)->GetPedWalkLeftRight();

	if ( X < 0 && oldfStickX >= 0 )
	{
		oldfStickX = X;
		return true;
	}
	else
	{
		oldfStickX = X;
		return false;
	}
}

bool CPad::GetAnaloguePadRight(void)
{
	static int16 oldfStickX = 0;

	int16 X = CPad::GetPad(0)->GetPedWalkLeftRight();

	if ( X > 0 && oldfStickX <= 0 )
	{
		oldfStickX = X;
		return true;
	}
	else
	{
		oldfStickX = X;
		return false;
	}
}

bool CPad::GetAnaloguePadLeftJustUp(void)
{
	static int16 oldfStickX = 0;

	int16 X = GetPad(0)->GetPedWalkLeftRight();

	if ( X == 0 && oldfStickX < 0 )
	{
		oldfStickX = 0;

		return true;
	}
	else
	{
		oldfStickX = X;

		return false;
	}
}

bool CPad::GetAnaloguePadRightJustUp(void)
{
	static int16 oldfStickX = 0;

	int16 X = GetPad(0)->GetPedWalkLeftRight();

	if ( X == 0 && oldfStickX > 0 )
	{
		oldfStickX = 0;

		return true;
	}
	else
	{
		oldfStickX = X;

		return false;
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static void
DeleteLastChar(char *pStr, int32 pos)
{
	if ( CPad::GetPad(0)->GetDeleteJustDown() || CPad::GetPad(0)->GetBackspaceJustDown() )
	{
		if ( pos > 0 )
			pStr[pos - 1] = '\0';
	}
}

static void
TypeLetter(int32 i, int32 nSize, char *&pStr, int32 &pos)
{
	if ( CPad::GetPad(0)->GetCharJustDown(i + 'A') && pos < nSize - 1 )
	{
		pStr[pos++] = i + 'A';
		pStr[pos] = '\0';
	}

	if ( CPad::GetPad(0)->GetCharJustDown(i + 'a') && pos < nSize - 1 )
	{
		pStr[pos++] = i + 'a';
		pStr[pos] = '\0';
	}
}

static bool
IsEditFinished(void)
{
	return CPad::GetPad(0)->GetReturnJustDown() || CPad::GetPad(0)->GetUpJustDown() || CPad::GetPad(0)->GetDownJustDown();
}

char *CPad::EditString(char *pStr, int32 nSize)
{
	int32 pos = (int32)strlen(pStr);

	// letters
	for ( int32 i = 0; i < ('Z' - 'A' + 1); i++ )
	{
		TypeLetter(i, nSize, pStr, pos);
	}

	// numbers
	for ( int32 i = 0; i < ('9' - '0' + 1); i++ )
	{
		if ( GetPad(0)->GetCharJustDown(i + '0') && pos < nSize - 1 )
		{
			pStr[pos++] = i + '0';
			pStr[pos] = '\0';
		}
	}

	// space
	if ( GetPad(0)->GetCharJustDown(' ') && pos < nSize - 1 )
	{
		pStr[pos++] = ' ';
		pStr[pos] = '\0';
	}


	// del
	DeleteLastChar(pStr, pos);

	// extenter/up/down
	if (IsEditFinished())
		return nil;

	return pStr;
}

static void
EditFunctionKeys(int32 *pRsKeys)
{
	for ( int32 i = 0; i < 12; i++ )
	{
		if ( CPad::GetPad(0)->GetFJustDown(i) )
			*pRsKeys = i + rsF1;
	}
}

static void
EditCharAndFunctionKeys(int32 *pRsKeys)
{
	for ( int32 i = 0; i < 255; i++ )
	{
		if ( CPad::GetPad(0)->GetCharJustDown(i) )
			*pRsKeys = i;
	}

	EditFunctionKeys(pRsKeys);
}

static void
EditArrowKeys(int32 *pRsKeys)
{
	if ( CPad::GetPad(0)->GetUpJustDown() )
		*pRsKeys = rsUP;

	if ( CPad::GetPad(0)->GetDownJustDown() )
		*pRsKeys = rsDOWN;

	if ( CPad::GetPad(0)->GetLeftJustDown() )
		*pRsKeys = rsLEFT;

	if ( CPad::GetPad(0)->GetRightJustDown() )
		*pRsKeys = rsRIGHT;
}

static void
EditNavigationKeys(int32 *pRsKeys)
{
	if ( CPad::GetPad(0)->GetEscapeJustDown() )
		*pRsKeys = rsESC;

	if ( CPad::GetPad(0)->GetInsertJustDown() )
		*pRsKeys = rsINS;

	if ( CPad::GetPad(0)->GetDeleteJustDown() )
		*pRsKeys = rsDEL;

	if ( CPad::GetPad(0)->GetHomeJustDown() )
		*pRsKeys = rsHOME;

	if ( CPad::GetPad(0)->GetEndJustDown() )
		*pRsKeys = rsEND;

	if ( CPad::GetPad(0)->GetPageUpJustDown() )
		*pRsKeys = rsPGUP;

	if ( CPad::GetPad(0)->GetPageDownJustDown() )
		*pRsKeys = rsPGDN;

	EditArrowKeys(pRsKeys);
}

static void
EditPadOperatorKeys(int32 *pRsKeys)
{
	if ( CPad::GetPad(0)->GetScrollLockJustDown() )
		*pRsKeys = rsSCROLL;

	if ( CPad::GetPad(0)->GetPauseJustDown() )
		*pRsKeys = rsPAUSE;

	if ( CPad::GetPad(0)->GetNumLockJustDown() )
		*pRsKeys = rsNUMLOCK;

	if ( CPad::GetPad(0)->GetDivideJustDown() )
		*pRsKeys = rsDIVIDE;

	if ( CPad::GetPad(0)->GetTimesJustDown() )
		*pRsKeys = rsTIMES;

	if ( CPad::GetPad(0)->GetMinusJustDown() )
		*pRsKeys = rsMINUS;

	if ( CPad::GetPad(0)->GetPlusJustDown() )
		*pRsKeys = rsPLUS;
}

static void
EditHighPadDigitKeys(int32 *pRsKeys)
{
	if ( CPad::GetPad(0)->GetPad6JustDown() )
		*pRsKeys = rsPADRIGHT;

	if ( CPad::GetPad(0)->GetPad7JustDown() )
		*pRsKeys = rsPADHOME;

	if ( CPad::GetPad(0)->GetPad8JustDown() )
		*pRsKeys = rsPADUP;

	if ( CPad::GetPad(0)->GetPad9JustDown() )
		*pRsKeys = rsPADPGUP;

	if ( CPad::GetPad(0)->GetPad0JustDown() )
		*pRsKeys = rsPADINS;
}

static void
EditPadDigitKeys(int32 *pRsKeys)
{
	if ( CPad::GetPad(0)->GetPadEnterJustDown() )
		*pRsKeys = rsPADENTER;

	if ( CPad::GetPad(0)->GetPadDelJustDown() )
		*pRsKeys = rsPADDEL;

	if ( CPad::GetPad(0)->GetPad1JustDown() )
		*pRsKeys = rsPADEND;

	if ( CPad::GetPad(0)->GetPad2JustDown() )
		*pRsKeys = rsPADDOWN;

	if ( CPad::GetPad(0)->GetPad3JustDown() )
		*pRsKeys = rsPADPGDN;

	if ( CPad::GetPad(0)->GetPad4JustDown() )
		*pRsKeys = rsPADLEFT;

	if ( CPad::GetPad(0)->GetPad5JustDown() )
		*pRsKeys = rsPAD5;

	EditHighPadDigitKeys(pRsKeys);
}

static void
EditShiftAndCtrlKeys(int32 *pRsKeys)
{
	if ( CPad::GetPad(0)->GetLeftShiftJustDown() )
		*pRsKeys = rsLSHIFT;

	if ( CPad::GetPad(0)->GetShiftJustDown() )
		*pRsKeys = rsSHIFT;

	if ( CPad::GetPad(0)->GetRightShiftJustDown() )
		*pRsKeys = rsRSHIFT;

	if ( CPad::GetPad(0)->GetLeftCtrlJustDown() )
		*pRsKeys = rsLCTRL;

	if ( CPad::GetPad(0)->GetRightCtrlJustDown() )
		*pRsKeys = rsRCTRL;
}

static void
EditAltAndWinKeys(int32 *pRsKeys)
{
	if ( CPad::GetPad(0)->GetLeftAltJustDown() )
		*pRsKeys = rsLALT;

	if ( CPad::GetPad(0)->GetRightAltJustDown() )
		*pRsKeys = rsRALT;

	if ( CPad::GetPad(0)->GetLeftWinJustDown() )
		*pRsKeys = rsLWIN;

	if ( CPad::GetPad(0)->GetRightWinJustDown() )
		*pRsKeys = rsRWIN;

	if ( CPad::GetPad(0)->GetAppsJustDown() )
		*pRsKeys = rsAPPS;
}

static void
EditModifierKeys(int32 *pRsKeys)
{
	if ( CPad::GetPad(0)->GetBackspaceJustDown() )
		*pRsKeys = rsBACKSP;

	if ( CPad::GetPad(0)->GetTabJustDown() )
		*pRsKeys = rsTAB;

	if ( CPad::GetPad(0)->GetCapsLockJustDown() )
		*pRsKeys = rsCAPSLK;

	if ( CPad::GetPad(0)->GetReturnJustDown() )
		*pRsKeys = rsENTER;

	EditShiftAndCtrlKeys(pRsKeys);

	EditAltAndWinKeys(pRsKeys);
}

int32 *CPad::EditCodesForControls(int32 *pRsKeys, int32 nSize)
{
	*pRsKeys = rsNULL;

	EditCharAndFunctionKeys(pRsKeys);

	EditNavigationKeys(pRsKeys);

	EditPadOperatorKeys(pRsKeys);

	EditPadDigitKeys(pRsKeys);

	EditModifierKeys(pRsKeys);

	return pRsKeys;
}
#endif
