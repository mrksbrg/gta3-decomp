#include "common.h"
#include "Pad.h"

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
TakeKeyIfDown(bool isJustDown, int32 key, int32 *pRsKeys)
{
	if ( isJustDown )
		*pRsKeys = key;
}

static void
EditFunctionKeys(int32 *pRsKeys)
{
	for ( int32 i = 0; i < 12; i++ )
		TakeKeyIfDown(CPad::GetPad(0)->GetFJustDown(i), i + rsF1, pRsKeys);
}

static void
EditCharAndFunctionKeys(int32 *pRsKeys)
{
	for ( int32 i = 0; i < 255; i++ )
		TakeKeyIfDown(CPad::GetPad(0)->GetCharJustDown(i), i, pRsKeys);

	EditFunctionKeys(pRsKeys);
}

static void
EditArrowKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetUpJustDown(), rsUP, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetDownJustDown(), rsDOWN, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetLeftJustDown(), rsLEFT, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetRightJustDown(), rsRIGHT, pRsKeys);
}

static void
EditHomeAndPageKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetHomeJustDown(), rsHOME, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetEndJustDown(), rsEND, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPageUpJustDown(), rsPGUP, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPageDownJustDown(), rsPGDN, pRsKeys);
}

static void
EditNavigationKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetEscapeJustDown(), rsESC, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetInsertJustDown(), rsINS, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetDeleteJustDown(), rsDEL, pRsKeys);

	EditHomeAndPageKeys(pRsKeys);

	EditArrowKeys(pRsKeys);
}

static void
EditPadArithmeticKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetDivideJustDown(), rsDIVIDE, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetTimesJustDown(), rsTIMES, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetMinusJustDown(), rsMINUS, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPlusJustDown(), rsPLUS, pRsKeys);
}

static void
EditPadOperatorKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetScrollLockJustDown(), rsSCROLL, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPauseJustDown(), rsPAUSE, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetNumLockJustDown(), rsNUMLOCK, pRsKeys);

	EditPadArithmeticKeys(pRsKeys);
}

static void
EditHighPadDigitKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetPad6JustDown(), rsPADRIGHT, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad7JustDown(), rsPADHOME, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad8JustDown(), rsPADUP, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad9JustDown(), rsPADPGUP, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad0JustDown(), rsPADINS, pRsKeys);
}

static void
EditPadDigitKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetPadEnterJustDown(), rsPADENTER, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPadDelJustDown(), rsPADDEL, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad1JustDown(), rsPADEND, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad2JustDown(), rsPADDOWN, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad3JustDown(), rsPADPGDN, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad4JustDown(), rsPADLEFT, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetPad5JustDown(), rsPAD5, pRsKeys);

	EditHighPadDigitKeys(pRsKeys);
}

static void
EditShiftAndCtrlKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetLeftShiftJustDown(), rsLSHIFT, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetShiftJustDown(), rsSHIFT, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetRightShiftJustDown(), rsRSHIFT, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetLeftCtrlJustDown(), rsLCTRL, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetRightCtrlJustDown(), rsRCTRL, pRsKeys);
}

static void
EditAltAndWinKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetLeftAltJustDown(), rsLALT, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetRightAltJustDown(), rsRALT, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetLeftWinJustDown(), rsLWIN, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetRightWinJustDown(), rsRWIN, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetAppsJustDown(), rsAPPS, pRsKeys);
}

static void
EditModifierKeys(int32 *pRsKeys)
{
	TakeKeyIfDown(CPad::GetPad(0)->GetBackspaceJustDown(), rsBACKSP, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetTabJustDown(), rsTAB, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetCapsLockJustDown(), rsCAPSLK, pRsKeys);
	TakeKeyIfDown(CPad::GetPad(0)->GetReturnJustDown(), rsENTER, pRsKeys);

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
