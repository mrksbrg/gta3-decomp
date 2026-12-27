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

static void
TurnBackFromHighY(CAutomobile *car)
{
	float heading;

	if(car->m_vecMoveSpeed.y > 0.0f)
		car->m_vecMoveSpeed.y *= -1.0f;
	heading = car->GetForward().Heading();
	if(heading < HALFPI && heading > 0.0f)
		car->SetHeading(PI-heading);
	else if(heading > -HALFPI && heading < 0.0f)
		car->SetHeading(-PI-heading);
}

void
TurnAroundAtEdgeY(CAutomobile *car)
{
	float heading;
	if(car->GetPosition().y > 1900.0f){
		TurnBackFromHighY(car);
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
