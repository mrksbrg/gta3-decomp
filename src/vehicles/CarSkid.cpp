#include "common.h"
#include "General.h"
#include "Particle.h"
#include "Skidmarks.h"
#include "Automobile.h"
#include "CarSkid.h"

void
LeaveSkidmark(CAutomobile *car, int i)
{
	if(car->m_aWheelTimer[i] > 0.0f)
		CSkidmarks::RegisterOne((uintptr)car + i, car->m_aWheelColPoints[i].point,
			car->GetForward().x, car->GetForward().y,
			&car->m_aWheelSkidmarkMuddy[i], &car->m_aWheelSkidmarkBloody[i]);
}

void
AddRubberSmoke(CAutomobile *car, int i)
{
	CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
		car->m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f),
		CVector(0.0f, 0.0f, 0.0f));
}

void
BurnRubber(CAutomobile *car, int i, int drawParticles)
{
	if(car->AddWheelDirtAndWater(&car->m_aWheelColPoints[i], drawParticles)){
		CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
			car->m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f),
			CVector(0.0f, 0.0f, 0.0f));

		CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
			car->m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f),
			CVector(0.0f, 0.0f, 0.05f));
	}
}

bool
LeavesMark(int i, bool rearSkidding)
{
	return i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT || rearSkidding;
}

void
SkidWithWheel(CAutomobile *car, int i, int drawParticles)
{
	car->AddWheelDirtAndWater(&car->m_aWheelColPoints[i], drawParticles);

	AddRubberSmoke(car, i);

	LeaveSkidmark(car, i);
}

void
FindDirectionOfSmoke(CAutomobile *car, float fwdSpeed, CVector &dir)
{
	if(fwdSpeed < 10.0f){
		CVector steerFwd(-Sin(car->m_fSteerAngle), Cos(car->m_fSteerAngle), 0.0f);
		steerFwd = Multiply3x3(car->GetMatrix(), steerFwd);
		float r = CGeneral::GetRandomNumberInRange(-0.06f, -0.03f);
		dir.x = steerFwd.x * r;
		dir.y = steerFwd.y * r;
	}else{
		dir.x = car->m_vecMoveSpeed.x;
		dir.y = car->m_vecMoveSpeed.y;
	}
}

bool
IsRearWheelSkidding(CAutomobile *car)
{
	return car->m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SKIDDING ||
		car->m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SKIDDING;
}

void
SmokeFromMiddleWheel(CAutomobile *car, int wheel, int id, const CVector &offset)
{
	switch(car->m_aWheelState[wheel]){
	// Game has same code three times here
	case WHEEL_STATE_SPINNING:
	case WHEEL_STATE_SKIDDING:
	case WHEEL_STATE_FIXED:
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
			car->m_aWheelColPoints[wheel].point + CVector(0.0f, 0.0f, 0.25f) + offset,
			CVector(0.0f, 0.0f, 0.0f));

		if(car->m_aWheelTimer[wheel] > 0.0f)
			CSkidmarks::RegisterOne((uintptr)car + id,
				car->m_aWheelColPoints[wheel].point + offset,
				car->GetForward().x, car->GetForward().y,
				&car->m_aWheelSkidmarkMuddy[wheel], &car->m_aWheelSkidmarkBloody[wheel]);
		break;
	default: break;
	}
}

void
SmokeFromToyWheel(CAutomobile *car, int i)
{
	// Game has same code three times here
	switch(car->m_aWheelState[i]){
	case WHEEL_STATE_SPINNING:
	case WHEEL_STATE_SKIDDING:
	case WHEEL_STATE_FIXED:
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
			car->m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.05f),
			CVector(0.0f, 0.0f, 0.0f), nil, 0.1f);
		break;
	default: break;
	}
}
