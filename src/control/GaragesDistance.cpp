#include "common.h"

#include "Garages.h"
#include "main.h"
#include "ModelIndices.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "Vehicle.h"
#include "World.h"

static void
FindDistToRange(float value, float min, float max, float &dist)
{
	if (value < min)
		dist = min - value;
	else if (value > max)
		dist = value - max;
	else
		dist = 0.0f;
}

float CGarage::CalcDistToGarageRectangleSquared(float X, float Y)
{
	float distX, distY;
	FindDistToRange(X, m_fX1, m_fX2, distX);
	FindDistToRange(Y, m_fY1, m_fY2, distY);
	return SQR(distX) + SQR(distY);
}

float CGarage::CalcSmallestDistToGarageDoorSquared(float X, float Y)
{
	float dist1 = 10000000.0f;
	float dist2 = 10000000.0f;
	if (m_pDoor1)
		dist1 = SQR(m_fDoor1X - X) + SQR(m_fDoor1Y - Y);
	if (m_pDoor2)
		dist2 = SQR(m_fDoor2X - X) + SQR(m_fDoor2Y - Y);
	return Min(dist1, dist2);
}
