#pragma once

// Where two things touch, and where to put how hard they hit each other
struct ContactWithMovable
{
	CColPoint *aColPoints;
	int numCollisions;
	float *impulseA;
	float *impulseB;
};

void CollideWithMovable(CPhysical *A, CPhysical *B, const ContactWithMovable &contact);
