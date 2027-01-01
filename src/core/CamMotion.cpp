#include "common.h"
#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "Boat.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "RpAnimBlend.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "Frontend.h"
#include "General.h"
#include "Renderer.h"
#include "Shadows.h"
#include "Hud.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "MBlur.h"
#include "SceneEdit.h"
#include "Debug.h"
#include "Camera.h"
#include "DMAudio.h"

void
WellBufferMe(float Target, float *CurrentValue, float *CurrentSpeed, float MaxSpeed, float Acceleration, bool IsAngle)
{
	float Delta = Target - *CurrentValue;

	if(IsAngle){
		while(Delta >= PI) Delta -= 2*PI;
		while(Delta < -PI) Delta += 2*PI;
	}

	float TargetSpeed = Delta * MaxSpeed;
	// Add or subtract absolute depending on sign, genius!
//	if(TargetSpeed - *CurrentSpeed > 0.0f)
//		*CurrentSpeed += Acceleration * Abs(TargetSpeed - *CurrentSpeed) * CTimer::GetTimeStep();
//	else
//		*CurrentSpeed -= Acceleration * Abs(TargetSpeed - *CurrentSpeed) * CTimer::GetTimeStep();
	// this is simpler:
	*CurrentSpeed += Acceleration * (TargetSpeed - *CurrentSpeed) * CTimer::GetTimeStep();

	// Clamp speed if we overshot
	if(TargetSpeed < 0.0f && *CurrentSpeed < TargetSpeed)
		*CurrentSpeed = TargetSpeed;
	else if(TargetSpeed > 0.0f && *CurrentSpeed > TargetSpeed)
		*CurrentSpeed = TargetSpeed;

	*CurrentValue += *CurrentSpeed * Min(10.0f, CTimer::GetTimeStep());
}

void
CCam::KeepTrackOfTheSpeed(const ViewOfCam &now)
{
	static CVector PreviousSource = *now.source;
	static CVector PreviousTarget = *now.target;
	static CVector PreviousUp = *now.up;
	static float PreviousBeta = *now.beta;
	static float PreviousAlpha = *now.alpha;
	static float PreviousFov = *now.fov;

	if(TheCamera.m_bJust_Switched){
		PreviousSource = *now.source;
		PreviousTarget = *now.target;
		PreviousUp = *now.up;
	}

	m_cvecSourceSpeedOverOneFrame = *now.source - PreviousSource;
	m_cvecTargetSpeedOverOneFrame = *now.target - PreviousTarget;
	m_cvecUpOverOneFrame = *now.up - PreviousUp;
	m_fFovSpeedOverOneFrame = *now.fov - PreviousFov;
	m_fBetaSpeedOverOneFrame = *now.beta - PreviousBeta;
	MakeAngleLessThan180(m_fBetaSpeedOverOneFrame);
	m_fAlphaSpeedOverOneFrame = *now.alpha - PreviousAlpha;
	MakeAngleLessThan180(m_fAlphaSpeedOverOneFrame);

	PreviousSource = *now.source;
	PreviousTarget = *now.target;
	PreviousUp = *now.up;
	PreviousBeta = *now.beta;
	PreviousAlpha = *now.alpha;
	PreviousFov = *now.fov;
}

static void
LimitRunningVectors(CCam *cam)
{
	if(cam->m_iRunningVectorArrayPos >= NUMBER_OF_VECTORS_FOR_AVERAGE)
		cam->m_iRunningVectorArrayPos = NUMBER_OF_VECTORS_FOR_AVERAGE-1;
	if(cam->m_iRunningVectorCounter > NUMBER_OF_VECTORS_FOR_AVERAGE+1)
		cam->m_iRunningVectorCounter = NUMBER_OF_VECTORS_FOR_AVERAGE+1;
}

CVector
CCam::DoAverageOnVector(const CVector &vec)
{
	int i;
	CVector Average(0.0f, 0.0f, 0.0f);

	if(ResetStatics){
		m_iRunningVectorArrayPos = 0;
		m_iRunningVectorCounter = 1;
	}

	// TODO: make this work with NUMBER_OF_VECTORS_FOR_AVERAGE != 2
	if(m_iRunningVectorCounter == 3){
		m_arrPreviousVectors[0] = m_arrPreviousVectors[1];
		m_arrPreviousVectors[1] = vec;
	}else
		m_arrPreviousVectors[m_iRunningVectorArrayPos] = vec;

	for(i = 0; i <= m_iRunningVectorArrayPos; i++)
		Average += m_arrPreviousVectors[i];
	Average /= i;

	m_iRunningVectorArrayPos++;
	m_iRunningVectorCounter++;
	LimitRunningVectors(this);

	return Average;
}
