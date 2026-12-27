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

void
FindGripForChase(CAutomobile *car, bool &strongGrip1, bool &strongGrip2)
{
	if(IsAttackingWantedPlayer(car)){

		strongGrip1 = true;
		if(FindPlayerSpeed().Magnitude() > 0.4f &&
			car->m_vecMoveSpeed.Magnitude() < 0.3f)
			strongGrip2 = true;
		else if((car->GetPosition() - FindPlayerCoors()).Magnitude() > 50.0f)
			strongGrip2 = true;
	}
}

void
ProcessDriver(CAutomobile *car)
{
	if(car->pDriver){
		if(!car->bDriverLastFrame && car->m_bombType == CARBOMB_ONIGNITIONACTIVE){
			// If someone enters the car and there is a bomb, detonate
			car->m_nBombTimer = 1000;
			car->m_pBlowUpEntity = car->m_pBombRigger;
			if(car->m_pBlowUpEntity)
				car->m_pBlowUpEntity->RegisterReference((CEntity**)&car->m_pBlowUpEntity);
			DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_BOMB_TICK, 1.0f);
		}
		car->bDriverLastFrame = true;

		if(car->IsUpsideDown() && car->CanPedEnterCar()){
			if(ShouldDriverLeaveUpsideDownCar(car))
				car->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, car);
		}
	}else
		car->bDriverLastFrame = false;
}

void
BlendClump(CAutomobile *car)
{
	int clumpAlpha = CVisibilityPlugins::GetClumpAlpha((RpClump*)car->m_rwObject);
	if(car->bFadeOut){
		clumpAlpha -= 8;
		if(clumpAlpha < 0)
			clumpAlpha = 0;
	}else if(clumpAlpha < 255){
		clumpAlpha += 16;
		if(clumpAlpha > 255)
			clumpAlpha = 255;
	}
	CVisibilityPlugins::SetClumpAlpha((RpClump*)car->m_rwObject, clumpAlpha);
}

void
SetSpringOfDamagedWheel(CAutomobile *car, int i, float fwdSpeed)
{
	if(car->Damage.GetWheelStatus(i) == WHEEL_STATUS_MISSING)
		car->m_aSuspensionSpringRatio[i] = 1.0f;
	else if(car->Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST){
		// wheel more bumpy the faster we are
		if(CGeneral::GetRandomNumberInRange(0, (uint16)(40*fwdSpeed) + 98) < 100){
			car->m_aSuspensionSpringRatio[i] += 0.3f*(car->m_aSuspensionLineLength[i]-car->m_aSuspensionSpringLength[i])/car->m_aSuspensionSpringLength[i];
			if(car->m_aSuspensionSpringRatio[i] > 1.0f)
				car->m_aSuspensionSpringRatio[i] = 1.0f;
		}
	}
}

void
ActivateBombOfPlayer(CAutomobile *car)
{
	if(CPad::GetPad(0)->CarGunJustDown()){
		if(car->m_bombType == CARBOMB_TIMED){
			car->m_bombType = CARBOMB_TIMEDACTIVE;
			car->m_nBombTimer = 7000;
			car->m_pBlowUpEntity = FindPlayerPed();
			CGarages::TriggerMessage("GA_12", -1, 3000, -1);
			DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_BOMB_TIMED_ACTIVATED, 1.0f);
		}else if(car->m_bombType == CARBOMB_ONIGNITION){
			car->m_bombType = CARBOMB_ONIGNITIONACTIVE;
			CGarages::TriggerMessage("GA_12", -1, 3000, -1);
			DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_BOMB_ONIGNITION_ACTIVATED, 1.0f);
		}
	}
}

void
ImproveGrip(bool strongGrip2, float &traction, float &acceleration)
{
	traction *= 1.2f;
	acceleration *= 1.4f;
	if(strongGrip2 || CVehicle::bCheat3){
		traction *= 1.3f;
		acceleration *= 1.4f;
	}
}

float
FindRearWheelThrust(CAutomobile *car, float acceleration)
{
	if(mod_HandlingManager.HasRearWheelDrive(car->pHandling->nIdentifier))
		return acceleration;
	return 0.0f;
}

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

void
ProcessHorn(CAutomobile *car)
{
	if(car->GetStatus() != STATUS_PLAYER){
		car->ReduceHornCounter();
	}else{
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
}

void
SpinRotorAndFly(CAutomobile *car)
{
	if (CPad::GetPad(0)->GetCircleJustDown())
		car->m_aWheelSpeed[0] = Max(car->m_aWheelSpeed[0] - 0.03f, 0.0f);
	if (car->m_aWheelSpeed[0] < 0.22f)
		car->m_aWheelSpeed[0] += 0.0001f;
	if (car->m_aWheelSpeed[0] > 0.15f)
		car->FlyingControl(FLIGHT_MODEL_HELI);
}

void
MoveFireForwardInFirstPerson(CAutomobile *car, CVector &damagePos)
{
	if(car == FindPlayerVehicle() && TheCamera.GetLookingForwardFirstPerson())
		if(car->m_fHealth < 250.0f && car->GetStatus() != STATUS_WRECKED){
			if(car->GetModelIndex() == MI_FIRETRUCK)
				damagePos += CVector(0.0f, 3.0f, -0.2f);
			else
				damagePos += CVector(0.0f, 1.2f, -0.8f);
		}
}

void
ShakeBySurface(CAutomobile *car, int i, float &surfShake)
{
	uint8 surf = car->m_aWheelColPoints[i].surfaceB;
	if(surf == SURFACE_GRAVEL || surf == SURFACE_WATER || surf == SURFACE_HEDGE){
		if(surfShake < 0.2f)
			surfShake = 0.3f;
	}else if(surf == SURFACE_MUD_DRY || surf == SURFACE_SAND){
		if(surfShake < 0.1f)
			surfShake = 0.2f;
	}else if(surf == SURFACE_GRASS){
		if(surfShake < 0.05f)
			surfShake = 0.1f;
	}
}

void
TurnAroundAtEdgeX(CAutomobile *car)
{
	float heading;
	if(car->GetPosition().x > 1900.0f){
		if(car->m_vecMoveSpeed.x > 0.0f)
			car->m_vecMoveSpeed.x *= -1.0f;
		heading = car->GetForward().Heading();
		if(heading > 0.0f)	// going west
			car->SetHeading(-heading);
	}else if(car->GetPosition().x < -1900.0f){
		if(car->m_vecMoveSpeed.x < 0.0f)
			car->m_vecMoveSpeed.x *= -1.0f;
		heading = car->GetForward().Heading();
		if(heading < 0.0f)	// going east
			car->SetHeading(-heading);
	}
}

void
TurnAroundAtEdgeY(CAutomobile *car)
{
	float heading;
	if(car->GetPosition().y > 1900.0f){
		if(car->m_vecMoveSpeed.y > 0.0f)
			car->m_vecMoveSpeed.y *= -1.0f;
		heading = car->GetForward().Heading();
		if(heading < HALFPI && heading > 0.0f)
			car->SetHeading(PI-heading);
		else if(heading > -HALFPI && heading < 0.0f)
			car->SetHeading(-PI-heading);
	}else if(car->GetPosition().y < -1900.0f){
		if(car->m_vecMoveSpeed.y < 0.0f)
			car->m_vecMoveSpeed.y *= -1.0f;
		heading = car->GetForward().Heading();
		if(heading > HALFPI)
			car->SetHeading(PI-heading);
		else if(heading < -HALFPI)
			car->SetHeading(-PI-heading);
	}
}

void
StopIfFixedOrStationary(CAutomobile *car, bool skipPhysics, float brake)
{
	if(car->bInfiniteMass){
		car->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		car->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		car->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
		car->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	}else if(IsRollingFreely(car, skipPhysics, brake)){
		if(IsNearlyStationary(car)){
			car->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			car->m_vecTurnSpeed.z = 0.0f;
		}
	}
}
