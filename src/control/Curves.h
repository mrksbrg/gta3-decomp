#ifndef __GTA_CURVES_H__
#define __GTA_CURVES_H__
class CVector;

struct CCurvePoints
{
	CVector* pPos1;
	CVector* pPos2;
};

struct CCurveDirections
{
	CVector* pDir1;
	CVector* pDir2;
};

struct CCurveTime
{
	float between;
	int32 timeOnCurve;
};

struct CCurveResult
{
	CVector* pOutPos;
	CVector* pOutDir;
};

class CCurves
{
public:
	static float CalcSpeedScaleFactor(CVector*, CVector*, float, float, float, float);
	static void CalcCurvePoint(const CCurvePoints &, const CCurveDirections &, const CCurveTime &, const CCurveResult &);
};

#endif // __GTA_CURVES_H__
