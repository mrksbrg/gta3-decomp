#pragma once

// what the physics part has worked out for the wheels of one axle
struct WheelForces
{
	CVector *contactSpeeds;
	CVector *contactPoints;
	tWheelState *wheelState;
	CVector wheelFwd;
	CVector wheelRight;
	float traction;
	float brake;
	float brakeBias;
	float tractionBias;
};

void ProcessWheelOnGround(CAutomobile *car, int wheel, float thrust, WheelForces forces);
