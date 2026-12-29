#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "skeleton.h"
#include "platform.h"
#include "win.h"
#include "debugmenu.h"
#include "main.h"
#include "SceneEdit.h"

namespace harness {

static void
AddAnswer(const void *data, int32 size)
{
	for(int32 i = 0; i < size; i++)
		gAnswers = (gAnswers ^ ((const uint8*)data)[i]) * 1099511628211ULL;
}

// "input=messages": the game's window gets a message of Windows for every key in turn, with and without the mark of
// the keys beside the number block, as from a keyboard; then the pad's buttons come the same way.
bool gMessages;
enum { FIRST_KEY = VK_BACK, KEY_CODES = 0xE0 - FIRST_KEY, KEY_WAYS = 3, KEY_FRAMES = 2, PAD_FRAMES = 2, PAD_WAYS = 4 };

static bool
IsKeyOfTheUser(int32 key)
{
	// the game asks Windows for the real shift key, F12 saves a picture in the game's folder
	return key == VK_SHIFT || key == VK_LSHIFT || key == VK_RSHIFT || key == VK_F12;
}

static void
SendKey(int32 key, int32 way, bool down)
{
	if(IsKeyOfTheUser(key))
		return;
	if(way == 2){ // as with Alt; Windows itself acts on the others
		if(key >= 'A' && key <= 'Z')
			SendMessage(PSGLOBAL(window), down ? WM_SYSKEYDOWN : WM_SYSKEYUP, key, 0);
		return;
	}
	SendMessage(PSGLOBAL(window), down ? WM_KEYDOWN : WM_KEYUP, key, way << 24);
}

static void
SendPadButton(int32 i)
{
	int32 button = i / PAD_FRAMES % 16, way = i / PAD_FRAMES / 16 % PAD_WAYS;
	bool down = i % PAD_FRAMES == 0;
	RsPadButtonStatus status;
	status.padID = way & 1;
	CPad::m_bMapPadOneToPadTwo = way == 2;
	memset(&ControlsManager.m_NewState, 0, sizeof(ControlsManager.m_NewState));
	ControlsManager.m_NewState.rgbButtons[button] = down ? 0x80 : 0;
	RsPadEventHandler(down ? rsPADBUTTONDOWN : rsPADBUTTONUP, &status);
}

void
SendMessages(void)
{
	int32 frame = ViewFrame();
	CPad::TempKeyState = gKeys;
	gAnswers = 1469598103934665603ULL;
	if(FrontEndMenuManager.m_bMenuActive && frame % 8 == 0) // Esc opened it
		FrontEndMenuManager.RequestFrontEndShutDown();
	if(frame >= 0){
		int32 keys = KEY_CODES * KEY_WAYS * KEY_FRAMES, i = frame % (keys + 16 * PAD_WAYS * PAD_FRAMES);
		if(i < keys){
			CPad::m_bMapPadOneToPadTwo = i / KEY_FRAMES % KEY_WAYS == 1 || i / KEY_FRAMES / KEY_WAYS % 2 == 1;
			SendKey(FIRST_KEY + i / KEY_FRAMES / KEY_WAYS, i / KEY_FRAMES % KEY_WAYS, i % KEY_FRAMES == 0);
		}else
			SendPadButton(i - keys);
	}
	gKeys = CPad::TempKeyState;
	AddAnswer(&gKeys, sizeof(gKeys));
	for(int32 i = 0; i < 2; i++){
		AddAnswer(&CPad::GetPad(i)->PCTempKeyState, sizeof(CControllerState));
		AddAnswer(&CPad::GetPad(i)->PCTempJoyState, sizeof(CControllerState));
	}
}

// "input=debugmenu": opens the menu for debugging and goes through its pages, with a page of the driver's own that
// has a number of every type.
bool gDebugMenu;
enum { MENU_TAP = 3, MENU_TAPS = 40, MENU_WAY = 13 };
static struct
{
	int8 i8; int16 i16; int32 i32; int64 i64;
	uint8 u8; uint16 u16; uint32 u32; uint64 u64;
	float f32; double f64;
	int32 calls;
} aNumbers[3];

static void CountCall(void) { aNumbers[0].calls++; }

static void
AddNumbers(const char *page, int32 n, bool wrap, const char **names)
{
	MenuEntry *e[10];
	int32 most = names ? 3 : 100;
	e[0] = DebugMenuAddInt8(page, "int8", &aNumbers[n].i8, CountCall, names ? 1 : 60, names ? 0 : -128, names ? most : 127, names);
	e[1] = DebugMenuAddInt16(page, "int16", &aNumbers[n].i16, nil, names ? 1 : 9000, names ? 0 : -32768, names ? most : 32767, names);
	e[2] = DebugMenuAddInt32(page, "int32", &aNumbers[n].i32, CountCall, names ? 1 : 30, 0, most, names);
	e[3] = DebugMenuAddInt64(page, "int64", &aNumbers[n].i64, nil, names ? 1 : 30, 0, most, names);
	e[4] = DebugMenuAddUInt8(page, "uint8", &aNumbers[n].u8, CountCall, names ? 1 : 70, 0, names ? most : 255, names);
	e[5] = DebugMenuAddUInt16(page, "uint16", &aNumbers[n].u16, nil, names ? 1 : 20000, 0, names ? most : 65535, names);
	e[6] = DebugMenuAddUInt32(page, "uint32", &aNumbers[n].u32, CountCall, names ? 1 : 30, 0, most, names);
	e[7] = DebugMenuAddUInt64(page, "uint64", &aNumbers[n].u64, nil, names ? 1 : 30, 0, most, names);
	e[8] = DebugMenuAddFloat32(page, "float32", &aNumbers[n].f32, CountCall, 0.75f, -1.0f, 2.0f);
	e[9] = DebugMenuAddFloat64(page, "float64", &aNumbers[n].f64, nil, 0.75, -1.0, 2.0);
	for(int32 i = 0; i < ARRAY_SIZE(e); i++)
		DebugMenuEntrySetWrap(e[i], wrap);
}

void
StartDebugMenu(void)
{
	static const char *aNames[] = { "none", "one", "a longer name", "last" };
	gDebugMenu = gUseKeys = true;
	g_GIT_SHA1 = "00000000"; // the menu can show it on the screen, and it differs from build to build
	AddNumbers("~Numbers|Around", 0, true, nil);
	AddNumbers("~Numbers|To the end", 1, false, nil);
	AddNumbers("~Numbers|Names", 2, true, aNames);
	DebugMenuAddCmd("~Numbers", "Count", CountCall);
}

static void
TapInMenu(CMouseControllerState &mouse)
{
	int32 what = GenRange(0, 19);
	if(what < 4)
		gKeys.DOWN = 255;
	else if(what < 7)
		gKeys.UP = 255;
	else if(what < 10)
		gKeys.RIGHT = 255;
	else if(what < 13)
		gKeys.LEFT = 255;
	else if(what < 15)
		gKeys.ENTER = 255;
	else if(what == 15)
		(GenRange(0, 1) ? gKeys.PGUP : gKeys.PGDN) = 255;
	else if(what == 16)
		(GenRange(0, 1) ? mouse.WHEELUP : mouse.WHEELDN) = true;
	else if(what == 17)
		(GenRange(0, 1) ? mouse.LMB : mouse.RMB) = true;
	else{
		mouse.x = GenRange(-120, 120);
		mouse.y = GenRange(-90, 90);
	}
	if(GenRange(0, 5) == 0)
		gKeys.LSHIFT = 255;
}

// back to the first menu and to its top
static bool
GoToMenuTop(int32 step)
{
	if(step < 3)
		gKeys.BACKSP = 255;
	else if(step < 5)
		gKeys.UP = gKeys.LSHIFT = 255;
	return step < 5;
}

static void
GoToMenuPage(int32 step, int32 page)
{
	if(GoToMenuTop(step))
		return;
	if(step < 5 + page)
		gKeys.DOWN = 255;
	else if(step == MENU_WAY - 1)
		gKeys.ENTER = 255;
}

// the driver's own menu is the last one: the first page is sorted by name, and "~" comes after all letters
static void
GoToNumbers(int32 step, int32 page)
{
	if(GoToMenuTop(step))
		return;
	if(step < 7)
		gKeys.DOWN = gKeys.LSHIFT = 255;
	else if(step == 7 || step == MENU_WAY - 1)
		gKeys.ENTER = 255;
	else if(step == 8) // it still stands where it was left
		gKeys.UP = gKeys.LSHIFT = 255;
	else if(step < 9 + page)
		gKeys.DOWN = 255;
}

void
GenDebugMenuFrame(CMouseControllerState &mouse)
{
	int32 frame = ViewFrame(), tap = frame / MENU_TAP - 2;
	CKeyboardState before = gKeys;
	gKeys.Clear();
	// real time and real memory are in these, and the last one writes files
	gbShowTimebars = gbPrintMemoryUsage = CSceneEdit::m_bEditOn = false;
	if(frame == 2){
		gKeys.LCTRL = 255;
		gKeys.VK_KEYS['M'] = 255;
	}
	if(tap < 0)
		return;
	if(tap % 60 == 59){ // a key that stays down repeats itself
		if(frame % MENU_TAP != 0)
			gKeys = before;
		else
			gKeys.DOWN = 255;
		return;
	}
	if(frame % MENU_TAP != 0)
		return;
	int32 step = tap % MENU_TAPS, round = tap / MENU_TAPS;
	if(step >= MENU_WAY)
		TapInMenu(mouse);
	else if(round % 2)
		GoToNumbers(step, round / 2 % 3);
	else
		GoToMenuPage(step, round / 2 % 8);
}

void
HashNumbers(void)
{
	gAnswers = 1469598103934665603ULL;
	for(int32 i = 0; i < ARRAY_SIZE(aNumbers); i++){
#define N(field) AddAnswer(&aNumbers[i].field, sizeof(aNumbers[i].field));
		N(i8) N(i16) N(i32) N(i64) N(u8) N(u16) N(u32) N(u64) N(f32) N(f64) N(calls)
#undef N
	}
}

} // namespace harness

#endif
