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

static void
RaiseTargetAboveCar(CVehicle *car, bool isHeli, float CARCAM_SET[][15], uint8 camSetArrPos, float colMaxZ, CVector &TargetCoors, float &newDistance, float &zoomModeAlphaOffset)
{
	if (IsCamAimedAboveRoof(car, isHeli)) {
		float radiusToStayOutside = colMaxZ * CARCAM_SET[camSetArrPos][0] - CARCAM_SET[camSetArrPos][2];
		RaiseCarCamTarget(TargetCoors, radiusToStayOutside, newDistance, zoomModeAlphaOffset);
	} else {
		// 0.6f = fTestShiftHeliCamTarget
		TargetCoors += 0.6f * car->GetUp() * colMaxZ;
	}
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

	RaiseTargetAboveCar(car, isHeli, CARCAM_SET, camSetArrPos, colMaxZ, TargetCoors, newDistance, zoomModeAlphaOffset);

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
