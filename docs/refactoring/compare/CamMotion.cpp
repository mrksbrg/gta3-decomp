// The old and the new WellBufferMe and KeepTrackOfTheSpeed side by side, bit by bit, with the speed kept over many pictures
// drawn: src/core/CamMotion.cpp c4e241ee7 7f8576277
// missed: CamMotion.cpp:126 `<` -> `<=` if(TargetSpeed < 0.0f && *Current.Speed < TargetSpeed), equal numbers give the same
// missed: CamMotion.cpp:128 `>` -> `>=` else if(TargetSpeed > 0.0f && *Current.Speed > TargetSpeed), equal numbers give the same
// missed: WellBufferMe: ` <= ` for ` < ` in `if(TargetSpeed < 0.0f && *Current.Speed < TargetSpeed)`, equal numbers give the same
// missed: WellBufferMe: ` >= ` for ` > ` in `else if(TargetSpeed > 0.0f && *Current.Speed > TargetSpeed)`, equal numbers give the same
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
const float PI=3.14159265f;struct CVector{float x,y,z;CVector operator-(const CVector&b)const{return{x-b.x,y-b.y,z-b.z};}};float step;struct CTimer{static float GetTimeStep(){return step;}};struct{bool m_bJust_Switched;}TheCamera;
#define debug(...)
void MakeAngleLessThan180(float&a){while(a>=PI)a-=2*PI;while(a<-PI)a+=2*PI;}
struct CamData{CVector m_cvecSourceSpeedOverOneFrame,m_cvecTargetSpeedOverOneFrame,m_cvecUpOverOneFrame;float m_fFovSpeedOverOneFrame,m_fBetaSpeedOverOneFrame,m_fAlphaSpeedOverOneFrame;};
namespace Old {
struct CCam:CamData{void KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const float &alpha, const float &beta, const float &fov);};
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
CCam::KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const float &alpha, const float &beta, const float &fov)
{
	static CVector PreviousSource = source;
	static CVector PreviousTarget = target;
	static CVector PreviousUp = up;
	static float PreviousBeta = beta;
	static float PreviousAlpha = alpha;
	static float PreviousFov = fov;

	if(TheCamera.m_bJust_Switched){
		PreviousSource = source;
		PreviousTarget = target;
		PreviousUp = up;
	}

	m_cvecSourceSpeedOverOneFrame = source - PreviousSource;
	m_cvecTargetSpeedOverOneFrame = target - PreviousTarget;
	m_cvecUpOverOneFrame = up - PreviousUp;
	m_fFovSpeedOverOneFrame = fov - PreviousFov;
	m_fBetaSpeedOverOneFrame = beta - PreviousBeta;
	MakeAngleLessThan180(m_fBetaSpeedOverOneFrame);
	m_fAlphaSpeedOverOneFrame = alpha - PreviousAlpha;
	MakeAngleLessThan180(m_fAlphaSpeedOverOneFrame);

	PreviousSource = source;
	PreviousTarget = target;
	PreviousUp = up;
	PreviousBeta = beta;
	PreviousAlpha = alpha;
	PreviousFov = fov;
}

}
namespace New {
// NEW CODE: above stand the stand-ins, below the words of the draft
struct AnglesOfView
{
	float alpha;
	float beta;
	float fov;
};
struct BufferedValue
{
	float *Value;
	float *Speed;
};
struct BufferLimits
{
	float MaxSpeed;
	float Acceleration;
};
struct CCam:CamData{void KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const AnglesOfView &angles);};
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

}
// END OF NEW
float r(){return((int)R(200001)-100000)*.0001f;}
int main(){const int n=5000000;static Old::CCam o;static New::CCam w;float v[2]={},s[2]={};for(int k=0;k<n;k++){step=R(1200)*.01f;if(R(50)==0||!(v[0]>-50&&v[0]<50&&s[0]>-50&&s[0]<50)){v[0]=v[1]=r();s[0]=s[1]=r();}float t=r();if(R(30)==0){v[0]=v[1]=0;t=R(3)?(R(2)?PI:-PI):0;}float m=R(100)*.01f,c=R(100)*.01f;bool g=R(2);Old::WellBufferMe(t,&v[0],&s[0],m,c,g);New::WellBufferMe(t,{&v[1],&s[1]},{m,c},g);TheCamera.m_bJust_Switched=R(4)==0;CVector a={r(),r(),r()},b={r(),r(),r()},u={r(),r(),r()};float al=r(),be=r(),f=r();o.KeepTrackOfTheSpeed(a,b,u,al,be,f);w.KeepTrackOfTheSpeed(a,b,u,{al,be,f});
 if(memcmp(&v[0],&v[1],4)||memcmp(&s[0],&s[1],4)||memcmp((void*)&o,(void*)&w,sizeof(CamData))){printf("differs at picture %d\n",k);return 1;}}printf("same: %d pictures\n",n);}
