// The old and the new reading of the buttons of a mouse side by side: every number of buttons up to 100000, and numbers by chance
// The helper is there only with GTA_PC_CONTROLS and one of RW_D3D9 and RWLIBS; without them the other half asks for the mouse of glfw
// settings: RW_D3D9
// not compared under: GTA_PC_CONTROLS, without it the file holds none of these functions
// not compared under: RWLIBS, it chooses the same lines as RW_D3D9
// drawn: src/core/PadMouse.cpp a8da82ee6 60c808397
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#define GTA_PC_CONTROLS
typedef uint32 DWORD;struct DIDEVCAPS{DWORD dwSize,dwButtons,dwAxes;};uint32 buttons,axes;bool hasMouse;
struct Mouse{void GetCapabilities(DIDEVCAPS*c){L(c->dwSize);c->dwButtons=buttons;c->dwAxes=axes;}}theMouse,*ps_mouse;
#define PSGLOBAL(v) ps_##v
void*ps_window;void glfwGetCursorPos(void*,double*x,double*y){L(9);*x=hasMouse?5:0;*y=1;}
void _InputInitialiseMouse(){L(1);if(hasMouse)ps_mouse=&theMouse;}
namespace Old {
class CMouseControllerState{public:bool LMB,RMB,MMB,WHEELUP,WHEELDN;CMouseControllerState(){LMB=RMB=MMB=WHEELUP=WHEELDN=false;}};class CMousePointerStateHelper{public:CMouseControllerState GetMouseSetUp();};
#define WITHDINPUT
#ifdef XINPUT
#if !defined(PSAPI_VERSION) || (PSAPI_VERSION > 1)
#pragma comment( lib, "Xinput9_1_0.lib" )
#else
#pragma comment( lib, "Xinput.lib" )
#endif
#endif


#ifdef GTA_PS2
#endif

#ifdef GTA_PC_CONTROLS

#if defined RW_D3D9 || defined RWLIBS
static void
NoteMouseButtons(DWORD numButtons, CMouseControllerState &state)
{
	switch ( numButtons )
	{
		case 3:
		case 4:
		case 5:
		case 6:
		case 7:
		case 8:
			state.MMB = true;

		case 2:
			state.RMB = true;

		case 1:
			state.LMB = true;
	}
}
#endif

CMouseControllerState CMousePointerStateHelper::GetMouseSetUp()
{
	CMouseControllerState state;

#if defined RW_D3D9 || defined RWLIBS
	if ( PSGLOBAL(mouse) == nil )
		_InputInitialiseMouse();

	if ( PSGLOBAL(mouse) != nil )
	{
		DIDEVCAPS devCaps;
		devCaps.dwSize = sizeof(DIDEVCAPS);

		PSGLOBAL(mouse)->GetCapabilities(&devCaps);
		NoteMouseButtons(devCaps.dwButtons, state);

		if ( devCaps.dwAxes == 3 )
		{
			state.WHEELDN = true;
			state.WHEELUP = true;
		}
	}
#else
	// It seems there is no way to get number of buttons on mouse, so assign all buttons if we have mouse.
	double xpos = 1.0f, ypos;
	glfwGetCursorPos(PSGLOBAL(window), &xpos, &ypos);

	if (xpos != 0.f) {
		state.MMB = true;
		state.RMB = true;
		state.LMB = true;
		state.WHEELDN = true;
		state.WHEELUP = true;
	}
#endif

	return state;
}
#endif
}
namespace New {
class CMouseControllerState{public:bool LMB,RMB,MMB,WHEELUP,WHEELDN;CMouseControllerState(){LMB=RMB=MMB=WHEELUP=WHEELDN=false;}};class CMousePointerStateHelper{public:CMouseControllerState GetMouseSetUp();};
// NEW CODE: above stand the stand-ins, below the words of the draft
#define WITHDINPUT
#ifdef XINPUT
#if !defined(PSAPI_VERSION) || (PSAPI_VERSION > 1)
#pragma comment( lib, "Xinput9_1_0.lib" )
#else
#pragma comment( lib, "Xinput.lib" )
#endif
#endif


#ifdef GTA_PS2
#endif

#ifdef GTA_PC_CONTROLS

#if defined RW_D3D9 || defined RWLIBS
static void
NoteMouseButtons(DWORD numButtons, CMouseControllerState &state)
{
	// More than eight buttons count as none
	if ( numButtons > 8 )
		return;

	if ( numButtons >= 3 )
		state.MMB = true;
	if ( numButtons >= 2 )
		state.RMB = true;
	if ( numButtons >= 1 )
		state.LMB = true;
}
#endif

CMouseControllerState CMousePointerStateHelper::GetMouseSetUp()
{
	CMouseControllerState state;

#if defined RW_D3D9 || defined RWLIBS
	if ( PSGLOBAL(mouse) == nil )
		_InputInitialiseMouse();

	if ( PSGLOBAL(mouse) != nil )
	{
		DIDEVCAPS devCaps;
		devCaps.dwSize = sizeof(DIDEVCAPS);

		PSGLOBAL(mouse)->GetCapabilities(&devCaps);
		NoteMouseButtons(devCaps.dwButtons, state);

		if ( devCaps.dwAxes == 3 )
		{
			state.WHEELDN = true;
			state.WHEELUP = true;
		}
	}
#else
	// It seems there is no way to get number of buttons on mouse, so assign all buttons if we have mouse.
	double xpos = 1.0f, ypos;
	glfwGetCursorPos(PSGLOBAL(window), &xpos, &ypos);

	if (xpos != 0.f) {
		state.MMB = true;
		state.RMB = true;
		state.LMB = true;
		state.WHEELDN = true;
		state.WHEELUP = true;
	}
#endif

	return state;
}
#endif
}
// END OF NEW
int main(){int n=0;std::vector<uint32>a,b;for(int k=0;k<2000000;k++){buttons=k<100000?k:R(2)?R(12):sd;axes=R(5);hasMouse=R(9);bool known=R(2);a.clear();b.clear();lg=&a;ps_mouse=known?&theMouse:nil;auto s=Old::CMousePointerStateHelper().GetMouseSetUp();L(s.LMB|s.RMB<<1|s.MMB<<2|s.WHEELUP<<3|s.WHEELDN<<4);lg=&b;ps_mouse=known?&theMouse:nil;auto t=New::CMousePointerStateHelper().GetMouseSetUp();L(t.LMB|t.RMB<<1|t.MMB<<2|t.WHEELUP<<3|t.WHEELDN<<4);
 if(a!=b){printf("differs at %u buttons\n",buttons);return 1;}n++;}printf("same: %d mice\n",n);}
