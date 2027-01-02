// The old and the new CCam::Process_FollowCar_SA side by side, picture after picture. Every function that it calls writes down what it gets and the whole camera, and answers by chance, but the same for both
// settings: GTA_PC_CONTROLS, INVERT_LOOK_FOR_PAD
// not compared under: FREE_CAM, without it the file holds none of these functions
// drawn: src/core/CamFree.cpp d549258f4 c61c88f1e
// missed: CamFree.cpp:675 `2` -> `3` return isHeli ? 2 : 0;, isHeli is always false
// missed: CamFree.cpp:700 `TargetCoors += 0.6f * car->GetUp() * roof.colMaxZ;` -> `nothing` TargetCoors += 0.6f * car->GetUp() * roof.colMaxZ;, isHeli is always false
// missed: CamFree.cpp:867 `history.m_nCurrentHistoryPoints = 0;` -> `nothing` history.m_nCurrentHistoryPoints = 0;, nobody reads it
// missed: CamFree.cpp:875 `history.m_aTargetHistoryPosThree = history.m_aTargetHistoryP` -> `nothing` history.m_aTargetHistoryPosThree = history.m_aTargetHistoryPosOne;, nobody reads it
// missed: CamFree.cpp:867 `0` -> `1` history.m_nCurrentHistoryPoints = 0;, nobody reads it
// missed: CamFree.cpp:700 `0.6f` -> `1.1f` TargetCoors += 0.6f * car->GetUp() * roof.colMaxZ;, isHeli is always false
// missed: IsCamAimedAboveRoof: `!=` for `==` in `return !isHeli || car->GetStatus() == STATUS_PLAYER_REMOTE;`, isHeli is always false
// missed: KeepDistToMovingCar: ` <= ` for ` < ` in `if (carPosChange < newDistance && newDistance > minDistForThisCar) {`, with equal numbers both ways give the same
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#define FREE_CAM
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32;
#define nil NULL
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
#define Clamp(v,low,high) ((v)<(low) ? (low) : (v)>(high) ? (high) : (v))
#define Abs(a) fabsf(a)
#define Sin sinf
#define Cos cosf
#define Asin asinf
#define Pow powf
const float PI=3.14159265f;
#define DEGTORAD(x) ((x) * PI / 180.0f)
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
float v_[3]; // one after the other: a compiler may choose the order of arguments
#define VEC(a,b,c) (v_[0]=(a),v_[1]=(b),v_[2]=(c),CVector(v_[0],v_[1],v_[2]))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}float Magnitude()const{return sqrtf(x*x+y*y+z*z);}void Normalise(){float m=Magnitude();if(m>0){x/=m;y/=m;z/=m;}else x=1;}CVector&operator+=(const CVector&b){x+=b.x;y+=b.y;z+=b.z;return*this;}};
CVector operator*(float s,const CVector&v){return CVector(s*v.x,s*v.y,s*v.z);} CVector operator*(const CVector&v,float s){return s*v;} CVector operator+(const CVector&a,const CVector&b){return CVector(a.x+b.x,a.y+b.y,a.z+b.z);} CVector operator-(const CVector&a,const CVector&b){return CVector(a.x-b.x,a.y-b.y,a.z-b.z);} void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
uint32 salt; uint32 mix(){uint32 h=salt;const std::vector<uint32>&l=*lg;for(size_t i=l.size()>25?l.size()-25:0;i<l.size();i++)h=(h^l[i])*16777619u;h^=h>>15;h*=2246822519u;h^=h>>13;L(h);return h;} // an answer that depends on what was written down last
float G(){return((int)(mix()%4001)-2000)*.001f;} void chg(float&f){if(mix()%4==0)f=G();} void chg(CVector&v){if(mix()%4==0)v=CVector(G(),G(),G());}
enum{MI_DODO=126,MI_FIRETRUCK=97,STATUS_PLAYER_REMOTE=5,LOOKING_FORWARD=3};
struct CPad{float gx,gy,mx,my;static bool bInvertLook4Pad;static CPad*GetPad(int i);float GetCarGunLeftRight(){L(1);return gx;}float GetCarGunUpDown(){L(2);return gy;}float GetMouseX(){L(3);return mx;}float GetMouseY(){L(4);return my;}}; bool CPad::bInvertLook4Pad; CPad pad0; CPad*CPad::GetPad(int i){L(5);L(i);return&pad0;}
struct CColModel{struct{CVector min,max;}boundingBox;};
struct CEntity{bool veh;int model,status;CVector up,m_vecMoveSpeed;CColModel col;bool car;int m_nWheelsOnGround;bool IsVehicle(){return veh;}bool IsPed(){return false;}bool IsCar(){return car;}int GetModelIndex(){L(6);return model;}int GetStatus(){return status;}CVector GetUp(){return up;}CColModel*GetColModel(){return&col;}}; typedef CEntity CVehicle; typedef CEntity CAutomobile; CEntity it;
float step; struct CTimer{static float GetTimeStep(){return step;}}; struct CColPoint{CVector point;};
struct Cam0{float CarZoomValueSmooth,m_fMouseAccelHorzntl;bool m_bJustCameOutOfGarage,m_bCamDirectlyBehind,m_bCamDirectlyInFront;}TheCamera;
struct CamData{CEntity*CamTargetEntity;int DirectionWasLooking;float FOV,Alpha,Beta,AlphaSpeed,BetaSpeed,CA_MAX_DISTANCE,CA_MIN_DISTANCE;CVector Source,Front,m_cvecTargetCoorsForFudgeInter;
 void log(){for(float*p=&FOV;p<=&CA_MIN_DISTANCE;p++)F(*p);V(Source);V(Front);V(m_cvecTargetCoorsForFudgeInter);L(TheCamera.m_bJustCameOutOfGarage|TheCamera.m_bCamDirectlyBehind<<1|TheCamera.m_bCamDirectlyInFront<<2);}
 void change(){chg(FOV);chg(Alpha);chg(Beta);chg(AlphaSpeed);chg(BetaSpeed);chg(Source);chg(Front);if(mix()%8==0)TheCamera.m_bJustCameOutOfGarage=mix()&1;}};
namespace Old {
struct CCam:CamData{void Process_FollowCar_SA(const CVector&,float,float,float);};
struct CCarCamAlpha
{
	float target;
	float current;
};
void LimitPedCamDist(CVector &Dist, float MinDist, float MaxDist){L(101);V(Dist);F(MinDist);F(MaxDist);chg(Dist);}
void UpdateAlphaAndRotation(CCam *cam, float BetaDiff, bool Shooting, float TargetOrientation){L(102);cam->log();F(BetaDiff);L(Shooting);F(TargetOrientation);cam->change();}
void LookAroundPed(CCam *cam, const CVector &Dist, float GroundDist){L(103);cam->log();V(Dist);F(GroundDist);cam->change();}
void SetNearClipForPedCol(float PedColDist){L(104);F(PedColDist);}
void ResetFromTopDown(CCam *cam, CVector &Dist, const float MaxDist, const CVector &TargetCoors){L(105);cam->log();V(Dist);F(MaxDist);V(TargetCoors);cam->change();chg(Dist);}
void PlaceCamBehindPed(CCam *cam, const float BaseOffset, float CamDist, CVector &TargetCoors){L(106);cam->log();F(BaseOffset);F(CamDist);V(TargetCoors);cam->change();chg(TargetCoors);}
bool IsShootingWithAim(CCam *cam){L(107);cam->log();cam->change();return mix()>>9&1;}
void LimitFreeCamAngles(CCam *cam){L(108);cam->log();cam->change();}
CEntity* MovePedCamOutOfWalls(CCam *cam, const CVector &TargetCoors){L(109);cam->log();V(TargetCoors);cam->change();return nil;}
void MovePedCamToCollision(CCam *cam, float PedColDist, const CColPoint &colPoint){L(110);cam->log();F(PedColDist);V(colPoint.point);cam->change();}
bool ShouldResetCarCam(CCam *cam){L(111);cam->log();cam->change();return mix()>>9&1;}
bool ShouldLowerCarCam(uint8 camSetArrPos, const CCarCamAlpha &alpha, float carPosChange, float newDistance){L(112);L(camSetArrPos);F(alpha.target);F(alpha.current);F(carPosChange);F(newDistance);return mix()>>9&1;}
bool IsMouseControllingCarCam(CPad *pad, uint8 nextDirectionIsForward){L(113);L(pad==&pad0);L(nextDirectionIsForward);return mix()>>9&1;}
bool IsMouseTurningCarCam(float mouseX, float mouseY){L(114);F(mouseX);F(mouseY);return mix()>>9&1;}
bool IsCamAboveCar(CCam *cam, CVehicle *car){L(115);cam->log();L(car==&it);cam->change();return mix()>>9&1;}
float FindMaxAlphaAboveCar(CCam *cam, CVehicle *car, const CVector &TargetCoors, bool isCar){L(116);cam->log();L(car==&it);V(TargetCoors);L(isCar);cam->change();return G();}
void AddSteeringToCamMovement(CCam *cam, CPad *pad, CVehicle *car, float &yMovement){L(117);cam->log();L(pad==&pad0);L(car==&it);F(yMovement);cam->change();chg(yMovement);}
void MoveCamOutOfWalls(CCam *cam, const CVector &TargetCoors){L(118);cam->log();V(TargetCoors);cam->change();}
float LimitToRange(float value, float min, float max){L(119);F(value);F(min);F(max);return G();}
uint8 FindCarCamSet(CVehicle *car, bool isBike, bool isPlane, bool isHeli){L(120);L(car==&it);L(isBike);L(isPlane);L(isHeli);return mix()%8;}
float FindCarTargetBeta(CCam *cam, CVehicle *car, float betaChangeMult1, float betaChangeLimit){L(121);cam->log();L(car==&it);F(betaChangeMult1);F(betaChangeLimit);cam->change();return G();}
void LimitCarCamAlpha(CCam *cam, float minAlphaAllowed, float maxAlphaAllowed){L(122);cam->log();F(minAlphaAllowed);F(maxAlphaAllowed);cam->change();}
void UpdateCarBetaSpeed(CCam *cam, float targetBetaWithStickBlendAmount, float newAngleSpeedMaxBlendAmount, float angleChangeStep){L(123);cam->log();F(targetBetaWithStickBlendAmount);F(newAngleSpeedMaxBlendAmount);F(angleChangeStep);cam->change();}
bool IsPlayerLookingAway(CPad *pad){L(124);L(pad==&pad0);return mix()>>9&1;}
void UpdateCarAlphaSpeed(CCam *cam, float alphaSpeedFromStickY, float newAngleSpeedMaxBlendAmount, float angleChangeStep){L(125);cam->log();F(alphaSpeedFromStickY);F(newAngleSpeedMaxBlendAmount);F(angleChangeStep);cam->change();}
void UpdateCarFOV(CCam *cam, CVehicle *car, bool isCarOrBike){L(126);cam->log();L(car==&it);L(isCarOrBike);cam->change();}
void RequestLookingBehind(CCam *cam, CPad *pad){L(127);cam->log();L(pad==&pad0);cam->change();}
void RequestLookingForward(CCam *cam, CPad *pad){L(128);cam->log();L(pad==&pad0);cam->change();}
float ShortenDistForNearZoom(uint8 camSetArrPos, float minDistForVehType){L(129);L(camSetArrPos);F(minDistForVehType);return G();}
float WrapToPositiveAngle(float angle){L(130);F(angle);return G();}
void CorrectCarCamAlpha(CCam *cam, float zoomModeAlphaOffset, bool &alphaCorrected, float &yMovement){L(131);cam->log();F(zoomModeAlphaOffset);L(alphaCorrected);F(yMovement);cam->change();if(mix()%4==0)alphaCorrected=mix()&1;chg(yMovement);}
void TurnOutOfGarage(CCam *cam){L(132);cam->log();cam->change();}
void RaiseCarCamTarget(CVector &TargetCoors, float radiusToStayOutside, float &newDistance, float &zoomModeAlphaOffset){L(133);V(TargetCoors);F(radiusToStayOutside);F(newDistance);F(zoomModeAlphaOffset);chg(TargetCoors);chg(newDistance);chg(zoomModeAlphaOffset);}
void ChangeBetaByStep(CCam *cam, float betaSpeedFromStickX, bool mouseChangesBeta){L(134);cam->log();F(betaSpeedFromStickX);L(mouseChangesBeta);cam->change();}
void SetFrontAndTurret(CCam *cam, const CVector&CameraTarget, const CVector &TargetCoors, CVehicle *car){L(135);cam->log();V(CameraTarget);V(TargetCoors);L(car==&it);cam->change();}
bool ShouldCorrectAlpha(CVehicle *car, bool isCar, float &xMovement, float &yMovement){L(136);L(car==&it);L(isCar);F(xMovement);F(yMovement);chg(xMovement);chg(yMovement);return mix()>>9&1;}
void PlaceCamBehindCar(CCam *cam, CVehicle *car){L(137);cam->log();L(car==&it);cam->change();}
void ApplyCarCamAngles(CCam *cam, float &lastAlpha, float &lastBeta){L(138);cam->log();F(lastAlpha);F(lastBeta);cam->change();chg(lastAlpha);chg(lastBeta);}
void IgnoreMovementUnlessForward(uint8 nextDirectionIsForward, float &xMovement, float &yMovement){L(139);L(nextDirectionIsForward);F(xMovement);F(yMovement);chg(xMovement);chg(yMovement);}
CVector FindPosBehind(const CVector &TargetCoors, const CVector &nextFront, float distance){L(140);V(TargetCoors);V(nextFront);F(distance);return CVector(G(),G(),G());}
void SlowDownUpwardMovement(float &yMovement){L(141);F(yMovement);chg(yMovement);}
void FindAlphaOffsetOfZoom(CVehicle *car, bool isHeli, uint8 alphaArrPos, float &zoomModeAlphaOffset){L(142);L(car==&it);L(isHeli);L(alphaArrPos);F(zoomModeAlphaOffset);chg(zoomModeAlphaOffset);}
void RaiseCarCamInPlaces(CCam *cam, uint8 camSetArrPos){L(143);cam->log();L(camSetArrPos);cam->change();}
void KeepCarCamInFrontOfWalls(CCam *cam, const CVector &TargetCoors, float newDistance, float dontCollideWithCars){L(144);cam->log();V(TargetCoors);F(newDistance);F(dontCollideWithCars);cam->change();}



#ifdef FREE_CAM
// defined in Cam.cpp
extern int nPreviousMode;
extern float fStickSens;
extern float fTweakFOV;


static CVector
GetNextFront(CCam *cam, float nextAlpha)
{
	float nextFrontX = -(Cos(cam->Beta) * Cos(nextAlpha));
	float nextFrontY = -(Sin(cam->Beta) * Cos(nextAlpha));
	float nextFrontZ = Sin(nextAlpha);

	CVector nextFront(nextFrontX, nextFrontY, nextFrontZ);
	return nextFront;
}

static void
KeepDistToMovingCar(float carPosChange, float minDistForThisCar, float &newDistance)
{
	if (carPosChange < newDistance && newDistance > minDistForThisCar) {
		newDistance = Max(minDistForThisCar, carPosChange);
	}
}

static float
GetStickUpDown(CPad *pad)
{
	float stickY = -pad->GetCarGunUpDown();

	// In SA this is for not let num2/num8 move camera when Keyboard & Mouse controls are used.
	// if (CCamera::m_bUseMouse3rdPerson)
	//	stickY = 0.0f;
#ifdef INVERT_LOOK_FOR_PAD
	if (CPad::bInvertLook4Pad)
		stickY = -stickY;
#endif
	return stickY;
}

static bool
IsCarOrFiretruck(uint8 camSetArrPos)
{
	return camSetArrPos == 0 || camSetArrPos == 7;
}

static bool
IsAlphaLimitedByCar(CCam *cam, CVehicle *car)
{
	// if (!isBike || GetMysteriousWheelRelatedThingBike(car) > 3)
	// if (!isHeli && (!isPlane || car->GetWheelsOnGround())) {
	return car->GetModelIndex() != MI_FIRETRUCK && IsCamAboveCar(cam, car);
}

static bool
IsNextDirectionForward(CCam *cam, CPad *pad)
{
	return !IsPlayerLookingAway(pad) &&
		cam->DirectionWasLooking == LOOKING_FORWARD;
}

static bool
IsCarOnWheels(CVehicle *car, bool isCar)
{
	return isCar && ((CAutomobile*)car)->m_nWheelsOnGround > 1;
}

// What a vehicle may be instead of a car
struct tOtherKindOfVehicle
{
	bool isPlane;
	bool isHeli;
	bool isBike;
};

static bool
IsCarWithFourWheels(CVehicle *car, const tOtherKindOfVehicle &other)
{
	return car->IsCar() && !other.isPlane && !other.isHeli && !other.isBike;
}

static bool
IsCamAimedAboveRoof(CVehicle *car, bool isHeli)
{
	return !isHeli || car->GetStatus() == STATUS_PLAYER_REMOTE;
}

static void
TurnIfOutOfGarage(CCam *cam)
{
	if (TheCamera.m_bJustCameOutOfGarage) {
		TurnOutOfGarage(cam);
	}
}

// How the camera is turned around the car, by the stick or by the mouse
struct CarCamMovement
{
	float x;
	float y;
	float targetAlpha;
	bool byMouse;
};

#ifdef GTA_PC_CONTROLS
static void
TurnWithMouse(CCam *cam, CPad *pad, float &stepsLeftToChangeBetaByMouse, CarCamMovement &movement)
{
	float mouseY = pad->GetMouseY() * 2.0f;
	float mouseX = pad->GetMouseX() * -2.0f;

	// If you want an ability to toggle free cam while steering with mouse, you can add an OR after DisableMouseSteering.
	// There was a pad->NewState.m_bVehicleMouseLook in SA, which doesn't exists in III.

	if (IsMouseTurningCarCam(mouseX, mouseY)) {
		movement.y = mouseY * cam->FOV / 80.0f * TheCamera.m_fMouseAccelHorzntl; // Same as SA, horizontal sensitivity.
		cam->BetaSpeed = 0.0;
		cam->AlphaSpeed = 0.0;
		movement.x = mouseX * cam->FOV / 80.0f * TheCamera.m_fMouseAccelHorzntl;
		movement.targetAlpha = cam->Alpha;
		stepsLeftToChangeBetaByMouse = 1.0f * 50.0f;
		movement.byMouse = true;
	} else if (stepsLeftToChangeBetaByMouse > 0.0f) {
		// Finish rotation by decreasing speed when we stopped moving mouse
		cam->BetaSpeed = 0.0;
		cam->AlphaSpeed = 0.0;
		movement.y = 0.0;
		movement.x = 0.0;
		movement.targetAlpha = cam->Alpha;
		stepsLeftToChangeBetaByMouse = Max(0.0f, stepsLeftToChangeBetaByMouse - CTimer::GetTimeStep());
		movement.byMouse = true;
	}
}
#endif

// The distances of a fresh camera, and the places that it remembers
struct tFreshCarCam
{
	float nextDistance;
	float newDistance;
	float zoomModeAlphaOffset;
	CVector *historyPosOne;
	CVector *historyPosTwo;
	int *currentHistoryPoints;
};

static void
ResetCarCam(CCam *cam, CVehicle *car, const CVector &TargetCoors, const tFreshCarCam &fresh)
{
	if (ShouldResetCarCam(cam)) {
		PlaceCamBehindCar(cam, car);
		// }

		*fresh.historyPosOne = TargetCoors - fresh.nextDistance * cam->Front;

		*fresh.historyPosTwo = TargetCoors - fresh.newDistance * cam->Front;

		*fresh.currentHistoryPoints = 0;
		if (!TheCamera.m_bJustCameOutOfGarage) // && !sthForScript)
			cam->Alpha = -fresh.zoomModeAlphaOffset;
	}
}

// What the movement by hand depends on, and where it goes
struct tCarCamInput
{
	bool isCar;
	uint8 nextDirectionIsForward;
	uint8 camSetArrPos;
	float *xMovement;
	float *yMovement;
};

static bool
ReadCarCamMovement(CCam *cam, CPad *pad, CVehicle *car, const tCarCamInput &input)
{
	float stickX = -(pad->GetCarGunLeftRight());
	float stickY = GetStickUpDown(pad);

	*input.xMovement = Abs(stickX) * (cam->FOV / 80.0f * 5.f / 70.f) * stickX * 0.007f * 0.007f;
	*input.yMovement = Abs(stickY) * (cam->FOV / 80.0f * 3.f / 70.f) * stickY * 0.007f * 0.007f;

	bool correctAlpha = ShouldCorrectAlpha(car, input.isCar, *input.xMovement, *input.yMovement);
	//	} else
	//		yMovement = 0.0;

	IgnoreMovementUnlessForward(input.nextDirectionIsForward, *input.xMovement, *input.yMovement);

	if (IsCarOrFiretruck(input.camSetArrPos)) {
		// This is not working on cars as SA
		// Because III/VC doesn't have any buttons tied to LeftStick if you're not in Classic Configuration, using Dodo or using GInput/Pad, so :shrug:
		AddSteeringToCamMovement(cam, pad, car, *input.yMovement);
	}

	SlowDownUpwardMovement(*input.yMovement);
	return correctAlpha;
}

static float
AddAlphaSpeed(CCam *cam, const CarCamMovement &movement, float alphaSpeedFromStickY, float targetAlphaBlendAmount)
{
	float alphaWithSpeedAccounted;
	if (movement.byMouse) {
		alphaWithSpeedAccounted = alphaSpeedFromStickY + movement.targetAlpha;
			cam->Alpha += alphaSpeedFromStickY;
	} else {
		alphaWithSpeedAccounted = CTimer::GetTimeStep() * cam->AlphaSpeed + movement.targetAlpha;
		cam->Alpha += targetAlphaBlendAmount;
	}
	return alphaWithSpeedAccounted;
}

// The car and how far it moved away from the camera
struct tCarBelowCam
{
	CVehicle *car;
	bool isCar;
	uint8 camSetArrPos;
	float carPosChange;
	float newDistance;
};

static void
LowerCarCam(CCam *cam, const tCarBelowCam &below, const CarCamMovement &movement, float &alphaSpeedFromStickY)
{
	if (ShouldLowerCarCam(below.camSetArrPos, { movement.targetAlpha, cam->Alpha }, below.carPosChange, below.newDistance) &&
	    IsCarOnWheels(below.car, below.isCar))
		// || isBike && GetMysteriousWheelRelatedThingBike(car) > 1)
		alphaSpeedFromStickY += (movement.targetAlpha - cam->Alpha) * 0.075f;
}

// How far the camera is from the car, and how fast that one was lately
struct tCarCamDistance
{
	float newDistance;
	float *dontCollideWithCars;
};

static void
KeepCarCamOutOfWalls(CCam *cam, CVehicle *car, const CVector &TargetCoors, const tCarCamDistance &distance)
{
	// LCS uses exactly the same collision code as FollowPedWithMouse, so we will do so.

	// This is only in LCS!
	float timestepFactor = Pow(0.99f, CTimer::GetTimeStep());
	*distance.dontCollideWithCars = (timestepFactor * *distance.dontCollideWithCars) + ((1.0f - timestepFactor) * car->m_vecMoveSpeed.Magnitude());

	KeepCarCamInFrontOfWalls(cam, TargetCoors, distance.newDistance, *distance.dontCollideWithCars);

	// If we're seeing blue hell due to camera intersects some surface, fix it.
	// SA and LCS have this unrolled.

	MoveCamOutOfWalls(cam, TargetCoors);
}

void
CCam::Process_FollowCar_SA(const CVector& CameraTarget, float TargetOrientation, float, float)
{
	// Missing things on III CCam
	static CVector m_aTargetHistoryPosOne;
	static CVector m_aTargetHistoryPosTwo;
	static CVector m_aTargetHistoryPosThree;
	static int m_nCurrentHistoryPoints = 0;
	static float lastBeta = -9999.0f;
	static float lastAlpha = -9999.0f;
	static float stepsLeftToChangeBetaByMouse;
	static float dontCollideWithCars;
	static bool alphaCorrected;
	static float heightIncreaseMult;

	if (!CamTargetEntity->IsVehicle())
		return;

	CVehicle* car = (CVehicle*)CamTargetEntity;
	CVector TargetCoors = CameraTarget;

	// We may need those later
	bool isPlane = car->GetModelIndex() == MI_DODO;
	bool isHeli = false;
	bool isBike = false;
	bool isCar = IsCarWithFourWheels(car, { isPlane, isHeli, isBike });

	CPad* pad = CPad::GetPad(0);

	// Next direction is non-existent in III
	uint8 nextDirectionIsForward = IsNextDirectionForward(this, pad);

	uint8 camSetArrPos = FindCarCamSet(car, isBike, isPlane, isHeli);

	// LCS one but index 1(firetruck) moved to last
	float CARCAM_SET[][15] = {
		{1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // cars
		{1.1f, 1.0f, 0.1f, 10.0f, 11.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.75f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // bike
		{1.1f, 1.0f, 0.2f, 10.0f, 15.0f, 0.05f, 0.05f, 0.0f, 0.9f, 0.05f, 0.01f, 0.05f, 1.0f, DEGTORAD(10.0f), DEGTORAD(70.0f)}, // heli (SA values)
		{1.1f, 1.0f, 0.2f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(89.0f), DEGTORAD(89.0f)}, // plane (SA values)
		{0.9f, 1.0f, 0.1f, 10.0f, 15.0f, 0.5f, 1.0f, 0.0f, 0.9f, 0.05f, 0.005f, 0.05f, 1.0f, -0.2f, DEGTORAD(70.0f)}, // boat
		{1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // rc cars
		{1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(20.0f), DEGTORAD(70.0f)}, // rc heli/planes
		{1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, -0.18f, DEGTORAD(40.0f)}, // firetruck...
	};

	// RC Heli/planes use same alpha values with heli/planes (LCS firetruck will fallback to 0)
	uint8 alphaArrPos = (camSetArrPos > 4 ? (isPlane ? 3 : (isHeli ? 2 : 0)) : camSetArrPos);
	float zoomModeAlphaOffset = 0.0f;
	FindAlphaOffsetOfZoom(car, isHeli, alphaArrPos, zoomModeAlphaOffset);

	CColModel* carCol = (CColModel*)car->GetColModel();
	float colMaxZ = carCol->boundingBox.max.z;  // As opposed to LCS and SA, VC does this: carCol->boundingBox.max.z - carCol->boundingBox.min.z;
	float approxCarLength = 2.0f * Abs(carCol->boundingBox.min.y); // SA taxi min.y = -2.95, max.z = 0.883502f

	float newDistance = TheCamera.CarZoomValueSmooth + CARCAM_SET[camSetArrPos][1] + approxCarLength;

	float minDistForThisCar = approxCarLength * CARCAM_SET[camSetArrPos][3];

	if (IsCamAimedAboveRoof(car, isHeli)) {
		float radiusToStayOutside = colMaxZ * CARCAM_SET[camSetArrPos][0] - CARCAM_SET[camSetArrPos][2];
		RaiseCarCamTarget(TargetCoors, radiusToStayOutside, newDistance, zoomModeAlphaOffset);
	} else {
		// 0.6f = fTestShiftHeliCamTarget
		TargetCoors += 0.6f * car->GetUp() * colMaxZ;
	}

	float minDistForVehType = ShortenDistForNearZoom(camSetArrPos, CARCAM_SET[camSetArrPos][4]);

	float nextDistance = Max(newDistance, minDistForVehType);

	CA_MAX_DISTANCE = newDistance;
	CA_MIN_DISTANCE = 3.5f;

	UpdateCarFOV(this, car, isCar || isBike);

	// WORKAROUND: I still don't know how looking behind works (m_bCamDirectlyInFront is unused in III, they seem to use m_bUseTransitionBeta)
	RequestLookingBehind(this, pad);

	// Taken from RotCamIfInFrontCar, because we don't call it anymore
	RequestLookingForward(this, pad);

	// Called when we just entered the car, just started to look behind or returned back from looking left, right or behind
	ResetCarCam(this, car, TargetCoors, { nextDistance, newDistance, zoomModeAlphaOffset, &m_aTargetHistoryPosOne, &m_aTargetHistoryPosTwo, &m_nCurrentHistoryPoints });

	Front = TargetCoors - m_aTargetHistoryPosOne;
	Front.Normalise();

	float betaChangeMult1 = CTimer::GetTimeStep() * CARCAM_SET[camSetArrPos][10];
	float betaChangeLimit = CTimer::GetTimeStep() * CARCAM_SET[camSetArrPos][11];

	float targetBeta = FindCarTargetBeta(this, car, betaChangeMult1, betaChangeLimit);

	float carPosChange = (TargetCoors - m_aTargetHistoryPosTwo).Magnitude();
	KeepDistToMovingCar(carPosChange, minDistForThisCar, newDistance);
	float maxAlphaAllowed = CARCAM_SET[camSetArrPos][13];

	// Originally this is to prevent camera enter into car while we're stopping, but what about moving???
	// This is also original LCS and SA bug, or some attempt to fix lag. We'll never know

	// if (car->m_vecMoveSpeed.MagnitudeSqr() < sq(0.2f))
		if (IsAlphaLimitedByCar(this, car)) {
			maxAlphaAllowed = FindMaxAlphaAboveCar(this, car, TargetCoors, isCar);
		}

	float targetAlpha = Asin(Clamp(Front.z, -1.0f, 1.0f)) - zoomModeAlphaOffset;
	targetAlpha = LimitToRange(targetAlpha, -CARCAM_SET[camSetArrPos][14], maxAlphaAllowed);
	float maxAlphaBlendAmount = CTimer::GetTimeStep() * CARCAM_SET[camSetArrPos][6];
	float targetAlphaBlendAmount = (1.0f - Pow(CARCAM_SET[camSetArrPos][5], CTimer::GetTimeStep())) * (targetAlpha - Alpha);
	targetAlphaBlendAmount = LimitToRange(targetAlphaBlendAmount, -maxAlphaBlendAmount, maxAlphaBlendAmount);

	// Using GetCarGun(LR/UD) will give us same unprocessed RightStick value as SA
	float xMovement, yMovement;
	bool correctAlpha = ReadCarCamMovement(this, pad, car, { isCar, nextDirectionIsForward, camSetArrPos, &xMovement, &yMovement });

	CarCamMovement movement = { xMovement, yMovement, targetAlpha, false };

#ifdef GTA_PC_CONTROLS
	// FIX: Disable mouse movement in drive-by, it's buggy. Original SA bug.
	if (IsMouseControllingCarCam(pad, nextDirectionIsForward)) {
		TurnWithMouse(this, pad, stepsLeftToChangeBetaByMouse, movement);
	}
#endif

	if (correctAlpha) {
		CorrectCarCamAlpha(this, zoomModeAlphaOffset, alphaCorrected, movement.y);
	}
	float alphaSpeedFromStickY = movement.y * CARCAM_SET[camSetArrPos][12];
	float betaSpeedFromStickX = movement.x * CARCAM_SET[camSetArrPos][12];

	float newAngleSpeedMaxBlendAmount = CARCAM_SET[camSetArrPos][9];
	float angleChangeStep = Pow(CARCAM_SET[camSetArrPos][8], CTimer::GetTimeStep());
	float targetBetaWithStickBlendAmount = betaSpeedFromStickX + (targetBeta - Beta) / Max(CTimer::GetTimeStep(), 1.0f);

	UpdateCarBetaSpeed(this, targetBetaWithStickBlendAmount, newAngleSpeedMaxBlendAmount, angleChangeStep);

	ChangeBetaByStep(this, betaSpeedFromStickX, movement.byMouse);

	TurnIfOutOfGarage(this);

	Beta = WrapToPositiveAngle(Beta);

	LowerCarCam(this, { car, isCar, camSetArrPos, carPosChange, newDistance }, movement, alphaSpeedFromStickY);

	UpdateCarAlphaSpeed(this, alphaSpeedFromStickY, newAngleSpeedMaxBlendAmount, angleChangeStep);

	float alphaWithSpeedAccounted = AddAlphaSpeed(this, movement, alphaSpeedFromStickY, targetAlphaBlendAmount);

	LimitCarCamAlpha(this, -CARCAM_SET[camSetArrPos][14], maxAlphaAllowed);

	ApplyCarCamAngles(this, lastAlpha, lastBeta);

	Source = TargetCoors - newDistance * Front;

	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	m_aTargetHistoryPosThree = m_aTargetHistoryPosOne;
	float nextAlpha = alphaWithSpeedAccounted + zoomModeAlphaOffset;
	CVector nextFront = GetNextFront(this, nextAlpha);
	m_aTargetHistoryPosOne = FindPosBehind(TargetCoors, nextFront, nextDistance);
	m_aTargetHistoryPosTwo = FindPosBehind(TargetCoors, nextFront, newDistance);

	// SA calls SetColVarsVehicle in here
	if (nextDirectionIsForward) {

		KeepCarCamOutOfWalls(this, car, TargetCoors, { newDistance, &dontCollideWithCars });
#undef IS_TRAFFIC_LIGHT
	}
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;

	// ------- LCS specific part starts

	RaiseCarCamInPlaces(this, camSetArrPos);

	SetFrontAndTurret(this, CameraTarget, TargetCoors, car);
}
#endif
}
namespace New {
struct CCam:CamData{void Process_FollowCar_SA(const CVector&,float,float,float);};
struct CCarCamAlpha
{
	float target;
	float current;
};
void LimitPedCamDist(CVector &Dist, float MinDist, float MaxDist){L(101);V(Dist);F(MinDist);F(MaxDist);chg(Dist);}
void UpdateAlphaAndRotation(CCam *cam, float BetaDiff, bool Shooting, float TargetOrientation){L(102);cam->log();F(BetaDiff);L(Shooting);F(TargetOrientation);cam->change();}
void LookAroundPed(CCam *cam, const CVector &Dist, float GroundDist){L(103);cam->log();V(Dist);F(GroundDist);cam->change();}
void SetNearClipForPedCol(float PedColDist){L(104);F(PedColDist);}
void ResetFromTopDown(CCam *cam, CVector &Dist, const float MaxDist, const CVector &TargetCoors){L(105);cam->log();V(Dist);F(MaxDist);V(TargetCoors);cam->change();chg(Dist);}
void PlaceCamBehindPed(CCam *cam, const float BaseOffset, float CamDist, CVector &TargetCoors){L(106);cam->log();F(BaseOffset);F(CamDist);V(TargetCoors);cam->change();chg(TargetCoors);}
bool IsShootingWithAim(CCam *cam){L(107);cam->log();cam->change();return mix()>>9&1;}
void LimitFreeCamAngles(CCam *cam){L(108);cam->log();cam->change();}
CEntity* MovePedCamOutOfWalls(CCam *cam, const CVector &TargetCoors){L(109);cam->log();V(TargetCoors);cam->change();return nil;}
void MovePedCamToCollision(CCam *cam, float PedColDist, const CColPoint &colPoint){L(110);cam->log();F(PedColDist);V(colPoint.point);cam->change();}
bool ShouldResetCarCam(CCam *cam){L(111);cam->log();cam->change();return mix()>>9&1;}
bool ShouldLowerCarCam(uint8 camSetArrPos, const CCarCamAlpha &alpha, float carPosChange, float newDistance){L(112);L(camSetArrPos);F(alpha.target);F(alpha.current);F(carPosChange);F(newDistance);return mix()>>9&1;}
bool IsMouseControllingCarCam(CPad *pad, uint8 nextDirectionIsForward){L(113);L(pad==&pad0);L(nextDirectionIsForward);return mix()>>9&1;}
bool IsMouseTurningCarCam(float mouseX, float mouseY){L(114);F(mouseX);F(mouseY);return mix()>>9&1;}
bool IsCamAboveCar(CCam *cam, CVehicle *car){L(115);cam->log();L(car==&it);cam->change();return mix()>>9&1;}
float FindMaxAlphaAboveCar(CCam *cam, CVehicle *car, const CVector &TargetCoors, bool isCar){L(116);cam->log();L(car==&it);V(TargetCoors);L(isCar);cam->change();return G();}
void AddSteeringToCamMovement(CCam *cam, CPad *pad, CVehicle *car, float &yMovement){L(117);cam->log();L(pad==&pad0);L(car==&it);F(yMovement);cam->change();chg(yMovement);}
void MoveCamOutOfWalls(CCam *cam, const CVector &TargetCoors){L(118);cam->log();V(TargetCoors);cam->change();}
float LimitToRange(float value, float min, float max){L(119);F(value);F(min);F(max);return G();}
uint8 FindCarCamSet(CVehicle *car, bool isBike, bool isPlane, bool isHeli){L(120);L(car==&it);L(isBike);L(isPlane);L(isHeli);return mix()%8;}
float FindCarTargetBeta(CCam *cam, CVehicle *car, float betaChangeMult1, float betaChangeLimit){L(121);cam->log();L(car==&it);F(betaChangeMult1);F(betaChangeLimit);cam->change();return G();}
void LimitCarCamAlpha(CCam *cam, float minAlphaAllowed, float maxAlphaAllowed){L(122);cam->log();F(minAlphaAllowed);F(maxAlphaAllowed);cam->change();}
void UpdateCarBetaSpeed(CCam *cam, float targetBetaWithStickBlendAmount, float newAngleSpeedMaxBlendAmount, float angleChangeStep){L(123);cam->log();F(targetBetaWithStickBlendAmount);F(newAngleSpeedMaxBlendAmount);F(angleChangeStep);cam->change();}
bool IsPlayerLookingAway(CPad *pad){L(124);L(pad==&pad0);return mix()>>9&1;}
void UpdateCarAlphaSpeed(CCam *cam, float alphaSpeedFromStickY, float newAngleSpeedMaxBlendAmount, float angleChangeStep){L(125);cam->log();F(alphaSpeedFromStickY);F(newAngleSpeedMaxBlendAmount);F(angleChangeStep);cam->change();}
void UpdateCarFOV(CCam *cam, CVehicle *car, bool isCarOrBike){L(126);cam->log();L(car==&it);L(isCarOrBike);cam->change();}
void RequestLookingBehind(CCam *cam, CPad *pad){L(127);cam->log();L(pad==&pad0);cam->change();}
void RequestLookingForward(CCam *cam, CPad *pad){L(128);cam->log();L(pad==&pad0);cam->change();}
float ShortenDistForNearZoom(uint8 camSetArrPos, float minDistForVehType){L(129);L(camSetArrPos);F(minDistForVehType);return G();}
float WrapToPositiveAngle(float angle){L(130);F(angle);return G();}
void CorrectCarCamAlpha(CCam *cam, float zoomModeAlphaOffset, bool &alphaCorrected, float &yMovement){L(131);cam->log();F(zoomModeAlphaOffset);L(alphaCorrected);F(yMovement);cam->change();if(mix()%4==0)alphaCorrected=mix()&1;chg(yMovement);}
void TurnOutOfGarage(CCam *cam){L(132);cam->log();cam->change();}
void RaiseCarCamTarget(CVector &TargetCoors, float radiusToStayOutside, float &newDistance, float &zoomModeAlphaOffset){L(133);V(TargetCoors);F(radiusToStayOutside);F(newDistance);F(zoomModeAlphaOffset);chg(TargetCoors);chg(newDistance);chg(zoomModeAlphaOffset);}
void ChangeBetaByStep(CCam *cam, float betaSpeedFromStickX, bool mouseChangesBeta){L(134);cam->log();F(betaSpeedFromStickX);L(mouseChangesBeta);cam->change();}
void SetFrontAndTurret(CCam *cam, const CVector&CameraTarget, const CVector &TargetCoors, CVehicle *car){L(135);cam->log();V(CameraTarget);V(TargetCoors);L(car==&it);cam->change();}
bool ShouldCorrectAlpha(CVehicle *car, bool isCar, float &xMovement, float &yMovement){L(136);L(car==&it);L(isCar);F(xMovement);F(yMovement);chg(xMovement);chg(yMovement);return mix()>>9&1;}
void PlaceCamBehindCar(CCam *cam, CVehicle *car){L(137);cam->log();L(car==&it);cam->change();}
void ApplyCarCamAngles(CCam *cam, float &lastAlpha, float &lastBeta){L(138);cam->log();F(lastAlpha);F(lastBeta);cam->change();chg(lastAlpha);chg(lastBeta);}
void IgnoreMovementUnlessForward(uint8 nextDirectionIsForward, float &xMovement, float &yMovement){L(139);L(nextDirectionIsForward);F(xMovement);F(yMovement);chg(xMovement);chg(yMovement);}
CVector FindPosBehind(const CVector &TargetCoors, const CVector &nextFront, float distance){L(140);V(TargetCoors);V(nextFront);F(distance);return CVector(G(),G(),G());}
void SlowDownUpwardMovement(float &yMovement){L(141);F(yMovement);chg(yMovement);}
void FindAlphaOffsetOfZoom(CVehicle *car, bool isHeli, uint8 alphaArrPos, float &zoomModeAlphaOffset){L(142);L(car==&it);L(isHeli);L(alphaArrPos);F(zoomModeAlphaOffset);chg(zoomModeAlphaOffset);}
void RaiseCarCamInPlaces(CCam *cam, uint8 camSetArrPos){L(143);cam->log();L(camSetArrPos);cam->change();}
void KeepCarCamInFrontOfWalls(CCam *cam, const CVector &TargetCoors, float newDistance, float dontCollideWithCars){L(144);cam->log();V(TargetCoors);F(newDistance);F(dontCollideWithCars);cam->change();}
// NEW CODE: above stand the stand-ins, below the words of the draft



#ifdef FREE_CAM
// defined in Cam.cpp
extern int nPreviousMode;
extern float fStickSens;
extern float fTweakFOV;


static CVector
GetNextFront(CCam *cam, float nextAlpha)
{
	float nextFrontX = -(Cos(cam->Beta) * Cos(nextAlpha));
	float nextFrontY = -(Sin(cam->Beta) * Cos(nextAlpha));
	float nextFrontZ = Sin(nextAlpha);

	CVector nextFront(nextFrontX, nextFrontY, nextFrontZ);
	return nextFront;
}

static void
KeepDistToMovingCar(float carPosChange, float minDistForThisCar, float &newDistance)
{
	if (carPosChange < newDistance && newDistance > minDistForThisCar) {
		newDistance = Max(minDistForThisCar, carPosChange);
	}
}

static float
GetStickUpDown(CPad *pad)
{
	float stickY = -pad->GetCarGunUpDown();

	// In SA this is for not let num2/num8 move camera when Keyboard & Mouse controls are used.
	// if (CCamera::m_bUseMouse3rdPerson)
	//	stickY = 0.0f;
#ifdef INVERT_LOOK_FOR_PAD
	if (CPad::bInvertLook4Pad)
		stickY = -stickY;
#endif
	return stickY;
}

static bool
IsCarOrFiretruck(uint8 camSetArrPos)
{
	return camSetArrPos == 0 || camSetArrPos == 7;
}

static bool
IsAlphaLimitedByCar(CCam *cam, CVehicle *car)
{
	// if (!isBike || GetMysteriousWheelRelatedThingBike(car) > 3)
	// if (!isHeli && (!isPlane || car->GetWheelsOnGround())) {
	return car->GetModelIndex() != MI_FIRETRUCK && IsCamAboveCar(cam, car);
}

static bool
IsNextDirectionForward(CCam *cam, CPad *pad)
{
	return !IsPlayerLookingAway(pad) &&
		cam->DirectionWasLooking == LOOKING_FORWARD;
}

static bool
IsCarOnWheels(CVehicle *car, bool isCar)
{
	return isCar && ((CAutomobile*)car)->m_nWheelsOnGround > 1;
}

// What a vehicle may be instead of a car
struct tOtherKindOfVehicle
{
	bool isPlane;
	bool isHeli;
	bool isBike;
};

static bool
IsCarWithFourWheels(CVehicle *car, const tOtherKindOfVehicle &other)
{
	return car->IsCar() && !other.isPlane && !other.isHeli && !other.isBike;
}

static bool
IsCamAimedAboveRoof(CVehicle *car, bool isHeli)
{
	return !isHeli || car->GetStatus() == STATUS_PLAYER_REMOTE;
}

static void
TurnIfOutOfGarage(CCam *cam)
{
	if (TheCamera.m_bJustCameOutOfGarage) {
		TurnOutOfGarage(cam);
	}
}

// How the camera is turned around the car, by the stick or by the mouse
struct CarCamMovement
{
	float x;
	float y;
	float targetAlpha;
	bool byMouse;
};

#ifdef GTA_PC_CONTROLS
static void
TurnWithMouse(CCam *cam, CPad *pad, float &stepsLeftToChangeBetaByMouse, CarCamMovement &movement)
{
	float mouseY = pad->GetMouseY() * 2.0f;
	float mouseX = pad->GetMouseX() * -2.0f;

	// If you want an ability to toggle free cam while steering with mouse, you can add an OR after DisableMouseSteering.
	// There was a pad->NewState.m_bVehicleMouseLook in SA, which doesn't exists in III.

	if (IsMouseTurningCarCam(mouseX, mouseY)) {
		movement.y = mouseY * cam->FOV / 80.0f * TheCamera.m_fMouseAccelHorzntl; // Same as SA, horizontal sensitivity.
		cam->BetaSpeed = 0.0;
		cam->AlphaSpeed = 0.0;
		movement.x = mouseX * cam->FOV / 80.0f * TheCamera.m_fMouseAccelHorzntl;
		movement.targetAlpha = cam->Alpha;
		stepsLeftToChangeBetaByMouse = 1.0f * 50.0f;
		movement.byMouse = true;
	} else if (stepsLeftToChangeBetaByMouse > 0.0f) {
		// Finish rotation by decreasing speed when we stopped moving mouse
		cam->BetaSpeed = 0.0;
		cam->AlphaSpeed = 0.0;
		movement.y = 0.0;
		movement.x = 0.0;
		movement.targetAlpha = cam->Alpha;
		stepsLeftToChangeBetaByMouse = Max(0.0f, stepsLeftToChangeBetaByMouse - CTimer::GetTimeStep());
		movement.byMouse = true;
	}
}
#endif

// LCS one but index 1(firetruck) moved to last
static const float CARCAM_SET[][15] = {
	{1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // cars
	{1.1f, 1.0f, 0.1f, 10.0f, 11.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.75f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // bike
	{1.1f, 1.0f, 0.2f, 10.0f, 15.0f, 0.05f, 0.05f, 0.0f, 0.9f, 0.05f, 0.01f, 0.05f, 1.0f, DEGTORAD(10.0f), DEGTORAD(70.0f)}, // heli (SA values)
	{1.1f, 1.0f, 0.2f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(89.0f), DEGTORAD(89.0f)}, // plane (SA values)
	{0.9f, 1.0f, 0.1f, 10.0f, 15.0f, 0.5f, 1.0f, 0.0f, 0.9f, 0.05f, 0.005f, 0.05f, 1.0f, -0.2f, DEGTORAD(70.0f)}, // boat
	{1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // rc cars
	{1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(20.0f), DEGTORAD(70.0f)}, // rc heli/planes
	{1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, -0.18f, DEGTORAD(40.0f)}, // firetruck...
};

static uint8
FindAlphaArrPos(uint8 camSetArrPos, bool isPlane, bool isHeli)
{
	if (camSetArrPos <= 4)
		return camSetArrPos;
	if (isPlane)
		return 3;
	return isHeli ? 2 : 0;
}

// What the camera knows about the roof of the car
struct CarCamRoof
{
	bool isHeli;
	float colMaxZ;
	const float *set;
};

struct CarCamView
{
	float *newDistance;
	float *zoomModeAlphaOffset;
};

static void
PlaceCarCamTarget(CVehicle *car, const CarCamRoof &roof, CVector &TargetCoors, const CarCamView &view)
{
	if (IsCamAimedAboveRoof(car, roof.isHeli)) {
		float radiusToStayOutside = roof.colMaxZ * roof.set[0] - roof.set[2];
		RaiseCarCamTarget(TargetCoors, radiusToStayOutside, *view.newDistance, *view.zoomModeAlphaOffset);
	} else {
		// 0.6f = fTestShiftHeliCamTarget
		TargetCoors += 0.6f * car->GetUp() * roof.colMaxZ;
	}
}

struct CarCamDrive
{
	CVehicle *car;
	bool isCar;
	uint8 camSetArrPos;
	uint8 nextDirectionIsForward;
	float targetAlpha;
	float zoomModeAlphaOffset;
};

// What is kept from one picture to the next
struct CarCamMemory
{
	float *stepsLeftToChangeBetaByMouse;
	bool *alphaCorrected;
};

static CarCamMovement
ReadCarCamMovement(CCam *cam, CPad *pad, const CarCamDrive &drive, const CarCamMemory &memory)
{
	// Using GetCarGun(LR/UD) will give us same unprocessed RightStick value as SA
	float stickX = -(pad->GetCarGunLeftRight());
	float stickY = GetStickUpDown(pad);

	float xMovement = Abs(stickX) * (cam->FOV / 80.0f * 5.f / 70.f) * stickX * 0.007f * 0.007f;
	float yMovement = Abs(stickY) * (cam->FOV / 80.0f * 3.f / 70.f) * stickY * 0.007f * 0.007f;

	bool correctAlpha = ShouldCorrectAlpha(drive.car, drive.isCar, xMovement, yMovement);
	//	} else
	//		yMovement = 0.0;

	IgnoreMovementUnlessForward(drive.nextDirectionIsForward, xMovement, yMovement);

	if (IsCarOrFiretruck(drive.camSetArrPos)) {
		// This is not working on cars as SA
		// Because III/VC doesn't have any buttons tied to LeftStick if you're not in Classic Configuration, using Dodo or using GInput/Pad, so :shrug:
		AddSteeringToCamMovement(cam, pad, drive.car, yMovement);
	}

	SlowDownUpwardMovement(yMovement);

	CarCamMovement movement = { xMovement, yMovement, drive.targetAlpha, false };

#ifdef GTA_PC_CONTROLS
	// FIX: Disable mouse movement in drive-by, it's buggy. Original SA bug.
	if (IsMouseControllingCarCam(pad, drive.nextDirectionIsForward)) {
		TurnWithMouse(cam, pad, *memory.stepsLeftToChangeBetaByMouse, movement);
	}
#endif

	if (correctAlpha) {
		CorrectCarCamAlpha(cam, drive.zoomModeAlphaOffset, *memory.alphaCorrected, movement.y);
	}
	return movement;
}

struct CarCamTurn
{
	CVehicle *car;
	bool isCar;
	uint8 camSetArrPos;
	const float *set;
	float targetBeta;
	float carPosChange;
	float newDistance;
	float targetAlphaBlendAmount;
};

static float
TurnCarCam(CCam *cam, const CarCamMovement &movement, const CarCamTurn &turn)
{
	float alphaSpeedFromStickY = movement.y * turn.set[12];
	float betaSpeedFromStickX = movement.x * turn.set[12];

	float newAngleSpeedMaxBlendAmount = turn.set[9];
	float angleChangeStep = Pow(turn.set[8], CTimer::GetTimeStep());
	float targetBetaWithStickBlendAmount = betaSpeedFromStickX + (turn.targetBeta - cam->Beta) / Max(CTimer::GetTimeStep(), 1.0f);

	UpdateCarBetaSpeed(cam, targetBetaWithStickBlendAmount, newAngleSpeedMaxBlendAmount, angleChangeStep);

	ChangeBetaByStep(cam, betaSpeedFromStickX, movement.byMouse);

	TurnIfOutOfGarage(cam);

	cam->Beta = WrapToPositiveAngle(cam->Beta);

	if (ShouldLowerCarCam(turn.camSetArrPos, { movement.targetAlpha, cam->Alpha }, turn.carPosChange, turn.newDistance) &&
	    IsCarOnWheels(turn.car, turn.isCar))
		// || isBike && GetMysteriousWheelRelatedThingBike(turn.car) > 1)
		alphaSpeedFromStickY += (movement.targetAlpha - cam->Alpha) * 0.075f;

	UpdateCarAlphaSpeed(cam, alphaSpeedFromStickY, newAngleSpeedMaxBlendAmount, angleChangeStep);

		float alphaWithSpeedAccounted;
		if (movement.byMouse) {
			alphaWithSpeedAccounted = alphaSpeedFromStickY + movement.targetAlpha;
				cam->Alpha += alphaSpeedFromStickY;
		} else {
			alphaWithSpeedAccounted = CTimer::GetTimeStep() * cam->AlphaSpeed + movement.targetAlpha;
			cam->Alpha += turn.targetAlphaBlendAmount;
		}
	return alphaWithSpeedAccounted;
}

static void
KeepCarCamOutOfWalls(CCam *cam, CVector &TargetCoors, float newDistance, float &dontCollideWithCars)
{
	// LCS uses exactly the same collision code as FollowPedWithMouse, so we will do so.

	// This is only in LCS!
	float timestepFactor = Pow(0.99f, CTimer::GetTimeStep());
	dontCollideWithCars = (timestepFactor * dontCollideWithCars) + ((1.0f - timestepFactor) * ((CVehicle*)cam->CamTargetEntity)->m_vecMoveSpeed.Magnitude());

	KeepCarCamInFrontOfWalls(cam, TargetCoors, newDistance, dontCollideWithCars);

	// If we're seeing blue hell due to camera intersects some surface, fix it.
	// SA and LCS have this unrolled.

	MoveCamOutOfWalls(cam, TargetCoors);
}

static float
FindMaxAlphaOfCarCam(CCam *cam, const CVector &TargetCoors, bool isCar, const float *set)
{
	CVehicle *car = (CVehicle*)cam->CamTargetEntity;
	float maxAlphaAllowed = set[13];

	// Originally this is to prevent camera enter into car while we're stopping, but what about moving???
	// This is also original LCS and SA bug, or some attempt to fix lag. We'll never know

	// if (car->m_vecMoveSpeed.MagnitudeSqr() < sq(0.2f))
		if (IsAlphaLimitedByCar(cam, car)) {
			maxAlphaAllowed = FindMaxAlphaAboveCar(cam, car, TargetCoors, isCar);
		}
	return maxAlphaAllowed;
}

// Where the camera was before
struct CarCamHistory
{
	CVector m_aTargetHistoryPosOne;
	CVector m_aTargetHistoryPosTwo;
	CVector m_aTargetHistoryPosThree;
	int m_nCurrentHistoryPoints;
};

struct CarCamDistances
{
	float newDistance;
	float nextDistance;
	float alpha;
};

static void
StartCarCamHistory(CCam *cam, const CVector &TargetCoors, const CarCamDistances &view, CarCamHistory &history)
{
	PlaceCamBehindCar(cam, (CVehicle*)cam->CamTargetEntity);
	// }

	history.m_aTargetHistoryPosOne = TargetCoors - view.nextDistance * cam->Front;

	history.m_aTargetHistoryPosTwo = TargetCoors - view.newDistance * cam->Front;

	history.m_nCurrentHistoryPoints = 0;
	if (!TheCamera.m_bJustCameOutOfGarage) // && !sthForScript)
		cam->Alpha = -view.alpha;
}

static void
KeepCarCamHistory(CCam *cam, const CVector &TargetCoors, const CarCamDistances &view, CarCamHistory &history)
{
	history.m_aTargetHistoryPosThree = history.m_aTargetHistoryPosOne;
	CVector nextFront = GetNextFront(cam, view.alpha);
	history.m_aTargetHistoryPosOne = FindPosBehind(TargetCoors, nextFront, view.nextDistance);
	history.m_aTargetHistoryPosTwo = FindPosBehind(TargetCoors, nextFront, view.newDistance);
}

void
CCam::Process_FollowCar_SA(const CVector& CameraTarget, float TargetOrientation, float, float)
{
	// Missing things on III CCam
	static CarCamHistory history;
	static float lastBeta = -9999.0f;
	static float lastAlpha = -9999.0f;
	static float stepsLeftToChangeBetaByMouse;
	static float dontCollideWithCars;
	static bool alphaCorrected;
	static float heightIncreaseMult;

	if (!CamTargetEntity->IsVehicle())
		return;

	CVehicle* car = (CVehicle*)CamTargetEntity;
	CVector TargetCoors = CameraTarget;

	// We may need those later
	bool isPlane = car->GetModelIndex() == MI_DODO;
	bool isHeli = false;
	bool isBike = false;
	bool isCar = IsCarWithFourWheels(car, { isPlane, isHeli, isBike });

	CPad* pad = CPad::GetPad(0);

	// Next direction is non-existent in III
	uint8 nextDirectionIsForward = IsNextDirectionForward(this, pad);

	uint8 camSetArrPos = FindCarCamSet(car, isBike, isPlane, isHeli);

	const float *set = CARCAM_SET[camSetArrPos];

	// RC Heli/planes use same alpha values with heli/planes (LCS firetruck will fallback to 0)
	float zoomModeAlphaOffset = 0.0f;
	FindAlphaOffsetOfZoom(car, isHeli, FindAlphaArrPos(camSetArrPos, isPlane, isHeli), zoomModeAlphaOffset);

	CColModel* carCol = (CColModel*)car->GetColModel();
	float colMaxZ = carCol->boundingBox.max.z;  // As opposed to LCS and SA, VC does this: carCol->boundingBox.max.z - carCol->boundingBox.min.z;
	float approxCarLength = 2.0f * Abs(carCol->boundingBox.min.y); // SA taxi min.y = -2.95, max.z = 0.883502f

	float newDistance = TheCamera.CarZoomValueSmooth + set[1] + approxCarLength;

	float minDistForThisCar = approxCarLength * set[3];

	PlaceCarCamTarget(car, { isHeli, colMaxZ, set }, TargetCoors, { &newDistance, &zoomModeAlphaOffset });

	float minDistForVehType = ShortenDistForNearZoom(camSetArrPos, set[4]);

	float nextDistance = Max(newDistance, minDistForVehType);

	CA_MAX_DISTANCE = newDistance;
	CA_MIN_DISTANCE = 3.5f;

	UpdateCarFOV(this, car, isCar || isBike);

	// WORKAROUND: I still don't know how looking behind works (m_bCamDirectlyInFront is unused in III, they seem to use m_bUseTransitionBeta)
	RequestLookingBehind(this, pad);

	// Taken from RotCamIfInFrontCar, because we don't call it anymore
	RequestLookingForward(this, pad);

	// Called when we just entered the car, just started to look behind or returned back from looking left, right or behind
	if (ShouldResetCarCam(this)) {
		StartCarCamHistory(this, TargetCoors, { newDistance, nextDistance, zoomModeAlphaOffset }, history);
	}

	Front = TargetCoors - history.m_aTargetHistoryPosOne;
	Front.Normalise();

	float betaChangeMult1 = CTimer::GetTimeStep() * set[10];
	float betaChangeLimit = CTimer::GetTimeStep() * set[11];

	float targetBeta = FindCarTargetBeta(this, car, betaChangeMult1, betaChangeLimit);

	float carPosChange = (TargetCoors - history.m_aTargetHistoryPosTwo).Magnitude();
	KeepDistToMovingCar(carPosChange, minDistForThisCar, newDistance);
	float maxAlphaAllowed = FindMaxAlphaOfCarCam(this, TargetCoors, isCar, set);

	float targetAlpha = Asin(Clamp(Front.z, -1.0f, 1.0f)) - zoomModeAlphaOffset;
	targetAlpha = LimitToRange(targetAlpha, -set[14], maxAlphaAllowed);
	float maxAlphaBlendAmount = CTimer::GetTimeStep() * set[6];
	float targetAlphaBlendAmount = (1.0f - Pow(set[5], CTimer::GetTimeStep())) * (targetAlpha - Alpha);
	targetAlphaBlendAmount = LimitToRange(targetAlphaBlendAmount, -maxAlphaBlendAmount, maxAlphaBlendAmount);

	CarCamMovement movement = ReadCarCamMovement(this, pad, { car, isCar, camSetArrPos, nextDirectionIsForward, targetAlpha, zoomModeAlphaOffset }, { &stepsLeftToChangeBetaByMouse, &alphaCorrected });
	float alphaWithSpeedAccounted = TurnCarCam(this, movement, { car, isCar, camSetArrPos, set, targetBeta, carPosChange, newDistance, targetAlphaBlendAmount });

	LimitCarCamAlpha(this, -set[14], maxAlphaAllowed);

	ApplyCarCamAngles(this, lastAlpha, lastBeta);

	Source = TargetCoors - newDistance * Front;

	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	KeepCarCamHistory(this, TargetCoors, { newDistance, nextDistance, alphaWithSpeedAccounted + zoomModeAlphaOffset }, history);

	// SA calls SetColVarsVehicle in here
	if (nextDirectionIsForward) {

		KeepCarCamOutOfWalls(this, TargetCoors, newDistance, dontCollideWithCars);
#undef IS_TRAFFIC_LIGHT
	}
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;

	// ------- LCS specific part starts

	RaiseCarCamInPlaces(this, camSetArrPos);

	SetFrontAndTurret(this, CameraTarget, TargetCoors, car);
}
#endif
}
// END OF NEW
float r(float s){return((int)R(2001)-1000)*.001f*s;} template<class C>void look(C&c,const CVector&at,float to,std::vector<uint32>&l,Cam0&t){TheCamera=t;lg=&l;l.clear();c.Process_FollowCar_SA(at,to,0,0);c.log();t=TheCamera;}
int main(){const int n=100000;std::vector<uint32>a,b;static Old::CCam o;static New::CCam w;CamData d;memset((void*)&d,0,sizeof d);d.CamTargetEntity=&it;d.FOV=70;Cam0 t={1,.003f,false,false,false};
 for(int k=0;k<n;k++){salt=sd;it.veh=R(40)!=0;it.model=R(4)==0?MI_DODO:R(4)==0?MI_FIRETRUCK:90;it.status=R(4)?0:STATUS_PLAYER_REMOTE;it.up=VEC(r(1),r(1),r(1));it.m_vecMoveSpeed=VEC(r(1),r(1),r(1));it.col.boundingBox.min=CVector(-1,r(4),-1);it.col.boundingBox.max=CVector(1,3,r(2));it.car=R(5)!=0;it.m_nWheelsOnGround=R(5);
  pad0={r(128),r(128),r(9),r(9)};CPad::bInvertLook4Pad=R(2);step=R(3)?1:R(60)*.1f;if(R(4)==0)t.CarZoomValueSmooth=r(3);if(R(6)==0)t.m_fMouseAccelHorzntl=r(.01f);if(R(20)==0)t.m_bJustCameOutOfGarage=R(2);if(R(5)==0)t.m_bCamDirectlyBehind=R(2);if(R(5)==0)t.m_bCamDirectlyInFront=R(2);d.DirectionWasLooking=R(3)?LOOKING_FORWARD:R(3);
  static_cast<CamData&>(o)=d;static_cast<CamData&>(w)=d;CVector at=VEC(r(5),r(5),r(5));float to=r(3);Cam0 s=t,u=t;look(o,at,to,a,s);look(w,at,to,b,u);if(a!=b){size_t i=0;while(i<a.size()&&i<b.size()&&a[i]==b[i])i++;printf("differs at picture %d, entry %zu\n",k,i);return 1;}d=o;t=s;if(!(fabsf(d.Alpha)<9&&fabsf(d.Beta)<9))d.Alpha=d.Beta=0;if(!(fabsf(d.AlphaSpeed)<9&&fabsf(d.BetaSpeed)<9))d.AlphaSpeed=d.BetaSpeed=0;}
 printf("same: %d pictures\n",n);}
