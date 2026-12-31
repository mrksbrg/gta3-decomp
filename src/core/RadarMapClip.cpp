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
extern bool IsPointInsideRadar(const CVector2D &point);
extern int LineRadarBoxCollision(CVector2D &out, const CVector2D &p1, const CVector2D &p2);
#endif

// Why not a proper clipping algorithm?
#ifdef THIS_IS_STUPID

static void
CoverWholeRadar(CVector2D *poly, const CVector2D *rect, const CVector2D *corners, int &n)
{
	// If no points, either the rectangle is completely outside or completely surrounds the radar
	// no idea what's going on here...
	float m = (rect[0].y - rect[1].y) / (rect[0].x - rect[1].x);
	if ((m*rect[3].x - rect[3].y) * (m*rect[0].x - rect[0].y) < 0.0f) {
		m = (rect[0].y - rect[3].y) / (rect[0].x - rect[3].x);
		if ((m*rect[1].x - rect[1].y) * (m*rect[0].x - rect[0].y) < 0.0f) {
			poly[0] = corners[0];
			poly[1] = corners[1];
			poly[2] = corners[2];
			poly[3] = corners[3];
			n = 4;
		}
	}
}

static void
FindLastClippedEdge(const CVector2D *rect, int i, int &laste)
{
	CVector2D tmp;
	int j, e;

	for (j = 3; j >= i; j--) {
		// game uses an if here for j == 0
		e = LineRadarBoxCollision(tmp, rect[j], rect[(j + 4 - 1) % 4]);
		if (e != -1) {
			laste = e;
			break;
		}
	}
}

struct SkippedCorners
{
	const CVector2D *rect;
	const CVector2D *corners;
	int point;
	int edgeOfLineTo;
	int edgeOfLineFrom;
};

static void
AddSkippedCorners(CVector2D *poly, int &n, int &laste, const SkippedCorners &skipped)
{
	CVector2D tmp;
	int e;

	if (skipped.edgeOfLineTo == -1) {
		// if other line wasn't clipped, i.e. it was complete outside,
		// we may have to insert another vertex if last clipped line
		// was on a different edge

		// find the last intersection if we haven't seen it yet
		if (laste == -1)
			FindLastClippedEdge(skipped.rect, skipped.point, laste);
		assert(laste != -1);

		// insert corners that were skipped
		tmp = poly[n];
		for (e = laste; e != skipped.edgeOfLineFrom; e = (e + 1) % 4)
			poly[n++] = skipped.corners[e];
		poly[n] = tmp;
	}
}

struct OutsidePoint
{
	const CVector2D *rect;
	const CVector2D *corners;
	int point;
};

static void
AddClippedLines(CVector2D *poly, int &n, int &laste, const OutsidePoint &outside)
{
	int e1, e2;

	// point is outside but line to this point might be clipped
	e1 = LineRadarBoxCollision(poly[n], outside.rect[outside.point], outside.rect[(outside.point + 4 - 1) % 4]);
	if (e1 != -1) {
		laste = e1;
		n++;
	}
	// and line from this point might be clipped as well
	e2 = LineRadarBoxCollision(poly[n], outside.rect[outside.point], outside.rect[(outside.point + 1) % 4]);
	if (e2 != -1) {
		AddSkippedCorners(poly, n, laste, { outside.rect, outside.corners, outside.point, e1, e2 });
		n++;
	}
}

int CRadar::ClipRadarPoly(CVector2D *poly, const CVector2D *rect)
{
	CVector2D corners[4] = {
		CVector2D(  1.0f, -1.0f ),	// top right
		CVector2D(  1.0f,  1.0f ),	// bottom right
		CVector2D( -1.0f,  1.0f ),	// bottom left
		CVector2D( -1.0f, -1.0f ),	// top left
	};
	int i, n;
	int laste;;
	bool inside[4];

	for (i = 0; i < 4; i++)
		inside[i] = IsPointInsideRadar(rect[i]);

	laste = -1;
	n = 0;
	for (i = 0; i < 4; i++)
		if (inside[i]) {
			// point is inside, just add
			poly[n++] = rect[i];
		}
		else {
			AddClippedLines(poly, n, laste, { rect, corners, i });
		}

	if (n == 0) {
		CoverWholeRadar(poly, rect, corners, n);
	}

	return n;
}
#else

int
ClipPolyPlane(const CVector2D *in, int nin, CVector2D *out, CVector *plane)
{
	int j;
	int nout;
	int x1, x2;
	float d1, d2, t;

	nout = 0;
	for(j = 0; j < nin; j++){
		x1 = j;
		x2 = (j+1) % nin;

		d1 = plane->x*in[x1].x + plane->y*in[x1].y + plane->z;
		d2 = plane->x*in[x2].x + plane->y*in[x2].y + plane->z;
		if(d1*d2 < 0.0f){
			t = d1/(d1 - d2);
			out[nout++] = in[x1]*(1.0f-t) + in[x2]*t;
		}
		if(d2 >= 0.0f)
			out[nout++] = in[x2];
	}
	return nout;
}

int CRadar::ClipRadarPoly(CVector2D *poly, const CVector2D *rect)
{
	CVector planes[4] = {
		CVector(-1.0f, 0.0f, 1.0f),
		CVector( 1.0f, 0.0f, 1.0f),
		CVector(0.0f, -1.0f, 1.0f),
		CVector(0.0f,  1.0f, 1.0f)
	};
	CVector2D tmp[8];
	int n;
	if(n = ClipPolyPlane(rect, 4, tmp, &planes[0]), n == 0) return 0;
	if(n = ClipPolyPlane(tmp, n, poly, &planes[1]), n == 0) return 0;
	if(n = ClipPolyPlane(poly, n, tmp, &planes[2]), n == 0) return 0;
	if(n = ClipPolyPlane(tmp, n, poly, &planes[3]), n == 0) return 0;
	return n;
}
#endif
