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
WellBufferMe(float Target, const BufferedValue &Current, const BufferLimits &Limits, bool IsAngle)
{
	float Delta = Target - *Current.Value;

	if(IsAngle){
		while(Delta >= PI) Delta -= 2*PI;
		while(Delta < -PI) Delta += 2*PI;
	}

	float TargetSpeed = Delta * Limits.MaxSpeed;
	// Add or subtract absolute depending on sign, genius!
//	if(TargetSpeed - *Current.Speed > 0.0f)
//		*Current.Speed += Limits.Acceleration * Abs(TargetSpeed - *Current.Speed) * CTimer::GetTimeStep();
//	else
//		*Current.Speed -= Limits.Acceleration * Abs(TargetSpeed - *Current.Speed) * CTimer::GetTimeStep();
	// this is simpler:
	*Current.Speed += Limits.Acceleration * (TargetSpeed - *Current.Speed) * CTimer::GetTimeStep();

	// Clamp speed if we overshot
	if(TargetSpeed < 0.0f && *Current.Speed < TargetSpeed)
		*Current.Speed = TargetSpeed;
	else if(TargetSpeed > 0.0f && *Current.Speed > TargetSpeed)
		*Current.Speed = TargetSpeed;

	*Current.Value += *Current.Speed * Min(10.0f, CTimer::GetTimeStep());
}

void
CCam::KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const AnglesOfView &angles)
{
	static CVector PreviousSource = source;
	static CVector PreviousTarget = target;
	static CVector PreviousUp = up;
	static float PreviousBeta = angles.beta;
	static float PreviousAlpha = angles.alpha;
	static float PreviousFov = angles.fov;

	if(TheCamera.m_bJust_Switched){
		PreviousSource = source;
		PreviousTarget = target;
		PreviousUp = up;
	}

	m_cvecSourceSpeedOverOneFrame = source - PreviousSource;
	m_cvecTargetSpeedOverOneFrame = target - PreviousTarget;
	m_cvecUpOverOneFrame = up - PreviousUp;
	m_fFovSpeedOverOneFrame = angles.fov - PreviousFov;
	m_fBetaSpeedOverOneFrame = angles.beta - PreviousBeta;
	MakeAngleLessThan180(m_fBetaSpeedOverOneFrame);
	m_fAlphaSpeedOverOneFrame = angles.alpha - PreviousAlpha;
	MakeAngleLessThan180(m_fAlphaSpeedOverOneFrame);

	PreviousSource = source;
	PreviousTarget = target;
	PreviousUp = up;
	PreviousBeta = angles.beta;
	PreviousAlpha = angles.alpha;
	PreviousFov = angles.fov;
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
