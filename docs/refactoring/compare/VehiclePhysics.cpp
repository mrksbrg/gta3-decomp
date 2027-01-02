// The old and the new CVehicle::ProcessWheel side by side: one car after the other, since the function remembers three answers; every force and every random number compared
// settings: FIX_BUGS, FIX_SIGNIFICANT_BUGS
// drawn: src/vehicles/VehiclePhysics.cpp a8da82ee6 761d7b4fb
// missed: KeepBelow: ` >= ` for ` > ` in `if(force > limit)`, with equal numbers both ways give the same
// missed: KeepWithinLimit: ` >= ` for ` > ` in `if(force > 0.0f)`, at the limit and at 0 both ways give the same
// missed: KeepWithinLimit: ` <= ` for ` < ` in `else if(force < -limit)`, at the limit and at 0 both ways give the same
// missed: CVehicle::ProcessWheelRotation: `;` for `break;` in `break;`, the last case of the switch
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
typedef int8_t int8; typedef uint16_t uint16; typedef uint32_t uint32; typedef int32_t int32;
#define nil NULL
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
#define Abs(a) fabsf(a)
#define Sqrt(a) sqrtf(a)
#define sq(x) ((x) * (x))
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
float v_[3]; // one after the other: a compiler may choose the order of arguments
#define VEC(a,b,c) (v_[0]=(a),v_[1]=(b),v_[2]=(c),CVector(v_[0],v_[1],v_[2]))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}float Magnitude()const{return sqrtf(x*x+y*y+z*z);}void Normalise(){float m=Magnitude();if(m>0){x/=m;y/=m;z/=m;}else x=1;}};
CVector operator*(float s,const CVector&v){return CVector(s*v.x,s*v.y,s*v.z);} CVector operator+(const CVector&a,const CVector&b){return CVector(a.x+b.x,a.y+b.y,a.z+b.z);} float DotProduct(const CVector&a,const CVector&b){return a.x*b.x+a.y*b.y+a.z*b.z;} void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
enum tWheelState{WHEEL_STATE_NORMAL,WHEEL_STATE_SPINNING,WHEEL_STATE_SKIDDING,WHEEL_STATE_FIXED}; enum{WHEEL_STATUS_OK,WHEEL_STATUS_BURST,WHEEL_STATUS_MISSING}; enum eBikeWheelSpecial{BIKE_WHEEL}; enum{MI_RCBANDIT=131};
float step; struct CTimer{static float GetTimeStep(){return step;}static float GetTimeStepFix(){return step/1.6f;}};
float chance; struct CGeneral{static float GetRandomNumberInRange(float a,float b){L(1);F(a);F(b);return a+(b-a)*chance;}};
struct tHandlingData{float fMass,fTractionLoss;}; struct{float fWheelFriction;}mod_HandlingManager={0.9f};
struct CarData{float m_fMass,m_fGasPedal;tHandlingData*pHandling;int model;};
namespace Old {
struct CVehicle:CarData{int GetModelIndex(){return model;}float GetMass(const CVector&a,const CVector&b){L(2);V(a);V(b);return m_fMass*.5f;}void ApplyMoveForce(const CVector&f){L(3);V(f);}void ApplyTurnForce(const CVector&f,const CVector&p){L(4);V(f);V(p);}
	void ProcessWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
		int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, uint16 wheelStatus);
	void ProcessBikeWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint, int32 wheelsOnGround, float thrust,
	                      float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, eBikeWheelSpecial special, uint16 wheelStatus);
	void ExtinguishCarFire(void);
	void ProcessDelayedExplosion(void);
	float ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius);
};


float fBurstSpeedMax = 0.3f;
float fBurstTyreMod = 0.1f;

static void
SetSlipState(tWheelState *wheelState, bool bDriving, float contactSpeedFwd)
{
	if(*wheelState != WHEEL_STATE_FIXED){
		if(bDriving && contactSpeedFwd < 0.2f)
			*wheelState = WHEEL_STATE_SPINNING;
		else
			*wheelState = WHEEL_STATE_SKIDDING;
	}
}

static void
HoldWithHandbrake(CVehicle *veh, float &brake)
{
	if(veh->GetModelIndex() == MI_RCBANDIT)
		brake = 0.2f * mod_HandlingManager.fWheelFriction / veh->pHandling->fMass;
	else
		brake = mod_HandlingManager.fWheelFriction / veh->pHandling->fMass;
}

static void
KeepBelow(float limit, float &force)
{
	if(force > limit)
		force = limit;
}

static void
KeepWithinLimit(float limit, float &force)
{
	if(force > 0.0f)
		KeepBelow(limit, force);
	else if(force < -limit)
		force = -limit;
}

static void
PushCarAtWheel(CVehicle *veh, const CVector &direction, float speed, CVector &wheelContactPoint)
{
	float impulse = speed*veh->m_fMass;
	float turnImpulse = speed*veh->GetMass(wheelContactPoint, direction);

	veh->ApplyMoveForce(impulse * direction);
	veh->ApplyTurnForce(turnImpulse * direction, wheelContactPoint);
}

static void
BlockWheelWhenMoving(tWheelState *wheelState, float contactSpeedFwd)
{
	if(Abs(contactSpeedFwd) > 0.005f)
		*wheelState = WHEEL_STATE_FIXED;
}

static void
HoldWhenNotBraking(CVehicle *veh, bool bBraking, float &brake)
{
	if(!bBraking){
		if(veh->m_fGasPedal < 0.01f){
			HoldWithHandbrake(veh, brake);
#ifdef FIX_BUGS
			brake *= CTimer::GetTimeStepFix();
#endif
		}
	}
}

static void
PullAtBurstTyre(uint16 wheelStatus, float &right, float contactSpeedFwd)
{
	if(wheelStatus == WHEEL_STATUS_BURST){
		float fwdspeed = Min(contactSpeedFwd, fBurstSpeedMax);
		right += fwdspeed * CGeneral::GetRandomNumberInRange(-fBurstTyreMod, fBurstTyreMod);
	}
}

static void
LowerAdhesion(CVehicle *veh, bool bAlreadySkidding, float &adhesion)
{
	adhesion *= CTimer::GetTimeStep();
	if(bAlreadySkidding)
		adhesion *= veh->pHandling->fTractionLoss;
}

static void
ResetWheelState(tWheelState *wheelState, bool &bAlreadySkidding)
{
	if(*wheelState != WHEEL_STATE_NORMAL)
		bAlreadySkidding = true;
	*wheelState = WHEEL_STATE_NORMAL;
}

static float
FindTractionLoss(CVehicle *veh, bool bAlreadySkidding)
{
	return bAlreadySkidding ? 1.0f : veh->pHandling->fTractionLoss;
}

static void
CutThrustWhenBraking(float brake, bool &bBraking, float &thrust)
{
	bBraking = brake != 0.0f;
	if(bBraking)
		thrust = 0.0f;
}

void
CVehicle::ProcessWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
	int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, uint16 wheelStatus)
{
	// BUG: using statics here is probably a bad idea
	static bool bAlreadySkidding = false;	// this is never reset
	static bool bBraking;
	static bool bDriving;

#ifdef FIX_SIGNIFICANT_BUGS
	bAlreadySkidding = false;
#endif

	// how much force we want to apply in these axes
	float fwd = 0.0f;
	float right = 0.0f;

	CutThrustWhenBraking(brake, bBraking, thrust);
	bDriving = thrust != 0.0f;

	float contactSpeedFwd = DotProduct(wheelContactSpeed, wheelFwd);
	float contactSpeedRight = DotProduct(wheelContactSpeed, wheelRight);

	ResetWheelState(wheelState, bAlreadySkidding);

	LowerAdhesion(this, bAlreadySkidding, adhesion);

	// moving sideways
	if(contactSpeedRight != 0.0f){
		// exert opposing force
		right = -contactSpeedRight/wheelsOnGround;
		// BUG?
		// contactSpeedRight is independent of framerate but right has timestep as a factor
		// so we probably have to fix this
		// fixing this causes jittery cars at 15fps, and causes the car to move backwards slowly at 18fps
		// at 19fps, the effects are gone ...
		//right *= CTimer::GetTimeStepFix();

		PullAtBurstTyre(wheelStatus, right, contactSpeedFwd);
	}

	if(bDriving){
		fwd = thrust;

		// limit sideways force (why?)
		KeepWithinLimit(adhesion, right);
	}else if(contactSpeedFwd != 0.0f){
		fwd = -contactSpeedFwd/wheelsOnGround;
#ifdef FIX_BUGS
		// contactSpeedFwd is independent of framerate but fwd has timestep as a factor
		// so we probably have to fix this
		// better get rid of it here too
		//fwd *= CTimer::GetTimeStepFix();
#endif

		HoldWhenNotBraking(this, bBraking, brake);

		if(brake > adhesion){
			BlockWheelWhenMoving(wheelState, contactSpeedFwd);
		}else {
			KeepWithinLimit(brake, fwd);
		}
	}

	float speedSq = sq(right) + sq(fwd);
	if(sq(adhesion) < speedSq){
		SetSlipState(wheelState, bDriving, contactSpeedFwd);

		float l = Sqrt(speedSq);
		float tractionLoss = FindTractionLoss(this, bAlreadySkidding);
		right *= adhesion * tractionLoss / l;
		fwd *= adhesion * tractionLoss / l;
	}

	if(fwd != 0.0f || right != 0.0f){
		CVector direction = fwd*wheelFwd + right*wheelRight;
		float speed = direction.Magnitude();
		direction.Normalise();

		PushCarAtWheel(this, direction, speed, wheelContactPoint);
	}
}

void
CVehicle::ProcessBikeWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint, int32 wheelsOnGround, float thrust,
                           float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, eBikeWheelSpecial special, uint16 wheelStatus)
{
	// TODO: mobile code
}

float
CVehicle::ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius)
{
	float angularVelocity;
	switch(state){
	case WHEEL_STATE_SPINNING:
		angularVelocity = -1.1f;	// constant speed forward
		break;
	case WHEEL_STATE_FIXED:
		angularVelocity = 0.0f;		// not moving
		break;
	default:
		angularVelocity = -DotProduct(fwd, speed) / radius;	// forward speed
		break;
	}
	return angularVelocity * CTimer::GetTimeStep();
}
}
namespace New {
struct tWheelOnGround
{
	CVector *fwd;
	CVector *right;
	CVector *contactSpeed;
	CVector *contactPoint;
	int32 wheelsOnGround;
	float thrust;
	float brake;
	float adhesion;
};
struct CVehicle:CarData{int GetModelIndex(){return model;}float GetMass(const CVector&a,const CVector&b){L(2);V(a);V(b);return m_fMass*.5f;}void ApplyMoveForce(const CVector&f){L(3);V(f);}void ApplyTurnForce(const CVector&f,const CVector&p){L(4);V(f);V(p);}
	void ProcessWheel(const tWheelOnGround &wheel, tWheelState *wheelState, uint16 wheelStatus);
	void ExtinguishCarFire(void);
	void ProcessDelayedExplosion(void);
	float ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius);
};
// NEW CODE: above stand the stand-ins, below the words of the draft


float fBurstSpeedMax = 0.3f;
float fBurstTyreMod = 0.1f;

static void
SetSlipState(tWheelState *wheelState, bool bDriving, float contactSpeedFwd)
{
	if(*wheelState != WHEEL_STATE_FIXED){
		if(bDriving && contactSpeedFwd < 0.2f)
			*wheelState = WHEEL_STATE_SPINNING;
		else
			*wheelState = WHEEL_STATE_SKIDDING;
	}
}

static void
HoldWithHandbrake(CVehicle *veh, float &brake)
{
	if(veh->GetModelIndex() == MI_RCBANDIT)
		brake = 0.2f * mod_HandlingManager.fWheelFriction / veh->pHandling->fMass;
	else
		brake = mod_HandlingManager.fWheelFriction / veh->pHandling->fMass;
}

static void
KeepBelow(float limit, float &force)
{
	if(force > limit)
		force = limit;
}

static void
KeepWithinLimit(float limit, float &force)
{
	if(force > 0.0f)
		KeepBelow(limit, force);
	else if(force < -limit)
		force = -limit;
}

static void
PushCarAtWheel(CVehicle *veh, const CVector &direction, float speed, CVector &wheelContactPoint)
{
	float impulse = speed*veh->m_fMass;
	float turnImpulse = speed*veh->GetMass(wheelContactPoint, direction);

	veh->ApplyMoveForce(impulse * direction);
	veh->ApplyTurnForce(turnImpulse * direction, wheelContactPoint);
}

static void
BlockWheelWhenMoving(tWheelState *wheelState, float contactSpeedFwd)
{
	if(Abs(contactSpeedFwd) > 0.005f)
		*wheelState = WHEEL_STATE_FIXED;
}

static void
HoldWhenNotBraking(CVehicle *veh, bool bBraking, float &brake)
{
	if(!bBraking){
		if(veh->m_fGasPedal < 0.01f){
			HoldWithHandbrake(veh, brake);
#ifdef FIX_BUGS
			brake *= CTimer::GetTimeStepFix();
#endif
		}
	}
}

static void
PullAtBurstTyre(uint16 wheelStatus, float &right, float contactSpeedFwd)
{
	if(wheelStatus == WHEEL_STATUS_BURST){
		float fwdspeed = Min(contactSpeedFwd, fBurstSpeedMax);
		right += fwdspeed * CGeneral::GetRandomNumberInRange(-fBurstTyreMod, fBurstTyreMod);
	}
}

static void
LowerAdhesion(CVehicle *veh, bool bAlreadySkidding, float &adhesion)
{
	adhesion *= CTimer::GetTimeStep();
	if(bAlreadySkidding)
		adhesion *= veh->pHandling->fTractionLoss;
}

static void
ResetWheelState(tWheelState *wheelState, bool &bAlreadySkidding)
{
	if(*wheelState != WHEEL_STATE_NORMAL)
		bAlreadySkidding = true;
	*wheelState = WHEEL_STATE_NORMAL;
}

static float
FindTractionLoss(CVehicle *veh, bool bAlreadySkidding)
{
	return bAlreadySkidding ? 1.0f : veh->pHandling->fTractionLoss;
}

static void
CutThrustWhenBraking(float brake, bool &bBraking, float &thrust)
{
	bBraking = brake != 0.0f;
	if(bBraking)
		thrust = 0.0f;
}

void
CVehicle::ProcessWheel(const tWheelOnGround &wheel, tWheelState *wheelState, uint16 wheelStatus)
{
	float thrust = wheel.thrust;
	float brake = wheel.brake;
	float adhesion = wheel.adhesion;

	// BUG: using statics here is probably a bad idea
	static bool bAlreadySkidding = false;	// this is never reset
	static bool bBraking;
	static bool bDriving;

#ifdef FIX_SIGNIFICANT_BUGS
	bAlreadySkidding = false;
#endif

	// how much force we want to apply in these axes
	float fwd = 0.0f;
	float right = 0.0f;

	CutThrustWhenBraking(brake, bBraking, thrust);
	bDriving = thrust != 0.0f;

	float contactSpeedFwd = DotProduct(*wheel.contactSpeed, *wheel.fwd);
	float contactSpeedRight = DotProduct(*wheel.contactSpeed, *wheel.right);

	ResetWheelState(wheelState, bAlreadySkidding);

	LowerAdhesion(this, bAlreadySkidding, adhesion);

	// moving sideways
	if(contactSpeedRight != 0.0f){
		// exert opposing force
		right = -contactSpeedRight/wheel.wheelsOnGround;
		// BUG?
		// contactSpeedRight is independent of framerate but right has timestep as a factor
		// so we probably have to fix this
		// fixing this causes jittery cars at 15fps, and causes the car to move backwards slowly at 18fps
		// at 19fps, the effects are gone ...
		//right *= CTimer::GetTimeStepFix();

		PullAtBurstTyre(wheelStatus, right, contactSpeedFwd);
	}

	if(bDriving){
		fwd = thrust;

		// limit sideways force (why?)
		KeepWithinLimit(adhesion, right);
	}else if(contactSpeedFwd != 0.0f){
		fwd = -contactSpeedFwd/wheel.wheelsOnGround;
#ifdef FIX_BUGS
		// contactSpeedFwd is independent of framerate but fwd has timestep as a factor
		// so we probably have to fix this
		// better get rid of it here too
		//fwd *= CTimer::GetTimeStepFix();
#endif

		HoldWhenNotBraking(this, bBraking, brake);

		if(brake > adhesion){
			BlockWheelWhenMoving(wheelState, contactSpeedFwd);
		}else {
			KeepWithinLimit(brake, fwd);
		}
	}

	float speedSq = sq(right) + sq(fwd);
	if(sq(adhesion) < speedSq){
		SetSlipState(wheelState, bDriving, contactSpeedFwd);

		float l = Sqrt(speedSq);
		float tractionLoss = FindTractionLoss(this, bAlreadySkidding);
		right *= adhesion * tractionLoss / l;
		fwd *= adhesion * tractionLoss / l;
	}

	if(fwd != 0.0f || right != 0.0f){
		CVector direction = fwd*(*wheel.fwd) + right*(*wheel.right);
		float speed = direction.Magnitude();
		direction.Normalise();

		PushCarAtWheel(this, direction, speed, *wheel.contactPoint);
	}
}

float
CVehicle::ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius)
{
	float angularVelocity;
	switch(state){
	case WHEEL_STATE_SPINNING:
		angularVelocity = -1.1f;	// constant speed forward
		break;
	case WHEEL_STATE_FIXED:
		angularVelocity = 0.0f;		// not moving
		break;
	default:
		angularVelocity = -DotProduct(fwd, speed) / radius;	// forward speed
		break;
	}
	return angularVelocity * CTimer::GetTimeStep();
}
}
// END OF NEW
float r(){return((int)R(2001)-1000)*.001f;} float small(){float f=r();return f*(R(2)?1:.01f);} float z(float v){return R(4)?v:0;}
int main(){const int n=2000000;std::vector<uint32>a,b;tHandlingData h;CarData c;for(int k=0;k<n;k++){h={500.0f+R(3000),.5f+R(50)*.01f};c={h.fMass,R(3)?R(200)*.0001f:.01f,&h,R(3)?100:MI_RCBANDIT};step=.5f+R(30)*.1f;chance=R(1000)*.001f;
  CVector fwd(1,0,0),right(0,1,0),at=VEC(r(),r(),r()),speed=VEC(z(small()),z(small()),r());if(R(2)){fwd=VEC(r(),r(),r());right=VEC(r(),r(),r());}if(R(20)==0)speed.x=R(2)?.2f:.005f;
  int on=1+R(4);float thrust=z(r()*.1f),brake=z(R(100)*.001f),adhesion=R(100)*.001f;if(R(30)==0)adhesion=brake;tWheelState s[2];s[0]=s[1]=(tWheelState)R(4);if(R(3))s[0]=s[1]=WHEEL_STATE_NORMAL;if(k==0){speed=CVector(1,1,0);fwd=CVector(1,0,0);right=CVector(0,1,0);adhesion=.1f;thrust=.3f;brake=0;s[0]=s[1]=WHEEL_STATE_NORMAL;} // the first wheel shows what the function starts with
  int8 id=R(4);float turn=r();uint16 tyre=R(3);
  Old::CVehicle o;New::CVehicle w;static_cast<CarData&>(o)=c;static_cast<CarData&>(w)=c;
  lg=&a;a.clear();{CVector p=fwd,q=right,u=speed,v=at;o.ProcessWheel(p,q,u,v,on,thrust,brake,adhesion,id,&turn,&s[0],tyre);V(p);V(q);V(u);V(v);}
  lg=&b;b.clear();{CVector p=fwd,q=right,u=speed,v=at;w.ProcessWheel({&p,&q,&u,&v,on,thrust,brake,adhesion},&s[1],tyre);V(p);V(q);V(u);V(v);}
  tWheelState st=(tWheelState)R(4);float e=.1f+R(9)*.1f;lg=&a;F(o.ProcessWheelRotation(st,fwd,speed,e));lg=&b;F(w.ProcessWheelRotation(st,fwd,speed,e));
  if(a!=b||s[0]!=s[1]){printf("differs at wheel %d\n",k);return 1;}}printf("same: %d wheels\n",n);}
