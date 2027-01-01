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

void CPad::Update(int16 pad)
{
	OldState = NewState;

#ifdef GTA_PS2
	if(pad != 0)
		bObsoleteControllerMessage = false;

	//int iPressureBtn;
	int i;
	int16 id;
	int16 ext_id=0;
	int16 state;
	unsigned short tpad;
	unsigned char rdata[32];

	state = scePadGetState(pad, 0);

	switch(Phase)
	{
	case 0:
		if (state != scePadStateStable && state != scePadStateFindCTP1)
			break;
		id = scePadInfoMode(pad, 0, InfoModeCurID, 0);
		if (id==0) break;

		ext_id = scePadInfoMode(pad, 0, InfoModeCurExID, 0);
		if (ext_id>0) id = ext_id;

		ChoosePhaseByController(this, id);
		break;

		// Analog Controller (old dualshock)
	case 40: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(pad, 0, InfoModeIdTable, -1)==0)
		{
			Phase = 99;
			break;
		}
		Phase++;

	case 41: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(pad, 0, 1, 3)==1) Phase++;
		break;

	case 42: // Analog controller: Check state of previous request
		FinishLockRequest(this, pad, 0);
		break;

		// DualShock 2 Controller
	case 50: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(pad, 0, InfoModeIdTable, -1)==0)
		{
			Phase = 99;
			break;
		}
		Phase++;

	case 51: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(pad, 0, 1, 3)==1) Phase++;
		break;

	case 52: // Analog controller: Check state of previous request
		FinishLockRequest(this, pad, 70);
		break;

	case 70: // DualShock 2 check pressure sensitive possible
		if (scePadInfoPressMode(pad, 0)==1)
		{
			Phase = 76;
			break;
		}
		Phase = 99;
		break;

	case 76: // DualShock2 enable pressure sensitive mode (asynchronous function)
		if (scePadEnterPressMode(pad, 0)==1) Phase++;
		break;

	case 77: // Dualshock2 check status of request pressure sensitive mode
		FinishPressureRequest(this, pad);
		break;

		// DualShock 2 Controller
	case 80: // Set motors
		AlignMotors(this, pad);
		break;


	case 81:
		FinishSettingMotors(this, pad);

		break;

	default:
		if ( state == scePadStateError ) break;

		if ( state == scePadStateStable || state == scePadStateFindCTP1 )
		{
			UpdateShake(this, pad);

			if (scePadRead( pad, 0, rdata )==0)
			{
				NewState.Clear();
				break;
			}

			if ((rdata[0] == 0))
			{
				ReadController(this, pad, rdata);

				if ( NewState.IsAnyButtonPressed() )
					LastTimeTouched = CTimer::GetTimeInMilliseconds();

				break;
			}

			RememberHorn(this);
			NewState.Clear();
			return;
		}
		break;
	}

	if ( pad == 0 )
	{
		UpdateNoControllerMessage(this, state);
	}

	RememberHorn(this);

	if ( !bDisplayNoControllerMessage )
		CGame::bDemoMode = false;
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
