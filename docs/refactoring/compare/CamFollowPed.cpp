// The old and the new Process_FollowPed side by side: long rows of pictures with everything that is kept between them, and every call and every value of the camera compared
// drawn: src/core/CamFollowPed.cpp a8da82ee6 17acd6798
// missed: CamFollowPed.cpp:1568 `0` -> `1` static int TimeIndicatedWantedToGoDown = 0;, it is set before it is read
// missed: CamFollowPed.cpp:1541 `room.RealGroundDist = 0.0f;` -> `nothing` room.RealGroundDist = 0.0f;, it is set again before it is read
// missed: CamFollowPed.cpp:1564 `0.0f` -> `0.5f` static float FixedTargetOrientation = 0.0f;, the first picture resets it
// missed: CamFollowPed.cpp:1473 `0.0f` -> `0.5f` float LateralLeft = 0.0f;, read only together with a Center that is not 0
// missed: CamFollowPed.cpp:1451 `0.0f` -> `0.5f` float AngleToGoTo = 0.0f;, it is set again before it is read
// missed: CamFollowPed.cpp:1569 `false` -> `true` static bool StartedCountingForGoDown = false;, the first picture resets it
// missed: CamFollowPed.cpp:1541 `0.0f` -> `0.5f` room.RealGroundDist = 0.0f;, it is set again before it is read
// missed: CamFollowPed.cpp:1567 `false` -> `true` bool StandingInTrain = false;, it is set again before it is read
// missed: CamFollowPed.cpp:1494 `1.0f` -> `1.5f` cam->m_fAmountFractionObscured = 1.0f;, it is limited to 1 later
// missed: CamFollowPed.cpp:1474 `0.0f` -> `0.5f` float LateralRight = 0.0f;, read only together with a Center that is not 0
// missed: LimitObscuredFraction: ` >= ` for ` > ` in `if(cam->m_fAmountFractionObscured > 1.0f) cam->m_fAmountFractionObscured = 1.0f;`, with equal numbers both ways give the same
// missed: LimitRotationSpeed: ` >= ` for ` > ` in `if(MaxSpeed > MaxSpeedLimit) MaxSpeed = MaxSpeedLimit;`, with equal numbers both ways give the same
// missed: MeasureObscuredFraction: ` + ` for ` - ` in `if((PlayerPos - RotatedSource).Magnitude() != 0.0f)`, the camera and the character are never at the same place in these pictures; the draft leaves the function alone
// missed: ResetRealGroundDist: `!=` for `==` in `if(TheCamera.PedZoomIndicator == CAM_ZOOM_1) cam->m_fRealGroundDist = 2.090556f;`, the value is set again before it is read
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
float v_[3]; // one after the other: a compiler may choose the order of arguments
#define VEC(a,b,c) (v_[0]=(a),v_[1]=(b),v_[2]=(c),CVector(v_[0],v_[1],v_[2]))
#define PI 3.1415927f
#define DEGTORAD(x) ((x)*PI/180.0f)
template<class T>T sq(T x){return x*x;} float Abs(float f){return fabsf(f);} float Cos(float f){return cosf(f);} float Sin(float f){return sinf(f);}
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}float Magnitude()const{return sqrtf(x*x+y*y+z*z);}float Magnitude2D()const{return sqrtf(x*x+y*y);}void Normalise(){float m=Magnitude();if(m>0){x/=m;y/=m;z/=m;}else x=1;}CVector&operator-=(const CVector&b){x-=b.x;y-=b.y;z-=b.z;return*this;}};
CVector operator-(const CVector&a,const CVector&b){return CVector(a.x-b.x,a.y-b.y,a.z-b.z);}CVector operator+(const CVector&a,const CVector&b){return CVector(a.x+b.x,a.y+b.y,a.z+b.z);}CVector operator*(const CVector&a,float f){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator/(const CVector&a,float f){return CVector(a.x/f,a.y/f,a.z/f);}
void V(const CVector&v){F(v.x);F(v.y);F(v.z);} uint32 mix(){uint32 h=7;const std::vector<uint32>&l=*lg;for(size_t i=l.size()>9?l.size()-9:0;i<l.size();i++)h=h*16777619u^l[i];return h>>7;} // an answer that depends on the last arguments
enum{PEDMOVE_NONE,PEDMOVE_STILL,PEDMOVE_WALK,CAM_ZOOM_1=1,CAM_ZOOM_2,CAM_ZOOM_3,CAM_ZOOM_TOPDOWN,VEHICLE_TYPE_TRAIN=2,WEAPONTYPE_UNARMED=0,WEAPONTYPE_BASEBALLBAT,WEAPONTYPE_COLT,WEAPONTYPE_DETONATOR,SURFACE_GRASS=1,SURFACE_GRAVEL,SURFACE_PAVEMENT,SURFACE_THICK_METAL_PLATE=6,SURFACE_RUBBER,SURFACE_STEEP_CLIFF};
struct CWeapon{int m_eWeaponType;};struct CEntity{bool ped;CVector pos;int m_nSurfaceTouched,m_nMoveState;CWeapon w;int m_vehType;bool IsPed(){return ped;}CWeapon*GetWeapon(){return&w;}CVector GetPosition(){return pos;}};typedef CEntity CPhysical;typedef CEntity CPed;typedef CEntity CVehicle;struct CColPoint{CVector point;};
CEntity who,train;bool riding;CVehicle*FindPlayerVehicle(){return riding?&train:nil;}CPed*FindPlayerPed(){return&who;}
struct CPad{bool behind,weapon;static CPad*GetPad(int i){if(lg)L(i);static CPad p;return&p;}bool ForceCameraBehindPlayer(){L(1);return behind;}bool GetWeapon(){L(2);return weapon;}};
struct{struct{int x;}*camera;}Scene;void RwCameraSetNearClipPlane(void*,float f){L(3);F(f);}
struct CTimer{static uint32 t;static float s;static uint32 GetTimeInMilliseconds(){return t;}static float GetTimeStep(){return s;}};uint32 CTimer::t=1;float CTimer::s=1;
struct CWorld{static bool ProcessLineOfSight(const CVector&a,const CVector&b,CColPoint&p,CEntity*&e,bool c,bool d,bool f,bool g,bool h,bool i,bool j){L(4);V(a);V(b);L(c|d<<1|f<<2|g<<3|h<<4|i<<5|j<<6);uint32 m=mix();if(m%3)return false;float t=(m/3%23)/20.0f;p.point=a+(b-a)*t;e=&who;return true;}};
struct CGeneral{static float GetATanOfXY(float x,float y){return atan2f(y,x);}};
struct Cam0{float m_bUseTransition;int PedZoomIndicator;bool m_bCamDirectlyBehind,m_bCamDirectlyInFront,m_bUseTransitionBeta;float m_fPedZoomValueSmooth;}TheCamera;
void WellBufferMe(float Target,float*v,float*s,float m,float a,bool ang){L(5);F(Target);F(m);F(a);L(ang);float d=Target-*v;if(ang){while(d>=PI)d-=2*PI;while(d<-PI)d+=2*PI;}float t=d*m;*s+=a*(t-*s)*CTimer::s;if(t<0&&*s<t)*s=t;else if(t>0&&*s>t)*s=t;*v+=*s*Min(10.0f,CTimer::s);}
struct Directions{bool a,b,c,d,e;};
#define DefaultFOV 70.0f
struct CamData{bool m_bCollisionChecksOn,m_bFixingBeta,bBelowMinDist,bBehindPlayerDesired,ResetStatics,Rotating;float m_fCloseInPedHeightOffset,m_fAmountFractionObscured,m_fCamBufferedHeight,m_fCamBufferedHeightSpeed,Beta,BetaSpeed,m_fTransitionBeta,m_fPedBetweenCameraHeightOffset,m_fRoadOffSet,m_fRealGroundDist,m_fDimensionOfHighestNearCar,m_fMinDistAwayFromCamWhenInterPolating,m_fSyphonModeTargetZOffSet,FOV,m_fDistanceBeforeChanges;CVector Source,Front,m_cvecTargetCoorsForFudgeInter;CEntity*CamTargetEntity;CamData(){}
 CVector DoAverageOnVector(const CVector&v){L(6);V(v);return v*0.875f;}void GetVectorsReadyForRW(){L(7);}float GetPedBetaAngleForClearView(const CVector&a,float d,float b,Directions w){L(8);V(a);F(d);F(b);L(w.a|w.b<<1|w.c<<2|w.d<<3|w.e<<4);uint32 m=mix();return m%2?0.0f:((int)(m/2%41)-20)*0.05f;}};
namespace Old {
struct CCam:CamData{void Process_FollowPed(const CVector&,float,float,float);};

float DefaultAcceleration = 0.045f;
float DefaultMaxStep = 0.15f;

struct CPedCamTurn
{
	float AngleToGoTo;
	bool Shooting;
};

static bool
IsPedMovingFreely(int MoveState, bool Obscured, bool Shooting)
{
	return MoveState != PEDMOVE_NONE && MoveState != PEDMOVE_STILL &&
	   !CPad::GetPad(0)->ForceCameraBehindPlayer() && !Obscured && !Shooting;
}

static bool
IsBetaSetDirectly(bool StandingInTrain, bool Rotating)
{
	return TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront ||
	   StandingInTrain || Rotating;
}

static bool
MustCheckForBuildings(CCam *cam, bool PreviouslyObscured, float Center)
{
	return cam->m_bCollisionChecksOn || PreviouslyObscured || Center != 0.0f || cam->m_fCloseInPedHeightOffset > 0.00001f;
}

static bool
IsAnyDirectionBlocked(float LateralLeft, float LateralRight, float Center)
{
	return LateralLeft != 0.0f || LateralRight != 0.0f || Center != 0.0f;
}

static bool
ShouldClipSource(CCam *cam, bool GoingBehind, bool ClipSource)
{
	return GoingBehind || cam->ResetStatics || ClipSource;
}

static void
MeasureObscuredFraction(CCam *cam, const CVector &PlayerPos, const CVector &RotatedSource)
{
	CColPoint colpoint;
	CEntity *entity;
	if(CWorld::ProcessLineOfSight(PlayerPos, RotatedSource, colpoint, entity, true, false, false, true, false, false, false)){
		if((PlayerPos - RotatedSource).Magnitude() != 0.0f)
			cam->m_fAmountFractionObscured = (PlayerPos - colpoint.point).Magnitude() / (PlayerPos - RotatedSource).Magnitude();
		else
			cam->m_fAmountFractionObscured = 1.0f;
	}
}

static CVector
FindSourceAtGroundDist(CVector IdealSource, const CVector &TargetCoors, float GroundDist)
{
	CVector Dist;
	float Length = 0.0f;
	Dist.x = IdealSource.x - TargetCoors.x;
	Dist.y = IdealSource.y - TargetCoors.y;
	Length = Dist.Magnitude2D();

	// Cam on a string. With a fixed distance. Zoom in/out is done later.
	if(Length != 0.0f)
		IdealSource = TargetCoors + CVector(Dist.x, Dist.y, 0.0f)/Length * GroundDist;
	else
		IdealSource = TargetCoors + CVector(1.0f, 1.0f, 0.0f);
	return IdealSource;
}

static float
FindRealGroundDist(CCam *cam)
{
	float RealGroundDist;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1) RealGroundDist = 2.090556f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_2) RealGroundDist = 3.34973f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_3) RealGroundDist = 4.704914f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN) RealGroundDist = 2.090556f;
	if(cam->m_fCloseInPedHeightOffset >  0.00001f)
		RealGroundDist = 1.7016f;
	return RealGroundDist;
}

static void
LowerPedCam(CCam *cam, float TargetHeight, bool &StartedCountingForGoDown, int &TimeIndicatedWantedToGoDown)
{
	if(StartedCountingForGoDown){
		if(CTimer::GetTimeInMilliseconds() != TimeIndicatedWantedToGoDown){
			if(TargetHeight > 0.0f)
				WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.01f, false);
			else
				WellBufferMe(0.0f, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.01f, false);
		}
	}else{
		StartedCountingForGoDown = true;
		TimeIndicatedWantedToGoDown = CTimer::GetTimeInMilliseconds();
	}
}

static float
WrapPedAngle(float Angle)
{
	while(Angle >= PI) Angle -= 2*PI;
	while(Angle < -PI) Angle += 2*PI;
	return Angle;
}

static bool
IsPlayerInTrain(void)
{
	bool StandingInTrain = false;
	if(FindPlayerVehicle())
		if(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_TRAIN)
			StandingInTrain = true;
	return StandingInTrain;
}

static void
KeepNearClipFromWall(CCam *cam)
{
	if(cam->m_fCloseInPedHeightOffset > 0.0f)
		RwCameraSetNearClipPlane(Scene.camera, 0.7f);
}

static float
TurnFromBuildingAtSide(CCam *cam, float AngleToGoTo, float LateralLeft, float LateralRight)
{
	if(LateralLeft == 0.0f && LateralRight != 0.0f){
		AngleToGoTo += LateralRight;
		KeepNearClipFromWall(cam);
	}else if(LateralLeft != 0.0f && LateralRight == 0.0f){
		AngleToGoTo += LateralLeft;
		if(cam->m_fCloseInPedHeightOffset > 0.0f)
			RwCameraSetNearClipPlane(Scene.camera, 0.7f);
	}
	return AngleToGoTo;
}

static void
StopRotationAtTarget(CCam *cam, float FixedTargetOrientation, bool &PickedASide)
{
	float DeltaBeta = FixedTargetOrientation - cam->Beta;
	DeltaBeta = WrapPedAngle(DeltaBeta);
	if(Abs(DeltaBeta) < DEGTORAD(1.0f) && !cam->bBehindPlayerDesired){
		// Stop rotation
		PickedASide = false;
		cam->Rotating = false;
		cam->BetaSpeed = 0.0f;
	}
}

static void
LimitRotationSpeed(float &Acceleration, float &MaxSpeed)
{
	static float AccelerationLimit = 0.3f;
	static float MaxSpeedLimit = 0.65f;
	if(Acceleration > AccelerationLimit) Acceleration = AccelerationLimit;
	if(MaxSpeed > MaxSpeedLimit) MaxSpeed = MaxSpeedLimit;
}

static void
LimitObscuredFraction(CCam *cam)
{
	if(cam->m_fAmountFractionObscured < 0.0f) cam->m_fAmountFractionObscured = 0.0f;
	if(cam->m_fAmountFractionObscured > 1.0f) cam->m_fAmountFractionObscured = 1.0f;
}

static void
FindPedBeta(CCam *cam, const CVector &TargetCoors, float GroundDist, CVector &IdealSource)
{
	if(TheCamera.m_bUseTransitionBeta && cam->ResetStatics){
		CVector VecDistance;
		IdealSource.x = TargetCoors.x + GroundDist*Cos(cam->m_fTransitionBeta);
		IdealSource.y = TargetCoors.y + GroundDist*Sin(cam->m_fTransitionBeta);
		cam->Beta = CGeneral::GetATanOfXY(IdealSource.x - TargetCoors.x, IdealSource.y - TargetCoors.y);
	}else
		cam->Beta = CGeneral::GetATanOfXY(cam->Source.x - TargetCoors.x, cam->Source.y - TargetCoors.y);
}

static bool
IsOnRoughSurface(CEntity *entity)
{
	bool foo = false;
	switch(((CPhysical*)entity)->m_nSurfaceTouched)
	case SURFACE_GRASS:
	case SURFACE_GRAVEL:
	case SURFACE_PAVEMENT:
	case SURFACE_THICK_METAL_PLATE:
	case SURFACE_RUBBER:
	case SURFACE_STEEP_CLIFF:
		foo = true;
	return foo;
}

static void
RaisePedCam(CCam *cam, float TargetHeight, float TargetZOffSet)
{
	if(TargetZOffSet == cam->m_fPedBetweenCameraHeightOffset && TargetZOffSet > cam->m_fCamBufferedHeight)
		WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.04f, false);
	else if(TargetZOffSet == cam->m_fRoadOffSet && TargetZOffSet > cam->m_fCamBufferedHeight){
		// TODO: figure this out
		bool foo = IsOnRoughSurface(cam->CamTargetEntity);
		if(foo)
			WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.4f, 0.05f, false);
		else
			WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.025f, false);
	}else
		WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.025f, false);
}

static void
FindRotationSpeed(CCam *cam, const CPedCamTurn &turn, float &Acceleration, float &MaxSpeed)
{
	static float AccelerationMult = 0.35f;
	static float MaxSpeedMult = 0.85f;
	static float AccelerationMultClose = 0.7f;
	static float MaxSpeedMultClose = 1.6f;
	float BaseAcceleration = 0.025f;
	float BaseMaxSpeed = 0.09f;
	if(cam->m_fCloseInPedHeightOffset > 0.00001f){
		if(turn.AngleToGoTo == 0.0f){
			BaseAcceleration = 0.022f;
			BaseMaxSpeed = 0.04f;
		}else{
			BaseAcceleration = DefaultAcceleration;
			BaseMaxSpeed = DefaultMaxStep;
		}
	}
	if(turn.AngleToGoTo == 0.0f){
		Acceleration = BaseAcceleration;
		MaxSpeed = BaseMaxSpeed;
	}else if(CPad::GetPad(0)->ForceCameraBehindPlayer() && !turn.Shooting){
		Acceleration = 0.051f;
		MaxSpeed = 0.18f;
	}else if(cam->m_fCloseInPedHeightOffset > 0.00001f){
		Acceleration = BaseAcceleration + AccelerationMultClose*sq(cam->m_fAmountFractionObscured - 1.05f);
		MaxSpeed = BaseMaxSpeed + MaxSpeedMultClose*sq(cam->m_fAmountFractionObscured - 1.05f);
	}else{
		Acceleration = DefaultAcceleration + AccelerationMult*sq(cam->m_fAmountFractionObscured - 1.05f);
		MaxSpeed = DefaultMaxStep + MaxSpeedMult*sq(cam->m_fAmountFractionObscured - 1.05f);
	}
	LimitRotationSpeed(Acceleration, MaxSpeed);
}

static bool
IsPedShooting(CPed *ped)
{
	bool Shooting = false;
	if(ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		if(CPad::GetPad(0)->GetWeapon())
			Shooting = true;
	if(ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR ||
	   ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT)
		Shooting = false;
	return Shooting;
}

static void
ResetRealGroundDist(CCam *cam)
{
	if(cam->ResetStatics){
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_1) cam->m_fRealGroundDist = 2.090556f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_2) cam->m_fRealGroundDist = 3.34973f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_3) cam->m_fRealGroundDist = 4.704914f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN) cam->m_fRealGroundDist = 2.090556f;
	}
}

static void
PlaceCamInTrain(CCam *cam, const CVector &TargetCoors, float TargetOrientation, float RotDistance)
{
	cam->Beta = TargetOrientation + PI;
	cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
	cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	cam->m_fDimensionOfHighestNearCar = 0.0f;
	cam->m_fCamBufferedHeight = 0.0f;
	cam->m_fCamBufferedHeightSpeed = 0.0f;
}

static void
ApplyPedZoom(CCam *cam, const CVector &TargetCoors)
{
	// Apply zoom now
	// m_fPedZoomValueSmooth makes the cam go down the further out it is
	//  0.25 ->  0.20 for nearest dist
	//  1.50 -> -0.05 for mid dist
	//  2.90 -> -0.33 for far dist
	cam->Source.z += (2.5f - TheCamera.m_fPedZoomValueSmooth)*0.2f - 0.25f;
	// Zoom out camera
	cam->Front = TargetCoors - cam->Source;
	cam->Front.Normalise();
	cam->Source -= cam->Front * TheCamera.m_fPedZoomValueSmooth;
	// and then we move up again
	//  -0.375
	//   0.25
	//   0.95
	cam->Source.z += (TheCamera.m_fPedZoomValueSmooth - 1.0f)*0.5f + cam->m_fCloseInPedHeightOffset;
}

static void
TurnFurther(float &AngleToGoTo, float AngleToGoToSpeed)
{
	if(AngleToGoTo < 0.0f)
		AngleToGoTo -= AngleToGoToSpeed;
	else
		AngleToGoTo += AngleToGoToSpeed;
}

static void
TurnToClearSide(float &AngleToGoTo, float LateralLeft, float LateralRight)
{
	if(LateralLeft == 0.0f && LateralRight != 0.0f)
		AngleToGoTo += LateralRight;
	else if(LateralLeft != 0.0f && LateralRight == 0.0f)
		AngleToGoTo += LateralLeft;
}

static void
FinishFollowPed(CCam *cam, bool GoingBehind, CVector &TargetCoors)
{
	cam->Source.z += cam->m_fCamBufferedHeight;


	// Clip Source if necessary

	bool ClipSource = cam->m_fCloseInPedHeightOffset > 0.00001f && cam->m_fCamBufferedHeight > 0.001f;
	if(ShouldClipSource(cam, GoingBehind, ClipSource)){
		CColPoint colpoint;
		CEntity *entity;
		if(CWorld::ProcessLineOfSight(TargetCoors, cam->Source, colpoint, entity, true, false, false, true, false, true, true)){
			cam->Source = colpoint.point;
			if((TargetCoors - cam->Source).Magnitude2D() < 1.0f)
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
		}
	}

	TargetCoors.z += Min(1.0f, cam->m_fCamBufferedHeight/2.0f);
	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;

	cam->Front = TargetCoors - cam->Source;
	cam->m_fRealGroundDist = cam->Front.Magnitude2D();
	cam->m_fMinDistAwayFromCamWhenInterPolating = cam->m_fRealGroundDist;	
	cam->Front.Normalise();
	cam->GetVectorsReadyForRW();
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
}

static bool
SetBetaForDirectView(CCam *cam, float TargetOrientation)
{
	bool StandingInTrain;
	if(TheCamera.m_bCamDirectlyBehind){
		 cam->m_bCollisionChecksOn = true;
		 cam->Beta = TargetOrientation + PI;
	}

	StandingInTrain = IsPlayerInTrain();

	if(TheCamera.m_bCamDirectlyInFront){
		 cam->m_bCollisionChecksOn = true;
		 cam->Beta = TargetOrientation;
	}

	cam->Beta = WrapPedAngle(cam->Beta);

	// BUG? is this ever used?
	// The values seem to be roughly m_fPedZoomValueSmooth + 1.85
	ResetRealGroundDist(cam);
	return StandingInTrain;
}

static void
SetSourceForDirectView(CCam *cam, float RotDistance, const CVector &TargetCoors, float TargetOrientation)
{
	if(TheCamera.m_bCamDirectlyBehind){
		cam->Beta = TargetOrientation + PI;
		cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
		cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	}
	if(TheCamera.m_bCamDirectlyInFront){
		cam->Beta = TargetOrientation;
		cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
		cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	}
}

static void
SetOffsetsInTheOpen(float &AngleToGoToSpeed, float &CenterDist, float &LateralDist)
{
	LateralDist = 0.8f;
	CenterDist = 1.35f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1 || TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN){
		LateralDist = 1.25f;
		CenterDist = 1.6f;
	}
	AngleToGoToSpeed = 0.43254671f;
}

static void
FindIdealSource(CCam *cam, const float GroundDist, CVector &IdealSource, CVector &TargetCoors)
{
	IdealSource = cam->Source;
	TargetCoors.z += cam->m_fSyphonModeTargetZOffSet;

	TargetCoors = cam->DoAverageOnVector(TargetCoors);
	TargetCoors.z += cam->m_fRoadOffSet;

	IdealSource = FindSourceAtGroundDist(IdealSource, TargetCoors, GroundDist);

	FindPedBeta(cam, TargetCoors, GroundDist, IdealSource);
}

static void
StopRotatingWhenMoving(CCam *cam, bool Obscured, bool Shooting)
{
	int MoveState = ((CPed*)cam->CamTargetEntity)->m_nMoveState;
	if(IsPedMovingFreely(MoveState, Obscured, Shooting)){
		cam->Rotating = false;
		cam->BetaSpeed = 0.0f;
	}
}

static void
SetOffsetsWithPedClose(float &BetaOffsetAvoidBuildings, float &BetaOffsetGoingBehind, float &CenterDist, float &LateralDist)
{
	LateralDist = 0.55f;
	CenterDist = 1.25f;
	BetaOffsetAvoidBuildings = 0.9f;	// ~50 deg
	BetaOffsetGoingBehind = 0.9f;
}

static void
ClearBetaFlags(CCam *cam)
{
	cam->m_bFixingBeta = false;
	cam->bBelowMinDist = false;
	cam->bBehindPlayerDesired = false;
}

static float
TurnBetaBehindPlayer(CCam *cam, CVector &TargetCoors, float TargetOrientation)
{
	cam->m_bCollisionChecksOn = true;
	float OriginalBeta = cam->Beta;
	// Set Beta behind player
	cam->Beta = TargetOrientation + PI;
	TargetCoors.z -= 0.1f;
	return OriginalBeta;
}

static void
MeasureObscuredFromAngle(CCam *cam, float AngleToGoTo, const CVector &PlayerPos, float RotationDist)
{
	CVector RotatedSource = PlayerPos + CVector(Cos(cam->Beta - AngleToGoTo), Sin(cam->Beta - AngleToGoTo), 0.0f) * RotationDist;

	MeasureObscuredFraction(cam, PlayerPos, RotatedSource);
}

static void
KeepPickedSide(CCam *cam, float AngleToGoTo, float &FixedTargetOrientation, float TargetOrientation)
{
	if(AngleToGoTo == 0.0f)
		FixedTargetOrientation = TargetOrientation + PI;
	cam->Rotating = true;
}

static void
ResetRotation(CCam *cam, float &FixedTargetOrientation, bool &PreviouslyObscured)
{
	cam->Rotating = false;
	cam->m_bCollisionChecksOn = true;
	FixedTargetOrientation = 0.0f;
	PreviouslyObscured = false;
}

static void
RotateToFixedTarget(CCam *cam, float &FixedTargetOrientation, float MaxSpeed, float Acceleration)
{
	cam->m_bFixingBeta = true;

	FixedTargetOrientation = WrapPedAngle(FixedTargetOrientation);

	cam->Beta = WrapPedAngle(cam->Beta);


/*
	// This is inlined WellBufferMe
	DeltaBeta = FixedTargetOrientation - cam->Beta;
	while(DeltaBeta >= PI) DeltaBeta -= 2*PI;
	while(DeltaBeta < -PI) DeltaBeta += 2*PI;

	float ReqSpeed = DeltaBeta * MaxSpeed;
	// Add or subtract absolute depending on sign, genius!
	if(ReqSpeed - cam->BetaSpeed > 0.0f)
		cam->BetaSpeed += SpeedStep * Abs(ReqSpeed - cam->BetaSpeed) * CTimer::GetTimeStep();
	else
		cam->BetaSpeed -= SpeedStep * Abs(ReqSpeed - cam->BetaSpeed) * CTimer::GetTimeStep();
	// this would be simpler:
	// cam->BetaSpeed += SpeedStep * (ReqSpeed - cam->BetaSpeed) * CTimer::ms_fTimeStep;

	if(ReqSpeed < 0.0f && cam->BetaSpeed < ReqSpeed)
		cam->BetaSpeed = ReqSpeed;
	else if(ReqSpeed > 0.0f && cam->BetaSpeed > ReqSpeed)
		cam->BetaSpeed = ReqSpeed;

	cam->Beta += cam->BetaSpeed * Min(10.0f, CTimer::GetTimeStep());
*/
	WellBufferMe(FixedTargetOrientation, &cam->Beta, &cam->BetaSpeed, MaxSpeed, Acceleration, true);

	if(cam->ResetStatics){
		cam->Beta = FixedTargetOrientation;
		cam->BetaSpeed = 0.0f;
	}
}

static void
UpdatePedCamHeight(CCam *cam, const CVector &CameraTarget, bool &StartedCountingForGoDown, int &TimeIndicatedWantedToGoDown)
{
	float TargetZOffSet = cam->m_fRoadOffSet + cam->m_fDimensionOfHighestNearCar;
	TargetZOffSet = Max(TargetZOffSet, cam->m_fPedBetweenCameraHeightOffset);
	float TargetHeight = CameraTarget.z + TargetZOffSet - cam->Source.z;

	if(TargetHeight > cam->m_fCamBufferedHeight){
		// Have to go up
		RaisePedCam(cam, TargetHeight, TargetZOffSet);
		StartedCountingForGoDown = false;
	}else{
		// Have to go down
		LowerPedCam(cam, TargetHeight, StartedCountingForGoDown, TimeIndicatedWantedToGoDown);
	}
}

// Where the camera turns to get out of a collision, and why
struct CPedCamAvoiding
{
	float AngleToGoTo;
	bool Shooting;
	bool PickedASide;
};

static void
SetFixedTarget(CCam *cam, const CPedCamAvoiding &avoiding, float &FixedTargetOrientation)
{
	if(CPad::GetPad(0)->ForceCameraBehindPlayer() || avoiding.Shooting){
		if(!avoiding.PickedASide)
			FixedTargetOrientation = cam->Beta + avoiding.AngleToGoTo;	// can this even happen?
	}else
		FixedTargetOrientation = cam->Beta + avoiding.AngleToGoTo;
}

// From where the player is seen if the camera does not rotate
struct CPedCamDirect
{
	float RotDistance;
	float TargetOrientation;
	bool StandingInTrain;
};

static void
PlaceCamDirectly(CCam *cam, const CVector &TargetCoors, const CPedCamDirect &direct)
{
	SetSourceForDirectView(cam, direct.RotDistance, TargetCoors, direct.TargetOrientation);
	if(direct.StandingInTrain){
		PlaceCamInTrain(cam, TargetCoors, direct.TargetOrientation, direct.RotDistance);
	}
}

// How far to look for a clear view behind the player
struct CPedCamBehind
{
	float CenterDist;
	float LateralDist;
	float RealGroundDist;
	float BetaOffset;
	float AngleToGoToSpeed;
};

static void
FindClearAngleBehind(CCam *cam, const CVector &TargetCoors, const CPedCamBehind &behind, float &AngleToGoTo)
{
	AngleToGoTo = cam->GetPedBetaAngleForClearView(TargetCoors, behind.CenterDist * behind.RealGroundDist, 0.0f, { true, false, false, true, false });
	if(AngleToGoTo != 0.0f){
		TurnFurther(AngleToGoTo, behind.AngleToGoToSpeed);
	}else{
		float LateralLeft = cam->GetPedBetaAngleForClearView(TargetCoors, behind.LateralDist * behind.RealGroundDist, behind.BetaOffset, { true, false, false, true, false });
		float LateralRight = cam->GetPedBetaAngleForClearView(TargetCoors, behind.LateralDist * behind.RealGroundDist, -behind.BetaOffset, { true, false, false, true, false });
		TurnToClearSide(AngleToGoTo, LateralLeft, LateralRight);
	}
}

void
CCam::Process_FollowPed(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	if(!CamTargetEntity->IsPed())
		return;

	const float GroundDist = 1.85f;

	CVector TargetCoors, IdealSource;
	float LateralLeft = 0.0f;
	float LateralRight = 0.0f;
	float Center = 0.0f;
	static bool PreviouslyObscured;
	static bool PickedASide;
	static float FixedTargetOrientation = 0.0f;
	float AngleToGoTo = 0.0f;
	float BetaOffsetAvoidBuildings = 0.45f;		// ~25 deg
	float BetaOffsetGoingBehind = 0.45f;
	bool GoingBehind = false;
	bool Obscured = false;
	bool BuildingCheckObscured = false;
	bool StandingInTrain = false;
	static int TimeIndicatedWantedToGoDown = 0;
	static bool StartedCountingForGoDown = false;

	ClearBetaFlags(this);

	// CenterDist should be > LateralDist because we don't have an angle for safety in this case
	float CenterDist, LateralDist;
	float AngleToGoToSpeed;
	if(m_fCloseInPedHeightOffset > 0.00001f){
		SetOffsetsWithPedClose(BetaOffsetAvoidBuildings, BetaOffsetGoingBehind, CenterDist, LateralDist);
		AngleToGoToSpeed = 0.88254666f;
	}else{
		SetOffsetsInTheOpen(AngleToGoToSpeed, CenterDist, LateralDist);
	}

	FOV = DefaultFOV;

	if(ResetStatics){
		ResetRotation(this, FixedTargetOrientation, PreviouslyObscured);
		PickedASide = false;
		StartedCountingForGoDown = false;
		AngleToGoTo = 0.0f;
		// unused LastAngleWithNoPickedASide
	}


	TargetCoors = CameraTarget;
	FindIdealSource(this, GroundDist, IdealSource, TargetCoors);

	StandingInTrain = SetBetaForDirectView(this, TargetOrientation);
	// And what is this? It's only used for collision and rotation it seems
	float RealGroundDist = FindRealGroundDist(this);


	bool Shooting = IsPedShooting((CPed*)CamTargetEntity);


	if(m_fCloseInPedHeightOffset > 0.00001f)
		TargetCoors.z -= m_fRoadOffSet;

	// Figure out if and where we want to rotate

	if(CPad::GetPad(0)->ForceCameraBehindPlayer() || Shooting){

		// Center cam behind player

		GoingBehind = true;
		float OriginalBeta = TurnBetaBehindPlayer(this, TargetCoors, TargetOrientation);

		FindClearAngleBehind(this, TargetCoors, { CenterDist, LateralDist, RealGroundDist, BetaOffsetGoingBehind, AngleToGoToSpeed }, AngleToGoTo);

		TargetCoors.z += 0.1f;
		Beta = OriginalBeta;

		if(PickedASide){
			KeepPickedSide(this, AngleToGoTo, FixedTargetOrientation, TargetOrientation);
		}else{
			FixedTargetOrientation = TargetOrientation + PI + AngleToGoTo;
			Rotating = true;
			PickedASide = true;
		}
	}else{

		// Rotate cam to avoid clipping into buildings

		TargetCoors.z -= 0.1f;

		Center = GetPedBetaAngleForClearView(TargetCoors, CenterDist * RealGroundDist, 0.0f, { true, false, false, true, false });
		if(MustCheckForBuildings(this, PreviouslyObscured, Center)){
			if(Center != 0.0f){
				AngleToGoTo = Center;
			}else{
				LateralLeft = GetPedBetaAngleForClearView(TargetCoors, LateralDist * RealGroundDist, BetaOffsetAvoidBuildings, { true, false, false, true, false });
				LateralRight = GetPedBetaAngleForClearView(TargetCoors, LateralDist * RealGroundDist, -BetaOffsetAvoidBuildings, { true, false, false, true, false });
				AngleToGoTo = TurnFromBuildingAtSide(this, AngleToGoTo, LateralLeft, LateralRight);
			}
			if(IsAnyDirectionBlocked(LateralLeft, LateralRight, Center))
				BuildingCheckObscured = true;
		}

		TargetCoors.z += 0.1f;
	}

	if(m_fCloseInPedHeightOffset > 0.00001f)
		TargetCoors.z += m_fRoadOffSet;


	// Have to fix to avoid collision

	if(AngleToGoTo != 0.0f){
		Obscured = true;
		Rotating = true;
		SetFixedTarget(this, { AngleToGoTo, Shooting, PickedASide }, FixedTargetOrientation);

		// This calculation is only really used to figure out how fast to rotate out of collision

		m_fAmountFractionObscured = 1.0f;
		CVector PlayerPos = FindPlayerPed()->GetPosition();
		float RotationDist = (AngleToGoTo == Center ? CenterDist : LateralDist) * RealGroundDist;
		// What's going on here? - AngleToGoTo?
		MeasureObscuredFromAngle(this, AngleToGoTo, PlayerPos, RotationDist);
	}
	LimitObscuredFraction(this);



	// Figure out speed values for Beta rotation

	float Acceleration, MaxSpeed;
	FindRotationSpeed(this, { AngleToGoTo, Shooting }, Acceleration, MaxSpeed);


	StopRotatingWhenMoving(this, Obscured, Shooting);

	// Now do the Beta rotation

	float RotDistance = (IdealSource - TargetCoors).Magnitude2D();
	m_fDistanceBeforeChanges = RotDistance;

	if(Rotating){
		RotateToFixedTarget(this, FixedTargetOrientation, MaxSpeed, Acceleration);

		Source.x = TargetCoors.x + RotDistance * Cos(Beta);
		Source.y = TargetCoors.y + RotDistance * Sin(Beta);

		// Check if we can stop rotating
		StopRotationAtTarget(this, FixedTargetOrientation, PickedASide);
	}


	if(IsBetaSetDirectly(StandingInTrain, Rotating)){
		PlaceCamDirectly(this, TargetCoors, { RotDistance, TargetOrientation, StandingInTrain });
		// Beta and Source already set in the rotation code
	}else{
		Source = IdealSource;
		BetaSpeed = 0.0f;
	}

	// Subtract m_fRoadOffSet from both?
	TargetCoors.z -= m_fRoadOffSet;
	Source.z = IdealSource.z - m_fRoadOffSet;

	ApplyPedZoom(this, TargetCoors);


	// Process height offset to avoid peds and cars

	UpdatePedCamHeight(this, CameraTarget, StartedCountingForGoDown, TimeIndicatedWantedToGoDown);

	FinishFollowPed(this, GoingBehind, TargetCoors);
	PreviouslyObscured = BuildingCheckObscured;

	ResetStatics = false;
}
}
namespace New {
struct CCam:CamData{void Process_FollowPed(const CVector&,float,float,float);};
// NEW CODE: above stand the stand-ins, below the words of the draft

float DefaultAcceleration = 0.045f;
float DefaultMaxStep = 0.15f;

struct CPedCamTurn
{
	float AngleToGoTo;
	bool Shooting;
};

static bool
IsPedMovingFreely(int MoveState, bool Obscured, bool Shooting)
{
	return MoveState != PEDMOVE_NONE && MoveState != PEDMOVE_STILL &&
	   !CPad::GetPad(0)->ForceCameraBehindPlayer() && !Obscured && !Shooting;
}

static bool
IsBetaSetDirectly(bool StandingInTrain, bool Rotating)
{
	return TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront ||
	   StandingInTrain || Rotating;
}

static bool
MustCheckForBuildings(CCam *cam, bool PreviouslyObscured, float Center)
{
	return cam->m_bCollisionChecksOn || PreviouslyObscured || Center != 0.0f || cam->m_fCloseInPedHeightOffset > 0.00001f;
}

static bool
IsAnyDirectionBlocked(float LateralLeft, float LateralRight, float Center)
{
	return LateralLeft != 0.0f || LateralRight != 0.0f || Center != 0.0f;
}

static bool
ShouldClipSource(CCam *cam, bool GoingBehind, bool ClipSource)
{
	return GoingBehind || cam->ResetStatics || ClipSource;
}

static void
MeasureObscuredFraction(CCam *cam, const CVector &PlayerPos, const CVector &RotatedSource)
{
	CColPoint colpoint;
	CEntity *entity;
	if(CWorld::ProcessLineOfSight(PlayerPos, RotatedSource, colpoint, entity, true, false, false, true, false, false, false)){
		if((PlayerPos - RotatedSource).Magnitude() != 0.0f)
			cam->m_fAmountFractionObscured = (PlayerPos - colpoint.point).Magnitude() / (PlayerPos - RotatedSource).Magnitude();
		else
			cam->m_fAmountFractionObscured = 1.0f;
	}
}

static CVector
FindSourceAtGroundDist(CVector IdealSource, const CVector &TargetCoors, float GroundDist)
{
	CVector Dist;
	float Length = 0.0f;
	Dist.x = IdealSource.x - TargetCoors.x;
	Dist.y = IdealSource.y - TargetCoors.y;
	Length = Dist.Magnitude2D();

	// Cam on a string. With a fixed distance. Zoom in/out is done later.
	if(Length != 0.0f)
		IdealSource = TargetCoors + CVector(Dist.x, Dist.y, 0.0f)/Length * GroundDist;
	else
		IdealSource = TargetCoors + CVector(1.0f, 1.0f, 0.0f);
	return IdealSource;
}

static float
FindRealGroundDist(CCam *cam)
{
	float RealGroundDist;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1) RealGroundDist = 2.090556f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_2) RealGroundDist = 3.34973f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_3) RealGroundDist = 4.704914f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN) RealGroundDist = 2.090556f;
	if(cam->m_fCloseInPedHeightOffset >  0.00001f)
		RealGroundDist = 1.7016f;
	return RealGroundDist;
}

static void
LowerPedCam(CCam *cam, float TargetHeight, bool &StartedCountingForGoDown, int &TimeIndicatedWantedToGoDown)
{
	if(StartedCountingForGoDown){
		if(CTimer::GetTimeInMilliseconds() != TimeIndicatedWantedToGoDown){
			if(TargetHeight > 0.0f)
				WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.01f, false);
			else
				WellBufferMe(0.0f, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.01f, false);
		}
	}else{
		StartedCountingForGoDown = true;
		TimeIndicatedWantedToGoDown = CTimer::GetTimeInMilliseconds();
	}
}

static float
WrapPedAngle(float Angle)
{
	while(Angle >= PI) Angle -= 2*PI;
	while(Angle < -PI) Angle += 2*PI;
	return Angle;
}

static bool
IsPlayerInTrain(void)
{
	bool StandingInTrain = false;
	if(FindPlayerVehicle())
		if(FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_TRAIN)
			StandingInTrain = true;
	return StandingInTrain;
}

static void
KeepNearClipFromWall(CCam *cam)
{
	if(cam->m_fCloseInPedHeightOffset > 0.0f)
		RwCameraSetNearClipPlane(Scene.camera, 0.7f);
}

static float
TurnFromBuildingAtSide(CCam *cam, float AngleToGoTo, float LateralLeft, float LateralRight)
{
	if(LateralLeft == 0.0f && LateralRight != 0.0f){
		AngleToGoTo += LateralRight;
		KeepNearClipFromWall(cam);
	}else if(LateralLeft != 0.0f && LateralRight == 0.0f){
		AngleToGoTo += LateralLeft;
		if(cam->m_fCloseInPedHeightOffset > 0.0f)
			RwCameraSetNearClipPlane(Scene.camera, 0.7f);
	}
	return AngleToGoTo;
}

static void
StopRotationAtTarget(CCam *cam, float FixedTargetOrientation, bool &PickedASide)
{
	float DeltaBeta = FixedTargetOrientation - cam->Beta;
	DeltaBeta = WrapPedAngle(DeltaBeta);
	if(Abs(DeltaBeta) < DEGTORAD(1.0f) && !cam->bBehindPlayerDesired){
		// Stop rotation
		PickedASide = false;
		cam->Rotating = false;
		cam->BetaSpeed = 0.0f;
	}
}

static void
LimitRotationSpeed(float &Acceleration, float &MaxSpeed)
{
	static float AccelerationLimit = 0.3f;
	static float MaxSpeedLimit = 0.65f;
	if(Acceleration > AccelerationLimit) Acceleration = AccelerationLimit;
	if(MaxSpeed > MaxSpeedLimit) MaxSpeed = MaxSpeedLimit;
}

static void
LimitObscuredFraction(CCam *cam)
{
	if(cam->m_fAmountFractionObscured < 0.0f) cam->m_fAmountFractionObscured = 0.0f;
	if(cam->m_fAmountFractionObscured > 1.0f) cam->m_fAmountFractionObscured = 1.0f;
}

static void
FindPedBeta(CCam *cam, const CVector &TargetCoors, float GroundDist, CVector &IdealSource)
{
	if(TheCamera.m_bUseTransitionBeta && cam->ResetStatics){
		CVector VecDistance;
		IdealSource.x = TargetCoors.x + GroundDist*Cos(cam->m_fTransitionBeta);
		IdealSource.y = TargetCoors.y + GroundDist*Sin(cam->m_fTransitionBeta);
		cam->Beta = CGeneral::GetATanOfXY(IdealSource.x - TargetCoors.x, IdealSource.y - TargetCoors.y);
	}else
		cam->Beta = CGeneral::GetATanOfXY(cam->Source.x - TargetCoors.x, cam->Source.y - TargetCoors.y);
}

static bool
IsOnRoughSurface(CEntity *entity)
{
	bool foo = false;
	switch(((CPhysical*)entity)->m_nSurfaceTouched)
	case SURFACE_GRASS:
	case SURFACE_GRAVEL:
	case SURFACE_PAVEMENT:
	case SURFACE_THICK_METAL_PLATE:
	case SURFACE_RUBBER:
	case SURFACE_STEEP_CLIFF:
		foo = true;
	return foo;
}

static void
RaisePedCam(CCam *cam, float TargetHeight, float TargetZOffSet)
{
	if(TargetZOffSet == cam->m_fPedBetweenCameraHeightOffset && TargetZOffSet > cam->m_fCamBufferedHeight)
		WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.04f, false);
	else if(TargetZOffSet == cam->m_fRoadOffSet && TargetZOffSet > cam->m_fCamBufferedHeight){
		// TODO: figure this out
		bool foo = IsOnRoughSurface(cam->CamTargetEntity);
		if(foo)
			WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.4f, 0.05f, false);
		else
			WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.025f, false);
	}else
		WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.025f, false);
}

static void
FindRotationSpeed(CCam *cam, const CPedCamTurn &turn, float &Acceleration, float &MaxSpeed)
{
	static float AccelerationMult = 0.35f;
	static float MaxSpeedMult = 0.85f;
	static float AccelerationMultClose = 0.7f;
	static float MaxSpeedMultClose = 1.6f;
	float BaseAcceleration = 0.025f;
	float BaseMaxSpeed = 0.09f;
	if(cam->m_fCloseInPedHeightOffset > 0.00001f){
		if(turn.AngleToGoTo == 0.0f){
			BaseAcceleration = 0.022f;
			BaseMaxSpeed = 0.04f;
		}else{
			BaseAcceleration = DefaultAcceleration;
			BaseMaxSpeed = DefaultMaxStep;
		}
	}
	if(turn.AngleToGoTo == 0.0f){
		Acceleration = BaseAcceleration;
		MaxSpeed = BaseMaxSpeed;
	}else if(CPad::GetPad(0)->ForceCameraBehindPlayer() && !turn.Shooting){
		Acceleration = 0.051f;
		MaxSpeed = 0.18f;
	}else if(cam->m_fCloseInPedHeightOffset > 0.00001f){
		Acceleration = BaseAcceleration + AccelerationMultClose*sq(cam->m_fAmountFractionObscured - 1.05f);
		MaxSpeed = BaseMaxSpeed + MaxSpeedMultClose*sq(cam->m_fAmountFractionObscured - 1.05f);
	}else{
		Acceleration = DefaultAcceleration + AccelerationMult*sq(cam->m_fAmountFractionObscured - 1.05f);
		MaxSpeed = DefaultMaxStep + MaxSpeedMult*sq(cam->m_fAmountFractionObscured - 1.05f);
	}
	LimitRotationSpeed(Acceleration, MaxSpeed);
}

static bool
IsPedShooting(CPed *ped)
{
	bool Shooting = false;
	if(ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		if(CPad::GetPad(0)->GetWeapon())
			Shooting = true;
	if(ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR ||
	   ped->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT)
		Shooting = false;
	return Shooting;
}

static void
ResetRealGroundDist(CCam *cam)
{
	if(cam->ResetStatics){
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_1) cam->m_fRealGroundDist = 2.090556f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_2) cam->m_fRealGroundDist = 3.34973f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_3) cam->m_fRealGroundDist = 4.704914f;
		if(TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN) cam->m_fRealGroundDist = 2.090556f;
	}
}

static void
PlaceCamInTrain(CCam *cam, const CVector &TargetCoors, float TargetOrientation, float RotDistance)
{
	cam->Beta = TargetOrientation + PI;
	cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
	cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	cam->m_fDimensionOfHighestNearCar = 0.0f;
	cam->m_fCamBufferedHeight = 0.0f;
	cam->m_fCamBufferedHeightSpeed = 0.0f;
}

static void
ApplyPedZoom(CCam *cam, const CVector &TargetCoors)
{
	// Apply zoom now
	// m_fPedZoomValueSmooth makes the cam go down the further out it is
	//  0.25 ->  0.20 for nearest dist
	//  1.50 -> -0.05 for mid dist
	//  2.90 -> -0.33 for far dist
	cam->Source.z += (2.5f - TheCamera.m_fPedZoomValueSmooth)*0.2f - 0.25f;
	// Zoom out camera
	cam->Front = TargetCoors - cam->Source;
	cam->Front.Normalise();
	cam->Source -= cam->Front * TheCamera.m_fPedZoomValueSmooth;
	// and then we move up again
	//  -0.375
	//   0.25
	//   0.95
	cam->Source.z += (TheCamera.m_fPedZoomValueSmooth - 1.0f)*0.5f + cam->m_fCloseInPedHeightOffset;
}

static void
TurnFurther(float &AngleToGoTo, float AngleToGoToSpeed)
{
	if(AngleToGoTo < 0.0f)
		AngleToGoTo -= AngleToGoToSpeed;
	else
		AngleToGoTo += AngleToGoToSpeed;
}

static void
TurnToClearSide(float &AngleToGoTo, float LateralLeft, float LateralRight)
{
	if(LateralLeft == 0.0f && LateralRight != 0.0f)
		AngleToGoTo += LateralRight;
	else if(LateralLeft != 0.0f && LateralRight == 0.0f)
		AngleToGoTo += LateralLeft;
}

static void
FinishFollowPed(CCam *cam, bool GoingBehind, CVector &TargetCoors)
{
	cam->Source.z += cam->m_fCamBufferedHeight;


	// Clip Source if necessary

	bool ClipSource = cam->m_fCloseInPedHeightOffset > 0.00001f && cam->m_fCamBufferedHeight > 0.001f;
	if(ShouldClipSource(cam, GoingBehind, ClipSource)){
		CColPoint colpoint;
		CEntity *entity;
		if(CWorld::ProcessLineOfSight(TargetCoors, cam->Source, colpoint, entity, true, false, false, true, false, true, true)){
			cam->Source = colpoint.point;
			if((TargetCoors - cam->Source).Magnitude2D() < 1.0f)
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
		}
	}

	TargetCoors.z += Min(1.0f, cam->m_fCamBufferedHeight/2.0f);
	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;

	cam->Front = TargetCoors - cam->Source;
	cam->m_fRealGroundDist = cam->Front.Magnitude2D();
	cam->m_fMinDistAwayFromCamWhenInterPolating = cam->m_fRealGroundDist;	
	cam->Front.Normalise();
	cam->GetVectorsReadyForRW();
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
}

static bool
SetBetaForDirectView(CCam *cam, float TargetOrientation)
{
	bool StandingInTrain;
	if(TheCamera.m_bCamDirectlyBehind){
		 cam->m_bCollisionChecksOn = true;
		 cam->Beta = TargetOrientation + PI;
	}

	StandingInTrain = IsPlayerInTrain();

	if(TheCamera.m_bCamDirectlyInFront){
		 cam->m_bCollisionChecksOn = true;
		 cam->Beta = TargetOrientation;
	}

	cam->Beta = WrapPedAngle(cam->Beta);

	// BUG? is this ever used?
	// The values seem to be roughly m_fPedZoomValueSmooth + 1.85
	ResetRealGroundDist(cam);
	return StandingInTrain;
}

static void
SetSourceForDirectView(CCam *cam, float RotDistance, const CVector &TargetCoors, float TargetOrientation)
{
	if(TheCamera.m_bCamDirectlyBehind){
		cam->Beta = TargetOrientation + PI;
		cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
		cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	}
	if(TheCamera.m_bCamDirectlyInFront){
		cam->Beta = TargetOrientation;
		cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
		cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);
	}
}

static void
SetOffsetsInTheOpen(float &AngleToGoToSpeed, float &CenterDist, float &LateralDist)
{
	LateralDist = 0.8f;
	CenterDist = 1.35f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1 || TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN){
		LateralDist = 1.25f;
		CenterDist = 1.6f;
	}
	AngleToGoToSpeed = 0.43254671f;
}

static void
FindIdealSource(CCam *cam, const float GroundDist, CVector &IdealSource, CVector &TargetCoors)
{
	IdealSource = cam->Source;
	TargetCoors.z += cam->m_fSyphonModeTargetZOffSet;

	TargetCoors = cam->DoAverageOnVector(TargetCoors);
	TargetCoors.z += cam->m_fRoadOffSet;

	IdealSource = FindSourceAtGroundDist(IdealSource, TargetCoors, GroundDist);

	FindPedBeta(cam, TargetCoors, GroundDist, IdealSource);
}

static void
StopRotatingWhenMoving(CCam *cam, bool Obscured, bool Shooting)
{
	int MoveState = ((CPed*)cam->CamTargetEntity)->m_nMoveState;
	if(IsPedMovingFreely(MoveState, Obscured, Shooting)){
		cam->Rotating = false;
		cam->BetaSpeed = 0.0f;
	}
}

static void
SetOffsetsWithPedClose(float &BetaOffsetAvoidBuildings, float &BetaOffsetGoingBehind, float &CenterDist, float &LateralDist)
{
	LateralDist = 0.55f;
	CenterDist = 1.25f;
	BetaOffsetAvoidBuildings = 0.9f;	// ~50 deg
	BetaOffsetGoingBehind = 0.9f;
}

static void
ClearBetaFlags(CCam *cam)
{
	cam->m_bFixingBeta = false;
	cam->bBelowMinDist = false;
	cam->bBehindPlayerDesired = false;
}

static float
TurnBetaBehindPlayer(CCam *cam, CVector &TargetCoors, float TargetOrientation)
{
	cam->m_bCollisionChecksOn = true;
	float OriginalBeta = cam->Beta;
	// Set Beta behind player
	cam->Beta = TargetOrientation + PI;
	TargetCoors.z -= 0.1f;
	return OriginalBeta;
}

static void
MeasureObscuredFromAngle(CCam *cam, float AngleToGoTo, const CVector &PlayerPos, float RotationDist)
{
	CVector RotatedSource = PlayerPos + CVector(Cos(cam->Beta - AngleToGoTo), Sin(cam->Beta - AngleToGoTo), 0.0f) * RotationDist;

	MeasureObscuredFraction(cam, PlayerPos, RotatedSource);
}

static void
KeepPickedSide(CCam *cam, float AngleToGoTo, float &FixedTargetOrientation, float TargetOrientation)
{
	if(AngleToGoTo == 0.0f)
		FixedTargetOrientation = TargetOrientation + PI;
	cam->Rotating = true;
}

static void
ResetRotation(CCam *cam, float &FixedTargetOrientation, bool &PreviouslyObscured)
{
	cam->Rotating = false;
	cam->m_bCollisionChecksOn = true;
	FixedTargetOrientation = 0.0f;
	PreviouslyObscured = false;
}

static void
RotateToFixedTarget(CCam *cam, float &FixedTargetOrientation, float MaxSpeed, float Acceleration)
{
	cam->m_bFixingBeta = true;

	FixedTargetOrientation = WrapPedAngle(FixedTargetOrientation);

	cam->Beta = WrapPedAngle(cam->Beta);


/*
	// This is inlined WellBufferMe
	DeltaBeta = FixedTargetOrientation - cam->Beta;
	while(DeltaBeta >= PI) DeltaBeta -= 2*PI;
	while(DeltaBeta < -PI) DeltaBeta += 2*PI;

	float ReqSpeed = DeltaBeta * MaxSpeed;
	// Add or subtract absolute depending on sign, genius!
	if(ReqSpeed - cam->BetaSpeed > 0.0f)
		cam->BetaSpeed += SpeedStep * Abs(ReqSpeed - cam->BetaSpeed) * CTimer::GetTimeStep();
	else
		cam->BetaSpeed -= SpeedStep * Abs(ReqSpeed - cam->BetaSpeed) * CTimer::GetTimeStep();
	// this would be simpler:
	// cam->BetaSpeed += SpeedStep * (ReqSpeed - cam->BetaSpeed) * CTimer::ms_fTimeStep;

	if(ReqSpeed < 0.0f && cam->BetaSpeed < ReqSpeed)
		cam->BetaSpeed = ReqSpeed;
	else if(ReqSpeed > 0.0f && cam->BetaSpeed > ReqSpeed)
		cam->BetaSpeed = ReqSpeed;

	cam->Beta += cam->BetaSpeed * Min(10.0f, CTimer::GetTimeStep());
*/
	WellBufferMe(FixedTargetOrientation, &cam->Beta, &cam->BetaSpeed, MaxSpeed, Acceleration, true);

	if(cam->ResetStatics){
		cam->Beta = FixedTargetOrientation;
		cam->BetaSpeed = 0.0f;
	}
}

static void
UpdatePedCamHeight(CCam *cam, const CVector &CameraTarget, bool &StartedCountingForGoDown, int &TimeIndicatedWantedToGoDown)
{
	float TargetZOffSet = cam->m_fRoadOffSet + cam->m_fDimensionOfHighestNearCar;
	TargetZOffSet = Max(TargetZOffSet, cam->m_fPedBetweenCameraHeightOffset);
	float TargetHeight = CameraTarget.z + TargetZOffSet - cam->Source.z;

	if(TargetHeight > cam->m_fCamBufferedHeight){
		// Have to go up
		RaisePedCam(cam, TargetHeight, TargetZOffSet);
		StartedCountingForGoDown = false;
	}else{
		// Have to go down
		LowerPedCam(cam, TargetHeight, StartedCountingForGoDown, TimeIndicatedWantedToGoDown);
	}
}

// Where the camera turns to get out of a collision, and why
struct CPedCamAvoiding
{
	float AngleToGoTo;
	bool Shooting;
	bool PickedASide;
};

static void
SetFixedTarget(CCam *cam, const CPedCamAvoiding &avoiding, float &FixedTargetOrientation)
{
	if(CPad::GetPad(0)->ForceCameraBehindPlayer() || avoiding.Shooting){
		if(!avoiding.PickedASide)
			FixedTargetOrientation = cam->Beta + avoiding.AngleToGoTo;	// can this even happen?
	}else
		FixedTargetOrientation = cam->Beta + avoiding.AngleToGoTo;
}

// From where the player is seen if the camera does not rotate
struct CPedCamDirect
{
	float RotDistance;
	float TargetOrientation;
	bool StandingInTrain;
};

static void
PlaceCamDirectly(CCam *cam, const CVector &TargetCoors, const CPedCamDirect &direct)
{
	SetSourceForDirectView(cam, direct.RotDistance, TargetCoors, direct.TargetOrientation);
	if(direct.StandingInTrain){
		PlaceCamInTrain(cam, TargetCoors, direct.TargetOrientation, direct.RotDistance);
	}
}

// How far to look for a clear view behind the player
struct CPedCamBehind
{
	float CenterDist;
	float LateralDist;
	float RealGroundDist;
	float BetaOffset;
	float AngleToGoToSpeed;
};

static void
FindClearAngleBehind(CCam *cam, const CVector &TargetCoors, const CPedCamBehind &behind, float &AngleToGoTo)
{
	AngleToGoTo = cam->GetPedBetaAngleForClearView(TargetCoors, behind.CenterDist * behind.RealGroundDist, 0.0f, { true, false, false, true, false });
	if(AngleToGoTo != 0.0f){
		TurnFurther(AngleToGoTo, behind.AngleToGoToSpeed);
	}else{
		float LateralLeft = cam->GetPedBetaAngleForClearView(TargetCoors, behind.LateralDist * behind.RealGroundDist, behind.BetaOffset, { true, false, false, true, false });
		float LateralRight = cam->GetPedBetaAngleForClearView(TargetCoors, behind.LateralDist * behind.RealGroundDist, -behind.BetaOffset, { true, false, false, true, false });
		TurnToClearSide(AngleToGoTo, LateralLeft, LateralRight);
	}
}

// How far the walls may be from the ped, and how fast the camera turns away from them
struct PedCamRoom
{
	float CenterDist;
	float LateralDist;
	float RealGroundDist;
	float BetaOffsetAvoidBuildings;
	float BetaOffsetGoingBehind;
	float AngleToGoToSpeed;
};

// Where the camera turns to
struct PedCamTurn
{
	float AngleToGoTo;
	float Center;
	bool BuildingCheckObscured;
	bool PreviouslyObscured;
};

// What is kept from one picture to the next
struct PedCamMemory
{
	float TargetOrientation;
	float *FixedTargetOrientation;
	bool *PickedASide;
};

// Center cam behind player
static float
GoBehindPed(CCam *cam, CVector &TargetCoors, const PedCamRoom &room, const PedCamMemory &memory)
{
	float AngleToGoTo = 0.0f;
	float OriginalBeta = TurnBetaBehindPlayer(cam, TargetCoors, memory.TargetOrientation);

	FindClearAngleBehind(cam, TargetCoors, { room.CenterDist, room.LateralDist, room.RealGroundDist, room.BetaOffsetGoingBehind, room.AngleToGoToSpeed }, AngleToGoTo);

	TargetCoors.z += 0.1f;
	cam->Beta = OriginalBeta;

	if(*memory.PickedASide){
		KeepPickedSide(cam, AngleToGoTo, *memory.FixedTargetOrientation, memory.TargetOrientation);
	}else{
		*memory.FixedTargetOrientation = memory.TargetOrientation + PI + AngleToGoTo;
		cam->Rotating = true;
		*memory.PickedASide = true;
	}
	return AngleToGoTo;
}

// Rotate cam to avoid clipping into buildings
static void
TurnFromBuildings(CCam *cam, CVector &TargetCoors, const PedCamRoom &room, PedCamTurn &turn)
{
	float LateralLeft = 0.0f;
	float LateralRight = 0.0f;

	turn.Center = cam->GetPedBetaAngleForClearView(TargetCoors, room.CenterDist * room.RealGroundDist, 0.0f, { true, false, false, true, false });
	if(!MustCheckForBuildings(cam, turn.PreviouslyObscured, turn.Center))
		return;
	if(turn.Center != 0.0f){
		turn.AngleToGoTo = turn.Center;
	}else{
		LateralLeft = cam->GetPedBetaAngleForClearView(TargetCoors, room.LateralDist * room.RealGroundDist, room.BetaOffsetAvoidBuildings, { true, false, false, true, false });
		LateralRight = cam->GetPedBetaAngleForClearView(TargetCoors, room.LateralDist * room.RealGroundDist, -room.BetaOffsetAvoidBuildings, { true, false, false, true, false });
		turn.AngleToGoTo = TurnFromBuildingAtSide(cam, turn.AngleToGoTo, LateralLeft, LateralRight);
	}
	if(IsAnyDirectionBlocked(LateralLeft, LateralRight, turn.Center))
		turn.BuildingCheckObscured = true;
}

// This calculation is only really used to figure out how fast to rotate out of collision
static void
MeasureObscuredByTurn(CCam *cam, const PedCamTurn &turn, const PedCamRoom &room)
{
	cam->m_fAmountFractionObscured = 1.0f;
	CVector PlayerPos = FindPlayerPed()->GetPosition();
	float RotationDist = (turn.AngleToGoTo == turn.Center ? room.CenterDist : room.LateralDist) * room.RealGroundDist;
	// What's going on here? - AngleToGoTo?
	MeasureObscuredFromAngle(cam, turn.AngleToGoTo, PlayerPos, RotationDist);
}

// How the camera gets to its place around the ped
struct PedCamRotation
{
	const CVector *IdealSource;
	float MaxSpeed;
	float Acceleration;
	bool StandingInTrain;
};

static void
RotateOrPlaceCam(CCam *cam, CVector &TargetCoors, const PedCamRotation &rotation, const PedCamMemory &memory)
{
	float RotDistance = (*rotation.IdealSource - TargetCoors).Magnitude2D();
	cam->m_fDistanceBeforeChanges = RotDistance;

	if(cam->Rotating){
		RotateToFixedTarget(cam, *memory.FixedTargetOrientation, rotation.MaxSpeed, rotation.Acceleration);

		cam->Source.x = TargetCoors.x + RotDistance * Cos(cam->Beta);
		cam->Source.y = TargetCoors.y + RotDistance * Sin(cam->Beta);

		// Check if we can stop rotating
		StopRotationAtTarget(cam, *memory.FixedTargetOrientation, *memory.PickedASide);
	}


	if(IsBetaSetDirectly(rotation.StandingInTrain, cam->Rotating)){
		PlaceCamDirectly(cam, TargetCoors, { RotDistance, memory.TargetOrientation, rotation.StandingInTrain });
		// Beta and cam->Source already set in the rotation code
	}else{
		cam->Source = *rotation.IdealSource;
		cam->BetaSpeed = 0.0f;
	}
}

// The room that the camera needs; RealGroundDist is found later
static PedCamRoom
FindPedCamRoom(CCam *cam)
{
	PedCamRoom room;
	room.RealGroundDist = 0.0f;
	room.BetaOffsetAvoidBuildings = 0.45f;		// ~25 deg
	room.BetaOffsetGoingBehind = 0.45f;
	if(cam->m_fCloseInPedHeightOffset > 0.00001f){
		SetOffsetsWithPedClose(room.BetaOffsetAvoidBuildings, room.BetaOffsetGoingBehind, room.CenterDist, room.LateralDist);
		room.AngleToGoToSpeed = 0.88254666f;
	}else{
		SetOffsetsInTheOpen(room.AngleToGoToSpeed, room.CenterDist, room.LateralDist);
	}
	return room;
}

void
CCam::Process_FollowPed(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	if(!CamTargetEntity->IsPed())
		return;

	const float GroundDist = 1.85f;

	CVector TargetCoors, IdealSource;
	static bool PreviouslyObscured;
	static bool PickedASide;
	static float FixedTargetOrientation = 0.0f;
	bool GoingBehind = false;
	bool Obscured = false;
	bool StandingInTrain = false;
	static int TimeIndicatedWantedToGoDown = 0;
	static bool StartedCountingForGoDown = false;

	ClearBetaFlags(this);

	// CenterDist should be > LateralDist because we don't have an angle for safety in this case
	PedCamRoom room = FindPedCamRoom(this);

	FOV = DefaultFOV;

	if(ResetStatics){
		ResetRotation(this, FixedTargetOrientation, PreviouslyObscured);
		PickedASide = false;
		StartedCountingForGoDown = false;
		// unused LastAngleWithNoPickedASide
	}


	TargetCoors = CameraTarget;
	FindIdealSource(this, GroundDist, IdealSource, TargetCoors);

	StandingInTrain = SetBetaForDirectView(this, TargetOrientation);
	// And what is this? It's only used for collision and rotation it seems
	room.RealGroundDist = FindRealGroundDist(this);


	bool Shooting = IsPedShooting((CPed*)CamTargetEntity);


	if(m_fCloseInPedHeightOffset > 0.00001f)
		TargetCoors.z -= m_fRoadOffSet;

	// Figure out if and where we want to rotate

	PedCamTurn turn = { 0.0f, 0.0f, false, PreviouslyObscured };
	if(CPad::GetPad(0)->ForceCameraBehindPlayer() || Shooting){
		GoingBehind = true;
		turn.AngleToGoTo = GoBehindPed(this, TargetCoors, room, { TargetOrientation, &FixedTargetOrientation, &PickedASide });
	}else{
		TargetCoors.z -= 0.1f;
		TurnFromBuildings(this, TargetCoors, room, turn);
		TargetCoors.z += 0.1f;
	}

	if(m_fCloseInPedHeightOffset > 0.00001f)
		TargetCoors.z += m_fRoadOffSet;


	// Have to fix to avoid collision

	if(turn.AngleToGoTo != 0.0f){
		Obscured = true;
		Rotating = true;
		SetFixedTarget(this, { turn.AngleToGoTo, Shooting, PickedASide }, FixedTargetOrientation);
		MeasureObscuredByTurn(this, turn, room);
	}
	LimitObscuredFraction(this);



	// Figure out speed values for Beta rotation

	float Acceleration, MaxSpeed;
	FindRotationSpeed(this, { turn.AngleToGoTo, Shooting }, Acceleration, MaxSpeed);


	StopRotatingWhenMoving(this, Obscured, Shooting);

	// Now do the Beta rotation

	PedCamMemory memory = { TargetOrientation, &FixedTargetOrientation, &PickedASide };
	RotateOrPlaceCam(this, TargetCoors, { &IdealSource, MaxSpeed, Acceleration, StandingInTrain }, memory);

	// Subtract m_fRoadOffSet from both?
	TargetCoors.z -= m_fRoadOffSet;
	Source.z = IdealSource.z - m_fRoadOffSet;

	ApplyPedZoom(this, TargetCoors);


	// Process height offset to avoid peds and cars

	UpdatePedCamHeight(this, CameraTarget, StartedCountingForGoDown, TimeIndicatedWantedToGoDown);

	FinishFollowPed(this, GoingBehind, TargetCoors);
	PreviouslyObscured = turn.BuildingCheckObscured;

	ResetStatics = false;
}
}
// END OF NEW
float C(float s){return ((int)R(2001)-1000)*0.001f*s;}
template<class M>void step(M&c,const CVector&t,float o,std::vector<uint32>&l,Cam0 tc){TheCamera=tc;lg=&l;l.clear();c.Process_FollowPed(t,o,0,0);L(c.m_bCollisionChecksOn|c.m_bFixingBeta<<1|c.bBelowMinDist<<2|c.bBehindPlayerDesired<<3|c.ResetStatics<<4|c.Rotating<<5);const float*p=&c.m_fCloseInPedHeightOffset;for(;p<=&c.m_fDistanceBeforeChanges;p++)F(*p);V(c.Source);V(c.Front);V(c.m_cvecTargetCoorsForFudgeInter);L(TheCamera.m_bCamDirectlyBehind|TheCamera.m_bCamDirectlyInFront<<1);}
int main(){const int n=500000;static Old::CCam o;static New::CCam w;CamData&d=o;memset((void*)&d,0,sizeof d);d.CamTargetEntity=&who;d.ResetStatics=true;d.Source=CVector(3,4,5);bool force=false;
 for(int k=0;k<n;k++){who.ped=R(50)!=0;who.pos=VEC(C(9),C(9),C(3));who.m_nSurfaceTouched=R(10);who.m_nMoveState=R(4);if(R(8)==0)who.w.m_eWeaponType=R(4);riding=R(12)==0;train.m_vehType=1+R(2);CPad*p=CPad::GetPad(0);if(R(6)==0)force=!force;p->behind=force&&R(2);p->weapon=R(4)==0;CTimer::t+=R(3)*20;CTimer::s=R(4)?1.0f:0.25f*(1+R(12));
  TheCamera.PedZoomIndicator=1+R(4);TheCamera.m_bCamDirectlyBehind=R(15)==0;TheCamera.m_bCamDirectlyInFront=R(15)==0;TheCamera.m_bUseTransitionBeta=R(3)==0;TheCamera.m_fPedZoomValueSmooth=R(30)*0.1f;
  if(R(9)==0)d.ResetStatics=true;if(R(5)==0)d.m_fCloseInPedHeightOffset=R(2)?0:R(8)?R(4)*0.1f:0.00001f;if(R(7)==0)d.m_bCollisionChecksOn=!d.m_bCollisionChecksOn;d.m_fTransitionBeta=C(3);d.m_fPedBetweenCameraHeightOffset=R(2)?0:C(2);d.m_fRoadOffSet=C(1);d.m_fDimensionOfHighestNearCar=R(2)?0:C(3);d.m_fSyphonModeTargetZOffSet=C(1);if(R(20)==0)d.Beta=C(20);if(R(4)==0)d.Source=VEC(C(9),C(9),C(4));
  static_cast<CamData&>(w)=d;CVector t=VEC(C(5),C(5),C(3));float a=C(4);static std::vector<uint32>x,y;Cam0 tc=TheCamera;step(o,t,a,x,tc);step(w,t,a,y,tc);if(x!=y){size_t i=0;while(i<x.size()&&i<y.size()&&x[i]==y[i])i++;printf("differs at picture %d, entry %zu\n",k,i);return 1;}}printf("same: %d pictures\n",n);}
