#include "common.h"

#include "main.h"
#include "World.h"
#include "CopPed.h"
#include "Pad.h"
#include "General.h"
#include "ZoneCull.h"
#include "WaterLevel.h"
#include "Camera.h"

static bool
IsEntityObscured(bool UseEntityPos, const CVector &EntityPos, const CVector &TempSource, CColPoint &colPoint)
{
	CEntity *ent;
	bool Obscured = true;
	if(UseEntityPos)
		Obscured = CWorld::ProcessLineOfSight(EntityPos, TempSource, colPoint, ent, true, false, false, true, false, true, true);
	return Obscured;
}

static void
MoveCamToObstacle(CCam *cam, const CVector &Target, const CColPoint &colPoint, float Dist)
{
	cam->Source.x = Target.x - Cos(cam->Beta)*Dist;
	cam->Source.y = Target.y - Sin(cam->Beta)*Dist;
	if(cam->Mode == CCam::MODE_BEHINDCAR)
		cam->Source = colPoint.point;
}

static void
ResetObscuredCam(CCam *cam, const CVector &Target, const CColPoint &colPoint)
{
	if(cam->ResetStatics){
		cam->m_fDistanceBeforeChanges = (cam->Source - Target).Magnitude2D();
		cam->DistanceSpeed = 0.0f;
		cam->Source.x = colPoint.point.x;
		cam->Source.y = colPoint.point.y;
	}
}

static void
RaiseTargetBehindCar(CCam *cam, CVector &Target, float TargetHeight)
{
	if(cam->Mode == CCam::MODE_BEHINDCAR)
		Target.z += TargetHeight/2.0f;
}

static bool
MustLookForObstacles(CCam *cam, bool LastObscured)
{
	return cam->m_bCollisionChecksOn || LastObscured;
}

static bool
RaiseTargetOfCamOnString(CCam *cam, CVector &Target, float TargetHeight, CVector &EntityPos)
{
	bool UseEntityPos = false;
	if(cam->Mode == CCam::MODE_CAM_ON_A_STRING){
		UseEntityPos = true;
		Target.z += TargetHeight/2.0f;
		EntityPos = cam->CamTargetEntity->GetPosition();
	}
	return UseEntityPos;
}

// Move the cam to avoid clipping through buildings
bool
CCam::FixCamIfObscured(CVector &TargetCoors, float TargetHeight, float TargetOrientation)
{
	CVector Target = TargetCoors;
	CVector EntityPos;
	static CColPoint colPoint;
	static bool LastObscured = false;

	RaiseTargetBehindCar(this, Target, TargetHeight);
	bool UseEntityPos = RaiseTargetOfCamOnString(this, Target, TargetHeight, EntityPos);

	CVector TempSource = Source;

	bool Obscured1 = false;
	bool Obscured2 = false;
	bool Fix1 = false;
	float Dist1 = 0.0f;
	float Dist2 = 0.0f;
	CEntity *ent;
	if(MustLookForObstacles(this, LastObscured)){
		Obscured1 = CWorld::ProcessLineOfSight(Target, TempSource, colPoint, ent, true, false, false, true, false, true, true);
		if(Obscured1){
			Dist1 = (Target - colPoint.point).Magnitude2D();
			Fix1 = true;
			Obscured1 = IsEntityObscured(UseEntityPos, EntityPos, TempSource, colPoint);
		}else if(m_bFixingBeta){
			float d = (TempSource - Target).Magnitude();
			TempSource.x = Target.x - d*Cos(TargetOrientation);
			TempSource.y = Target.y - d*Sin(TargetOrientation);

			// same check again
			Obscured2 = CWorld::ProcessLineOfSight(Target, TempSource, colPoint, ent, true, false, false, true, false, true, true);
			if(Obscured2){
				Dist2 = (Target - colPoint.point).Magnitude2D();
				Obscured2 = IsEntityObscured(UseEntityPos, EntityPos, TempSource, colPoint);
			}
		}
		LastObscured = Obscured1 || Obscured2;
	}

	// nothing to do
	if(!LastObscured)
		return false;

	if(Fix1){
		MoveCamToObstacle(this, Target, colPoint, Dist1);
	}else{
		WellBufferMe(Dist2, &m_fDistanceBeforeChanges, &DistanceSpeed, 0.2f, 0.025f, false);
		Source.x = Target.x - Cos(Beta)*m_fDistanceBeforeChanges;
		Source.y = Target.y - Sin(Beta)*m_fDistanceBeforeChanges;
	}

	ResetObscuredCam(this, Target, colPoint);
	return true;
}
