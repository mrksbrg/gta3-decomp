#include "common.h"
#include "Messages.h"
#include "RwHelper.h"
#include "Hud.h"
#include "User.h"
#include "Timer.h"
#include "Text.h"
#include "ControllerConfig.h"
#include "Font.h"

static void
ShowNoNumbers(uint16 style, int32 i)
{
	CMessages::BIGMessages[style].m_Stack[i].m_nNumber[0] = -1;
	CMessages::BIGMessages[style].m_Stack[i].m_nNumber[1] = -1;
	CMessages::BIGMessages[style].m_Stack[i].m_nNumber[2] = -1;
	CMessages::BIGMessages[style].m_Stack[i].m_nNumber[3] = -1;
	CMessages::BIGMessages[style].m_Stack[i].m_nNumber[4] = -1;
	CMessages::BIGMessages[style].m_Stack[i].m_nNumber[5] = -1;
}

void
CMessages::AddBigMessageQ(wchar *msg, uint32 time, uint16 style)
{
	wchar outstr[512]; // unused
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);

	int32 i = 0;
	while (i < 4 && BIGMessages[style].m_Stack[i].m_pText != nil)
		i++;

	if (i >= 4) return;

	BIGMessages[style].m_Stack[i].m_pText = msg;
	BIGMessages[style].m_Stack[i].m_nFlag = 0;
	BIGMessages[style].m_Stack[i].m_nTime = time;
	BIGMessages[style].m_Stack[i].m_nStartTime = CTimer::GetTimeInMilliseconds();
	ShowNoNumbers(style, i);
	BIGMessages[style].m_Stack[i].m_pString = nil;
}

inline bool
FastWideStringComparison(wchar *str1, wchar *str2)
{
	while (*str1 == *str2) {
		++str1;
		++str2;
		if (!*str1 && !*str2) return true;
	}
	return false;
}

static void
MoveBriefMessagesUp(uint16 &i)
{
	for (; i < NUMBRIEFMESSAGES-1 && CMessages::BriefMessages[i+1].m_pText != nil; i++) {
		CMessages::BriefMessages[i] = CMessages::BriefMessages[i + 1];
	}
	CMessages::BriefMessages[i].m_pText = nil;
}

static void
RememberFirstBriefMessage()
{
	if (CMessages::BriefMessages[0].m_pText != nil)
		CMessages::AddToPreviousBriefArray(
			CMessages::BriefMessages[0].m_pText,
			{ CMessages::BriefMessages[0].m_nNumber[0],
			CMessages::BriefMessages[0].m_nNumber[1],
			CMessages::BriefMessages[0].m_nNumber[2],
			CMessages::BriefMessages[0].m_nNumber[3],
			CMessages::BriefMessages[0].m_nNumber[4],
			CMessages::BriefMessages[0].m_nNumber[5] },
			CMessages::BriefMessages[0].m_pString);
}

static void
RemoveBriefMessage(uint16 i)
{
	if (i != 0) {
		CMessages::BriefMessages[i].m_pText = nil;
		MoveBriefMessagesUp(i);
	} else {
		CMessages::BriefMessages[0].m_pText = nil;
		MoveBriefMessagesUp(i);
		CMessages::BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
		RememberFirstBriefMessage();
	}
}

void
CMessages::ClearThisPrint(wchar *str)
{
	bool equal;

	do {
		equal = false;
		uint16 i;
		for (i = 0; i < NUMBRIEFMESSAGES && BriefMessages[i].m_pText != nil; i++) {
			equal = FastWideStringComparison(str, BriefMessages[i].m_pText);

			if (equal) break;
		}

		if (equal) {
			RemoveBriefMessage(i);
		}
	} while (equal);
}

static void
RemoveFirstBigMessage(uint16 style)
{
	uint16 i;

	CMessages::BIGMessages[style].m_Stack[0].m_pText = nil;
	i = 0;
	while (i < 3) {
		if (CMessages::BIGMessages[style].m_Stack[i + 1].m_pText == nil)
			break;
		CMessages::BIGMessages[style].m_Stack[i] = CMessages::BIGMessages[style].m_Stack[i + 1];
		i++;
	}
	CMessages::BIGMessages[style].m_Stack[i].m_pText = nil;
	CMessages::BIGMessages[style].m_Stack[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
}

static void
RemoveBigMessage(uint16 style, uint16 i)
{
	if (i != 0) {
		CMessages::BIGMessages[style].m_Stack[i].m_pText = nil;
		while (i < 3) {
			if (CMessages::BIGMessages[style].m_Stack[i + 1].m_pText == nil)
				break;
			CMessages::BIGMessages[style].m_Stack[i] = CMessages::BIGMessages[style].m_Stack[i + 1];
			i++;
		}
		CMessages::BIGMessages[style].m_Stack[i].m_pText = nil;
	} else {
		RemoveFirstBigMessage(style);
	}
}

static void
RemoveFirstEqualBigMessage(wchar *str, bool &equal)
{
	uint16 i = 0;
	equal = false;
	uint16 style = 0;
	while (style < NUMBIGMESSAGES)
	{
		if (i >= 4)
			break;

		if (CMessages::BIGMessages[style].m_Stack[i].m_pText == nil || equal)
			break;

		equal = FastWideStringComparison(str, CMessages::BIGMessages[style].m_Stack[i].m_pText);

		if (!equal && ++i == 4) {
			i = 0;
			style++;
		}
	}
	if (equal) {
		RemoveBigMessage(style, i);
	}
}

void
CMessages::ClearThisBigPrint(wchar *str)
{
	bool equal;

	do {
		RemoveFirstEqualBigMessage(str, equal);
	} while (equal);
}
