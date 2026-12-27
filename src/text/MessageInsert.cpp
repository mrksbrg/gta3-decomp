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
#endif

