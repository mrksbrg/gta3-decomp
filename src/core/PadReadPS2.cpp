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
#endif

#ifdef GTA_PS2
void
UpdateNoControllerMessage(CPad *controller, int16 state)
{
	CPad::bOldDisplayNoControllerMessage = CPad::bDisplayNoControllerMessage;
	if ( state == scePadStateDiscon )
	{
		CPad::bDisplayNoControllerMessage = true;
		controller->Phase = 0;
	}
	else
		CPad::bDisplayNoControllerMessage = false;
}
#endif

#ifdef GTA_PS2
void
ReadDualShock(CControllerState &NewState, const unsigned char *rdata, unsigned short paddata, int rterm_id)
{
	unsigned short tpad;

#define CLAMP_AXIS(x) (((x) < 43 && (x) >= -42) ? 0 : (((x) > 0) ? (Max((x)-42, 0)*127/85) : Min((x)+42, 0)*127/85))
#define FIX_AXIS(x) CLAMP_AXIS((x)-128)

	tpad = paddata;

	if((rterm_id&0xF) == 9){
		NewState.DPadUp			= rdata[10];
		NewState.DPadUp 		= Min(NewState.DPadUp*4, 255);
		NewState.DPadDown		= rdata[11];
		NewState.DPadDown 		= Min(NewState.DPadDown*4, 255);
		NewState.DPadLeft		= rdata[9];
		NewState.DPadLeft 		= Min(NewState.DPadLeft*4, 255);
		NewState.DPadRight		= rdata[8];
		NewState.DPadRight 		= Min(NewState.DPadRight*4, 255);
		NewState.Triangle		= rdata[12];
		NewState.Triangle 		= Min(NewState.Triangle*4, 255);
		NewState.Cross			= rdata[14];
		NewState.Cross 			= Min(NewState.Cross*4, 255);
		NewState.Square			= rdata[15];
		NewState.Square 		= Min(NewState.Square*4, 255);
		NewState.Circle			= rdata[13];
		NewState.Circle 		= Min(NewState.Circle*4, 255);
		NewState.Start			= ( tpad & SCE_PADstart )  ? 255 : 0;
		NewState.Select			= ( tpad & SCE_PADselect ) ? 255 : 0;
		NewState.LeftShoulder1	= rdata[16];
		NewState.LeftShoulder1 	= Min(NewState.LeftShoulder1*4, 255);
		NewState.LeftShoulder2	= rdata[18];
		NewState.LeftShoulder2 	= Min(NewState.LeftShoulder2*4, 255);
		NewState.RightShoulder1 = rdata[17];
		NewState.RightShoulder1	= Min(NewState.RightShoulder1*4, 255);
		NewState.RightShoulder2 = rdata[19];
		NewState.RightShoulder2	= Min(NewState.RightShoulder2*4, 255);
		NewState.LeftShock		= ( tpad & SCE_PADi )	   ? 255 : 0;
		NewState.RightShock		= ( tpad & SCE_PADj )	   ? 255 : 0;
		NewState.RightStickX	= (short)rdata[4];
		NewState.RightStickY	= (short)rdata[5];
		NewState.LeftStickX		= (short)rdata[6];
		NewState.LeftStickY		= (short)rdata[7];

		NewState.RightStickX = FIX_AXIS(NewState.RightStickX);
		NewState.RightStickY = FIX_AXIS(NewState.RightStickY);
		NewState.LeftStickX	 = FIX_AXIS(NewState.LeftStickX);
		NewState.LeftStickY	 = FIX_AXIS(NewState.LeftStickY);
	}else{
		NewState.DPadUp			= ( tpad & SCE_PADLup )	   ? 255 : 0;
		NewState.DPadDown		= ( tpad & SCE_PADLdown )  ? 255 : 0;
		NewState.DPadLeft		= ( tpad & SCE_PADLleft )  ? 255 : 0;
		NewState.DPadRight		= ( tpad & SCE_PADLright ) ? 255 : 0;
		NewState.Triangle		= ( tpad & SCE_PADRup )	   ? 255 : 0;
		NewState.Cross			= ( tpad & SCE_PADRdown )  ? 255 : 0;
		NewState.Square			= ( tpad & SCE_PADRleft )  ? 255 : 0;
		NewState.Circle			= ( tpad & SCE_PADRright ) ? 255 : 0;
		NewState.Start			= ( tpad & SCE_PADstart )  ? 255 : 0;
		NewState.Select			= ( tpad & SCE_PADselect ) ? 255 : 0;
		NewState.LeftShoulder1	= ( tpad & SCE_PADL1 )	   ? 255 : 0;
		NewState.LeftShoulder2	= ( tpad & SCE_PADL2 )	   ? 255 : 0;
		NewState.RightShoulder1 = ( tpad & SCE_PADR1 )	   ? 255 : 0;
		NewState.RightShoulder2 = ( tpad & SCE_PADR2 )	   ? 255 : 0;
		NewState.LeftShock		= ( tpad & SCE_PADi )	   ? 255 : 0;
		NewState.RightShock		= ( tpad & SCE_PADj )	   ? 255 : 0;
		NewState.RightStickX	= (short)rdata[4];
		NewState.RightStickY	= (short)rdata[5];
		NewState.LeftStickX		= (short)rdata[6];
		NewState.LeftStickY		= (short)rdata[7];

		NewState.RightStickX = FIX_AXIS(NewState.RightStickX);
		NewState.RightStickY = FIX_AXIS(NewState.RightStickY);
		NewState.LeftStickX	 = FIX_AXIS(NewState.LeftStickX);
		NewState.LeftStickY	 = FIX_AXIS(NewState.LeftStickY);
	}
#undef FIX_AXIS
#undef CLAMP_AXIS
}
#endif

#ifdef GTA_PS2
void
ChoosePhaseByController(CPad *controller, int16 id)
{
	switch(id)
	{
	case 4: // Digital controller
		controller->Phase = 40; // Try for analog(dualshock)
		break;
	case 7: // Dualshock2 controller
		controller->Phase = 50;
		break;
	default:
		controller->Phase = 99;
		break;
	}
}
#endif

#ifdef GTA_PS2
void
UpdateShake(CPad *controller, int16 pad)
{
	if ( controller->ShakeDur )
	{
		controller->ShakeDur = Max(controller->ShakeDur - (int32)CTimer::GetTimeStepInMilliseconds(), 0);

		if ( controller->ShakeDur == 0 )
		{
			act_direct[0] = 0;
			act_direct[1] = 0;
			scePadSetActDirect(pad, 0, act_direct);
		}
		else
		{
			act_direct[0] = 0;
			act_direct[1] = (unsigned char) controller->ShakeFreq;
			scePadSetActDirect(pad, 0, act_direct);
		}
	}
}
#endif

#ifdef GTA_PS2
void
FinishLockRequest(CPad *controller, int16 pad, int16 nextPhase)
{
	if (scePadGetReqState(pad, 0)==scePadReqStateFaild)
	{
		controller->Phase--;
	}

	if (scePadGetReqState(pad, 0)==scePadReqStateComplete)
	{
		// Lock mode complete
		controller->Phase=nextPhase; // Accept normal dualshock
	}
}
#endif

#ifdef GTA_PS2
void
AlignMotors(CPad *controller, int16 pad)
{
	int i;

	if (scePadInfoAct(pad, 0, -1, 0)==0)
	{
		controller->Phase = 99;
	}

	act_align[0] = 0; // Offset 0 for motor0
	act_align[1] = 1; // Offset 1 for motor1
	for(i = 2; i < 6; i++)
		act_align[i] = 0xff;

	// Asynchronous function
	if (scePadSetActAlign(pad, 0, act_align))
		controller->Phase++;
}
#endif
