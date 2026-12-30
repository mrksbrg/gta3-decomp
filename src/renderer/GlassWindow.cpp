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

// Where one group of falling panes is in its window
struct tPanePlace
{
	float upLen;
	float rightLen;
	float upScl;
	float rightScl;
	float stepx;
	float stepy;
	uint32 ysteps;
	float groundZ;
};

static void
GeneratePanesAt(const tPanePlace &place, uint32 type, const CGlassWindowPlace &window, const CGlassWindowHit &hit)
{
	for ( int32 i = 0; i < NUM_GLASSTRIANGLES; i++ )
	{
		CFallingGlassPane *pane = CGlass::FindFreePane();
		if ( pane )
		{
			pane->m_nTriIndex = i;
			
			pane->GetRight()  = (window.right * place.rightScl) / place.rightLen;
#ifdef FIX_BUGS
			pane->GetUp()     = (window.up    * place.upScl)    / place.upLen;
#else
			pane->GetUp()     = (window.up    * place.upScl)    / place.rightLen; // copypaste bug
#endif
			CVector fwd = CrossProduct(pane->GetRight(), pane->GetUp());
			fwd.Normalise();

			pane->GetForward() = fwd;

			pane->GetPosition() = window.right / place.rightLen * (place.rightScl * CentersWithTriangle[i].x + place.stepx)
								+ window.up    / place.upLen    * (place.upScl    * CentersWithTriangle[i].y + place.stepy)
								+ window.pos;

			pane->m_vecMoveSpeed.x = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.0015f + hit.speed.x;
			pane->m_vecMoveSpeed.y = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.0015f + hit.speed.y;
			pane->m_vecMoveSpeed.z = 0.0f + hit.speed.z;

			PushPaneFromHit(pane, hit.point, hit.moveSpeed);

			TurnPaneRandomly(pane);

			SetTimeOfFall(pane, type, hit.point);

			pane->m_fGroundZ = place.groundZ;
			pane->m_bShattered = hit.cracked;
			pane->m_fStep = place.upLen / float(place.ysteps);
			pane->m_bActive = true;
		}
	}
}

void
CGlass::GeneratePanesForWindow(uint32 type, const CGlassWindowPlace &window, const CGlassWindowHit &hit)
{
	float upLen    = window.up.Magnitude();
	float rightLen = window.right.Magnitude();

	float upSteps = GetAtLeastOneStep(upLen);

	float rightSteps = GetAtLeastOneStep(rightLen);

	uint32 ysteps = GetAtMostThreePanes(upSteps);

	uint32 xsteps = GetAtMostThreePanes(rightSteps);

	if ( hit.explosion )
		LeaveOnePane(ysteps, xsteps);

	float upScl    = upLen    / float(ysteps);
	float rightScl = rightLen / float(xsteps);

	bool bZFound;
	float groundZ = CWorld::FindGroundZFor3DCoord(window.pos.x, window.pos.y, window.pos.z, &bZFound);
	if ( !bZFound ) groundZ = window.pos.z - 2.0f;

	for ( uint32 y = 0; y < ysteps; y++  )
	{
		for ( uint32 x = 0; x < xsteps; x++ )
		{
			float stepy = float(y) * upLen    / float(ysteps);
			float stepx = float(x) * rightLen / float(xsteps);

			GeneratePanesAt({ upLen, rightLen, upScl, rightScl, stepx, stepy, ysteps, groundZ }, type, window, hit);
		}
	}
}
