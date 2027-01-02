#define WITHDINPUT
#include "common.h"
#include "harness.h"
#include "crossplatform.h"
#include "platform.h"
#ifdef XINPUT
#include <xinput.h>
#if !defined(PSAPI_VERSION) || (PSAPI_VERSION > 1)
#pragma comment( lib, "Xinput9_1_0.lib" )
#else
#pragma comment( lib, "Xinput.lib" )
#endif
#endif

#include "Pad.h"
#include "ControllerConfig.h"
#include "Timer.h"
#include "Frontend.h"
#include "Camera.h"
#include "Game.h"
#include "CutsceneMgr.h"
#include "Font.h"
#include "Hud.h"
#include "Text.h"
#include "Timer.h"
#include "Record.h"
#include "World.h"
#include "Vehicle.h"
#include "Ped.h"
#include "Population.h"
#include "Record.h"
#include "Replay.h"
#include "Weather.h"
#include "Streaming.h"
#include "PathFind.h"
#include "Wanted.h"
#include "General.h"

#ifdef GTA_PS2
#include "eetypes.h"
#include "libpad.h"
#endif

#include "PadReadPS2.h"

#ifdef GTA_PS2
extern unsigned char act_direct[6];
extern unsigned char act_align[6];
static void
FinishPressureRequest(CPad *pPad, int16 pad)
{
	if (scePadGetReqState(pad, 0)==scePadReqStateFaild) pPad->Phase--;
	if (scePadGetReqState(pad, 0)==scePadReqStateComplete)
	{
		pPad->Phase=80;
	}
}
static void
FinishSettingMotors(CPad *pPad, int16 pad)
{
	if ( scePadGetState(pad, 0) != scePadStateExecCmd )
	{
		pPad->Phase = 99;
	}
}
static void
IgnoreDigitalController(CPad *pPad, int16 pad)
{
	pPad->NewState.Clear();
	if ( pad == 0 )
		CPad::bObsoleteControllerMessage = true;
}
static void
ReadController(CPad *pPad, int16 pad, const unsigned char *rdata)
{
	int rterm_id = 0;
	unsigned short paddata;

	paddata = (unsigned short) ( 0xffff ^ ((rdata[2]<<8)|rdata[3]) );
	rterm_id = (rdata[1]);

	if ( (rterm_id>>4) == 7 ) // DUALSHOCK
	{
		if (!CRecordDataForGame::IsPlayingBack() && !CRecordDataForChase::ShouldThisPadBeLeftAlone(pad))
		{
			ReadDualShock(pPad->NewState, rdata, paddata, rterm_id);
		}
	}
	else if ( (rterm_id>>4) == 4 ) // Controller (digital)
	{
		IgnoreDigitalController(pPad, pad);
	}
}
#endif

static void
RememberHorn(CPad *controller)
{
	if ( ++controller->iCurrHornHistory >= CPad::HORNHISTORY_SIZE )
		controller->iCurrHornHistory = 0;

	controller->bHornHistory[controller->iCurrHornHistory] = controller->GetHorn();
}

#ifdef GTA_PS2
static void
RecogniseController(CPad *pPad, int16 pad, int16 state)
{
	if (state != scePadStateStable && state != scePadStateFindCTP1)
		return;
	int16 id = scePadInfoMode(pad, 0, InfoModeCurID, 0);
	if (id==0) return;

	int16 ext_id = scePadInfoMode(pad, 0, InfoModeCurExID, 0);
	if (ext_id>0) id = ext_id;

	ChoosePhaseByController(pPad, id);
}

// Request Lock analog mode (asynchronous)
static void
RequestLock(CPad *pPad, int16 pad)
{
	if (scePadSetMainMode(pad, 0, 1, 3)==1) pPad->Phase++;
}

// Analog Contoller check valid (otherwise fail phase)
static void
CheckAndRequestLock(CPad *pPad, int16 pad)
{
	if (scePadInfoMode(pad, 0, InfoModeIdTable, -1)==0)
	{
		pPad->Phase = 99;
		return;
	}
	pPad->Phase++;
	RequestLock(pPad, pad);
}

// true: the controller was in one of these phases
static bool
LockAnalogMode(CPad *pPad, int16 pad)
{
	switch(pPad->Phase)
	{
	case 40: // Analog Controller (old dualshock)
	case 50: // DualShock 2 Controller
		CheckAndRequestLock(pPad, pad);
		return true;
	case 41:
	case 51:
		RequestLock(pPad, pad);
		return true;
	case 42: // Analog controller: Check state of previous request
		FinishLockRequest(pPad, pad, 0);
		return true;
	case 52: // Analog controller: Check state of previous request
		FinishLockRequest(pPad, pad, 70);
		return true;
	default:
		return false;
	}
}

static void
ChoosePhaseByPressure(CPad *pPad, int16 pad)
{
	pPad->Phase = scePadInfoPressMode(pad, 0)==1 ? 76 : 99;
}

static void
RequestPressure(CPad *pPad, int16 pad)
{
	if (scePadEnterPressMode(pad, 0)==1) pPad->Phase++;
}

// true: the controller was in one of these phases
static bool
SetUpPressureAndMotors(CPad *pPad, int16 pad)
{
	switch(pPad->Phase)
	{
	case 70: // DualShock 2 check pressure sensitive possible
		ChoosePhaseByPressure(pPad, pad);
		return true;
	case 76: // DualShock2 enable pressure sensitive mode (asynchronous function)
		RequestPressure(pPad, pad);
		return true;
	case 77: // Dualshock2 check status of request pressure sensitive mode
		FinishPressureRequest(pPad, pad);
		return true;
	case 80: // Set motors
		AlignMotors(pPad, pad);
		return true;
	case 81:
		FinishSettingMotors(pPad, pad);
		return true;
	default:
		return false;
	}
}

// false: what was read is no good, and the update ends here
static bool
ReadReadyController(CPad *pPad, int16 pad, int16 state)
{
	unsigned char rdata[32];

	if ( state != scePadStateStable && state != scePadStateFindCTP1 )
		return true;

	UpdateShake(pPad, pad);

	if (scePadRead( pad, 0, rdata )==0)
	{
		pPad->NewState.Clear();
		return true;
	}

	if ((rdata[0] == 0))
	{
		ReadController(pPad, pad, rdata);

		if ( pPad->NewState.IsAnyButtonPressed() )
			pPad->LastTimeTouched = CTimer::GetTimeInMilliseconds();

		return true;
	}

	RememberHorn(pPad);
	pPad->NewState.Clear();
	return false;
}

static bool
PassPhase(CPad *pPad, int16 pad, int16 state)
{
	if (pPad->Phase == 0)
	{
		RecogniseController(pPad, pad, state);
		return true;
	}
	if (LockAnalogMode(pPad, pad) || SetUpPressureAndMotors(pPad, pad))
		return true;
	return ReadReadyController(pPad, pad, state);
}

static void
EndDemoMode(void)
{
	if ( !CPad::bDisplayNoControllerMessage )
		CGame::bDemoMode = false;
}

// false: the update ends here
static bool
UpdateFromPS2Controller(CPad *pPad, int16 pad)
{
	if(pad != 0)
		CPad::bObsoleteControllerMessage = false;

	int16 state = scePadGetState(pad, 0);

	if (!PassPhase(pPad, pad, state))
		return false;

	if ( pad == 0 )
		UpdateNoControllerMessage(pPad, state);

	RememberHorn(pPad);

	EndDemoMode();
	return true;
}
#endif

void CPad::Update(int16 pad)
{
	OldState = NewState;

#ifdef GTA_PS2
	if (!UpdateFromPS2Controller(this, pad))
		return;
#endif

#ifdef GTA_PC_CONTROLS
#if (defined GTA_PS2 || defined FIX_BUGS)
	if (!CRecordDataForGame::IsPlayingBack() && !CRecordDataForChase::ShouldThisPadBeLeftAlone(pad))
#endif
	{
		NewState = ReconcileTwoControllersInput(PCTempKeyState, PCTempJoyState);
		NewState = ReconcileTwoControllersInput(PCTempMouseState, NewState);
	}

	PCTempJoyState.Clear();
	PCTempKeyState.Clear();
	PCTempMouseState.Clear();

	ProcessPCSpecificStuff();
#endif

	RememberHorn(this);


	if ( !bDisplayNoControllerMessage )
		CGame::bDemoMode = false;
}
