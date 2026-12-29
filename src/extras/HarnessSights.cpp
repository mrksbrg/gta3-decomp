#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "sights": every 75 frames another camera for aiming, on foot or in a car, with the player at a wall every second time. The
// mouse, its wheel, the zoom buttons, the sticks and the cross turn and zoom it in turn, in all four modes of the pad.
bool gSights;

enum { SIGHT_FRAMES = 75, SIGHT_WAY_FRAMES = 9 };

static const uint8 aSights[] = {
	CCam::MODE_SNIPER, CCam::MODE_SYPHON, CCam::MODE_M16_1STPERSON, CCam::MODE_SNIPER_RUNABOUT, CCam::MODE_1STPERSON,
	CCam::MODE_SYPHON_CRIM_IN_FRONT, CCam::MODE_ROCKETLAUNCHER, CCam::MODE_SNIPER, CCam::MODE_M16_1STPERSON_RUNABOUT, CCam::MODE_NONE,
	CCam::MODE_ROCKETLAUNCHER_RUNABOUT, CCam::MODE_SNIPER_RUNABOUT, CCam::MODE_1STPERSON_RUNABOUT
};

static int32 gAimTurn;

static void
StartSight(int32 turn)
{
	int32 mode = aSights[turn % ARRAY_SIZE(aSights)];
	DebugCamMode = mode;
	TheCamera.PlayerWeaponMode.Mode = mode == CCam::MODE_SYPHON_CRIM_IN_FRONT ? CCam::MODE_SYPHON : mode;
	TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
	gAimTurn = turn;
	CPad::GetPad(0)->Mode = turn / 2 % 4;
	TurnPlayer(DEGTORAD(70.0f)*turn);
}

// what the camera aims at when the player has someone in sight
static void
MoveAim(int32 frame)
{
	CVector pos = FindPlayerCoors();
	float angle = DEGTORAD(3.0f)*frame + DEGTORAD(100.0f)*gAimTurn;
	TheCamera.m_cvecAimingTargetCoors = pos + CVector(9.0f*Cos(angle), 9.0f*Sin(angle), 2.0f*Sin(angle*0.7f));
}

static void
HashSight(void)
{
	const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	gCamsHash.I32(cam.Mode);
	gCamsHash.F(cam.FOV);
	gCamsHash.F(cam.Alpha);
	gCamsHash.F(cam.Beta);
	gCamsHash.Vec(cam.Source);
	gCamsHash.Vec(cam.Front);
	gCamsHash.Vec(cam.Up);
	gCamsHash.Vec(TheCamera.GetPosition());
}

void
UpdateSights(void)
{
	int32 frame = ViewFrame();
	if(frame < 0 || LivingPlayer() == nil)
		return;
	if(frame == 0){
		ControlsManager.SetMouseButtonAssociatedWithAction(PED_SNIPER_ZOOM_IN, rsMOUSEWHEELUPBUTTON);
		ControlsManager.SetMouseButtonAssociatedWithAction(PED_SNIPER_ZOOM_OUT, rsMOUSEWHEELDOWNBUTTON);
	}
	if(frame % SIGHT_FRAMES == 0)
		StartSight(frame / SIGHT_FRAMES);
	MoveAim(frame);
	HashSight();
}

static int16
StickSwing(int32 turn)
{
	return turn & 1 ? -128 + turn * 7 % 100 : 127 - turn * 11 % 100;
}

static void
MoveMouse(CControllerState&, CMouseControllerState &mouse, int32 turn)
{
	mouse.x = (turn % 9 - 4) * 5.0f;
	mouse.y = (turn % 5 - 2) * 6.0f;
}

static void
LookDown(CControllerState&, CMouseControllerState &mouse, int32)
{
	mouse.y = -150.0f;
}

// The game also asks the buttons for the zoom when the wheel turns.
static void
TurnWheel(CControllerState &pad, CMouseControllerState &mouse, int32 turn)
{
	mouse.WHEELUP = turn % 3 != 0;
	mouse.WHEELDN = !mouse.WHEELUP;
	pad.Square = mouse.WHEELUP ? 255 : 0;
	pad.Cross = mouse.WHEELDN ? 255 : 0;
}

static void
PressZoom(CControllerState &pad, CMouseControllerState&, int32 turn)
{
	static int16 CControllerState::*const buttons[] = { &CControllerState::Square, &CControllerState::Cross, &CControllerState::Square, &CControllerState::Triangle };
	pad.*buttons[turn % ARRAY_SIZE(buttons)] = 255;
}

static void
PushSticks(CControllerState &pad, CMouseControllerState&, int32 turn)
{
	pad.LeftStickX = StickSwing(turn);
	pad.LeftStickY = StickSwing(turn / 2);
	pad.RightStickX = StickSwing(turn / 3);
	pad.RightStickY = StickSwing(turn + 1);
}

static void
PushCross(CControllerState &pad, CMouseControllerState&, int32 turn)
{
	static int16 CControllerState::*const sides[] = { &CControllerState::DPadLeft, &CControllerState::DPadUp, &CControllerState::DPadRight, &CControllerState::DPadDown };
	pad.*sides[turn % ARRAY_SIZE(sides)] = 255;
}

void
GenSightsFrame(CControllerState &pad, CMouseControllerState &mouse)
{
	static void (*const ways[])(CControllerState &pad, CMouseControllerState &mouse, int32 turn) = { MoveMouse, PressZoom, PushSticks, TurnWheel, PushCross, LookDown, TurnWheel };
	int32 frame = ViewFrame();
	if(frame >= 0)
		ways[frame / SIGHT_WAY_FRAMES % ARRAY_SIZE(ways)](pad, mouse, frame / 3);
}

} // namespace harness

#endif
