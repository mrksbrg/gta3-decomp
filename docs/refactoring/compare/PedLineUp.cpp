// The old and the new CPed::LineUpPedWithCar side by side: peds at every door with every animation, in every phase, at times and heights by chance; every call and all that is kept compared, bit by bit
// settings: VC_PED_PORTS
// drawn: src/peds/PedLineUp.cpp a8da82ee6 9925ca9ac
// missed: StopSeeking: `.x` for `.y` in `ped->m_vecOffsetSeek.y = 0.0f;`, it is called only when the time is over, and its caller runs only while there is time left
// missed: TurnGraduallyToDest: `<` for `<=` in `if (timeUntilStateChange <= 0.0f) {`, its caller runs only while there is time left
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
enum AnimationId{ANIM_BEFORE=7,ANIM_STD_BOAT_DRIVE,ANIM_STD_CAR_CLOSE_DOOR_LHS,ANIM_STD_CAR_CLOSE_DOOR_LO_LHS,ANIM_STD_CAR_CLOSE_DOOR_LO_RHS,ANIM_STD_CAR_CLOSE_DOOR_RHS,ANIM_STD_CAR_CLOSE_LHS,ANIM_STD_CAR_CLOSE_RHS,ANIM_STD_CAR_GET_IN_LHS,ANIM_STD_CAR_GET_IN_LO_LHS,ANIM_STD_CAR_GET_IN_LO_RHS,ANIM_STD_CAR_GET_IN_RHS,ANIM_STD_CAR_SHUFFLE_LO_RHS,ANIM_STD_CAR_SHUFFLE_RHS,ANIM_STD_CAR_SIT,ANIM_STD_CAR_SIT_LO,ANIM_STD_CAR_SIT_P,ANIM_STD_CAR_SIT_P_LO,ANIM_STD_COACH_GET_IN_LHS,ANIM_STD_COACH_GET_IN_RHS,ANIM_STD_COACH_GET_OUT_LHS,ANIM_STD_COACH_OPEN_LHS,ANIM_STD_COACH_OPEN_RHS,ANIM_STD_CRAWLOUT_LHS,ANIM_STD_CRAWLOUT_RHS,ANIM_STD_GETOUT_LHS,ANIM_STD_GETOUT_LO_LHS,ANIM_STD_GETOUT_LO_RHS,ANIM_STD_GETOUT_RHS,ANIM_STD_JACKEDCAR_LHS,ANIM_STD_JACKEDCAR_LO_LHS,ANIM_STD_JACKEDCAR_LO_RHS,ANIM_STD_JACKEDCAR_RHS,ANIM_STD_QUICKJACK,ANIM_STD_QUICKJACKED,ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS,ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS,ANIM_STD_VAN_GET_IN_REAR_LHS,ANIM_STD_VAN_GET_IN_REAR_RHS,ANIM_STD_VAN_GET_OUT_REAR_LHS,ANIM_STD_VAN_GET_OUT_REAR_RHS, ANIM_AFTER};
#include <initializer_list>
const float PI=3.14159265f;
#define GRAVITY (0.008f)
enum PedLineUpPhase{LINE_UP_TO_CAR_START,LINE_UP_TO_CAR_END,LINE_UP_TO_CAR_2};enum{CAR_DOOR_RF=12,CAR_DOOR_RR,CAR_DOOR_LF,CAR_DOOR_LR,VEHICLE_TYPE_CAR=0,VEHICLE_TYPE_BOAT};
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}float Heading()const{L(1);return x-y;}CVector&operator+=(const CVector&b){x+=b.x;y+=b.y;z+=b.z;return*this;}CVector&operator-=(const CVector&b){x-=b.x;y-=b.y;z-=b.z;return*this;}};CVector operator*(float f,const CVector&v){return CVector(f*v.x,f*v.y,f*v.z);}void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
struct CMatrix{CVector r,p;CVector&GetPosition(){return p;}};CVector Multiply3x3(const CMatrix&m,const CVector&v){L(2);V(v);return CVector(m.r.x*v.x,m.r.y*v.y,m.r.z*v.z);}
struct Hierarchy{float totalLength;};struct CAnimBlendAssociation{int animId;float currentTime,timeStep;Hierarchy*hierarchy;float GetTimeLeft(){L(3);return hierarchy->totalLength-currentTime+0.01f;}};
struct CVehicle{int m_vehType;bool bIsBus,bIsInWater,down;CMatrix m;CVector up,fwd;bool IsCar(){return m_vehType==VEHICLE_TYPE_CAR;}bool IsUpsideDown(){L(4);return down;}const CVector&GetForward(){return fwd;}const CVector&GetUp(){return up;}CMatrix&GetMatrix(){return m;}};
uint32 now;float step,groundZ;bool replay;int sitting;struct CTimer{static uint32 GetTimeInMilliseconds(){return now;}static float GetTimeStep(){return step;}};struct CReplay{static bool IsPlayingBack(){L(5);return replay;}};struct CGeneral{static float LimitRadianAngle(float a){L(6);F(a);while(a>=PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}};struct CPedPlacement{static void FindZCoorForPed(CVector*p){L(7);V(*p);p->z=groundZ;}};
const int*RpAnimBlendClumpGetAssociation(int clump,int id){L(8);L(id);return id==sitting?&sitting:nil;}
struct PedData{CAnimBlendAssociation*m_pVehicleAnim;float m_fRotationCur,m_fRotationDest;CVector m_vecOffsetSeek,m_vecMoveSpeed;uint32 m_nPedStateTimer,m_vehDoor;bool bInVehicle,bOnBoat,bChangedSeat,entering;CVehicle*m_pMyVehicle;CMatrix m;
 const CVector&GetPosition(){return m.p;}CMatrix&GetMatrix(){return m;}int GetClump(){return 3;}void ApplyMoveSpeed(){L(9);V(m_vecMoveSpeed);m.p+=step*m_vecMoveSpeed;}void SetPosition(const CVector&v){L(10);V(v);m.p=v;}void SetHeading(float f){L(11);F(f);m.r.x=f;}bool EnteringCar(){L(12);return entering;}void SetPedPositionInCar(){L(13);}
 CVector GetLocalPositionToOpenCarDoor(CVehicle*,uint32 d,float f){L(14);L(d);F(f);return CVector(1+f,d*.5f,2-f);}CVector GetPositionToOpenCarDoor(CVehicle*v,uint32 d,float f){L(15);L(d);F(f);return CVector(v->m.p.x+f,v->m.p.y+d,v->m.p.z-f*.5f);}};
namespace Old {
struct CPed:PedData{void LineUpPedWithCar(PedLineUpPhase phase);};

#ifdef VC_PED_PORTS
static bool
IsBus(CVehicle *veh)
{
	return veh && veh->IsCar() && veh->bIsBus;
}
#endif

static bool
ShouldFallToGround(CVehicle *veh, bool vehIsUpsideDown)
{
	return !veh->bIsBus || (veh->bIsBus && vehIsUpsideDown);
}

static bool
ShouldSnapToGround(CPed *ped, const int &vehAnim)
{
	return ped->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_GET_IN_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS && vehAnim != ANIM_STD_VAN_GET_IN_REAR_RHS;
}

static bool
IsPlayingGetInAnim(CPed *ped, const int &vehAnim)
{
	return ped->m_pVehicleAnim &&
	       (vehAnim == ANIM_STD_CAR_GET_IN_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_LHS
	       || vehAnim == ANIM_STD_QUICKJACK || vehAnim == ANIM_STD_VAN_GET_IN_REAR_LHS || vehAnim == ANIM_STD_VAN_GET_IN_REAR_RHS);
}

static void
TakeShorterTurn(CPed *ped, float &limitedDest)
{
	if (PI + ped->m_fRotationCur < limitedDest) {
		limitedDest -= 2 * PI;
	} else if (ped->m_fRotationCur - PI > limitedDest) {
		limitedDest += 2 * PI;
	}
}

static void
StopSeeking(CPed *ped)
{
	ped->m_vecOffsetSeek.x = 0.0f;
	ped->m_vecOffsetSeek.y = 0.0f;
}

static void
TurnGraduallyToDest(CPed *ped, CVector &neededPos)
{
	float limitedDest = CGeneral::LimitRadianAngle(ped->m_fRotationDest);
	float timeUntilStateChange = (ped->m_nPedStateTimer - CTimer::GetTimeInMilliseconds())/600.0f;

	if (timeUntilStateChange <= 0.0f) {
		StopSeeking(ped);
	}
	ped->m_vecOffsetSeek.z = 0.0f;

	neededPos -= timeUntilStateChange * ped->m_vecOffsetSeek;

	TakeShorterTurn(ped, limitedDest);
	ped->m_fRotationCur -= (ped->m_fRotationCur - limitedDest) * (1.0f - timeUntilStateChange);
}

static void
KeepFalling(CPed *ped, CVector &neededPos, float nextZSpeed)
{
	ped->m_vecMoveSpeed.z = nextZSpeed;
	ped->ApplyMoveSpeed();
	// Removing below line breaks the animation
	neededPos.z = ped->GetPosition().z;
}

static void
StopMoving(CPed *ped)
{
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
}

static void
FallTowardsGround(CPed *ped, CVector &neededPos, CVector &autoZPos)
{
	float nextZSpeed = ped->m_vecMoveSpeed.z - GRAVITY * CTimer::GetTimeStep();

	// If we're not in ground at next step, apply animation
	if (neededPos.z + nextZSpeed >= autoZPos.z) {
		KeepFalling(ped, neededPos, nextZSpeed);
	} else {
		neededPos.z = autoZPos.z;
		StopMoving(ped);
	}
}

static bool
IsCapsized(CVehicle *veh)
{
	return veh->m_vehType == VEHICLE_TYPE_BOAT && veh->IsUpsideDown();
}

static void
RiseAboveCapsizedBoat(CVehicle *veh, CVector &autoZPos)
{
	if (IsCapsized(veh))
		autoZPos.z += 1.0f;
}

static void
FindGroundOrWaterZ(CVehicle *veh, CVector &autoZPos)
{
	if (veh->bIsInWater) {
		RiseAboveCapsizedBoat(veh, autoZPos);
	} else {
		CPedPlacement::FindZCoorForPed(&autoZPos);
	}
}

static bool
ShouldSinkSmoothly(CPed *ped, CVector &neededPos, float currentZ, const int &vehAnim)
{
	return neededPos.z < currentZ && ped->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS;
}

static bool
IsPlayingSitAnim(CPed *ped)
{
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_LO))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_P))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_P_LO))
		return true;
	return false;
}

static void
SetRotationAtRightDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	if (vehIsUpsideDown) {
		ped->m_fRotationDest = -PI + veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		ped->m_fRotationDest = 0.5f * PI + veh->GetForward().Heading();
	} else {
		ped->m_fRotationDest = veh->GetForward().Heading();
	}
}

static void
TurnLikeCar(CPed *ped, CVehicle *veh, bool vehIsUpsideDown, float turnInBus)
{
	if (vehIsUpsideDown) {
		ped->m_fRotationDest = veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		ped->m_fRotationDest = turnInBus + veh->GetForward().Heading();
	} else {
		ped->m_fRotationDest = veh->GetForward().Heading();
	}
}

static void
SetRotationAtLeftDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	TurnLikeCar(ped, veh, vehIsUpsideDown, -0.5f * PI);
}

static bool
IsAtRightDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR;
}

static void
SetRotationWithoutDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	TurnLikeCar(ped, veh, vehIsUpsideDown, 0.5f * PI);
}

static bool
IsAtLeftDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR;
}

static bool
LiesOnRoof(CVehicle *veh)
{
	return veh->GetUp().z <= -0.8f;
}

static void
SetRotationAtDoor(CPed *ped, bool &vehIsUpsideDown, CVehicle *veh)
{
	if (LiesOnRoof(veh))
		vehIsUpsideDown = true;

	if (IsAtRightDoor(ped)) {
		SetRotationAtRightDoor(ped, veh, vehIsUpsideDown);
	} else if (IsAtLeftDoor(ped)) {
		SetRotationAtLeftDoor(ped, veh, vehIsUpsideDown);
	} else {
		// I don't know will this part ever run(maybe boats?), but the game also handles that. I don't know is it intentional.

		SetRotationWithoutDoor(ped, veh, vehIsUpsideDown);
	}
}

static void
TurnTowardsCar(CPed *ped, bool stillGettingInOut, CVehicle *veh, CVector &neededPos)
{
	if (CTimer::GetTimeInMilliseconds() < ped->m_nPedStateTimer)
		stillGettingInOut = veh->m_vehType != VEHICLE_TYPE_BOAT || ped->bOnBoat;

	if (!stillGettingInOut) {
		ped->m_fRotationCur = ped->m_fRotationDest;
	} else {
		TurnGraduallyToDest(ped, neededPos);
	}
}

static bool
IsGettingOut(PedLineUpPhase phase)
{
	return phase == LINE_UP_TO_CAR_END || phase == LINE_UP_TO_CAR_2;
}

static bool
MaySitAlready(CPed *ped, PedLineUpPhase phase)
{
	return !ped->bChangedSeat && phase != LINE_UP_TO_CAR_2;
}

static void
PlaceAtDoor(CPed *ped, CVehicle *veh)
{
	CMatrix vehDoorMat(veh->GetMatrix());
	vehDoorMat.GetPosition() += Multiply3x3(vehDoorMat, ped->GetLocalPositionToOpenCarDoor(veh, ped->m_vehDoor, 0.0f));
	// VC couch anims are inverted, so they're fixing it here.
	ped->GetMatrix() = vehDoorMat;
}

static void
SinkSmoothly(CPed *ped, CVector &neededPos, float currentZ)
{
	float adjustedTimeStep;

	adjustedTimeStep = Max(ped->m_pVehicleAnim->timeStep, 0.1f);

	// Smoothly change ped position
	neededPos.z = currentZ - (currentZ - neededPos.z) / (ped->m_pVehicleAnim->GetTimeLeft() / adjustedTimeStep);
}

static void
SnapToGround(CPed *ped, CVector &neededPos, const CVector &autoZPos)
{
	neededPos.z = autoZPos.z;
	StopMoving(ped);
}

static void
RiseSmoothly(CPed *ped, CVector &neededPos, float currentZ)
{
	float adjustedTimeStep;

	adjustedTimeStep = Max(ped->m_pVehicleAnim->timeStep, 0.1f);

	// Smoothly change ped position
	neededPos.z = (neededPos.z - currentZ) / (ped->m_pVehicleAnim->GetTimeLeft() / adjustedTimeStep) + currentZ;
}

static void
PlaceAtSeat(CPed *ped, const CVector &neededPos)
{
	ped->SetPosition(neededPos);
	ped->SetHeading(ped->m_fRotationCur);
}

static CVector
FindLineUpPos(CPed *ped, CVehicle *veh, PedLineUpPhase phase, float seatPosMult)
{
	CVector neededPos;

	if (phase == LINE_UP_TO_CAR_2) {
		neededPos = ped->GetPosition();
	} else {
		neededPos = ped->GetPositionToOpenCarDoor(veh, ped->m_vehDoor, seatPosMult);
	}
	return neededPos;
}

static float
GetPlayedShare(CAnimBlendAssociation *anim)
{
	return anim->currentTime / anim->hierarchy->totalLength;
}

static float
GetRemainingShare(CAnimBlendAssociation *anim)
{
	return anim->GetTimeLeft() / anim->hierarchy->totalLength;
}

static void
LowerToGround(CPed *ped, CVector &neededPos, CVector &autoZPos, const int &vehAnim)
{
	float currentZ = ped->GetPosition().z;
	if (ShouldSnapToGround(ped, vehAnim)) {
		SnapToGround(ped, neededPos, autoZPos);
	} else if (ShouldSinkSmoothly(ped, neededPos, currentZ, vehAnim)) {
		SinkSmoothly(ped, neededPos, currentZ);
	}
}

static void
RaiseToSeat(CPed *ped, CVector &neededPos, CVector &autoZPos, const int &vehAnim)
{
	float currentZ = ped->GetPosition().z;
	if (IsPlayingGetInAnim(ped, vehAnim)) {
		RiseSmoothly(ped, neededPos, currentZ);
	} else if (ped->EnteringCar()) {
		neededPos.z = Max(currentZ, autoZPos.z);
	}
}

static bool
StaysSeated(CPed *ped, PedLineUpPhase phase)
{
	if (MaySitAlready(ped, phase)) {
		if (IsPlayingSitAnim(ped)) {
			ped->SetPedPositionInCar();
			return true;
		}
		ped->bChangedSeat = true;
	}
	return false;
}

static bool
KeepsItsPlace(CPed *ped, PedLineUpPhase phase)
{
	if (CReplay::IsPlayingBack())
		return true;

	if (StaysSeated(ped, phase))
		return true;
	return false;
}

static void
StopMovingAtStart(CPed *ped, PedLineUpPhase phase)
{
	if (phase == LINE_UP_TO_CAR_START) {
		StopMoving(ped);
	}
}

static void
PlaceInOrAtCar(CPed *ped, CVehicle *veh, const CVector &neededPos, bool isInCar)
{
	if (isInCar) {
		PlaceAtSeat(ped, neededPos);
	} else {
		PlaceAtDoor(ped, veh);
	}
}

#ifdef VC_PED_PORTS
static void
BlendInBus(CPed *ped, CVehicle *veh, bool &multExtractedFromAnimBus, float &zBlend)
{
	if (IsBus(veh)) {
		multExtractedFromAnimBus = true;
		zBlend = Min(ped->m_pVehicleAnim->currentTime / ped->m_pVehicleAnim->hierarchy->totalLength, 0.5f) / 0.5f;
	}
}
#endif

void
CPed::LineUpPedWithCar(PedLineUpPhase phase)
{
	bool vehIsUpsideDown = false;
	bool stillGettingInOut = false;
	int vehAnim;
	float seatPosMult = 0.0f;
	float currentZ;

	if (KeepsItsPlace(this, phase))
		return;
	StopMovingAtStart(this, phase);
	CVehicle *veh = m_pMyVehicle;

	// Not quite right, IsUpsideDown func. checks for <= -0.9f.
	SetRotationAtDoor(this, vehIsUpsideDown, veh);

	if (!bInVehicle)
		seatPosMult = 1.0f;

#ifdef VC_PED_PORTS
	bool multExtractedFromAnim = false;
	bool multExtractedFromAnimBus = false;
	float zBlend;
#endif
	if (m_pVehicleAnim) {
		vehAnim = m_pVehicleAnim->animId;

		switch (vehAnim) {
			case ANIM_STD_JACKEDCAR_RHS:
			case ANIM_STD_JACKEDCAR_LO_RHS:
			case ANIM_STD_JACKEDCAR_LHS:
			case ANIM_STD_JACKEDCAR_LO_LHS:
			case ANIM_STD_VAN_GET_IN_REAR_LHS:
			case ANIM_STD_VAN_GET_IN_REAR_RHS:
#ifdef VC_PED_PORTS
				multExtractedFromAnim = true;
				zBlend = Max(m_pVehicleAnim->currentTime / m_pVehicleAnim->hierarchy->totalLength - 0.3f, 0.0f) / (1.0f - 0.3f);
				// fall through
#endif
			case ANIM_STD_QUICKJACKED:
			case ANIM_STD_GETOUT_LHS:
			case ANIM_STD_GETOUT_LO_LHS:
			case ANIM_STD_GETOUT_RHS:
			case ANIM_STD_GETOUT_LO_RHS:
#ifdef VC_PED_PORTS
				if (!multExtractedFromAnim) {
					multExtractedFromAnim = true;
					zBlend = Max(m_pVehicleAnim->currentTime / m_pVehicleAnim->hierarchy->totalLength - 0.5f, 0.0f) / (1.0f - 0.5f);
				}
				// fall through
#endif
			case ANIM_STD_CRAWLOUT_LHS:
			case ANIM_STD_CRAWLOUT_RHS:
			case ANIM_STD_VAN_GET_OUT_REAR_LHS:
			case ANIM_STD_VAN_GET_OUT_REAR_RHS:
				seatPosMult = GetPlayedShare(m_pVehicleAnim);
				break;
			case ANIM_STD_CAR_GET_IN_RHS:
			case ANIM_STD_CAR_GET_IN_LHS:
#ifdef VC_PED_PORTS
				BlendInBus(this, veh, multExtractedFromAnimBus, zBlend);
				// fall through
#endif
			case ANIM_STD_QUICKJACK:
			case ANIM_STD_CAR_GET_IN_LO_LHS:
			case ANIM_STD_CAR_GET_IN_LO_RHS:
			case ANIM_STD_BOAT_DRIVE:
				seatPosMult = GetRemainingShare(m_pVehicleAnim);
				break;
			case ANIM_STD_CAR_CLOSE_DOOR_LHS:
			case ANIM_STD_CAR_CLOSE_DOOR_LO_LHS:
			case ANIM_STD_CAR_CLOSE_DOOR_RHS:
			case ANIM_STD_CAR_CLOSE_DOOR_LO_RHS:
			case ANIM_STD_CAR_SHUFFLE_RHS:
			case ANIM_STD_CAR_SHUFFLE_LO_RHS:
				seatPosMult = 0.0f;
				break;
			case ANIM_STD_CAR_CLOSE_LHS:
			case ANIM_STD_CAR_CLOSE_RHS:
			case ANIM_STD_COACH_OPEN_LHS:
			case ANIM_STD_COACH_OPEN_RHS:
			case ANIM_STD_COACH_GET_IN_LHS:
			case ANIM_STD_COACH_GET_IN_RHS:
			case ANIM_STD_COACH_GET_OUT_LHS:
				seatPosMult = 1.0f;
				break;
			default:
				break;
		}
	}

	CVector neededPos;

	neededPos = FindLineUpPos(this, veh, phase, seatPosMult);

	CVector autoZPos = neededPos;

	FindGroundOrWaterZ(veh, autoZPos);

	if (IsGettingOut(phase)) {
		neededPos.z = GetPosition().z;

		// Getting out
		if (ShouldFallToGround(veh, vehIsUpsideDown)) {
			FallTowardsGround(this, neededPos, autoZPos);
		}
	}

	if (autoZPos.z > neededPos.z) {
#ifdef VC_PED_PORTS
		if (multExtractedFromAnim) {
			neededPos.z += (autoZPos.z - neededPos.z) * zBlend;
		} else {
#endif
			LowerToGround(this, neededPos, autoZPos, vehAnim);
#ifdef VC_PED_PORTS
		}
#endif
	} else if (phase == LINE_UP_TO_CAR_START) {
		// We may need to raise up the ped
		currentZ = GetPosition().z;

		if (neededPos.z > currentZ) {
#ifdef VC_PED_PORTS
			if (multExtractedFromAnimBus) {
				neededPos.z = (neededPos.z - currentZ) * zBlend + currentZ;
			} else {
#endif
				RaiseToSeat(this, neededPos, autoZPos, vehAnim);
#ifdef VC_PED_PORTS
			}
#endif
		}
	}

	TurnTowardsCar(this, stillGettingInOut, veh, neededPos);

	PlaceInOrAtCar(this, veh, neededPos, seatPosMult > 0.2f || vehIsUpsideDown);

}
}
namespace New {
struct CPed:PedData{void LineUpPedWithCar(PedLineUpPhase phase);};
// NEW CODE: above stand the stand-ins, below the words of the draft

#ifdef VC_PED_PORTS
static bool
IsBus(CVehicle *veh)
{
	return veh && veh->IsCar() && veh->bIsBus;
}
#endif

static bool
ShouldFallToGround(CVehicle *veh, bool vehIsUpsideDown)
{
	return !veh->bIsBus || (veh->bIsBus && vehIsUpsideDown);
}

static bool
ShouldSnapToGround(CPed *ped, const int &vehAnim)
{
	return ped->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_GET_IN_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS && vehAnim != ANIM_STD_VAN_GET_IN_REAR_RHS;
}

static bool
IsPlayingGetInAnim(CPed *ped, const int &vehAnim)
{
	return ped->m_pVehicleAnim &&
	       (vehAnim == ANIM_STD_CAR_GET_IN_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_LHS
	       || vehAnim == ANIM_STD_QUICKJACK || vehAnim == ANIM_STD_VAN_GET_IN_REAR_LHS || vehAnim == ANIM_STD_VAN_GET_IN_REAR_RHS);
}

static void
TakeShorterTurn(CPed *ped, float &limitedDest)
{
	if (PI + ped->m_fRotationCur < limitedDest) {
		limitedDest -= 2 * PI;
	} else if (ped->m_fRotationCur - PI > limitedDest) {
		limitedDest += 2 * PI;
	}
}

static void
StopSeeking(CPed *ped)
{
	ped->m_vecOffsetSeek.x = 0.0f;
	ped->m_vecOffsetSeek.y = 0.0f;
}

static void
TurnGraduallyToDest(CPed *ped, CVector &neededPos)
{
	float limitedDest = CGeneral::LimitRadianAngle(ped->m_fRotationDest);
	float timeUntilStateChange = (ped->m_nPedStateTimer - CTimer::GetTimeInMilliseconds())/600.0f;

	if (timeUntilStateChange <= 0.0f) {
		StopSeeking(ped);
	}
	ped->m_vecOffsetSeek.z = 0.0f;

	neededPos -= timeUntilStateChange * ped->m_vecOffsetSeek;

	TakeShorterTurn(ped, limitedDest);
	ped->m_fRotationCur -= (ped->m_fRotationCur - limitedDest) * (1.0f - timeUntilStateChange);
}

static void
KeepFalling(CPed *ped, CVector &neededPos, float nextZSpeed)
{
	ped->m_vecMoveSpeed.z = nextZSpeed;
	ped->ApplyMoveSpeed();
	// Removing below line breaks the animation
	neededPos.z = ped->GetPosition().z;
}

static void
StopMoving(CPed *ped)
{
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
}

static void
FallTowardsGround(CPed *ped, CVector &neededPos, CVector &autoZPos)
{
	float nextZSpeed = ped->m_vecMoveSpeed.z - GRAVITY * CTimer::GetTimeStep();

	// If we're not in ground at next step, apply animation
	if (neededPos.z + nextZSpeed >= autoZPos.z) {
		KeepFalling(ped, neededPos, nextZSpeed);
	} else {
		neededPos.z = autoZPos.z;
		StopMoving(ped);
	}
}

static bool
IsCapsized(CVehicle *veh)
{
	return veh->m_vehType == VEHICLE_TYPE_BOAT && veh->IsUpsideDown();
}

static void
RiseAboveCapsizedBoat(CVehicle *veh, CVector &autoZPos)
{
	if (IsCapsized(veh))
		autoZPos.z += 1.0f;
}

static void
FindGroundOrWaterZ(CVehicle *veh, CVector &autoZPos)
{
	if (veh->bIsInWater) {
		RiseAboveCapsizedBoat(veh, autoZPos);
	} else {
		CPedPlacement::FindZCoorForPed(&autoZPos);
	}
}

static bool
ShouldSinkSmoothly(CPed *ped, CVector &neededPos, float currentZ, const int &vehAnim)
{
	return neededPos.z < currentZ && ped->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS;
}

static bool
IsPlayingSitAnim(CPed *ped)
{
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_LO))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_P))
		return true;
	if (RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_CAR_SIT_P_LO))
		return true;
	return false;
}

static void
SetRotationAtRightDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	if (vehIsUpsideDown) {
		ped->m_fRotationDest = -PI + veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		ped->m_fRotationDest = 0.5f * PI + veh->GetForward().Heading();
	} else {
		ped->m_fRotationDest = veh->GetForward().Heading();
	}
}

static void
TurnLikeCar(CPed *ped, CVehicle *veh, bool vehIsUpsideDown, float turnInBus)
{
	if (vehIsUpsideDown) {
		ped->m_fRotationDest = veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		ped->m_fRotationDest = turnInBus + veh->GetForward().Heading();
	} else {
		ped->m_fRotationDest = veh->GetForward().Heading();
	}
}

static void
SetRotationAtLeftDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	TurnLikeCar(ped, veh, vehIsUpsideDown, -0.5f * PI);
}

static bool
IsAtRightDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR;
}

static void
SetRotationWithoutDoor(CPed *ped, CVehicle *veh, bool vehIsUpsideDown)
{
	TurnLikeCar(ped, veh, vehIsUpsideDown, 0.5f * PI);
}

static bool
IsAtLeftDoor(CPed *ped)
{
	return ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR;
}

static bool
LiesOnRoof(CVehicle *veh)
{
	return veh->GetUp().z <= -0.8f;
}

static void
SetRotationAtDoor(CPed *ped, bool &vehIsUpsideDown, CVehicle *veh)
{
	if (LiesOnRoof(veh))
		vehIsUpsideDown = true;

	if (IsAtRightDoor(ped)) {
		SetRotationAtRightDoor(ped, veh, vehIsUpsideDown);
	} else if (IsAtLeftDoor(ped)) {
		SetRotationAtLeftDoor(ped, veh, vehIsUpsideDown);
	} else {
		// I don't know will this part ever run(maybe boats?), but the game also handles that. I don't know is it intentional.

		SetRotationWithoutDoor(ped, veh, vehIsUpsideDown);
	}
}

static void
TurnTowardsCar(CPed *ped, bool stillGettingInOut, CVehicle *veh, CVector &neededPos)
{
	if (CTimer::GetTimeInMilliseconds() < ped->m_nPedStateTimer)
		stillGettingInOut = veh->m_vehType != VEHICLE_TYPE_BOAT || ped->bOnBoat;

	if (!stillGettingInOut) {
		ped->m_fRotationCur = ped->m_fRotationDest;
	} else {
		TurnGraduallyToDest(ped, neededPos);
	}
}

static bool
IsGettingOut(PedLineUpPhase phase)
{
	return phase == LINE_UP_TO_CAR_END || phase == LINE_UP_TO_CAR_2;
}

static bool
MaySitAlready(CPed *ped, PedLineUpPhase phase)
{
	return !ped->bChangedSeat && phase != LINE_UP_TO_CAR_2;
}

static void
PlaceAtDoor(CPed *ped, CVehicle *veh)
{
	CMatrix vehDoorMat(veh->GetMatrix());
	vehDoorMat.GetPosition() += Multiply3x3(vehDoorMat, ped->GetLocalPositionToOpenCarDoor(veh, ped->m_vehDoor, 0.0f));
	// VC couch anims are inverted, so they're fixing it here.
	ped->GetMatrix() = vehDoorMat;
}

static void
SinkSmoothly(CPed *ped, CVector &neededPos, float currentZ)
{
	float adjustedTimeStep;

	adjustedTimeStep = Max(ped->m_pVehicleAnim->timeStep, 0.1f);

	// Smoothly change ped position
	neededPos.z = currentZ - (currentZ - neededPos.z) / (ped->m_pVehicleAnim->GetTimeLeft() / adjustedTimeStep);
}

static void
SnapToGround(CPed *ped, CVector &neededPos, const CVector &autoZPos)
{
	neededPos.z = autoZPos.z;
	StopMoving(ped);
}

static void
RiseSmoothly(CPed *ped, CVector &neededPos, float currentZ)
{
	float adjustedTimeStep;

	adjustedTimeStep = Max(ped->m_pVehicleAnim->timeStep, 0.1f);

	// Smoothly change ped position
	neededPos.z = (neededPos.z - currentZ) / (ped->m_pVehicleAnim->GetTimeLeft() / adjustedTimeStep) + currentZ;
}

static void
PlaceAtSeat(CPed *ped, const CVector &neededPos)
{
	ped->SetPosition(neededPos);
	ped->SetHeading(ped->m_fRotationCur);
}

static CVector
FindLineUpPos(CPed *ped, CVehicle *veh, PedLineUpPhase phase, float seatPosMult)
{
	CVector neededPos;

	if (phase == LINE_UP_TO_CAR_2) {
		neededPos = ped->GetPosition();
	} else {
		neededPos = ped->GetPositionToOpenCarDoor(veh, ped->m_vehDoor, seatPosMult);
	}
	return neededPos;
}

static float
GetPlayedShare(CAnimBlendAssociation *anim)
{
	return anim->currentTime / anim->hierarchy->totalLength;
}

static float
GetRemainingShare(CAnimBlendAssociation *anim)
{
	return anim->GetTimeLeft() / anim->hierarchy->totalLength;
}

static void
LowerToGround(CPed *ped, CVector &neededPos, CVector &autoZPos, const int &vehAnim)
{
	float currentZ = ped->GetPosition().z;
	if (ShouldSnapToGround(ped, vehAnim)) {
		SnapToGround(ped, neededPos, autoZPos);
	} else if (ShouldSinkSmoothly(ped, neededPos, currentZ, vehAnim)) {
		SinkSmoothly(ped, neededPos, currentZ);
	}
}

static void
RaiseToSeat(CPed *ped, CVector &neededPos, CVector &autoZPos, const int &vehAnim)
{
	float currentZ = ped->GetPosition().z;
	if (IsPlayingGetInAnim(ped, vehAnim)) {
		RiseSmoothly(ped, neededPos, currentZ);
	} else if (ped->EnteringCar()) {
		neededPos.z = Max(currentZ, autoZPos.z);
	}
}

static bool
StaysSeated(CPed *ped, PedLineUpPhase phase)
{
	if (MaySitAlready(ped, phase)) {
		if (IsPlayingSitAnim(ped)) {
			ped->SetPedPositionInCar();
			return true;
		}
		ped->bChangedSeat = true;
	}
	return false;
}

static bool
KeepsItsPlace(CPed *ped, PedLineUpPhase phase)
{
	if (CReplay::IsPlayingBack())
		return true;

	if (StaysSeated(ped, phase))
		return true;
	return false;
}

static void
StopMovingAtStart(CPed *ped, PedLineUpPhase phase)
{
	if (phase == LINE_UP_TO_CAR_START) {
		StopMoving(ped);
	}
}

static void
PlaceInOrAtCar(CPed *ped, CVehicle *veh, const CVector &neededPos, bool isInCar)
{
	if (isInCar) {
		PlaceAtSeat(ped, neededPos);
	} else {
		PlaceAtDoor(ped, veh);
	}
}

#ifdef VC_PED_PORTS
static void
BlendInBus(CPed *ped, CVehicle *veh, bool &multExtractedFromAnimBus, float &zBlend)
{
	if (IsBus(veh)) {
		multExtractedFromAnimBus = true;
		zBlend = Min(ped->m_pVehicleAnim->currentTime / ped->m_pVehicleAnim->hierarchy->totalLength, 0.5f) / 0.5f;
	}
}
#endif

// How far a ped is from the seat while an animation of entering or leaving a car plays
enum eSeatDistance
{
	SEAT_PLAYED_SHARE,
	SEAT_REMAINING_SHARE,
	SEAT_REACHED,
	SEAT_LEFT,
};

struct tSeatAnim
{
	int anim;
	eSeatDistance distance;
	float blendStart;	// share of the animation after which the height is blended in, 0: not at all
};

static const tSeatAnim aSeatAnims[] = {
	{ ANIM_STD_JACKEDCAR_RHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_JACKEDCAR_LO_RHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_JACKEDCAR_LHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_JACKEDCAR_LO_LHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_VAN_GET_IN_REAR_LHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_VAN_GET_IN_REAR_RHS, SEAT_PLAYED_SHARE, 0.3f },
	{ ANIM_STD_QUICKJACKED, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_GETOUT_LHS, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_GETOUT_LO_LHS, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_GETOUT_RHS, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_GETOUT_LO_RHS, SEAT_PLAYED_SHARE, 0.5f },
	{ ANIM_STD_CRAWLOUT_LHS, SEAT_PLAYED_SHARE, 0.0f },
	{ ANIM_STD_CRAWLOUT_RHS, SEAT_PLAYED_SHARE, 0.0f },
	{ ANIM_STD_VAN_GET_OUT_REAR_LHS, SEAT_PLAYED_SHARE, 0.0f },
	{ ANIM_STD_VAN_GET_OUT_REAR_RHS, SEAT_PLAYED_SHARE, 0.0f },
	{ ANIM_STD_CAR_GET_IN_RHS, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_CAR_GET_IN_LHS, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_QUICKJACK, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_CAR_GET_IN_LO_LHS, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_CAR_GET_IN_LO_RHS, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_BOAT_DRIVE, SEAT_REMAINING_SHARE, 0.0f },
	{ ANIM_STD_CAR_CLOSE_DOOR_LHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_CLOSE_DOOR_LO_LHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_CLOSE_DOOR_RHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_CLOSE_DOOR_LO_RHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_SHUFFLE_RHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_SHUFFLE_LO_RHS, SEAT_REACHED, 0.0f },
	{ ANIM_STD_CAR_CLOSE_LHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_CAR_CLOSE_RHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_OPEN_LHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_OPEN_RHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_GET_IN_LHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_GET_IN_RHS, SEAT_LEFT, 0.0f },
	{ ANIM_STD_COACH_GET_OUT_LHS, SEAT_LEFT, 0.0f },
};

static const tSeatAnim*
FindSeatAnim(int anim)
{
	for (const tSeatAnim &row : aSeatAnims)
		if (row.anim == anim)
			return &row;
	return nil;
}

static float
FindSeatPosMult(eSeatDistance distance, CAnimBlendAssociation *anim)
{
	switch (distance) {
		case SEAT_PLAYED_SHARE: return GetPlayedShare(anim);
		case SEAT_REMAINING_SHARE: return GetRemainingShare(anim);
		case SEAT_REACHED: return 0.0f;
		default: return 1.0f;
	}
}

// What the animation of a ped says about its way to or from the seat
struct tSeatAnimation
{
	int vehAnim;	// set if there is an animation
	float seatPosMult;
#ifdef VC_PED_PORTS
	bool multExtractedFromAnim;
	bool multExtractedFromAnimBus;
	float zBlend;
#endif
};

#ifdef VC_PED_PORTS
static void
ReadHeightBlend(CPed *ped, CVehicle *veh, float blendStart, tSeatAnimation &seat)
{
	CAnimBlendAssociation *anim = ped->m_pVehicleAnim;
	if (blendStart > 0.0f) {
		seat.multExtractedFromAnim = true;
		seat.zBlend = Max(anim->currentTime / anim->hierarchy->totalLength - blendStart, 0.0f) / (1.0f - blendStart);
	}
	if (seat.vehAnim == ANIM_STD_CAR_GET_IN_RHS || seat.vehAnim == ANIM_STD_CAR_GET_IN_LHS)
		BlendInBus(ped, veh, seat.multExtractedFromAnimBus, seat.zBlend);
}
#endif

static void
ReadSeatAnimation(CPed *ped, CVehicle *veh, tSeatAnimation &seat)
{
	if (!ped->m_pVehicleAnim)
		return;

	seat.vehAnim = ped->m_pVehicleAnim->animId;

	const tSeatAnim *row = FindSeatAnim(seat.vehAnim);
	if (!row)
		return;

#ifdef VC_PED_PORTS
	ReadHeightBlend(ped, veh, row->blendStart, seat);
#endif
	seat.seatPosMult = FindSeatPosMult(row->distance, ped->m_pVehicleAnim);
}

static void
LowerPed(CPed *ped, CVector &neededPos, CVector &autoZPos, const tSeatAnimation &seat)
{
#ifdef VC_PED_PORTS
	if (seat.multExtractedFromAnim) {
		neededPos.z += (autoZPos.z - neededPos.z) * seat.zBlend;
		return;
	}
#endif
	LowerToGround(ped, neededPos, autoZPos, seat.vehAnim);
}

static void
RaisePed(CPed *ped, CVector &neededPos, CVector &autoZPos, const tSeatAnimation &seat)
{
#ifdef VC_PED_PORTS
	if (seat.multExtractedFromAnimBus) {
		float currentZ = ped->GetPosition().z;
		neededPos.z = (neededPos.z - currentZ) * seat.zBlend + currentZ;
		return;
	}
#endif
	RaiseToSeat(ped, neededPos, autoZPos, seat.vehAnim);
}

static void
StepOutOfCar(CPed *ped, bool vehIsUpsideDown, CVector &neededPos, CVector &autoZPos)
{
	neededPos.z = ped->GetPosition().z;

	if (ShouldFallToGround(ped->m_pMyVehicle, vehIsUpsideDown)) {
		FallTowardsGround(ped, neededPos, autoZPos);
	}
}

void
CPed::LineUpPedWithCar(PedLineUpPhase phase)
{
	bool vehIsUpsideDown = false;
	bool stillGettingInOut = false;
	tSeatAnimation seat = { };

	if (KeepsItsPlace(this, phase))
		return;
	StopMovingAtStart(this, phase);
	CVehicle *veh = m_pMyVehicle;

	// Not quite right, IsUpsideDown func. checks for <= -0.9f.
	SetRotationAtDoor(this, vehIsUpsideDown, veh);

	if (!bInVehicle)
		seat.seatPosMult = 1.0f;

	ReadSeatAnimation(this, veh, seat);

	CVector neededPos;

	neededPos = FindLineUpPos(this, veh, phase, seat.seatPosMult);

	CVector autoZPos = neededPos;

	FindGroundOrWaterZ(veh, autoZPos);

	if (IsGettingOut(phase))
		StepOutOfCar(this, vehIsUpsideDown, neededPos, autoZPos);

	if (autoZPos.z > neededPos.z) {
		LowerPed(this, neededPos, autoZPos, seat);
	} else if (phase == LINE_UP_TO_CAR_START && neededPos.z > GetPosition().z) {
		// We may need to raise up the ped
		RaisePed(this, neededPos, autoZPos, seat);
	}

	TurnTowardsCar(this, stillGettingInOut, veh, neededPos);

	PlaceInOrAtCar(this, veh, neededPos, seat.seatPosMult > 0.2f || vehIsUpsideDown);

}
}
// END OF NEW
float r(int n){return((int)R(2*n+1)-n)*.01f;}
void all(PedData&p){F(p.m_fRotationCur);F(p.m_fRotationDest);V(p.m_vecOffsetSeek);V(p.m_vecMoveSpeed);V(p.m.r);V(p.m.p);L(p.bChangedSeat);}
int main(){const int n=2000000;int played=0;static Old::CPed o;static New::CPed w;PedData&p=o;std::vector<uint32>a,b;const int doors[]={12,13,14,15,0};for(int k=0;k<n;k++){Hierarchy h={(1+R(100))*.02f};CAnimBlendAssociation an={ANIM_BEFORE+(int)R(ANIM_AFTER-ANIM_BEFORE+1),0,R(30)*.01f,&h};an.currentTime=R(101)*.01f*h.totalLength;CVehicle v;v.m_vehType=R(3)==0;v.bIsBus=R(3)==0;v.bIsInWater=R(4)==0;v.down=R(2);v.m.r=VEC(r(100),r(100),r(100));v.m.p=VEC(r(900),r(900),r(300));v.up=VEC(0,0,R(4)?1:r(100));v.fwd=VEC(r(100),r(100),0);if(R(20)==0)v.up.z=-.8f;
 now=1000+R(1000);step=R(300)*.01f;groundZ=v.m.p.z+r(R(2)?60:300);replay=R(30)==0;const int sits[]={ANIM_STD_CAR_SIT,ANIM_STD_CAR_SIT_LO,ANIM_STD_CAR_SIT_P,ANIM_STD_CAR_SIT_P_LO};sitting=R(8)?-1:sits[R(4)];
 p.m_pVehicleAnim=R(8)?&an:nil;p.m_fRotationCur=r(314);p.m_fRotationDest=r(600);p.m_vecOffsetSeek=VEC(r(100),r(100),r(100));p.m_vecMoveSpeed=VEC(r(10),r(10),r(10));p.m_nPedStateTimer=now+(int)R(900)-300;p.m_vehDoor=doors[R(5)];p.bInVehicle=R(2);p.bOnBoat=R(2);p.bChangedSeat=R(2);p.entering=R(2);p.m_pMyVehicle=&v;p.m.r=CVector(r(100),0,0);p.m.p=VEC(v.m.p.x,v.m.p.y,v.m.p.z+r(R(2)?60:300));static_cast<PedData&>(w)=p;PedLineUpPhase phase=(PedLineUpPhase)R(3);
 a.clear();lg=&a;o.LineUpPedWithCar(phase);all(o);b.clear();lg=&b;w.LineUpPedWithCar(phase);all(w);played+=p.m_pVehicleAnim!=nil;if(a!=b){printf("differs at ped %d, animation %d\n",k,an.animId);return 1;}}printf("same: %d peds, %d of them with an animation\n",n,played);}
