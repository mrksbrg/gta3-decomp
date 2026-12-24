#include "common.h"

#include "Messages.h"
#include "RwHelper.h"
#include "Hud.h"
#include "User.h"
#include "Timer.h"
#include "Text.h"

#include "ControllerConfig.h"

#include "Font.h"

tMessage CMessages::BriefMessages[NUMBRIEFMESSAGES];
tPreviousBrief CMessages::PreviousBriefs[NUMPREVIOUSBRIEFS];
tBigMessage CMessages::BIGMessages[NUMBIGMESSAGES];
char CMessages::PreviousMissionTitle[16]; // unused

void
CMessages::Init()
{
	ClearMessages();

	for (int32 i = 0; i < NUMPREVIOUSBRIEFS; i++) {
		PreviousBriefs[i].m_pText = nil;
		PreviousBriefs[i].m_pString = nil;
	}
}

static void
RemoveShownBigMessage(int32 style)
{
	CMessages::BIGMessages[style].m_Stack[0].m_pText = nil;

	int32 i = 0;
	while (i < 3) {
		if (CMessages::BIGMessages[style].m_Stack[i + 1].m_pText == nil) break;
		CMessages::BIGMessages[style].m_Stack[i] = CMessages::BIGMessages[style].m_Stack[i + 1];
		i++;
	}

	CMessages::BIGMessages[style].m_Stack[i].m_pText = nil;
	CMessages::BIGMessages[style].m_Stack[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
}

static void
RemoveShownBriefMessage(void)
{
	CMessages::BriefMessages[0].m_pText = nil;
	int32 i;
	for (i = 0; i < NUMBRIEFMESSAGES-1 && CMessages::BriefMessages[i + 1].m_pText != nil; i++) {
		CMessages::BriefMessages[i] = CMessages::BriefMessages[i + 1];
	}
	CMessages::BriefMessages[i].m_pText = nil;
	CMessages::BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	if (CMessages::BriefMessages[0].m_pText != nil)
		CMessages::AddToPreviousBriefArray(
			CMessages::BriefMessages[0].m_pText,
			CMessages::BriefMessages[0].m_nNumber[0],
			CMessages::BriefMessages[0].m_nNumber[1],
			CMessages::BriefMessages[0].m_nNumber[2],
			CMessages::BriefMessages[0].m_nNumber[3],
			CMessages::BriefMessages[0].m_nNumber[4],
			CMessages::BriefMessages[0].m_nNumber[5],
			CMessages::BriefMessages[0].m_pString);
}

void
CMessages::Process()
{
	for (int32 style = 0; style < 6; style++) {
		if (BIGMessages[style].m_Stack[0].m_pText != nil && CTimer::GetTimeInMilliseconds() > BIGMessages[style].m_Stack[0].m_nTime + BIGMessages[style].m_Stack[0].m_nStartTime) {
			RemoveShownBigMessage(style);
		}
	}

	if (BriefMessages[0].m_pText != nil && CTimer::GetTimeInMilliseconds() > BriefMessages[0].m_nTime + BriefMessages[0].m_nStartTime) {
		RemoveShownBriefMessage();
	}
}

void
CMessages::Display()
{
	wchar outstr[256];

	DefinedState();

	for (int32 i = 0; i < NUMBIGMESSAGES; i++) {
		InsertNumberInString(
			BIGMessages[i].m_Stack[0].m_pText,
			BIGMessages[i].m_Stack[0].m_nNumber[0],
			BIGMessages[i].m_Stack[0].m_nNumber[1],
			BIGMessages[i].m_Stack[0].m_nNumber[2],
			BIGMessages[i].m_Stack[0].m_nNumber[3],
			BIGMessages[i].m_Stack[0].m_nNumber[4],
			BIGMessages[i].m_Stack[0].m_nNumber[5],
			outstr);
		InsertStringInString(outstr, BIGMessages[i].m_Stack[0].m_pString);
		InsertPlayerControlKeysInString(outstr);
		CHud::SetBigMessage(outstr, i);
	}

	InsertNumberInString(
		BriefMessages[0].m_pText,
		BriefMessages[0].m_nNumber[0],
		BriefMessages[0].m_nNumber[1],
		BriefMessages[0].m_nNumber[2],
		BriefMessages[0].m_nNumber[3],
		BriefMessages[0].m_nNumber[4],
		BriefMessages[0].m_nNumber[5],
		outstr);
	InsertStringInString(outstr, BriefMessages[0].m_pString);
	InsertPlayerControlKeysInString(outstr);
	CHud::SetMessage(outstr);
}

static void
SetNoNumbers(tMessage &message)
{
	message.m_nNumber[0] = -1;
	message.m_nNumber[1] = -1;
	message.m_nNumber[2] = -1;
	message.m_nNumber[3] = -1;
	message.m_nNumber[4] = -1;
	message.m_nNumber[5] = -1;
}

void
CMessages::AddMessage(wchar *msg, uint32 time, uint16 flag)
{
	wchar outstr[512]; // unused
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);

	int32 i = 0;
	while (i < NUMBRIEFMESSAGES && BriefMessages[i].m_pText != nil)
		i++;
	if (i >= NUMBRIEFMESSAGES) return;

	BriefMessages[i].m_pText = msg;
	BriefMessages[i].m_nFlag = flag;
	BriefMessages[i].m_nTime = time;
	BriefMessages[i].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BriefMessages[i].m_nNumber[0] = -1;
	BriefMessages[i].m_nNumber[1] = -1;
	BriefMessages[i].m_nNumber[2] = -1;
	BriefMessages[i].m_nNumber[3] = -1;
	BriefMessages[i].m_nNumber[4] = -1;
	BriefMessages[i].m_nNumber[5] = -1;
	BriefMessages[i].m_pString = nil;
	if (i == 0)
		AddToPreviousBriefArray(
			BriefMessages[0].m_pText,
			BriefMessages[0].m_nNumber[0],
			BriefMessages[0].m_nNumber[1],
			BriefMessages[0].m_nNumber[2],
			BriefMessages[0].m_nNumber[3],
			BriefMessages[0].m_nNumber[4],
			BriefMessages[0].m_nNumber[5],
			BriefMessages[0].m_pString);
}

void
CMessages::AddMessageJumpQ(wchar *msg, uint32 time, uint16 flag)
{
	wchar outstr[512]; // unused
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);

	BriefMessages[0].m_pText = msg;
	BriefMessages[0].m_nFlag = flag;
	BriefMessages[0].m_nTime = time;
	BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	SetNoNumbers(BriefMessages[0]);
	BriefMessages[0].m_pString = nil;
	AddToPreviousBriefArray(msg, -1, -1, -1, -1, -1, -1, 0);
}

static void
PutMessageNext(wchar *msg, uint32 time, uint16 flag)
{
	if (CMessages::BriefMessages[0].m_pText != nil) {
		for (int i = NUMBRIEFMESSAGES-1; i > 1; i--)
			CMessages::BriefMessages[i] = CMessages::BriefMessages[i-1];

		CMessages::BriefMessages[1].m_pText = msg;
		CMessages::BriefMessages[1].m_nFlag = flag;
		CMessages::BriefMessages[1].m_nTime = time;
		CMessages::BriefMessages[1].m_nStartTime = CTimer::GetTimeInMilliseconds();
		CMessages::BriefMessages[1].m_nNumber[0] = -1;
		CMessages::BriefMessages[1].m_nNumber[1] = -1;
		CMessages::BriefMessages[1].m_nNumber[2] = -1;
		CMessages::BriefMessages[1].m_nNumber[3] = -1;
		CMessages::BriefMessages[1].m_nNumber[4] = -1;
		CMessages::BriefMessages[1].m_nNumber[5] = -1;
		CMessages::BriefMessages[1].m_pString = nil;
	}else{
		CMessages::BriefMessages[0].m_pText = msg;
		CMessages::BriefMessages[0].m_nFlag = flag;
		CMessages::BriefMessages[0].m_nTime = time;
		CMessages::BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
		CMessages::BriefMessages[0].m_nNumber[0] = -1;
		CMessages::BriefMessages[0].m_nNumber[1] = -1;
		CMessages::BriefMessages[0].m_nNumber[2] = -1;
		CMessages::BriefMessages[0].m_nNumber[3] = -1;
		CMessages::BriefMessages[0].m_nNumber[4] = -1;
		CMessages::BriefMessages[0].m_nNumber[5] = -1;
		CMessages::BriefMessages[0].m_pString = nil;
		CMessages::AddToPreviousBriefArray(msg, -1, -1, -1, -1, -1, -1, nil);
	}
}

void
CMessages::AddMessageSoon(wchar *msg, uint32 time, uint16 flag)
{
	wchar outstr[512]; // unused
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);

	PutMessageNext(msg, time, flag);
}

void
CMessages::ClearMessages()
{
	for (int32 i = 0; i < NUMBIGMESSAGES; i++) {
		for (int32 j = 0; j < 4; j++) {
			BIGMessages[i].m_Stack[j].m_pText = nil;
			BIGMessages[i].m_Stack[j].m_pString = nil;
		}
	}
	ClearSmallMessagesOnly();
}

void
CMessages::ClearSmallMessagesOnly()
{
	for (int32 i = 0; i < NUMBRIEFMESSAGES; i++) {
		BriefMessages[i].m_pText = nil;
		BriefMessages[i].m_pString = nil;
	}
}

void
CMessages::AddBigMessage(wchar *msg, uint32 time, uint16 style)
{
	wchar outstr[512]; // unused
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);

	BIGMessages[style].m_Stack[0].m_pText = msg;
	BIGMessages[style].m_Stack[0].m_nFlag = 0;
	BIGMessages[style].m_Stack[0].m_nTime = time;
	BIGMessages[style].m_Stack[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	SetNoNumbers(BIGMessages[style].m_Stack[0]);
	BIGMessages[style].m_Stack[0].m_pString = nil;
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
	BIGMessages[style].m_Stack[i].m_nNumber[0] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[1] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[2] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[3] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[4] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[5] = -1;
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
RemoveBriefMessage(uint16 i)
{
	if (i != 0) {
		CMessages::BriefMessages[i].m_pText = nil;
		for (; i < NUMBRIEFMESSAGES-1 && CMessages::BriefMessages[i+1].m_pText != nil; i++) {
			CMessages::BriefMessages[i] = CMessages::BriefMessages[i + 1];
		}
		CMessages::BriefMessages[i].m_pText = nil;
	} else {
		CMessages::BriefMessages[0].m_pText = nil;
		for (; i < NUMBRIEFMESSAGES-1 && CMessages::BriefMessages[i+1].m_pText != nil; i++) {
			CMessages::BriefMessages[i] = CMessages::BriefMessages[i + 1];
		}
		CMessages::BriefMessages[i].m_pText = nil;
		CMessages::BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
		if (CMessages::BriefMessages[0].m_pText != nil)
			CMessages::AddToPreviousBriefArray(
				CMessages::BriefMessages[0].m_pText,
				CMessages::BriefMessages[0].m_nNumber[0],
				CMessages::BriefMessages[0].m_nNumber[1],
				CMessages::BriefMessages[0].m_nNumber[2],
				CMessages::BriefMessages[0].m_nNumber[3],
				CMessages::BriefMessages[0].m_nNumber[4],
				CMessages::BriefMessages[0].m_nNumber[5],
				CMessages::BriefMessages[0].m_pString);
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

void
CMessages::ClearAllMessagesDisplayedByGame()
{
	ClearMessages();
	for (int32 i = 0; i < NUMPREVIOUSBRIEFS; i++) {
		PreviousBriefs[i].m_pText = nil;
		PreviousBriefs[i].m_pString = nil;
	}
	CHud::GetRidOfAllHudMessages();
	CUserDisplay::Pager.ClearMessages();
}
