#include "common.h"
#include "Glass.h"
#include "Object.h"
#include "General.h"
#include "World.h"

// defined in GlassPane.cpp
extern CVector2D CentersWithTriangle[NUM_GLASSTRIANGLES];

static void
TurnPaneRandomly(CFallingGlassPane *pane)
{
	pane->m_vecTurn.x = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.002f;
	pane->m_vecTurn.y = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.002f;
	pane->m_vecTurn.z = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.002f;
}

static void
SetTimeOfFall(CFallingGlassPane *pane, uint32 type, const CVector &point)
{
	switch ( type )
	{
		case 0:
			pane->m_nTimer = CTimer::GetTimeInMilliseconds();
			break;
		case 1:
			float dist = (pane->GetPosition() - point).Magnitude();
			pane->m_nTimer = uint32(dist*100 + CTimer::GetTimeInMilliseconds());
			break;
	}
}

static void
PushPaneFromHit(CFallingGlassPane *pane, const CVector &point, float moveSpeed)
{
	if ( moveSpeed != 0.0f )
	{
		CVector dist = pane->GetPosition() - point;
		dist.Normalise();

		pane->m_vecMoveSpeed += moveSpeed * dist;
	}
}

static void
LeaveOnePane(uint32 &ysteps, uint32 &xsteps)
{
	if ( ysteps > 1 ) ysteps = 1;
	if ( xsteps > 1 ) xsteps = 1;
}

static float
GetAtLeastOneStep(float len)
{
	float steps = len + 0.75f;
	if ( steps < 1.0f ) steps = 1.0f;
	return steps;
}

static uint32
GetAtMostThreePanes(float steps)
{
	uint32 panes = (uint32)steps;
	if ( panes > 3 ) panes = 3;
	return panes;
}

void
CGlass::GeneratePanesForWindow(uint32 type, CVector pos, CVector up, CVector right, CVector speed, CVector point,
								float moveSpeed, bool cracked, bool explosion)
{
	float upLen    = up.Magnitude();
	float rightLen = right.Magnitude();

	float upSteps = GetAtLeastOneStep(upLen);

	float rightSteps = GetAtLeastOneStep(rightLen);

	uint32 ysteps = GetAtMostThreePanes(upSteps);

	uint32 xsteps = GetAtMostThreePanes(rightSteps);

	if ( explosion )
		LeaveOnePane(ysteps, xsteps);

	float upScl    = upLen    / float(ysteps);
	float rightScl = rightLen / float(xsteps);

	bool bZFound;
	float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &bZFound);
	if ( !bZFound ) groundZ = pos.z - 2.0f;

	for ( uint32 y = 0; y < ysteps; y++  )
	{
		for ( uint32 x = 0; x < xsteps; x++ )
		{
			float stepy = float(y) * upLen    / float(ysteps);
			float stepx = float(x) * rightLen / float(xsteps);

			for ( int32 i = 0; i < NUM_GLASSTRIANGLES; i++ )
			{
				CFallingGlassPane *pane = FindFreePane();
				if ( pane )
				{
					pane->m_nTriIndex = i;
					
					pane->GetRight()  = (right * rightScl) / rightLen;
#ifdef FIX_BUGS
					pane->GetUp()     = (up    * upScl)    / upLen;
#else
					pane->GetUp()     = (up    * upScl)    / rightLen; // copypaste bug
#endif
					CVector fwd = CrossProduct(pane->GetRight(), pane->GetUp());
					fwd.Normalise();

					pane->GetForward() = fwd;

					pane->GetPosition() = right / rightLen * (rightScl * CentersWithTriangle[i].x + stepx)
										+ up    / upLen    * (upScl    * CentersWithTriangle[i].y + stepy)
										+ pos;

					pane->m_vecMoveSpeed.x = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.0015f + speed.x;
					pane->m_vecMoveSpeed.y = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.0015f + speed.y;
					pane->m_vecMoveSpeed.z = 0.0f + speed.z;

					PushPaneFromHit(pane, point, moveSpeed);

					TurnPaneRandomly(pane);

					SetTimeOfFall(pane, type, point);

					pane->m_fGroundZ = groundZ;
					pane->m_bShattered = cracked;
					pane->m_fStep = upLen / float(ysteps);
					pane->m_bActive = true;
				}
			}
		}
	}
}
