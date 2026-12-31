#if (!defined(GTA_PS2_STUFF) && defined(RWLIBS)) || defined(__MWERKS__)
#define WITHD3D
#endif
#include "config.h"
#include "common.h"

#include "RwHelper.h"
#include "Radar.h"
#include "Camera.h"
#include "Hud.h"
#include "World.h"
#include "Frontend.h"
#include "General.h"
#include "Vehicle.h"
#include "Pools.h"
#include "Script.h"
#include "TxdStore.h"
#include "World.h"
#include "SaveBuf.h"
#include "Streaming.h"
#include "SpecialFX.h"


#ifdef THIS_IS_STUPID
bool IsPointInsideRadar(const CVector2D &point)
{
	if (point.x < -1.0f || point.x > 1.0f) return false;
	if (point.y < -1.0f || point.y > 1.0f) return false;
	return true;
}

static bool
IsNearestHitOnEdge(float pos, float t, float shortest)
{
	return pos >= -1.0f && pos <= 1.0f && t <= shortest;
}

struct EdgeCut
{
	float d1;
	float d2;
	float from;
	float to;
};

static float
GetPlaceOnEdge(const EdgeCut &cut, float &t)
{
	t = cut.d1 / (cut.d1 - cut.d2);
	return (cut.to - cut.from)*t + cut.from;
}

static bool
HitsEdge(const EdgeCut &cut, float &pos, float &t, float shortest)
{
	if (cut.d1 * cut.d2 < 0.0f) {
		// they are on opposite sides, get point of intersection
		pos = GetPlaceOnEdge(cut, t);
		return IsNearestHitOnEdge(pos, t, shortest);
	}
	return false;
}

// clip line p1,p2 against (-1.0, 1.0) in x and y, set out to clipped point closest to p1
int LineRadarBoxCollision(CVector2D &out, const CVector2D &p1, const CVector2D &p2)
{
	float d1, d2;
	float t;
	float x, y;
	float shortest = 1.0f;
	int edge = -1;

	// clip against left edge, x = -1.0
	d1 = -1.0f - p1.x;
	d2 = -1.0f - p2.x;
	if (HitsEdge({ d1, d2, p1.y, p2.y }, y, t, shortest)) {
		out.x = -1.0f;
		out.y = y;
		edge = 3;
		shortest = t;
	}

	// clip against right edge, x = 1.0
	d1 = p1.x - 1.0f;
	d2 = p2.x - 1.0f;
	if (d1 * d2 < 0.0f) {
		// they are on opposite sides, get point of intersection
		y = GetPlaceOnEdge({ d1, d2, p1.y, p2.y }, t);
		if (IsNearestHitOnEdge(y, t, shortest)) {
			out.x = 1.0f;
			out.y = y;
			edge = 1;
			shortest = t;
		}
	}

	// clip against top edge, y = -1.0
	d1 = -1.0f - p1.y;
	d2 = -1.0f - p2.y;
	if (d1 * d2 < 0.0f) {
		// they are on opposite sides, get point of intersection
		x = GetPlaceOnEdge({ d1, d2, p1.x, p2.x }, t);
		if (IsNearestHitOnEdge(x, t, shortest)) {
			out.y = -1.0f;
			out.x = x;
			edge = 0;
			shortest = t;
		}
	}

	// clip against bottom edge, y = 1.0
	d1 = p1.y - 1.0f;
	d2 = p2.y - 1.0f;
	if (d1 * d2 < 0.0f) {
		// they are on opposite sides, get point of intersection
		x = GetPlaceOnEdge({ d1, d2, p1.x, p2.x }, t);
		if (IsNearestHitOnEdge(x, t, shortest)) {
			out.y = 1.0f;
			out.x = x;
			edge = 2;
			shortest = t;
		}
	}

	return edge;
}

#else

#endif
