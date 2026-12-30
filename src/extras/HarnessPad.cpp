#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "buttons": what each question about the pad answers, in all four modes of the controller, for each button that is held,
// has just been pressed or just let go, alone and with others, and for each stick on both sides, weaker and stronger than
// the cross of the same direction. The pad of the game is put back afterwards, so nothing else in the run changes.
enum { PAD_BUTTONS = 17, PAD_STICKS = 4, PADS_A_FRAME = 40 };
static uint32 gPadDice = 12345;

static int32
RollPadDice(int32 sides)
{
	gPadDice = gPadDice*1664525 + 1013904223;
	return (gPadDice >> 16) % sides;
}

static void
HashPadAnswers(CPad *pad)
{
	const int32 answers[] = {
		pad->GetSteeringLeftRight(), pad->GetSteeringUpDown(), pad->GetCarGunUpDown(), pad->GetCarGunLeftRight(),
		pad->GetPedWalkLeftRight(), pad->GetPedWalkUpDown(), pad->GetAnalogueUpDown(), pad->GetLookLeft(), pad->GetLookRight(),
		pad->GetLookBehindForCar(), pad->GetLookBehindForPed(), pad->GetHorn(), pad->HornJustDown(), pad->GetCarGunFired(),
		pad->CarGunJustDown(), pad->GetHandBrake(), pad->GetBrake(), pad->GetExitVehicle(), pad->ExitVehicleJustDown(),
		pad->GetWeapon(), pad->WeaponJustDown(), pad->GetAccelerate(), pad->CycleCameraModeUpJustDown(),
		pad->CycleCameraModeDownJustDown(), pad->ChangeStationJustDown(), pad->CycleWeaponLeftJustDown(),
		pad->CycleWeaponRightJustDown(), pad->GetTarget(), pad->TargetJustDown(), pad->JumpJustDown(), pad->GetSprint(),
		pad->ShiftTargetLeftJustDown(), pad->ShiftTargetRightJustDown(), pad->ForceCameraBehindPlayer(), pad->SniperZoomIn(),
		pad->SniperZoomOut(), pad->SniperModeLookLeftRight(), pad->SniperModeLookUpDown(), pad->LookAroundLeftRight(),
		pad->LookAroundUpDown()
	};
	for(int32 i = 0; i < ARRAY_SIZE(answers); i++)
		gButtonHash.I32(answers[i]);
}

static void
PressButtons(CControllerState &state, int32 held)
{
	static int16 CControllerState::*const buttons[PAD_BUTTONS] = { &CControllerState::LeftShoulder1, &CControllerState::LeftShoulder2,
		&CControllerState::RightShoulder1, &CControllerState::RightShoulder2, &CControllerState::DPadUp, &CControllerState::DPadDown,
		&CControllerState::DPadLeft, &CControllerState::DPadRight, &CControllerState::Start, &CControllerState::Select,
		&CControllerState::Square, &CControllerState::Triangle, &CControllerState::Cross, &CControllerState::Circle,
		&CControllerState::LeftShock, &CControllerState::RightShock, &CControllerState::NetworkTalk };
	for(int32 i = 0; i < PAD_BUTTONS; i++)
		state.*buttons[i] = held >> i & 1 ? 255 : 0;
}

// `turn` below 0: all of them, at random
static void
MoveSticks(CControllerState &state, int32 turn)
{
	static int16 CControllerState::*const sticks[PAD_STICKS] = { &CControllerState::LeftStickX, &CControllerState::LeftStickY,
		&CControllerState::RightStickX, &CControllerState::RightStickY };
	static const int16 ways[] = { 0, 60, -60, 128, -128, 100, -100, 20, -20 };
	for(int32 i = 0; i < PAD_STICKS; i++){
		int32 way = 0;
		if(turn < 0)
			way = RollPadDice(ARRAY_SIZE(ways));
		else if(turn % PAD_STICKS == i)
			way = turn / PAD_STICKS % ARRAY_SIZE(ways);
		state.*sticks[i] = ways[way];
	}
}

enum { TAP, HOLD, RELEASE, PRESS_MORE, CHANGE_MORE, NUM_PRESSES };

static void
HoldPad(CPad *pad, int32 turn, int32 one)
{
	int32 what = turn / PAD_BUTTONS % NUM_PRESSES;
	int32 some = one | 1 << RollPadDice(PAD_BUTTONS) | 1 << RollPadDice(PAD_BUTTONS);
	const int32 now[NUM_PRESSES] = { one, one, 0, some, some };
	const int32 old[NUM_PRESSES] = { 0, one, one, 0, what == CHANGE_MORE ? 1 << RollPadDice(PAD_BUTTONS) : 0 };
	PressButtons(pad->NewState, now[what]);
	PressButtons(pad->OldState, old[what]);
}

void
UpdateButtons(void)
{
	int32 frame = ViewFrame();
	if(frame < 0)
		return;
	CPad *pad = CPad::GetPad(0);
	CPad before = *pad;
	bool byController = CPad::IsAffectedByController;
	pad->Mode = frame % 4;
	CPad::IsAffectedByController = frame / 4 % 8 != 7;
	for(int32 i = 0; i < PADS_A_FRAME; i++){
		int32 turn = frame / 4 * PADS_A_FRAME + i;
		HoldPad(pad, turn, 1 << i % PAD_BUTTONS);
		MoveSticks(pad->NewState, i & 1 ? -1 : turn / 2);
		pad->DisablePlayerControls = i % 20 == 19 ? PLAYERCONTROL_PHONE : PLAYERCONTROL_ENABLED;
		HashPadAnswers(pad);
	}
	if(gTrace && frame % 200 < 4)
		fprintf(gTrace, "# buttons at frame %d: mode %d, %d ways to hold the pad\n", gFrame, pad->Mode, PADS_A_FRAME);
	*pad = before;
	CPad::IsAffectedByController = byController;
}

} // namespace harness

#endif
