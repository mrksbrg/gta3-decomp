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

// The numbers after the first one
struct tNextNumbers
{
	int32 n2;
	int32 n3;
	int32 n4;
	int32 n5;
	int32 n6;
};

static void
PrintNextNumber(char *numStr, int32 i, const tNextNumbers &numbers)
{
	switch (i) {
	case 1: sprintf(numStr, "%d", numbers.n2); break;
	case 2: sprintf(numStr, "%d", numbers.n3); break;
	case 3: sprintf(numStr, "%d", numbers.n4); break;
	case 4: sprintf(numStr, "%d", numbers.n5); break;
	case 5: sprintf(numStr, "%d", numbers.n6); break;
	}
}

void
CMessages::InsertNumberInString(wchar *str, const CBriefNumbers &numbers, wchar *outstr)
{
	char numStr[10];
	wchar wNumStr[10];

	if (str == nil) {
		*outstr = '\0';
		return;
	}

	sprintf(numStr, "%d", numbers.n1);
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
			PrintNextNumber(numStr, i, { numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6 });
			outLen = strlen(numStr);
			AsciiToUnicode(numStr, wNumStr);
		} else {
			*(outstr++) = str[c++];
		}
	}
	*outstr = '\0';
}
