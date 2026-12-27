#include "common.h"
#include "Messages.h"
#include "RwHelper.h"
#include "Hud.h"
#include "User.h"
#include "Timer.h"
#include "Text.h"
#include "ControllerConfig.h"
#include "Font.h"

static bool
IsLetterInTildes(wchar *str, int32 i, wchar letter)
{
	return str[i] == '~' && str[i + 1] == letter && str[i + 2] == '~';
}

static bool
IsNumberToken(wchar *str, int32 c)
{
#ifdef MORE_LANGUAGES
	return (CFont::IsJapanese() && str[c] == (0x8000 | '~') && str[c + 1] == (0x8000 | '1') && str[c + 2] == (0x8000 | '~')) ||
		(!CFont::IsJapanese() && IsLetterInTildes(str, c, '1'));
#else
	return str[c] == '~' && str[c + 1] == '1' && str[c + 2] == '~';
#endif
}

static void
WriteDigits(wchar *wNumStr, size_t outLen, wchar *&outstr)
{
	for (int j = 0; j < outLen; )
		*(outstr++) = wNumStr[j++];
}

void
CMessages::InsertNumberInString(wchar *str, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6, wchar *outstr)
{
	char numStr[10];
	wchar wNumStr[10];

	if (str == nil) {
		*outstr = '\0';
		return;
	}

	sprintf(numStr, "%d", n1);
	size_t outLen = strlen(numStr);
	AsciiToUnicode(numStr, wNumStr);
	if (str[0] == 0) {
		*outstr = '\0';
		return;
	}

	int32 size = GetWideStringLength(str);

	int32 i = 0;

	for (int32 c = 0; c < size;) {
		if (IsNumberToken(str, c)) {
			c += 3;
			WriteDigits(wNumStr, outLen, outstr);

			i++;
			switch (i) {
			case 1: sprintf(numStr, "%d", n2); break;
			case 2: sprintf(numStr, "%d", n3); break;
			case 3: sprintf(numStr, "%d", n4); break;
			case 4: sprintf(numStr, "%d", n5); break;
			case 5: sprintf(numStr, "%d", n6); break;
			}
			outLen = strlen(numStr);
			AsciiToUnicode(numStr, wNumStr);
		} else {
			*(outstr++) = str[c++];
		}
	}
	*outstr = '\0';
}

static bool
IsMissing(wchar *str1, wchar *str2)
{
	return !str1 || !str2;
}

static void
InsertString(wchar *str2, int32 str2_size, wchar *tempstr, uint16 &i)
{
	for (int j = 0; j < str2_size; j++) {
		tempstr[i++] = str2[j];
	}
}

#ifdef MORE_LANGUAGES
static bool
IsJapaneseStringToken(wchar *_str1)
{
	return CFont::IsJapanese() && *_str1 == (0x8000 | '~') && *(_str1 + 1) == (0x8000 | 'a') && *(_str1 + 2) == (0x8000 | '~');
}
#endif

static bool
IsStringToken(wchar *_str1)
{
#ifdef MORE_LANGUAGES
	return IsJapaneseStringToken(_str1)
		|| (*_str1 == '~' && *(_str1 + 1) == 'a' && *(_str1 + 2) == '~');
#else
	return *_str1 == '~' && *(_str1 + 1) == 'a' && *(_str1 + 2) == '~';
#endif
}

void
CMessages::InsertStringInString(wchar *str1, wchar *str2)
{
	wchar tempstr[256];

	if (IsMissing(str1, str2)) return;

	int32 str1_size = GetWideStringLength(str1);
	int32 str2_size = GetWideStringLength(str2);
	int32 total_size = str1_size + str2_size;
	
	wchar *_str1 = str1;
	uint16 i;
	for (i = 0; i < total_size; ) {
		if (IsStringToken(_str1)) {
			_str1 += 3;
			InsertString(str2, str2_size, tempstr, i);
		} else {
			tempstr[i++] = *(_str1++);
		}
	}
	tempstr[i] = '\0';

	for (i = 0; i < total_size; i++)
		str1[i] = tempstr[i];

	while (i < 256)
		str1[i++] = '\0';
}

#ifdef GTA_PC_CONTROLS
#ifdef MORE_LANGUAGES
static bool
IsJapaneseKeyToken(wchar *str, int32 i)
{
	return CFont::IsJapanese() && str[i] == (0x8000 | '~') && str[i + 1] == (0x8000 | 'k') && str[i + 2] == (0x8000 | '~');
}
#endif

static bool
IsKeyToken(wchar *str, int32 i)
{
#ifdef MORE_LANGUAGES
	return IsJapaneseKeyToken(str, i) ||
		(!CFont::IsJapanese() && IsLetterInTildes(str, i, 'k'));
#else
	return str[i] == '~' && str[i + 1] == 'k' && str[i + 2] == '~';
#endif
}
#endif

#ifdef GTA_PC_CONTROLS
static void
MoveKeyNames(wchar *keybuf, uint16 keybuf_size, wchar *&_outstr)
{
	for (uint16 j = 0; j < keybuf_size; j++) {
		*(_outstr++) = keybuf[j];
		keybuf[j] = '\0';
	}
}
#endif

#ifdef GTA_PC_CONTROLS
static void
WriteKeysOfAction(wchar *str, uint16 &i, wchar *keybuf, wchar *&_outstr)
{
	bool done = false;
	for (int32 cont = 0; cont < MAX_CONTROLLERACTIONS && !done; cont++) {
		uint16 contSize = CMessages::GetWideStringLength(ControlsManager.m_aActionNames[cont]);
		if (contSize != 0) {
			if (CMessages::WideStringCompare(&str[i], ControlsManager.m_aActionNames[cont], contSize)) {
				done = true;
				ControlsManager.GetWideStringOfCommandKeys(cont, keybuf, 256);
				uint16 keybuf_size = CMessages::GetWideStringLength(keybuf);
				MoveKeyNames(keybuf, keybuf_size, _outstr);
				i += contSize + 1;
			}
		}
	}
}
#endif

void
CMessages::InsertPlayerControlKeysInString(wchar *str)
{
#ifdef GTA_PC_CONTROLS
	uint16 i;
	wchar outstr[256];
	wchar keybuf[256];

	if (!str) return;
	uint16 strSize = GetWideStringLength(str);
	memset(keybuf, 0, 256*sizeof(wchar));

	wchar *_outstr = outstr;
	for (i = 0; i < strSize;) {
		if (IsKeyToken(str, i)) {
			i += 4;
			WriteKeysOfAction(str, i, keybuf, _outstr);
		} else {
			*(_outstr++) = str[i++];
		}
	}
	*_outstr = '\0';

	for (i = 0; i < GetWideStringLength(outstr); i++)
		str[i] = outstr[i];

	while (i < 256)
		str[i++] = '\0';
#endif
}
