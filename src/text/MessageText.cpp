#include "common.h"
#include "Messages.h"
#include "RwHelper.h"
#include "Hud.h"
#include "User.h"
#include "Timer.h"
#include "Text.h"
#include "ControllerConfig.h"
#include "Font.h"

uint16
CMessages::GetWideStringLength(wchar *src)
{
	uint16 length = 0;
	while (*(src++)) length++;
	return length;
}

static void
CopyUntilEnd(wchar *dst, wchar *src, uint16 size, int32 &i)
{
	while (i < size - 1) {
		if (!src[i]) break;
		dst[i] = src[i];
		i++;
	}
}

void
CMessages::WideStringCopy(wchar *dst, wchar *src, uint16 size)
{
	int32 i = 0;
	if (src) {
		CopyUntilEnd(dst, src, size, i);
	} else {
		while (i < size - 1)
			dst[i++] = '\0';
	}
	dst[i] = '\0';
}

wchar FixupChar(wchar c)
{
#ifdef MORE_LANGUAGES
	if (CFont::IsJapanese())
		return c & 0x7fff;
#endif
	return c;
}

static bool
HasOtherLength(uint16 len1, uint16 len2, uint16 size)
{
	return len1 != len2 && (len1 < size || len2 < size);
}

bool
CMessages::WideStringCompare(wchar *str1, wchar *str2, uint16 size)
{
	uint16 len1 = GetWideStringLength(str1);
	uint16 len2 = GetWideStringLength(str2);
	if (HasOtherLength(len1, len2, size))
		return false;

	for (int32 i = 0; i < size && FixupChar(str1[i]) != '\0'; i++) {
		if (FixupChar(str1[i]) != FixupChar(str2[i]))
			return false;
	}
	return true;
}

static void
MovePreviousBriefs(int32 i)
{
	if (i == NUMPREVIOUSBRIEFS) i -= 2;
	else i--;

	while (i >= 0) {
		CMessages::PreviousBriefs[i + 1] = CMessages::PreviousBriefs[i];
		i--;
	}
}

static bool
HasSameFirstNumbers(int32 n1, int32 n2, int32 n3, int32 i)
{
	return CMessages::PreviousBriefs[i].m_nNumber[0] == n1
		&& CMessages::PreviousBriefs[i].m_nNumber[1] == n2
		&& CMessages::PreviousBriefs[i].m_nNumber[2] == n3;
}

static bool
HasSameTextAndLastNumber(wchar *text, int32 n6, wchar *string, int32 i)
{
	return CMessages::PreviousBriefs[i].m_nNumber[5] == n6
		&& CMessages::PreviousBriefs[i].m_pText == text
		&& CMessages::PreviousBriefs[i].m_pString == string;
}

static bool
HasSameMiddleNumbers(int32 n4, int32 n5, int32 i)
{
	return CMessages::PreviousBriefs[i].m_nNumber[3] == n4 && CMessages::PreviousBriefs[i].m_nNumber[4] == n5;
}

void
CMessages::AddToPreviousBriefArray(wchar *text, const CBriefNumbers &numbers, wchar *string)
{
	int32 i = 0;
	for (i = 0; i < NUMPREVIOUSBRIEFS && PreviousBriefs[i].m_pText != nil; i++) {
		if (!HasSameFirstNumbers(numbers.n1, numbers.n2, numbers.n3, i))
			continue;
		if (HasSameMiddleNumbers(numbers.n4, numbers.n5, i)
			&& HasSameTextAndLastNumber(text, numbers.n6, string, i))
			return;
	}

	if (i != 0) {
		MovePreviousBriefs(i);
	}
	PreviousBriefs[0].m_pText = text;
	PreviousBriefs[0].m_nNumber[0] = numbers.n1;
	PreviousBriefs[0].m_nNumber[1] = numbers.n2;
	PreviousBriefs[0].m_nNumber[2] = numbers.n3;
	PreviousBriefs[0].m_nNumber[3] = numbers.n4;
	PreviousBriefs[0].m_nNumber[4] = numbers.n5;
	PreviousBriefs[0].m_nNumber[5] = numbers.n6;
	PreviousBriefs[0].m_pString = string;
}
