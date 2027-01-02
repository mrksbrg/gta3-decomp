// The old and the new camera buttons of a pad side by side: every mode with every state of the buttons, and every position of the stick
// settings: FIX_BUGS, INVERT_LOOK_FOR_PAD, DETECT_PAD_INPUT_SWITCH
// drawn: src/core/PadCamera.cpp a8da82ee6 ad0d295b9
// missed: PadCamera.cpp:381 `>` -> `>=` return (int16) ( (axis + ( ( axis > 0 ) ? -85 : 85) ), the size of axis is above the dead zone here, so it is never 0
// missed: PadCamera.cpp:385 `0` -> `1` return (int16) ( (axis + ( ( axis > 0 ) ? -mouseDeadZone : mouseDeadZone) ), the size of axis is above the dead zone here, so it is never 0
// missed: PadCamera.cpp:381 `0` -> `1` return (int16) ( (axis + ( ( axis > 0 ) ? -85 : 85) ), the size of axis is above the dead zone here, so it is never 0
// missed: PadCamera.cpp:384 `>` -> `>=` else if ( TheCamera.Cams[0].Using3rdPersonMouseCam() && Abs(axis) > mouseDeadZone ), at the edge both answers are 0
// missed: PadCamera.cpp:385 `>` -> `>=` return (int16) ( (axis + ( ( axis > 0 ) ? -mouseDeadZone : mouseDeadZone) ), the size of axis is above the dead zone here, so it is never 0
// missed: LookAroundWithStick: ` >= ` for ` > ` in `return (int16) ( (axis + ( ( axis > 0 ) ? -mouseDeadZone : mouseDeadZone) )`, the size of axis is above the dead zone here, so it is never 0
// missed: CPad::ForceCameraBehindPlayer: `;` for `break;` in `break;`, it stands behind a return
// missed: LookAroundWithStick: ` >= ` for ` > ` in `return (int16) ( (axis + ( ( axis > 0 ) ? -85 : 85) )`, the size of axis is above the dead zone here, so it is never 0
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
#define Abs(a) ((a) < 0 ? -(a) : (a))
struct Cam_{bool mouse;bool Using3rdPersonMouseCam(){L(1);return mouse;}};struct{Cam_ Cams[1];}TheCamera;
struct State_{int16 LeftStickX,LeftStickY,RightStickX,RightStickY,LeftShoulder1,DPadUp,DPadDown,DPadLeft,DPadRight,Square,Triangle,Cross,Circle,Select;};
struct PadData{State_ NewState,OldState;int16 Mode;bool off,behind;};bool byPad,invert;
namespace Old {
struct CPad:PadData{static CPad pads[2];static bool&IsAffectedByController;static bool&bInvertLook4Pad;static CPad*GetPad(int i){L(2+i);return&pads[i];}bool ArePlayerControlsDisabled(){L(4);return off;}bool GetLookBehindForPed(){L(5);return behind;}
bool CycleCameraModeUpJustDown(void);bool CycleCameraModeDownJustDown(void);bool ForceCameraBehindPlayer(void);bool SniperZoomIn(void);bool SniperZoomOut(void);int16 SniperModeLookLeftRight(void);int16 SniperModeLookUpDown(void);int16 LookAroundLeftRight(void);int16 LookAroundUpDown(void);};
CPad CPad::pads[2];bool&CPad::IsAffectedByController=byPad;bool&CPad::bInvertLook4Pad=invert;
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

static bool
IsJustDown(int16 now, int16 before)
{
	return !!(now && !before);
}

#ifdef DETECT_PAD_INPUT_SWITCH
#define CURMODE (IsAffectedByController ? Mode : 0)
#else
#define CURMODE (Mode)
#endif

static bool
IsCameraModeButton(int16 mode, bool usualButton, bool firstModeButton)
{
	switch (mode)
	{
		case 0:
		case 2:
		case 3:
		{
			return usualButton;

			break;
		}

		case 1:
		{
			return firstModeButton;

			break;
		}
	}

	return false;
}

bool CPad::CycleCameraModeUpJustDown(void)
{
	return IsCameraModeButton(CURMODE, IsJustDown(NewState.Select, OldState.Select), IsJustDown(NewState.DPadUp, OldState.DPadUp));
}

bool CPad::CycleCameraModeDownJustDown(void)
{
	return IsCameraModeButton(CURMODE, false, IsJustDown(NewState.DPadDown, OldState.DPadDown));
}

bool CPad::ForceCameraBehindPlayer(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return !!NewState.LeftShoulder1;

			break;
		}

		case 2:
		{
			return !!NewState.Triangle;

			break;
		}

		case 3:
		{
			return !!NewState.Circle;

			break;
		}
	}

	return false;
}

static bool
IsZoomButton(int16 mode, bool usualButton, bool secondModeButton)
{
	switch (mode)
	{
		case 0:
		case 1:
		case 3:
		{
			return usualButton;

			break;
		}

		case 2:
		{
			return secondModeButton;

			break;
		}
	}

	return false;
}

bool CPad::SniperZoomIn(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsZoomButton(CURMODE, !!NewState.Square, !!NewState.Triangle);
}

bool CPad::SniperZoomOut(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsZoomButton(CURMODE, !!NewState.Cross, !!NewState.Square);
}

#undef CURMODE

int16 CPad::SniperModeLookLeftRight(void)
{
	int16 axis = NewState.LeftStickX;
	int16 dpad = (NewState.DPadRight - NewState.DPadLeft) / 2;

	if ( Abs(axis) > Abs(dpad) )
		return axis;
	else
		return dpad;
}

int16 CPad::SniperModeLookUpDown(void)
{
	int16 axis = NewState.LeftStickY;
	int16 dpad;
#ifdef FIX_BUGS
	axis = -axis;
#endif
#ifndef INVERT_LOOK_FOR_PAD
	dpad = (NewState.DPadUp - NewState.DPadDown) / 2;
#else
	if (CPad::bInvertLook4Pad) {
		axis = -axis;
		dpad = (NewState.DPadDown - NewState.DPadUp) / 2;
	} else {
		dpad = (NewState.DPadUp - NewState.DPadDown) / 2;
	}
#endif

	if ( Abs(axis) > Abs(dpad) )
		return axis;
	else
		return dpad;
}

int16 CPad::LookAroundLeftRight(void)
{
	float axis = GetPad(0)->NewState.RightStickX;

	if ( Abs(axis) > 85 && !GetLookBehindForPed() )
		return (int16) ( (axis + ( ( axis > 0 ) ? -85 : 85) )
							* (127.0f / 32.0f) ); // 3.96875f

	else if ( TheCamera.Cams[0].Using3rdPersonMouseCam() && Abs(axis) > 10 )
		return (int16) ( (axis + ( ( axis > 0 ) ? -10 : 10) )
							* (127.0f / 64.0f) ); // 1.984375f

	return 0;
}

int16 CPad::LookAroundUpDown(void)
{
	int16 axis = GetPad(0)->NewState.RightStickY;

#ifdef FIX_BUGS
	axis = -axis;
#endif
#ifdef INVERT_LOOK_FOR_PAD
	if (CPad::bInvertLook4Pad)
		axis = -axis;
#endif

	if ( Abs(axis) > 85 && !GetLookBehindForPed() )
		return (int16) ( (axis + ( ( axis > 0 ) ? -85 : 85) )
							* (127.0f / 32.0f) ); // 3.96875f

	else if ( TheCamera.Cams[0].Using3rdPersonMouseCam() && Abs(axis) > 40 )
		return (int16) ( (axis + ( ( axis > 0 ) ? -40 : 40) )
							* (127.0f / 64.0f) ); // 1.984375f

	return 0;
}
}
namespace New {
struct CPad:PadData{static CPad pads[2];static bool&IsAffectedByController;static bool&bInvertLook4Pad;static CPad*GetPad(int i){L(2+i);return&pads[i];}bool ArePlayerControlsDisabled(){L(4);return off;}bool GetLookBehindForPed(){L(5);return behind;}
bool CycleCameraModeUpJustDown(void);bool CycleCameraModeDownJustDown(void);bool ForceCameraBehindPlayer(void);bool SniperZoomIn(void);bool SniperZoomOut(void);int16 SniperModeLookLeftRight(void);int16 SniperModeLookUpDown(void);int16 LookAroundLeftRight(void);int16 LookAroundUpDown(void);};
CPad CPad::pads[2];bool&CPad::IsAffectedByController=byPad;bool&CPad::bInvertLook4Pad=invert;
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

static bool
IsJustDown(int16 now, int16 before)
{
	return !!(now && !before);
}

#ifdef DETECT_PAD_INPUT_SWITCH
#define CURMODE (IsAffectedByController ? Mode : 0)
#else
#define CURMODE (Mode)
#endif

// In one of the four modes of the pad another button does this
static bool
IsButtonOfMode(int16 mode, int16 otherMode, bool usualButton, bool otherButton)
{
	if (mode == otherMode)
		return otherButton;

	return mode >= 0 && mode <= 3 && usualButton;
}

bool CPad::CycleCameraModeUpJustDown(void)
{
	return IsButtonOfMode(CURMODE, 1, IsJustDown(NewState.Select, OldState.Select), IsJustDown(NewState.DPadUp, OldState.DPadUp));
}

bool CPad::CycleCameraModeDownJustDown(void)
{
	return IsButtonOfMode(CURMODE, 1, false, IsJustDown(NewState.DPadDown, OldState.DPadDown));
}

bool CPad::ForceCameraBehindPlayer(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return !!NewState.LeftShoulder1;

			break;
		}

		case 2:
		{
			return !!NewState.Triangle;

			break;
		}

		case 3:
		{
			return !!NewState.Circle;

			break;
		}
	}

	return false;
}

bool CPad::SniperZoomIn(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsButtonOfMode(CURMODE, 2, !!NewState.Square, !!NewState.Triangle);
}

bool CPad::SniperZoomOut(void)
{
	if ( ArePlayerControlsDisabled() )
		return false;

	return IsButtonOfMode(CURMODE, 2, !!NewState.Cross, !!NewState.Square);
}

#undef CURMODE

int16 CPad::SniperModeLookLeftRight(void)
{
	int16 axis = NewState.LeftStickX;
	int16 dpad = (NewState.DPadRight - NewState.DPadLeft) / 2;

	if ( Abs(axis) > Abs(dpad) )
		return axis;
	else
		return dpad;
}

int16 CPad::SniperModeLookUpDown(void)
{
	int16 axis = NewState.LeftStickY;
	int16 dpad;
#ifdef FIX_BUGS
	axis = -axis;
#endif
#ifndef INVERT_LOOK_FOR_PAD
	dpad = (NewState.DPadUp - NewState.DPadDown) / 2;
#else
	if (CPad::bInvertLook4Pad) {
		axis = -axis;
		dpad = (NewState.DPadDown - NewState.DPadUp) / 2;
	} else {
		dpad = (NewState.DPadUp - NewState.DPadDown) / 2;
	}
#endif

	if ( Abs(axis) > Abs(dpad) )
		return axis;
	else
		return dpad;
}

static int16
LookAroundWithStick(CPad *pad, float axis, int mouseDeadZone)
{
	if ( Abs(axis) > 85 && !pad->GetLookBehindForPed() )
		return (int16) ( (axis + ( ( axis > 0 ) ? -85 : 85) )
							* (127.0f / 32.0f) ); // 3.96875f

	else if ( TheCamera.Cams[0].Using3rdPersonMouseCam() && Abs(axis) > mouseDeadZone )
		return (int16) ( (axis + ( ( axis > 0 ) ? -mouseDeadZone : mouseDeadZone) )
							* (127.0f / 64.0f) ); // 1.984375f

	return 0;
}

int16 CPad::LookAroundLeftRight(void)
{
	float axis = GetPad(0)->NewState.RightStickX;

	return LookAroundWithStick(this, axis, 10);
}

int16 CPad::LookAroundUpDown(void)
{
	int16 axis = GetPad(0)->NewState.RightStickY;

#ifdef FIX_BUGS
	axis = -axis;
#endif
#ifdef INVERT_LOOK_FOR_PAD
	if (CPad::bInvertLook4Pad)
		axis = -axis;
#endif

	return LookAroundWithStick(this, axis, 40);
}
}
// END OF NEW
template<class P>void all(P&p){L(p.CycleCameraModeUpJustDown());L(p.CycleCameraModeDownJustDown());L(p.ForceCameraBehindPlayer());L(p.SniperZoomIn());L(p.SniperZoomOut());L(p.SniperModeLookLeftRight());L(p.SniperModeLookUpDown());}
template<class P>void look(P&p){L(p.LookAroundLeftRight());L(p.LookAroundUpDown());}
int main(){int n=0;std::vector<uint32>a,b;PadData d;for(int k=0;k<1500000;k++){int16*f=(int16*)&d.NewState;for(int i=0;i<28;i++)f[i]=R(2)?0:i%14<4?(int)R(256)-128:R(4)?255:R(256);d.Mode=(int)R(8)-2;d.off=R(8)==0;d.behind=R(3)==0;byPad=R(3);invert=R(2);TheCamera.Cams[0].mouse=R(2);
 int w=R(2);Old::CPad::pads[w^1]=Old::CPad();New::CPad::pads[w^1]=New::CPad();Old::CPad&o=Old::CPad::pads[w];New::CPad&q=New::CPad::pads[w];static_cast<PadData&>(o)=d;static_cast<PadData&>(q)=d;a.clear();lg=&a;all(o);look(o);b.clear();lg=&b;all(q);look(q);if(a!=b){printf("differs at pad %d, mode %d\n",k,d.Mode);return 1;}n++;}
 for(int x=-4000;x<=4000;x++)for(int s=0;s<8;s++){Old::CPad&o=Old::CPad::pads[0];New::CPad&q=New::CPad::pads[0];o.NewState.RightStickX=o.NewState.RightStickY=q.NewState.RightStickX=q.NewState.RightStickY=x;o.behind=q.behind=s&1;invert=s>>1&1;TheCamera.Cams[0].mouse=s>>2;a.clear();lg=&a;look(o);b.clear();lg=&b;look(q);if(a!=b){printf("differs at stick %d, %d\n",x,s);return 1;}n++;}
 printf("same: %d pads\n",n);}
