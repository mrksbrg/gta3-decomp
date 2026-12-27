#include "common.h"

#include "Curves.h"

float CCurves::CalcSpeedScaleFactor(CVector* pPoint1, CVector* pPoint2, float dir1X, float dir1Y, float dir2X, float dir2Y)
{
	CVector2D dir1(dir1X, dir1Y);
	CVector2D dir2(dir2X, dir2Y);
	float distance = (*pPoint1 - *pPoint2).Magnitude2D();
	float dp = DotProduct2D(dir1, dir2);
	if (dp > 0.9f)
		return distance + Abs((pPoint1->x * dir1Y - pPoint1->y * dir1X) - (pPoint2->x * dir1Y - pPoint2->y * dir1X));
	else
		return ((1.0f - dp) * 0.2f + 1.0f) * distance;
}

void CCurves::CalcCurvePoint(const CCurvePoints &points, const CCurveDirections &directions, const CCurveTime &time, const CCurveResult &result)
{
	float actualFactor = CalcSpeedScaleFactor(points.pPos1, points.pPos2, directions.pDir1->x, directions.pDir1->y, directions.pDir2->x, directions.pDir2->y);
	CVector2D dir1 = *directions.pDir1 * actualFactor;
	CVector2D dir2 = *directions.pDir2 * actualFactor;
	float curveCoef = 0.5f - 0.5f * Cos(3.1415f * time.between);
	*result.pOutPos = CVector(
		(points.pPos1->x + time.between * dir1.x) * (1.0f - curveCoef) + (points.pPos2->x - (1 - time.between) * dir2.x) * curveCoef,
		(points.pPos1->y + time.between * dir1.y) * (1.0f - curveCoef) + (points.pPos2->y - (1 - time.between) * dir2.y) * curveCoef,
		0.0f);
	*result.pOutDir = CVector(
		(dir1.x * (1.0f - curveCoef) + dir2.x * curveCoef) / (time.timeOnCurve * 0.001f),
		(dir1.y * (1.0f - curveCoef) + dir2.y * curveCoef) / (time.timeOnCurve * 0.001f),
		0.0f);
}
