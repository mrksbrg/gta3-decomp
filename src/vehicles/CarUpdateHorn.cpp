#include "common.h"

#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Rubbish.h"
#include "Particle.h"
#include "World.h"
#include "SurfaceTable.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "Remote.h"
#include "Population.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Garages.h"
#include "Ped.h"
#include "Automobile.h"
#include "Wanted.h"
#include "PlayerPed.h"
#include "CarUpdateHelpers.h"
#include "CarUpdateParts.h"

static void
ProcessHornWithSiren(CAutomobile *car)
{
	if(Pads[0].bHornHistory[Pads[0].iCurrHornHistory]){
		SetHornTimer(car);
	}else if(Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+CPad::HORNHISTORY_SIZE-1) % CPad::HORNHISTORY_SIZE] &&
	         !Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+1) % CPad::HORNHISTORY_SIZE]){
		car->m_nCarHornTimer = 0;
		car->m_bSirenOrAlarm = !car->m_bSirenOrAlarm;
	}else
		car->m_nCarHornTimer = 0;
}

static void
ToggleIceCreamJingle(CAutomobile *car)
{
	if(Pads[0].bHornHistory[Pads[0].iCurrHornHistory] &&
	   !Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+CPad::HORNHISTORY_SIZE-1) % CPad::HORNHISTORY_SIZE]){
		car->m_bSirenOrAlarm = !car->m_bSirenOrAlarm;
		printf("m_bSirenOrAlarm toggled to %d\n", car->m_bSirenOrAlarm);
	}
}

static void
ProcessHornOfPlayer(CAutomobile *car)
{
	if(car->GetModelIndex() == MI_MRWHOOP){
		ToggleIceCreamJingle(car);
	}else if(car->UsesSiren(car->GetModelIndex())){
		ProcessHornWithSiren(car);
	}else if(car->GetModelIndex() != MI_YARDIE && !CVehicle::bCheat3){
		if(Pads[0].GetHorn())
			car->m_nCarHornTimer = 1;
		else
			car->m_nCarHornTimer = 0;
	}
}

void
ProcessHorn(CAutomobile *car)
{
	if(car->GetStatus() != STATUS_PLAYER){
		car->ReduceHornCounter();
	}else{
		ProcessHornOfPlayer(car);
	}
}
