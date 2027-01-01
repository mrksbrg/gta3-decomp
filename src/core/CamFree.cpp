#include "common.h"

#include "main.h"
#include "World.h"
#include "Automobile.h"
#include "CopPed.h"
#include "Pad.h"
#include "General.h"
#include "WaterLevel.h"
#include "Camera.h"
#include "DMAudio.h"
#include "CamFreeHelpers.h"

#include "CamFreeWalls.h"

#ifdef FREE_CAM
// defined in Cam.cpp
extern int nPreviousMode;
extern float fStickSens;
extern float fTweakFOV;

void
CCam::Process_FollowPed_Rotation(const CVector &CameraTarget, float TargetOrientation, float, float)
{
	FOV = DefaultFOV;

	const float MinDist = 2.0f;
	const float MaxDist = 2.0f + TheCamera.m_fPedZoomValueSmooth;
	const float BaseOffset = 0.75f;	// base height of camera above target

	CVector TargetCoors = CameraTarget;

	TargetCoors.z += m_fSyphonModeTargetZOffSet;
	TargetCoors = DoAverageOnVector(TargetCoors);
	TargetCoors.z += BaseOffset;	// add offset so alpha evens out to 0
//	TargetCoors.z += m_fRoadOffSet;

	CVector Dist = Source - TargetCoors;
	CVector ToCam;

	bool Shooting = IsShootingWithAim(this);


	ResetFromTopDown(this, Dist, MaxDist, TargetCoors);

	// Drag the camera along at the look-down offset
	LimitPedCamDist(Dist, MinDist, MaxDist);
	float CamDist = Dist.Magnitude();

	// Beta = 0 is looking east, HALFPI is north, &c.
	// Alpha positive is looking up
	float GroundDist = Dist.Magnitude2D();
	LookAroundPed(this, Dist, GroundDist);
	LimitFreeCamAngles(this);


	float BetaDiff = TargetOrientation+PI - Beta;
	while(BetaDiff >= PI) BetaDiff -= 2.0f*PI;
	while(BetaDiff < -PI) BetaDiff += 2.0f*PI;
	UpdateAlphaAndRotation(this, BetaDiff, Shooting, TargetOrientation);


	PlaceCamBehindPed(this, BaseOffset, CamDist, TargetCoors);



	/*
	 * Handle collisions - taken from FollowPedWithMouse
	 */

	CEntity *entity;
	CColPoint colPoint;
	// Clip Source and fix near clip
	CWorld::pIgnoreEntity = CamTargetEntity;
	entity = nil;
	if(CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, true, true, true, true, false, false, true)){
		float PedColDist = (TargetCoors - colPoint.point).Magnitude();
		float ColCamDist = CamDist - PedColDist;
		if(entity->IsPed() && ColCamDist > DEFAULT_NEAR + 0.1f){
			// Ped in the way but not clipping through
			if(CWorld::ProcessLineOfSight(colPoint.point, Source, colPoint, entity, true, true, true, true, false, false, true)){
				PedColDist = (TargetCoors - colPoint.point).Magnitude();
				Source = colPoint.point;
				SetNearClipForPedCol(PedColDist);
			}else{
				RwCameraSetNearClipPlane(Scene.camera, Min(ColCamDist-0.35f, DEFAULT_NEAR));
			}
		}else{
			MovePedCamToCollision(this, PedColDist, colPoint);
		}
	}
	entity = MovePedCamOutOfWalls(this, TargetCoors);
}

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
