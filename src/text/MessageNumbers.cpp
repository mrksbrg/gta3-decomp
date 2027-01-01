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
RememberFirstMessage(void)
{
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

struct CNewMessage
{
	wchar *str;
	uint32 time;
	uint16 flag;
	int32 n1;
	int32 n2;
	int32 n3;
	int32 n4;
	int32 n5;
	int32 n6;
	wchar *string;
};

static void
FillMessage(tMessage &message, const CNewMessage &text)
{
	message.m_pText = text.str;
	message.m_nFlag = text.flag;
	message.m_nTime = text.time;
	message.m_nStartTime = CTimer::GetTimeInMilliseconds();
	message.m_nNumber[0] = text.n1;
	message.m_nNumber[1] = text.n2;
	message.m_nNumber[2] = text.n3;
	message.m_nNumber[3] = text.n4;
	message.m_nNumber[4] = text.n5;
	message.m_nNumber[5] = text.n6;
	message.m_pString = text.string;
}

struct CTextNumbers
{
	int32 n1;
	int32 n2;
	int32 n3;
	int32 n4;
	int32 n5;
	int32 n6;
};

static void
FormatTextWithNumbers(wchar *str, const CTextNumbers &numbers)
{
	wchar outstr[512]; // unused
	CMessages::InsertNumberInString(str, { numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 }, outstr);
	CMessages::InsertPlayerControlKeysInString(outstr);
	CMessages::GetWideStringLength(outstr);
}

static int32
FindFreeBigMessage(uint16 style)
{
	int32 i = 0;

	while (i < 4 && CMessages::BIGMessages[style].m_Stack[i].m_pText != nil)
		i++;

	return i;
}

void
CMessages::AddMessageWithNumber(wchar *str, uint32 time, uint16 flag, const CBriefNumbers &numbers)
{
	FormatTextWithNumbers(str, { numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 });

	uint16 i = 0;
	while (i < NUMBRIEFMESSAGES && BriefMessages[i].m_pText != nil)
		i++;

	if (i >= NUMBRIEFMESSAGES) return;

	FillMessage(BriefMessages[i], { str, time, flag, numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6, nil });
	if (i == 0)
		RememberFirstMessage();
}

void 
CMessages::AddMessageJumpQWithNumber(wchar *str, uint32 time, uint16 flag, const CBriefNumbers &numbers)
{
	FormatTextWithNumbers(str, { numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 });

	FillMessage(BriefMessages[0], { str, time, flag, numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6, nil });
	AddToPreviousBriefArray(str, { numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 }, nil);
}

void
CMessages::AddMessageSoonWithNumber(wchar *str, uint32 time, uint16 flag, const CBriefNumbers &numbers)
{
	FormatTextWithNumbers(str, { numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 });

	if (BriefMessages[0].m_pText != nil) {
		for (int32 i = NUMBRIEFMESSAGES-1; i > 1; i--)
			BriefMessages[i] = BriefMessages[i-1];

		FillMessage(BriefMessages[1], { str, time, flag, numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6, nil });
	} else {
		FillMessage(BriefMessages[0], { str, time, flag, numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6, nil });
		AddToPreviousBriefArray(str, { numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 }, nil);
	}
}

void
CMessages::AddBigMessageWithNumber(wchar *str, uint32 time, uint16 style, const CBriefNumbers &numbers)
{
	FormatTextWithNumbers(str, { numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 });

	FillMessage(BIGMessages[style].m_Stack[0], { str, time, 0, numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6, nil });
}

void
CMessages::AddBigMessageWithNumberQ(wchar *str, uint32 time, uint16 style, const CBriefNumbers &numbers)
{
	FormatTextWithNumbers(str, { numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 });

	int32 i = FindFreeBigMessage(style);

	if (i >= 4) return;

	FillMessage(BIGMessages[style].m_Stack[i], { str, time, 0, numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6, nil });
}

static void
FormatTextWithString(wchar *outstr, wchar *text, wchar *str)
{
	CMessages::WideStringCopy(outstr, text, 256);
	CMessages::InsertStringInString(outstr, str);
	CMessages::InsertPlayerControlKeysInString(outstr);
	CMessages::GetWideStringLength(outstr);
}

void
CMessages::AddMessageWithString(wchar *text, uint32 time, uint16 flag, wchar *str)
{
	wchar outstr[512]; // unused
	FormatTextWithString(outstr, text, str);

	int32 i = 0;
	while (i < NUMBRIEFMESSAGES && BriefMessages[i].m_pText != nil)
		i++;

	if (i >= NUMBRIEFMESSAGES) return;

	FillMessage(BriefMessages[i], { text, time, flag, -1, -1, -1, -1, -1, -1, str });
	if (i == 0)
		RememberFirstMessage();
}

void
CMessages::AddMessageJumpQWithString(wchar *text, uint32 time, uint16 flag, wchar *str)
{
	wchar outstr[512]; // unused
	FormatTextWithString(outstr, text, str);

	FillMessage(BriefMessages[0], { text, time, flag, -1, -1, -1, -1, -1, -1, str });
	AddToPreviousBriefArray(text, { -1, -1, -1, -1, -1, -1 }, str);
}
