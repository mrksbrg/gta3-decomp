#include "common.h"

#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Fire.h"
#include "Explosion.h"
#include "Particle.h"
#include "WaterCannon.h"
#include "World.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "PlayerPed.h"
#include "Automobile.h"
#include "HandlingMgr.h"

static int16 nLastControlInput;
static float fMouseCentreRange = 0.35f;
static float fMouseSteerSens = -0.0035f;
static float fMouseCentreMult = 0.975f;

#if !(1)
static void
SetPedalsMovingBackwards(CAutomobile *car, float acceleration)
{
	if(acceleration < 0.0f){
		// still go backwards
		car->m_fGasPedal = acceleration;
		car->m_fBrakePedal = 0.0f;
	}else{
		// want to go forwards, so brake
		car->m_fGasPedal = 0.0f;
		car->m_fBrakePedal = acceleration;
	}
}
#endif

#if !(1)
static void
SetPedalsMovingForwards(CAutomobile *car, float acceleration)
{
	if(acceleration < 0.0f){
		// want to go backwards, so brake
		car->m_fGasPedal = 0.0f;
		car->m_fBrakePedal = -acceleration;
	}else{
		// still go forwards
		car->m_fGasPedal = acceleration;
		car->m_fBrakePedal = 0.0f;
	}
}
#endif

static void
SetPedals(CAutomobile *car, float speed, float acceleration)
{
	if(Abs(speed) < 0.01f){
		// standing still, go into direction we want
		car->m_fGasPedal = acceleration;
		car->m_fBrakePedal = 0.0f;
	}else{
#if 1
		// simpler than the code below
		if(speed * acceleration < 0.0f){
			// if opposite directions, have to brake first
			car->m_fGasPedal = 0.0f;
			car->m_fBrakePedal = Abs(acceleration);
		}else{
			// accelerating in same direction we were already going
			car->m_fGasPedal = acceleration;
			car->m_fBrakePedal = 0.0f;
		}
#else
		if(speed < 0.0f){
			// moving backwards currently
			SetPedalsMovingBackwards(car, acceleration);
		}else{
			// moving forwards currently
			SetPedalsMovingForwards(car, acceleration);
		}
#endif
	}
}

static void
TurnFrontWheels(CAutomobile *car)
{
	static float fValue;	// why static?
	if(car->m_fSteerInput < 0.0f)
		fValue = -sq(car->m_fSteerInput);
	else
		fValue = sq(car->m_fSteerInput);
	car->m_fSteerAngle = DEGTORAD(car->pHandling->fSteeringLock) * fValue;
}

static void
SlowDownAtOnce(CAutomobile *car)
{
	// slow down car immediately
	float speed = car->m_vecMoveSpeed.Magnitude();
	if(speed > 0.28f)
		car->m_vecMoveSpeed *= 0.28f/speed;
}

static void
StopForCutscene(CAutomobile *car)
{
	car->m_fBrakePedal = 1.0f;
	car->bIsHandbrakeOn = true;
	car->m_fGasPedal = 0.0f;

	FindPlayerPed()->KeepAreaAroundPlayerClear();

	SlowDownAtOnce(car);
}

#ifdef GTA_PC_CONTROLS
static void
FollowMouse(CAutomobile *car, uint8 pad)
{
	car->m_fSteerInput += fMouseSteerSens*CPad::GetPad(pad)->GetMouseX();
	nLastControlInput = 2;
	if(Abs(car->m_fSteerInput) < fMouseCentreRange)
		car->m_fSteerInput *= Pow(fMouseCentreMult, CTimer::GetTimeStep());
}

static void
SteerWithMouse(CAutomobile *car, uint8 pad)
{
	if(CPad::GetPad(pad)->GetMouseX() != 0.0f){
		FollowMouse(car, pad);
	}else if(CPad::GetPad(pad)->GetSteeringLeftRight() || nLastControlInput != 2){
		// mouse hasn't move, steer with pad like below
		car->m_fSteerInput += (-CPad::GetPad(pad)->GetSteeringLeftRight()/128.0f - car->m_fSteerInput)*
			0.2f*CTimer::GetTimeStep();
		nLastControlInput = 0;
	}
}
#endif

static void
Steer(CAutomobile *car, uint8 pad)
{
#ifdef GTA_PC_CONTROLS
	if(CCamera::m_bUseMouse3rdPerson && !CVehicle::m_bDisableMouseSteering){
		SteerWithMouse(car, pad);
	}else
#endif
	{
		car->m_fSteerInput += (-CPad::GetPad(pad)->GetSteeringLeftRight()/128.0f - car->m_fSteerInput)*
			0.2f*CTimer::GetTimeStep();
		nLastControlInput = 0;
	}
}

static void
SteerAndPedal(CAutomobile *car, uint8 pad)
{
	float speed = DotProduct(car->m_vecMoveSpeed, car->GetForward());

	if(CPad::GetPad(pad)->GetExitVehicle())
		car->bIsHandbrakeOn = true;
	else
		car->bIsHandbrakeOn = !!CPad::GetPad(pad)->GetHandBrake();

	// Steer left/right
	Steer(car, pad);
	car->m_fSteerInput = Clamp(car->m_fSteerInput, -1.0f, 1.0f);

	// Accelerate/Brake
	float acceleration = (CPad::GetPad(pad)->GetAccelerate() - CPad::GetPad(pad)->GetBrake())/255.0f;
	if(car->GetModelIndex() == MI_DODO && acceleration < 0.0f)
		acceleration *= 0.3f;
	SetPedals(car, speed, acceleration);

	// Actually turn wheels
	TurnFrontWheels(car);
}

static void
StopWithoutControl(CAutomobile *car, uint8 pad)
{
	if(CPad::GetPad(pad)->ArePlayerControlsDisabled()){
		StopForCutscene(car);
	}
}

#if !(0)
static void
SwerveAtRandom(CAutomobile *car)
{
	int rnd = CGeneral::GetRandomNumber() % 10;
	switch(car->m_comedyControlState){
	case 0:
		if(rnd < 2)
			car->m_comedyControlState = 1;
		else if(rnd < 4)
			car->m_comedyControlState = 2;
		break;
	case 1:
		car->m_fSteerAngle += 0.05f;
		if(rnd < 2)
			car->m_comedyControlState = 0;
		break;
	case 2:
		car->m_fSteerAngle -= 0.05f;
		if(rnd < 2)
			car->m_comedyControlState = 0;
		break;
	}
}
#endif

void
CAutomobile::ProcessControlInputs(uint8 pad)
{
	SteerAndPedal(this, pad);

	if(bComedyControls){
#if 0	// old comedy controls from PS2 - same as bike's
		if(((CTimer::GetTimeInMilliseconds() >> 10) & 0xF) < 12)
			m_fGasPedal = 1.0f;
		if((((CTimer::GetTimeInMilliseconds() >> 10)+6) & 0xF) < 12)
			m_fBrakePedal = 0.0f;
		bIsHandbrakeOn = false;
		if(CTimer::GetTimeInMilliseconds() & 0x800)
			m_fSteerAngle += 0.08f;
		else
			m_fSteerAngle -= 0.03f;
#else
		SwerveAtRandom(this);
	}else{
		m_comedyControlState = 0;
#endif
	}

	// Brake if player isn't in control
	// BUG: game always uses pad 0 here
	StopWithoutControl(this, pad);
}
