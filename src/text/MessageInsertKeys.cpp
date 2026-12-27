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

#ifdef GTA_PC_CONTROLS
#ifdef MORE_LANGUAGES
static bool
IsJapaneseKeyToken(wchar *str, int32 i)
{
	return CFont::IsJapanese() && str[i] == (0x8000 | '~') && str[i + 1] == (0x8000 | 'k') && str[i + 2] == (0x8000 | '~');
}
#endif
#endif

#ifdef GTA_PC_CONTROLS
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
