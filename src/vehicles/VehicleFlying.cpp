#include "common.h"
#include "main.h"
#include "General.h"
#include "Timer.h"
#include "Pad.h"
#include "Vehicle.h"
#include "Pools.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "Population.h"
#include "ModelIndices.h"
#include "World.h"
#include "Lights.h"
#include "PointLights.h"
#include "Renderer.h"
#include "DMAudio.h"
#include "Radar.h"
#include "Fire.h"
#include "Darkel.h"
#include "SaveBuf.h"

const float fRCPropFallOff = 3.0f;
const float fRCAeroThrust = 0.003f;
const float fRCSideSlipMult = 0.1f;
const float fRCRudderMult = 0.2f;
const float fRCYawMult = -0.01f;
const float fRCRollMult = 0.02f;
const float fRCRollStabilise = -0.08f;
const float fRCPitchMult = 0.005f;
const float fRCTailMult = 0.3f;
const float fRCFormLiftMult = 0.02f;
const float fRCAttackLiftMult = 0.25f;
const CVector vecRCAeroResistance(0.998f, 0.998f, 0.9f);

const float fSeaPropFallOff = 2.3f;
const float fSeaThrust = 0.002f;
const float fSeaSideSlipMult = 0.1f;
const float fSeaRudderMult = 0.01f;
const float fSeaYawMult = -0.0003f;
const float fSeaRollMult = 0.0015f;
const float fSeaRollStabilise = -0.01f;
const float fSeaPitchMult = 0.0002f;
const float fSeaTailMult = 0.01f;
const float fSeaFormLiftMult = 0.012f;
const float fSeaAttackLiftMult = 0.1f;
const CVector vecSeaAeroResistance(0.995f, 0.995f, 0.85f);

const float fSpeedResistanceY = 500.0f;
const float fSpeedResistanceZ = 500.0f;

const CVector vecHeliMoveRes(0.995f, 0.995f, 0.99f);
const CVector vecRCHeliMoveRes(0.99f, 0.99f, 0.99f);
const float fThrustVar = 0.3f;
const float fRotorFallOff = 0.75f;
const float fStabiliseVar = 0.015f;
const float fPitchBrake = 10.0f;
const float fPitchVar = 0.006f;
const float fRollVar = 0.006f;
const float fYawVar = -0.001f;
const CVector vecHeliResistance(0.81f, 0.85f, 0.99f);
const CVector vecRCHeliResistance(0.92f, 0.92f, 0.998f);
const float fSpinSpeedRes = 20.0f;

static void
ChooseHeliMoveResistance(CVehicle *vehicle, CVector &vecMoveResistance)
{
	if (vehicle->GetModelIndex() == MI_MIAMI_SPARROW)
		vecMoveResistance = vecHeliMoveRes;
	else
		vecMoveResistance = vecRCHeliMoveRes;
}

void
CVehicle::FlyDodoPlane(void)
{
	// This seems pretty magic

	// Move Left/Right
	float moveSpeed = m_vecMoveSpeed.Magnitude();
	float sideSpeed = DotProduct(m_vecMoveSpeed, GetRight());
	float sideImpulse = -1.0f * sideSpeed / moveSpeed;
	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());
	float magic = m_vecMoveSpeed.MagnitudeSqr() * sq(fwdSpeed);
	float turnImpulse = (sideImpulse*0.003f + m_fSteerAngle*0.001f) *
		magic*m_fTurnMass*CTimer::GetTimeStep();
	ApplyTurnForce(turnImpulse*GetRight(), -4.0f*GetForward());

	float impulse = sideImpulse*0.2f *
		magic*m_fMass*CTimer::GetTimeStep();
	ApplyMoveForce(impulse*GetRight());
	ApplyTurnForce(impulse*GetRight(), 2.0f*GetUp());


	// Move Up/Down
	moveSpeed = m_vecMoveSpeed.Magnitude();
	float upSpeed = DotProduct(m_vecMoveSpeed, GetUp());
	float upImpulse = -1.0f * upSpeed / moveSpeed;
	turnImpulse = (upImpulse*0.002f + -CPad::GetPad(0)->GetSteeringUpDown()/128.0f*0.001f) *
		magic*m_fTurnMass*CTimer::GetTimeStep();
	ApplyTurnForce(turnImpulse*GetUp(), -4.0f*GetForward());

	impulse = (upImpulse*3.5f + 0.5f)*0.05f *
		magic*m_fMass*CTimer::GetTimeStep();
	if(GRAVITY*m_fMass*CTimer::GetTimeStep() < impulse &&
	   GetPosition().z > 100.0f)
		impulse = 0.9f*GRAVITY*m_fMass*CTimer::GetTimeStep();
	CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
	ApplyMoveForce(impulse*GetUp());
	ApplyTurnForce(impulse*GetUp(), 2.0f*GetUp() + com);


	m_vecTurnSpeed.y *= Pow(0.9f, CTimer::GetTimeStep());
	moveSpeed = m_vecMoveSpeed.MagnitudeSqr();
	if(moveSpeed > SQR(1.5f))
		m_vecMoveSpeed *= 1.5f/Sqrt(moveSpeed);

	float turnSpeed = m_vecTurnSpeed.MagnitudeSqr();
	if(turnSpeed > SQR(0.2f))
		m_vecTurnSpeed *= 0.2f/Sqrt(turnSpeed);
}

static float
FindRollOfPlane(eFlightModel flightModel, float fSteerLR)
{
	float fRollAccel;
	if (flightModel == FLIGHT_MODEL_RCPLANE) {
		float fDirectionMultiplier = CPad::GetPad(0)->GetLookRight();
		if (CPad::GetPad(0)->GetLookLeft())
			fDirectionMultiplier = -1;
		fRollAccel = (0.5f * fDirectionMultiplier + fSteerLR) * fRCRollMult;
	}
	else
		fRollAccel = fSteerLR * fSeaRollMult;
	return fRollAccel;
}

static bool
IsFastEnoughToFly(eFlightModel flightModel, float fForwSpeed)
{
	return fForwSpeed > 0.1f || (flightModel == FLIGHT_MODEL_RCPLANE && fForwSpeed > 0.02f);
}

static float
FindPedalOfPlane(eFlightModel flightModel, float fForwSpeed)
{
	float fPedalState = (CPad::GetPad(0)->GetAccelerate() - CPad::GetPad(0)->GetBrake()) / 255.0f;
	if (IsFastEnoughToFly(flightModel, fForwSpeed))
		fPedalState += 1.0f;
	else if (fForwSpeed > 0.0f && fPedalState < 0.0f)
		fPedalState = 0.0f;
	return fPedalState;
}

static float
FindSideSlipOfPlane(eFlightModel flightModel, float fSideSpeed)
{
	float fSideSlipAccel;
	if (flightModel == FLIGHT_MODEL_RCPLANE)
		fSideSlipAccel = Abs(fSideSpeed) * fSideSpeed * fRCSideSlipMult;
	else
		fSideSlipAccel = Abs(fSideSpeed) * fSideSpeed * fSeaSideSlipMult;
	return fSideSlipAccel;
}

static float
FindYawOfPlane(eFlightModel flightModel, float fYaw, float fSteerLR, float fForwSpeed)
{
	float fYawAccel;
	if (flightModel == FLIGHT_MODEL_RCPLANE)
		fYawAccel = fRCRudderMult * fYaw * Abs(fYaw) + fRCYawMult * fSteerLR * fForwSpeed;
	else
		fYawAccel = fSeaRudderMult * fYaw * Abs(fYaw) + fSeaYawMult * fSteerLR * fForwSpeed;
	return fYawAccel;
}

static float
FindLiftOfPlane(eFlightModel flightModel, float fLift, float fForwSpeed)
{
	float fLiftAccel;
	if (flightModel == FLIGHT_MODEL_RCPLANE)
		fLiftAccel = (fRCFormLiftMult - fRCAttackLiftMult * fLift) * SQR(fForwSpeed);
	else
		fLiftAccel = (fSeaFormLiftMult - fSeaAttackLiftMult * fLift) * SQR(fForwSpeed);
	return fLiftAccel;
}

static void
ChoosePlaneResistance(eFlightModel flightModel, CVector &vecResistance)
{
	if (flightModel == FLIGHT_MODEL_RCPLANE)
		vecResistance = vecRCAeroResistance;
	else
		vecResistance = vecSeaAeroResistance;
}

static void
LimitLift(CVehicle *vehicle, eFlightModel flightModel, float &fLiftImpulse)
{
	if (GRAVITY * CTimer::GetTimeStep() * vehicle->m_fMass < fLiftImpulse) {
		if (flightModel == FLIGHT_MODEL_RCPLANE && vehicle->GetPosition().z > 50.0f)
			fLiftImpulse = CTimer::GetTimeStep() * 0.9f*GRAVITY * vehicle->m_fMass;
		else if (flightModel == FLIGHT_MODEL_SEAPLANE && vehicle->GetPosition().z > 80.0f)
			fLiftImpulse = CTimer::GetTimeStep() * 0.9f*GRAVITY * vehicle->m_fMass;
	}
}

void
CVehicle::FlyPlane(eFlightModel flightModel)
{
	// thrust
	float fThrust = flightModel == FLIGHT_MODEL_RCPLANE ? fRCAeroThrust : fSeaThrust;
	float fThrustFallOff = flightModel == FLIGHT_MODEL_RCPLANE ? fRCPropFallOff : fSeaPropFallOff;
		
	float fForwSpeed = DotProduct(GetMoveSpeed(), GetForward());
	CVector vecTail = GetColModel()->boundingBox.min.y * GetForward();
	float fPedalState = FindPedalOfPlane(flightModel, fForwSpeed);
	float fThrustAccel = (fPedalState - fThrustFallOff * fForwSpeed) * fThrust;
			
	ApplyMoveForce(fThrustAccel * GetForward() * m_fMass * CTimer::GetTimeStep());

	// left/right
	float fSideSpeed = -DotProduct(GetMoveSpeed(), GetRight());
	float fSteerLR = CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f;
	float fSideSlipAccel = FindSideSlipOfPlane(flightModel, fSideSpeed);
	ApplyMoveForce(m_fMass * GetRight() * fSideSlipAccel * CTimer::GetTimeStep());

	float fYaw = -DotProduct(GetSpeed(vecTail), GetRight());
	float fYawAccel = FindYawOfPlane(flightModel, fYaw, fSteerLR, fForwSpeed);
	ApplyTurnForce(fYawAccel * GetRight() * m_fTurnMass * CTimer::GetTimeStep(), vecTail);

	float fRollAccel = FindRollOfPlane(flightModel, fSteerLR);
	ApplyTurnForce(GetRight() * fRollAccel * fForwSpeed * m_fTurnMass * CTimer::GetTimeStep(), GetUp());

	CVector vecFRight = CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f));
	CVector vecStabilise = (GetUp().z > 0.0f) ? vecFRight : -vecFRight;
	float fStabiliseDirection = (GetRight().z > 0.0f) ? -1.0f : 1.0f;
	float fStabiliseSpeed;
	if (flightModel == FLIGHT_MODEL_RCPLANE)
		fStabiliseSpeed = fRCRollStabilise * fStabiliseDirection * (1.0f - DotProduct(GetRight(), vecStabilise)) * (1.0f - Abs(GetForward().z));
	else
		fStabiliseSpeed = fSeaRollStabilise * fStabiliseDirection * (1.0f - DotProduct(GetRight(), vecStabilise)) * (1.0f - Abs(GetForward().z));
	ApplyTurnForce(fStabiliseSpeed * m_fTurnMass * GetRight(), GetUp()); // no CTimer::GetTimeStep(), is it right? VC doesn't have it too

	// up/down
	float fTail = -DotProduct(GetSpeed(vecTail), GetUp());
	float fSteerUD = -CPad::GetPad(0)->GetSteeringUpDown() / 128.0f;
	float fPitchAccel;
	if (flightModel == FLIGHT_MODEL_RCPLANE)
		fPitchAccel = fRCTailMult * fTail * Abs(fTail) + fRCPitchMult * fSteerUD * fForwSpeed;
	else
		fPitchAccel = fSeaTailMult * fTail * Abs(fTail) + fSeaPitchMult * fSteerUD * fForwSpeed;
	ApplyTurnForce(fPitchAccel * m_fTurnMass * GetUp() * CTimer::GetTimeStep(), vecTail);

	float fLift = DotProduct(GetMoveSpeed(), GetUp()) / Max(0.01f, GetMoveSpeed().Magnitude()); //accel*angle
	float fLiftAccel = FindLiftOfPlane(flightModel, fLift, fForwSpeed);
	float fLiftImpulse = fLiftAccel * m_fMass * CTimer::GetTimeStep();
	LimitLift(this, flightModel, fLiftImpulse);
	ApplyMoveForce(fLiftImpulse * GetUp());

	CVector vecResistance;
	ChoosePlaneResistance(flightModel, vecResistance);
	float rX = Pow(vecResistance.x, CTimer::GetTimeStep());
	float rY = Pow(vecResistance.y, CTimer::GetTimeStep());
	float rZ = Pow(vecResistance.z, CTimer::GetTimeStep());
	CVector vecTurnSpeed = Multiply3x3(m_vecTurnSpeed, GetMatrix());
	vecTurnSpeed.x *= rX;
	float fResistance = vecTurnSpeed.y * (1.0f / (fSpeedResistanceY * SQR(vecTurnSpeed.y) + 1.0f)) * rY - vecTurnSpeed.y;
	vecTurnSpeed.z *= rZ;
	m_vecTurnSpeed = Multiply3x3(GetMatrix(), vecTurnSpeed);
	ApplyTurnForce(-GetUp() * fResistance * m_fTurnMass, GetRight() + Multiply3x3(GetMatrix(), m_vecCentreOfMass));
}

static float
FindThrustOfHeli(CVehicle *vehicle)
{
	float fThrust;
	if (CVehicle::bCheat5)
		fThrust = CPad::GetPad(0)->GetSteeringUpDown() * fThrustVar / 128.0f + 0.95f;
	else
		fThrust = fThrustVar * (CPad::GetPad(0)->GetAccelerate() - 2 * CPad::GetPad(0)->GetBrake()) / 255.0f + 0.95f;
	fThrust -= fRotorFallOff * DotProduct(vehicle->m_vecMoveSpeed, vehicle->GetUp());
#if GTA_VERSION >= GTA3_PC_11
	if (fThrust > 0.9f && vehicle->GetPosition().z > 80.0f)
		fThrust = 0.9f;
#endif
	return fThrust;
}

bool
CVehicle::FlyHeli(void)
{
	CVector vecMoveResistance;
	ChooseHeliMoveResistance(this, vecMoveResistance);
	float rmX = Pow(vecMoveResistance.x, CTimer::GetTimeStep());
	float rmY = Pow(vecMoveResistance.y, CTimer::GetTimeStep());
	float rmZ = Pow(vecMoveResistance.z, CTimer::GetTimeStep());
	m_vecMoveSpeed.x *= rmX;
	m_vecMoveSpeed.y *= rmY;
	m_vecMoveSpeed.z *= rmZ;
	if (GetStatus() != STATUS_PLAYER && GetStatus() != STATUS_PLAYER_REMOTE)
		return false;
	float fThrust = FindThrustOfHeli(this);
	ApplyMoveForce(GRAVITY * GetUp() * fThrust * m_fMass * CTimer::GetTimeStep());

	if (GetUp().z > 0.0f)
		ApplyTurnForce(-CVector(GetUp().x, GetUp().y, 0.0f) * fStabiliseVar * m_fTurnMass * CTimer::GetTimeStep(), GetUp());

	float fRoll, fPitch, fYaw;
	if (bCheat5) {
		fPitch = CPad::GetPad(0)->GetCarGunUpDown() / 128.0f;
		fRoll = -CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f;
		fYaw = CPad::GetPad(0)->GetCarGunLeftRight() / 128.0f;
	}
	else {
		fPitch = CPad::GetPad(0)->GetSteeringUpDown() / 128.0f;
		fRoll = CPad::GetPad(0)->GetLookLeft();
		if (CPad::GetPad(0)->GetLookRight())
			fRoll = -1.0f;
		fYaw = CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f;
	}
	if (CPad::GetPad(0)->GetHorn()) {
		fYaw = 0.0f;
		fPitch = Clamp(10.0f * DotProduct(m_vecMoveSpeed, GetForward()), -200.0f, 1.3f);
		fRoll = Clamp(10.0f * DotProduct(m_vecMoveSpeed, GetRight()), -200.0f, 1.3f);
	}
	ApplyTurnForce(fPitch * GetUp() * fPitchVar * m_fTurnMass * CTimer::GetTimeStep(), GetForward());
	ApplyTurnForce(fRoll * GetUp() * fRollVar * m_fTurnMass * CTimer::GetTimeStep(), GetRight());
	ApplyTurnForce(fYaw * GetForward() * fYawVar * m_fTurnMass * CTimer::GetTimeStep(), GetRight());

	CVector vecResistance;
	if (GetModelIndex() == MI_MIAMI_SPARROW)
		vecResistance = vecHeliResistance;
	else
		vecResistance = vecRCHeliResistance;
	float rX = Pow(vecResistance.x, CTimer::GetTimeStep());
	float rY = Pow(vecResistance.y, CTimer::GetTimeStep());
	float rZ = Pow(vecResistance.z, CTimer::GetTimeStep());
	CVector vecTurnSpeed = Multiply3x3(m_vecTurnSpeed, GetMatrix());
	float fResistanceMultiplier = Pow(1.0f / (fSpinSpeedRes * SQR(vecTurnSpeed.z) + 1.0f) * rZ, CTimer::GetTimeStep());
	float fResistance = vecTurnSpeed.z * fResistanceMultiplier - vecTurnSpeed.z;
	vecTurnSpeed.x *= rX;
	vecTurnSpeed.y *= rY;
	vecTurnSpeed.z *= fResistanceMultiplier;
	m_vecTurnSpeed = Multiply3x3(GetMatrix(), vecTurnSpeed);
	ApplyTurnForce(-GetRight() * fResistance * m_fTurnMass, GetForward() + Multiply3x3(GetMatrix(), m_vecCentreOfMass));
	return true;
}

void
CVehicle::FlyingControl(eFlightModel flightModel)
{
	switch(flightModel){
	case FLIGHT_MODEL_DODO:
		FlyDodoPlane();
		break;

	case FLIGHT_MODEL_RCPLANE:
	case FLIGHT_MODEL_SEAPLANE:
		FlyPlane(flightModel);
		break;
	case FLIGHT_MODEL_HELI:
		if (!FlyHeli())
			return;
		break;
	}
}
