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

#ifdef FREE_CAM
// defined in Cam.cpp
extern int nPreviousMode;
extern float fStickSens;
extern float fTweakFOV;

static void
LimitPedCamDist(CVector &Dist, float MinDist, float MaxDist)
{
	float CamDist = Dist.Magnitude();
	if(CamDist == 0.0f)
		Dist = CVector(1.0f, 1.0f, 0.0f);
	else if(CamDist < MinDist)
		Dist *= MinDist/CamDist;
	else if(CamDist > MaxDist)
		Dist *= MaxDist/CamDist;
}

static void
RotateBehindPlayer(CCam *cam)
{
	WellBufferMe(cam->m_fTargetBeta, &cam->Beta, &cam->BetaSpeed, 0.1f, 0.06f, true);
	float DeltaBeta = cam->m_fTargetBeta - cam->Beta;
	while(DeltaBeta >= PI) DeltaBeta -= 2*PI;
	while(DeltaBeta < -PI) DeltaBeta += 2*PI;
	if(Abs(DeltaBeta) < 0.06f)
		cam->Rotating = false;
}

static void
UpdateAlphaAndRotation(CCam *cam, float BetaDiff, bool Shooting, float TargetOrientation)
{
	float TargetAlpha = cam->Alpha;
	// 12deg to account for our little height offset. we're not working on the true alpha here
	const float AlphaLimitUp = DEGTORAD(15.0f) + DEGTORAD(12.0f);
	const float AlphaLimitDown = -DEGTORAD(15.0f) + DEGTORAD(12.0f);
	if(Abs(BetaDiff) < DEGTORAD(25.0f) && ((CPed*)cam->CamTargetEntity)->GetMoveSpeed().Magnitude2D() > 0.01f){
		// Limit alpha when player is walking towards camera
		if(TargetAlpha > AlphaLimitUp) TargetAlpha = AlphaLimitUp;
		if(TargetAlpha < AlphaLimitDown) TargetAlpha = AlphaLimitDown;
	}

	WellBufferMe(TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.2f, 0.1f, true);

	if(CPad::GetPad(0)->ForceCameraBehindPlayer() || Shooting){
		cam->m_fTargetBeta = TargetOrientation;
		cam->Rotating = true;
	}

	if(cam->Rotating){
		RotateBehindPlayer(cam);
	}
}

static void
LookAroundPed(CCam *cam, const CVector &Dist, float GroundDist)
{
	cam->Beta = CGeneral::GetATanOfXY(-Dist.x, -Dist.y);
	cam->Alpha = CGeneral::GetATanOfXY(GroundDist, -Dist.z);
	while(cam->Beta >= PI) cam->Beta -= 2.0f*PI;
	while(cam->Beta < -PI) cam->Beta += 2.0f*PI;
	while(cam->Alpha >= PI) cam->Alpha -= 2.0f*PI;
	while(cam->Alpha < -PI) cam->Alpha += 2.0f*PI;

	// Look around
	float LookLeftRight, LookUpDown;
	bool UseMouse = false;
/*
	float MouseX = CPad::GetPad(0)->GetMouseX();
	float MouseY = CPad::GetPad(0)->GetMouseY();
	if((MouseX != 0.0f || MouseY != 0.0f) && !CPad::GetPad(0)->ArePlayerControlsDisabled()){
		UseMouse = true;
		LookLeftRight = -2.5f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else
*/
	{
		LookLeftRight = -CPad::GetPad(0)->LookAroundLeftRight();
		LookUpDown = CPad::GetPad(0)->LookAroundUpDown();
	}
	float AlphaOffset, BetaOffset;
	if(UseMouse){
		BetaOffset = LookLeftRight * TheCamera.m_fMouseAccelHorzntl * cam->FOV/80.0f;
		AlphaOffset = LookUpDown * TheCamera.m_fMouseAccelVertical * cam->FOV/80.0f;
	}else{
		BetaOffset = LookLeftRight * fStickSens * (1.0f/20.0f) * cam->FOV/80.0f * CTimer::GetTimeStep();
		AlphaOffset = LookUpDown * fStickSens * (0.6f/20.0f) * cam->FOV/80.0f * CTimer::GetTimeStep();
	}

	// Stop centering once stick has been touched
	if(BetaOffset)
		cam->Rotating = false;

	cam->Beta += BetaOffset;
	cam->Alpha += AlphaOffset;
}

static bool
IsFollowedPedShooting(CCam *cam)
{
	bool Shooting = false;
	if(((CPed*)cam->CamTargetEntity)->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		if(CPad::GetPad(0)->GetWeapon())
			Shooting = true;
	return Shooting;
}

static float
MoveNearClipToCollision(CCam *cam, float Near, float ViewPlaneWidth)
{
	CVector CamToCol = gaTempSphereColPoints[0].point - cam->Source;
	float frontDist = DotProduct(CamToCol, cam->Front);
	float dist = (CamToCol - cam->Front*frontDist).Magnitude() / ViewPlaneWidth;

	// Try to decrease near clip
	dist = Max(Min(Near, dist), 0.1f);
	if(dist < Near)
		RwCameraSetNearClipPlane(Scene.camera, dist);
	return dist;
}

static void
SetNearClipForPedCol(float PedColDist)
{
	if(PedColDist < DEFAULT_NEAR + 0.3f)
		RwCameraSetNearClipPlane(Scene.camera, Max(PedColDist-0.3f, 0.05f));
}

static void
ResetFromTopDown(CCam *cam, CVector &Dist, const float MaxDist, const CVector &TargetCoors)
{
	if(cam->ResetStatics){
		// Coming out of top down here probably
		// so keep Beta, reset alpha and calculate vectors
		cam->Beta = CGeneral::GetATanOfXY(Dist.x, Dist.y);
		cam->Alpha = 0.0f;

		Dist = MaxDist*CVector(Cos(cam->Alpha) * Cos(cam->Beta), Cos(cam->Alpha) * Sin(cam->Beta), Sin(cam->Alpha));
		cam->Source = TargetCoors + Dist;

		cam->ResetStatics = false;
	}
}

static bool
HasDetonatorOrBat(CCam *cam)
{
	return ((CPed*)cam->CamTargetEntity)->GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR ||
		((CPed*)cam->CamTargetEntity)->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT;
}

static void
PlaceCamBehindPed(CCam *cam, const float BaseOffset, float CamDist, CVector &TargetCoors)
{
	if(TheCamera.m_bUseTransitionBeta)
		cam->Beta = CGeneral::GetATanOfXY(-Cos(cam->m_fTransitionBeta), -Sin(cam->m_fTransitionBeta));

	cam->Front = CVector(Cos(cam->Alpha) * Cos(cam->Beta), Cos(cam->Alpha) * Sin(cam->Beta), Sin(cam->Alpha));
	cam->Source = TargetCoors - cam->Front*CamDist;
	TargetCoors.z -= BaseOffset;	// now get back to the real target coors again

	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;


	cam->Front = TargetCoors - cam->Source;
	cam->Front.Normalise();
}

static bool
IsShootingWithAim(CCam *cam)
{
	bool Shooting = IsFollowedPedShooting(cam);
	if(HasDetonatorOrBat(cam))
		Shooting = false;
	return Shooting;
}

static void
LimitFreeCamAngles(CCam *cam)
{
	while(cam->Beta >= PI) cam->Beta -= 2.0f*PI;
	while(cam->Beta < -PI) cam->Beta += 2.0f*PI;
	if(cam->Alpha > DEGTORAD(45.0f)) cam->Alpha = DEGTORAD(45.0f);
	else if(cam->Alpha < -DEGTORAD(89.5f)) cam->Alpha = -DEGTORAD(89.5f);
}

static void
MoveCloserToPed(CCam *cam, float Near, float ViewPlaneWidth, const CVector &TargetCoors)
{
	float dist = MoveNearClipToCollision(cam, Near, ViewPlaneWidth);

	// Move forward a bit
	if(dist == 0.1f)
		cam->Source += (TargetCoors - cam->Source)*0.3f;
}

static CEntity *
MovePedCamOutOfWalls(CCam *cam, const CVector &TargetCoors)
{
	CEntity *entity;
	CWorld::pIgnoreEntity = nil;

	float ViewPlaneHeight = Tan(DEGTORAD(cam->FOV) / 2.0f);
	float ViewPlaneWidth = ViewPlaneHeight * CDraw::FindAspectRatio() * fTweakFOV;
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	float radius = ViewPlaneWidth*Near;
	entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, true, true, false, true, false, false);
	int i = 0;
	while(entity){
		MoveCloserToPed(cam, Near, ViewPlaneWidth, TargetCoors);

		// Keep testing
		Near = RwCameraGetNearClipPlane(Scene.camera);
		radius = ViewPlaneWidth*Near;
		entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, true, true, false, true, false, false);

		i++;
		if(i > 5)
			entity = nil;
	}

	cam->GetVectorsReadyForRW();
	return entity;
}

static void
MovePedCamToCollision(CCam *cam, float PedColDist, const CColPoint &colPoint)
{
	cam->Source = colPoint.point;
	if(PedColDist < DEFAULT_NEAR + 0.3f)
		RwCameraSetNearClipPlane(Scene.camera, Max(PedColDist-0.3f, 0.05f));
}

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

static bool
ShouldResetCarCam(CCam *cam)
{
	return cam->ResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront;
}

static bool
IsNearZoomOnRoad(uint8 camSetArrPos)
{
	return TheCamera.CarZoomIndicator == CAM_ZOOM_1 && (camSetArrPos < 2 || camSetArrPos == 7);
}

static bool
ShouldLowerCarCam(uint8 camSetArrPos, float targetAlpha, float Alpha, float carPosChange, float newDistance)
{
	return (camSetArrPos <= 1 || camSetArrPos == 7) && targetAlpha < Alpha && carPosChange >= newDistance;
}

#ifdef GTA_PC_CONTROLS
static bool
IsMouseControllingCarCam(CPad *pad, uint8 nextDirectionIsForward)
{
	return /*bFreeMouseCam &&*/ CCamera::m_bUseMouse3rdPerson && !pad->ArePlayerControlsDisabled() && nextDirectionIsForward;
}

static bool
IsMouseTurningCarCam(float mouseX, float mouseY)
{
	return (mouseX != 0.0 || mouseY != 0.0) && (CVehicle::m_bDisableMouseSteering);
}
#endif

static bool
IsCarDrivingSteadily(CVehicle *car, bool isCar)
{
	return isCar && ((CAutomobile*)car)->m_nWheelsOnGround > 1 && Abs(DotProduct(car->m_vecTurnSpeed, car->GetForward())) < 0.05f;
}

static bool
IsCamAboveCar(CCam *cam, CVehicle *car)
{
	CVector left = CrossProduct(car->GetForward(), CVector(0.0f, 0.0f, 1.0f));
	left.Normalise();
	CVector up = CrossProduct(left, car->GetForward());
	up.Normalise();
	float lookingUp = DotProduct(up, cam->Front);
	return lookingUp > 0.0f;
}

static float
FindMaxAlphaAboveCar(CCam *cam, CVehicle *car, const CVector &TargetCoors, bool isCar)
{
	CColModel* carCol = (CColModel*)car->GetColModel();
	float v88 = Asin(Abs(Sin(cam->Beta - (car->GetForward().Heading() - HALFPI))));
	float v200;
	if (v88 <= Atan2(carCol->boundingBox.max.x, -carCol->boundingBox.min.y)) {
		v200 = (1.5f - carCol->boundingBox.min.y) / Cos(v88);
	} else {
		float a6g = 1.2f + carCol->boundingBox.max.x;
		v200 = a6g / Cos(Max(0.0f, HALFPI - v88));
	}
	float maxAlphaAllowed = Cos(cam->Beta - (car->GetForward().Heading() - HALFPI)) * Atan2(car->GetForward().z, car->GetForward().Magnitude2D())
		+ Atan2(TargetCoors.z - car->GetPosition().z + car->GetHeightAboveRoad(), v200 * 1.2f);

	if (IsCarDrivingSteadily(car, isCar)) {
		maxAlphaAllowed += Cos(cam->Beta - (car->GetForward().Heading() - HALFPI) + HALFPI) * Atan2(car->GetRight().z, car->GetRight().Magnitude2D());
	}
	return maxAlphaAllowed;
}

static void
AddSteeringToCamMovement(CCam *cam, CPad *pad, CVehicle *car, float &yMovement)
{
	if (Abs(pad->GetSteeringUpDown()) > 120.0f) {
		if (car->pDriver && car->pDriver->m_objective != OBJECTIVE_LEAVE_CAR) {
			yMovement += Abs(pad->GetSteeringUpDown()) * (cam->FOV / 80.0f * 3.f / 70.f) * pad->GetSteeringUpDown() * 0.007f * 0.007f * 0.5;
		}
	}
}

// Our addition
#define IS_TRAFFIC_LIGHT(ent) (ent->IsObject() && (IsStreetLight(ent->GetModelIndex())))

static void
MoveCamOutOfWalls(CCam *cam, const CVector &TargetCoors)
{
	float ViewPlaneHeight = Tan(DEGTORAD(cam->FOV) / 2.0f);
	float ViewPlaneWidth = ViewPlaneHeight * CDraw::FindAspectRatio() * fTweakFOV;
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	float radius = ViewPlaneWidth*Near;
	CEntity *entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, true, true, false, true, false, true);
	int i = 0;
	while(entity){

		if (IS_TRAFFIC_LIGHT(entity))
			break;

		CVector CamToCol = gaTempSphereColPoints[0].point - cam->Source;
		float frontDist = DotProduct(CamToCol, cam->Front);
		float dist = (CamToCol - cam->Front*frontDist).Magnitude() / ViewPlaneWidth;

		// Try to decrease near clip
		dist = Max(Min(Near, dist), 0.1f);
		if(dist < Near)
			RwCameraSetNearClipPlane(Scene.camera, dist);

		// Move forward a bit
		if(dist == 0.1f)
			cam->Source += (TargetCoors - cam->Source)*0.3f;

		// Keep testing
		Near = RwCameraGetNearClipPlane(Scene.camera);
		radius = ViewPlaneWidth*Near;
		entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, true, true, false, true, false, true);

		i++;
		if(i > 5)
			entity = nil;
	}
}

static void
WidenCarFOVWithSpeed(CCam *cam, CVehicle *car, bool isCarOrBike)
{
	if (isCarOrBike) {
		// 0.4f: CAR_FOV_START_SPEED
		if (DotProduct(car->GetForward(), car->m_vecMoveSpeed) > 0.4f)
			cam->FOV += (DotProduct(car->GetForward(), car->m_vecMoveSpeed) - 0.4f) * CTimer::GetTimeStep();
	}

	if (cam->FOV > DefaultFOV)
		// 0.98f: CAR_FOV_FADE_MULT
		cam->FOV = Pow(0.98f, CTimer::GetTimeStep()) * (cam->FOV - DefaultFOV) + DefaultFOV;

	cam->FOV = Clamp(cam->FOV, DefaultFOV, DefaultFOV + 30.0f);
}

static float
LimitToRange(float value, float min, float max)
{
	if (value <= max) {
		if (value < min)
			value = min;
	} else {
		value = max;
	}
	return value;
}

static uint8
FindCarCamSet(CVehicle *car, bool isBike, bool isPlane, bool isHeli)
{
	uint8 camSetArrPos = 0;
	if (car->GetModelIndex() == MI_FIRETRUCK) {
		camSetArrPos = 7;
	} else if (car->GetModelIndex() == MI_RCBANDIT) {
		camSetArrPos = 5;
	} else if (car->IsBoat()) {
		camSetArrPos = 4;
	} else if (isBike) {
		camSetArrPos = 1;
	} else if (isPlane) {
		camSetArrPos = 3;
	} else if (isHeli) {
		camSetArrPos = 2;
	}
	return camSetArrPos;
}

static float
FindMovementHeading(CVehicle *car, float camRightHeading)
{
	float velocityRightHeading;
	if (car->m_vecMoveSpeed.Magnitude2D() <= 0.02f)
		velocityRightHeading = camRightHeading;
	else
		velocityRightHeading = car->m_vecMoveSpeed.Heading() - HALFPI;

	if (velocityRightHeading < camRightHeading - PI)
		velocityRightHeading = velocityRightHeading + TWOPI;
	else if (velocityRightHeading > camRightHeading + PI)
		velocityRightHeading = velocityRightHeading - TWOPI;
	return velocityRightHeading;
}

static float
FindCarTargetBeta(CCam *cam, CVehicle *car, float betaChangeMult1, float betaChangeLimit)
{
	// Code that makes cam rotate around the car
	float camRightHeading = cam->Front.Heading() - HALFPI;
	if (camRightHeading < -PI)
		camRightHeading = camRightHeading + TWOPI;

	float velocityRightHeading = FindMovementHeading(car, camRightHeading);

	float betaChangeMult2 = (car->m_vecMoveSpeed - DotProduct(car->m_vecMoveSpeed, cam->Front) * cam->Front).Magnitude();

	float betaChange = Min(1.0f, betaChangeMult1 * betaChangeMult2) * (velocityRightHeading - camRightHeading);
	betaChange = LimitToRange(betaChange, -betaChangeLimit, betaChangeLimit);
	float targetBeta = camRightHeading + betaChange;

	if (targetBeta < cam->Beta - HALFPI)
		targetBeta += TWOPI;
	else if (targetBeta > cam->Beta + PI)
		targetBeta -= TWOPI;
	return targetBeta;
}

static void
LimitCarCamAlpha(CCam *cam, float minAlphaAllowed, float maxAlphaAllowed)
{
	if (cam->Alpha <= maxAlphaAllowed) {
		if (minAlphaAllowed > cam->Alpha) {
			cam->Alpha = minAlphaAllowed;
			cam->AlphaSpeed = 0.0f;
		}
	} else {
		cam->Alpha = maxAlphaAllowed;
		cam->AlphaSpeed = 0.0f;
	}
}

static void
UpdateCarBetaSpeed(CCam *cam, float targetBetaWithStickBlendAmount, float newAngleSpeedMaxBlendAmount, float angleChangeStep)
{
	if (targetBetaWithStickBlendAmount < -newAngleSpeedMaxBlendAmount)
		targetBetaWithStickBlendAmount = -newAngleSpeedMaxBlendAmount;
	else if (targetBetaWithStickBlendAmount > newAngleSpeedMaxBlendAmount)
		targetBetaWithStickBlendAmount = newAngleSpeedMaxBlendAmount;

	float angleChangeStepLeft = 1.0f - angleChangeStep;
	cam->BetaSpeed = targetBetaWithStickBlendAmount * angleChangeStepLeft + angleChangeStep * cam->BetaSpeed;
	if (Abs(cam->BetaSpeed) < 0.0001f)
		cam->BetaSpeed = 0.0f;
}

static void
IgnoreTinyAngleChange(float &angle, float &lastAngle)
{
	if (Abs(lastAngle - angle) < 0.0001f)
		angle = lastAngle;

	lastAngle = angle;
}

// CCam::FixSourceAboveWaterLevel
static void
KeepCamAboveWater(CCam *cam, const CVector &CameraTarget)
{
	if (CameraTarget.z >= -2.0f) {
		float level = -6000.0;
		// +0.5f is needed for III
		if (CWaterLevel::GetWaterLevelNoWaves(cam->Source.x, cam->Source.y, cam->Source.z, &level)) {
			if (cam->Source.z < level + 0.5f)
				cam->Source.z = level + 0.5f;
		}
	}
}

static bool
IsPlayerLookingAway(CPad *pad)
{
	return pad->GetLookBehindForCar() || pad->GetLookBehindForPed() || pad->GetLookLeft() || pad->GetLookRight();
}

static void
UpdateCarAlphaSpeed(CCam *cam, float alphaSpeedFromStickY, float newAngleSpeedMaxBlendAmount, float angleChangeStep)
{
	float angleChangeStepLeft = 1.0f - angleChangeStep;
	cam->AlphaSpeed = angleChangeStepLeft * alphaSpeedFromStickY + angleChangeStep * cam->AlphaSpeed;
	float maxAlphaSpeed = newAngleSpeedMaxBlendAmount;
	if (alphaSpeedFromStickY > 0.0f)
		maxAlphaSpeed = maxAlphaSpeed * 0.5;

	cam->AlphaSpeed = LimitToRange(cam->AlphaSpeed, -maxAlphaSpeed, maxAlphaSpeed);

	if (Abs(cam->AlphaSpeed) < 0.0001f)
		cam->AlphaSpeed = 0.0f;
}

static void
TurnCamBehindCar(CCam *cam, CVehicle *car)
{
	cam->Alpha = 0.0f;
	cam->Beta = car->GetForward().Heading() - HALFPI;
	if (TheCamera.m_bCamDirectlyInFront) {
		cam->Beta += PI;
	}

	cam->BetaSpeed = 0.0;
	cam->AlphaSpeed = 0.0;
	cam->Distance = 1000.0;

	cam->Front.x = -(Cos(cam->Beta) * Cos(cam->Alpha));
	cam->Front.y = -(Sin(cam->Beta) * Cos(cam->Alpha));
	cam->Front.z = Sin(cam->Alpha);
}

static void
UpdateCarFOV(CCam *cam, CVehicle *car, bool isCarOrBike)
{
	if (cam->ResetStatics) {
		cam->FOV = DefaultFOV;

		// GTA 3 has this in veh. camera
		if (TheCamera.m_bIdleOn)
			TheCamera.m_uiTimeWeEnteredIdle = CTimer::GetTimeInMilliseconds();
	} else {
		WidenCarFOVWithSpeed(cam, car, isCarOrBike);
	}
}

static void
RequestLookingBehind(CCam *cam, CPad *pad)
{
	if (pad->GetLookBehindForCar())
		if (cam->DirectionWasLooking == LOOKING_FORWARD || !cam->LookingBehind)
			TheCamera.m_bCamDirectlyInFront = true;
}

static void
RequestLookingForward(CCam *cam, CPad *pad)
{
	if (!IsPlayerLookingAway(pad))
		if (cam->DirectionWasLooking != LOOKING_FORWARD)
			TheCamera.m_bCamDirectlyBehind = true;
}

static float
ShortenDistForNearZoom(uint8 camSetArrPos, float minDistForVehType)
{
	if (IsNearZoomOnRoad(camSetArrPos)) {
		minDistForVehType = minDistForVehType * 0.65f;
	}
	return minDistForVehType;
}

static float
WrapToPositiveAngle(float angle)
{
	angle = CGeneral::LimitRadianAngle(angle);
	if (angle < 0.0f)
		angle += TWOPI;
	return angle;
}

static void
CorrectCarCamAlpha(CCam *cam, float zoomModeAlphaOffset, bool &alphaCorrected, float &yMovement)
{
	if (nPreviousMode != CCam::MODE_CAM_ON_A_STRING)
		alphaCorrected = false;

	if (!alphaCorrected && Abs(zoomModeAlphaOffset + cam->Alpha) > 0.05f) {
		yMovement = (-zoomModeAlphaOffset - cam->Alpha) * 0.05f;
	} else
		alphaCorrected = true;
}

// LCS cam hehe
static void
TurnOutOfGarage(CCam *cam)
{
	float invHeading = Atan2(cam->Front.y, cam->Front.x);
	if (invHeading < 0.0f)
		invHeading += TWOPI;

	cam->Beta = invHeading + PI;
}

static void
RaiseCarCamTarget(CVector &TargetCoors, float radiusToStayOutside, float &newDistance, float &zoomModeAlphaOffset)
{
	if (radiusToStayOutside > 0.0f) {
		TargetCoors.z += radiusToStayOutside;
		newDistance += radiusToStayOutside;
		zoomModeAlphaOffset += 0.3f / newDistance * radiusToStayOutside;
	}
}

static void
TurnTurret(float angleToFace, CVehicle *car, float &carGunLR)
{
	if (car->GetModelIndex() == MI_RHINO && carGunLR != angleToFace) {
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_TANK_TURRET_ROTATE, Abs(angleToFace - carGunLR));
	}
	carGunLR = angleToFace;

	if (carGunLR < -PI) {
		carGunLR += TWOPI;
	} else if (carGunLR > PI) {
		carGunLR -= TWOPI;
	}
}

static void
LimitTurretHeight(float &carGunUD)
{
	float turretMinY = -DEGTORAD(20.0f);
	float turretMaxY = DEGTORAD(20.0f);
	if (turretMinY <= carGunUD) {
		if (carGunUD > turretMaxY)
			carGunUD = turretMaxY;
	} else {
		carGunUD = turretMinY;
	}
}

static void
RaiseTurret(CVehicle *car, CVector &hi)
{
	float &carGunUD = ((CAutomobile*)car)->m_fCarGunUD;

	float alphaToFace = Atan2(hi.z, hi.Magnitude2D()) + DEGTORAD(15.0f);
	float neededAlphaTurn = alphaToFace - carGunUD;
	float alphaTurnPerFrame = CTimer::GetTimeStep() * 0.02f;

	if (neededAlphaTurn > alphaTurnPerFrame) {
		float neededTurn = alphaTurnPerFrame;
		carGunUD = neededTurn + carGunUD;
	} else {
		if (neededAlphaTurn >= -alphaTurnPerFrame) {
			carGunUD = alphaToFace;
		} else {
			carGunUD = carGunUD - alphaTurnPerFrame;
		}
	}

	LimitTurretHeight(carGunUD);
}

static float
TurnTurretTowards(float angleToFace, CVehicle *car, float &carGunLR)
{
	float neededTurn = angleToFace - carGunLR;
	float turnPerFrame = CTimer::GetTimeStep() * (car->GetModelIndex() == MI_FIRETRUCK ? 0.05f : 0.015f);
	if (neededTurn <= turnPerFrame) {
		if (neededTurn < -turnPerFrame)
			angleToFace = carGunLR - turnPerFrame;
	} else {
		angleToFace = turnPerFrame + carGunLR;
	}

	TurnTurret(angleToFace, car, carGunLR);
	return neededTurn;
}

static void
SetFrontAndDirections(CCam *cam)
{
	cam->Front.x = -(Cos(cam->Beta) * Cos(cam->Alpha));
	cam->Front.y = -(Sin(cam->Beta) * Cos(cam->Alpha));
	cam->Front.z = Sin(cam->Alpha);
	cam->GetVectorsReadyForRW();
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
}

static void
ChangeBetaByStep(CCam *cam, float betaSpeedFromStickX, bool mouseChangesBeta)
{
	float betaChangePerFrame;
	if (mouseChangesBeta)
		betaChangePerFrame = betaSpeedFromStickX;
	else
		betaChangePerFrame = CTimer::GetTimeStep() * cam->BetaSpeed;
	cam->Beta = betaChangePerFrame + cam->Beta;
}

static CVector
TurnTurretWithCam(CCam *cam, CVehicle *car)
{
	float &carGunLR = ((CAutomobile*)car)->m_fCarGunLR;
	CVector hi = Multiply3x3(cam->Front, car->GetMatrix());

	// III/VC's firetruck turret angle is reversed
	float angleToFace = (car->GetModelIndex() == MI_FIRETRUCK ? -hi.Heading() : hi.Heading());

	if (angleToFace <= carGunLR + PI) {
		if (angleToFace < carGunLR - PI)
			angleToFace = angleToFace + TWOPI;
	} else {
		angleToFace = angleToFace - TWOPI;
	}

	float neededTurn = TurnTurretTowards(angleToFace, car, carGunLR);
	return hi;
}

static void
SetFrontAndTurret(CCam *cam, const CVector&CameraTarget, const CVector &TargetCoors, CVehicle *car)
{
	KeepCamAboveWater(cam, CameraTarget);
	cam->Front = TargetCoors - cam->Source;

	// -------- LCS specific part ends

	cam->GetVectorsReadyForRW();
	// SA
	// gTargetCoordsForLookingBehind = TargetCoors;

	// SA code from CAutomobile::TankControl/FireTruckControl.
	if (car->GetModelIndex() == MI_RHINO || car->GetModelIndex() == MI_FIRETRUCK) {

		CVector hi = TurnTurretWithCam(cam, car);

		// Because firetruk turret also has Y movement
		if (car->GetModelIndex() == MI_FIRETRUCK) {
			RaiseTurret(car, hi);
		}
	}
}

static bool
ShouldCorrectAlpha(CVehicle *car, bool isCar, float &xMovement, float &yMovement)
{
	bool correctAlpha = true;
	//	if (SA checks if we aren't in work car, why?) {
	if (!isCar || car->GetModelIndex() != MI_YARDIE) {
		correctAlpha = false;
	}
	else {
		xMovement = 0.0f;
		yMovement = 0.0f;
	}
	return correctAlpha;
}

static void
PlaceCamBehindCar(CCam *cam, CVehicle *car)
{
	cam->ResetStatics = false;
	cam->Rotating = false;
	cam->m_bCollisionChecksOn = true;
	// TheCamera.m_bResetOldMatrix = 1;

	// Garage exit cam is not working well in III...
	// if (!TheCamera.m_bJustCameOutOfGarage) // && !sthForScript)
	// {
	TurnCamBehindCar(cam, car);
}

static void
ApplyCarCamAngles(CCam *cam, float &lastAlpha, float &lastBeta)
{
	// Prevent unsignificant angle changes
	IgnoreTinyAngleChange(cam->Alpha, lastAlpha);

	IgnoreTinyAngleChange(cam->Beta, lastBeta);

	SetFrontAndDirections(cam);
}

static void
IgnoreMovementUnlessForward(uint8 nextDirectionIsForward, float &xMovement, float &yMovement)
{
	if (!nextDirectionIsForward) {
		yMovement = 0.0f;
		xMovement = 0.0f;
	}
}

static CVector
FindPosBehind(const CVector &TargetCoors, const CVector &nextFront, float distance)
{
	return TargetCoors - nextFront * distance;
}

static void
SlowDownUpwardMovement(float &yMovement)
{
	if (yMovement > 0.0)
		yMovement = yMovement * 0.5;
}

static void
FindAlphaOffsetOfZoom(CVehicle *car, bool isHeli, uint8 alphaArrPos, float &zoomModeAlphaOffset)
{
	static float ZmOneAlphaOffsetLCS[] = { 0.12f, 0.08f, 0.15f, 0.08f, 0.08f };
	static float ZmTwoAlphaOffsetLCS[] = { 0.1f, 0.08f, 0.3f, 0.08f, 0.08f };
	static float ZmThreeAlphaOffsetLCS[] = { 0.065f, 0.05f, 0.15f, 0.06f, 0.08f };

	if (isHeli && car->GetStatus() == STATUS_PLAYER_REMOTE)
		zoomModeAlphaOffset = ZmTwoAlphaOffsetLCS[alphaArrPos];
	else {
		switch ((int)TheCamera.CarZoomIndicator) {
			// near
		case CAM_ZOOM_1:
			zoomModeAlphaOffset = ZmOneAlphaOffsetLCS[alphaArrPos];
			break;
			// mid
		case CAM_ZOOM_2:
			zoomModeAlphaOffset = ZmTwoAlphaOffsetLCS[alphaArrPos];
			break;
			// far
		case CAM_ZOOM_3:
			zoomModeAlphaOffset = ZmThreeAlphaOffsetLCS[alphaArrPos];
			break;
		default:
			break;
		}
	}
}

static void
RaiseCarCamInPlaces(CCam *cam, uint8 camSetArrPos)
{
	if (camSetArrPos == 5 && cam->Source.z < 1.0f) // RC Bandit and Baron
		cam->Source.z = 1.0f;

	// Obviously some specific place in LC
	if (cam->Source.x > 11.0f && cam->Source.x < 91.0f) {
		if (cam->Source.y > -680.0f && cam->Source.y < -600.0f && cam->Source.z < 24.4f)
			cam->Source.z = 24.4f;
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
	bool isCar = car->IsCar() && !isPlane && !isHeli && !isBike;

	CPad* pad = CPad::GetPad(0);

	// Next direction is non-existent in III
	uint8 nextDirectionIsForward = !IsPlayerLookingAway(pad) &&
		DirectionWasLooking == LOOKING_FORWARD;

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

	if (!isHeli || car->GetStatus() == STATUS_PLAYER_REMOTE) {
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
	if (ShouldResetCarCam(this)) {
		PlaceCamBehindCar(this, car);
		// }

		m_aTargetHistoryPosOne = TargetCoors - nextDistance * Front;

		m_aTargetHistoryPosTwo = TargetCoors - newDistance * Front;

		m_nCurrentHistoryPoints = 0;
		if (!TheCamera.m_bJustCameOutOfGarage) // && !sthForScript)
			Alpha = -zoomModeAlphaOffset;
	}

	Front = TargetCoors - m_aTargetHistoryPosOne;
	Front.Normalise();

	float betaChangeMult1 = CTimer::GetTimeStep() * CARCAM_SET[camSetArrPos][10];
	float betaChangeLimit = CTimer::GetTimeStep() * CARCAM_SET[camSetArrPos][11];

	float targetBeta = FindCarTargetBeta(this, car, betaChangeMult1, betaChangeLimit);

	float carPosChange = (TargetCoors - m_aTargetHistoryPosTwo).Magnitude();
	if (carPosChange < newDistance && newDistance > minDistForThisCar) {
		newDistance = Max(minDistForThisCar, carPosChange);
	}
	float maxAlphaAllowed = CARCAM_SET[camSetArrPos][13];

	// Originally this is to prevent camera enter into car while we're stopping, but what about moving???
	// This is also original LCS and SA bug, or some attempt to fix lag. We'll never know

	// if (car->m_vecMoveSpeed.MagnitudeSqr() < sq(0.2f))
		if (car->GetModelIndex() != MI_FIRETRUCK) {
			// if (!isBike || GetMysteriousWheelRelatedThingBike(car) > 3)
				// if (!isHeli && (!isPlane || car->GetWheelsOnGround())) {

					if (IsCamAboveCar(this, car)) {
						maxAlphaAllowed = FindMaxAlphaAboveCar(this, car, TargetCoors, isCar);
					}
				}

	float targetAlpha = Asin(Clamp(Front.z, -1.0f, 1.0f)) - zoomModeAlphaOffset;
	targetAlpha = LimitToRange(targetAlpha, -CARCAM_SET[camSetArrPos][14], maxAlphaAllowed);
	float maxAlphaBlendAmount = CTimer::GetTimeStep() * CARCAM_SET[camSetArrPos][6];
	float targetAlphaBlendAmount = (1.0f - Pow(CARCAM_SET[camSetArrPos][5], CTimer::GetTimeStep())) * (targetAlpha - Alpha);
	targetAlphaBlendAmount = LimitToRange(targetAlphaBlendAmount, -maxAlphaBlendAmount, maxAlphaBlendAmount);

	// Using GetCarGun(LR/UD) will give us same unprocessed RightStick value as SA
	float stickX = -(pad->GetCarGunLeftRight());
	float stickY = -pad->GetCarGunUpDown();

	// In SA this is for not let num2/num8 move camera when Keyboard & Mouse controls are used.
	// if (CCamera::m_bUseMouse3rdPerson)
	//	stickY = 0.0f;
#ifdef INVERT_LOOK_FOR_PAD
	if (CPad::bInvertLook4Pad)
		stickY = -stickY;
#endif

	float xMovement = Abs(stickX) * (FOV / 80.0f * 5.f / 70.f) * stickX * 0.007f * 0.007f;
	float yMovement = Abs(stickY) * (FOV / 80.0f * 3.f / 70.f) * stickY * 0.007f * 0.007f;

	bool correctAlpha = ShouldCorrectAlpha(car, isCar, xMovement, yMovement);
	//	} else
	//		yMovement = 0.0;

	IgnoreMovementUnlessForward(nextDirectionIsForward, xMovement, yMovement);

	if (camSetArrPos == 0 || camSetArrPos == 7) {
		// This is not working on cars as SA
		// Because III/VC doesn't have any buttons tied to LeftStick if you're not in Classic Configuration, using Dodo or using GInput/Pad, so :shrug:
		AddSteeringToCamMovement(this, pad, car, yMovement);
	}

	SlowDownUpwardMovement(yMovement);

	bool mouseChangesBeta = false;

#ifdef GTA_PC_CONTROLS
	// FIX: Disable mouse movement in drive-by, it's buggy. Original SA bug.
	if (IsMouseControllingCarCam(pad, nextDirectionIsForward)) {
		float mouseY = pad->GetMouseY() * 2.0f;
		float mouseX = pad->GetMouseX() * -2.0f;

		// If you want an ability to toggle free cam while steering with mouse, you can add an OR after DisableMouseSteering.
		// There was a pad->NewState.m_bVehicleMouseLook in SA, which doesn't exists in III.

		if (IsMouseTurningCarCam(mouseX, mouseY)) {
			yMovement = mouseY * FOV / 80.0f * TheCamera.m_fMouseAccelHorzntl; // Same as SA, horizontal sensitivity.
			BetaSpeed = 0.0;
			AlphaSpeed = 0.0;
			xMovement = mouseX * FOV / 80.0f * TheCamera.m_fMouseAccelHorzntl;
			targetAlpha = Alpha;
			stepsLeftToChangeBetaByMouse = 1.0f * 50.0f;
			mouseChangesBeta = true;
		} else if (stepsLeftToChangeBetaByMouse > 0.0f) {
			// Finish rotation by decreasing speed when we stopped moving mouse
			BetaSpeed = 0.0;
			AlphaSpeed = 0.0;
			yMovement = 0.0;
			xMovement = 0.0;
			targetAlpha = Alpha;
			stepsLeftToChangeBetaByMouse = Max(0.0f, stepsLeftToChangeBetaByMouse - CTimer::GetTimeStep());
			mouseChangesBeta = true;
		}
	}
#endif

	if (correctAlpha) {
		CorrectCarCamAlpha(this, zoomModeAlphaOffset, alphaCorrected, yMovement);
	}
	float alphaSpeedFromStickY = yMovement * CARCAM_SET[camSetArrPos][12];
	float betaSpeedFromStickX = xMovement * CARCAM_SET[camSetArrPos][12];

	float newAngleSpeedMaxBlendAmount = CARCAM_SET[camSetArrPos][9];
	float angleChangeStep = Pow(CARCAM_SET[camSetArrPos][8], CTimer::GetTimeStep());
	float targetBetaWithStickBlendAmount = betaSpeedFromStickX + (targetBeta - Beta) / Max(CTimer::GetTimeStep(), 1.0f);

	UpdateCarBetaSpeed(this, targetBetaWithStickBlendAmount, newAngleSpeedMaxBlendAmount, angleChangeStep);

	ChangeBetaByStep(this, betaSpeedFromStickX, mouseChangesBeta);

	if (TheCamera.m_bJustCameOutOfGarage) {
		TurnOutOfGarage(this);
	}

	Beta = WrapToPositiveAngle(Beta);

	if (ShouldLowerCarCam(camSetArrPos, targetAlpha, Alpha, carPosChange, newDistance)) {
		if (isCar && ((CAutomobile*)car)->m_nWheelsOnGround > 1)
			// || isBike && GetMysteriousWheelRelatedThingBike(car) > 1)
			alphaSpeedFromStickY += (targetAlpha - Alpha) * 0.075f;
	}

	UpdateCarAlphaSpeed(this, alphaSpeedFromStickY, newAngleSpeedMaxBlendAmount, angleChangeStep);

		float alphaWithSpeedAccounted;
		if (mouseChangesBeta) {
			alphaWithSpeedAccounted = alphaSpeedFromStickY + targetAlpha;
				Alpha += alphaSpeedFromStickY;
		} else {
			alphaWithSpeedAccounted = CTimer::GetTimeStep() * AlphaSpeed + targetAlpha;
			Alpha += targetAlphaBlendAmount;
		}

	LimitCarCamAlpha(this, -CARCAM_SET[camSetArrPos][14], maxAlphaAllowed);

	ApplyCarCamAngles(this, lastAlpha, lastBeta);

	Source = TargetCoors - newDistance * Front;

	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	m_aTargetHistoryPosThree = m_aTargetHistoryPosOne;
	float nextAlpha = alphaWithSpeedAccounted + zoomModeAlphaOffset;
	float nextFrontX = -(Cos(Beta) * Cos(nextAlpha));
	float nextFrontY = -(Sin(Beta) * Cos(nextAlpha));
	float nextFrontZ = Sin(nextAlpha);

	CVector nextFront(nextFrontX, nextFrontY, nextFrontZ);
	m_aTargetHistoryPosOne = FindPosBehind(TargetCoors, nextFront, nextDistance);
	m_aTargetHistoryPosTwo = FindPosBehind(TargetCoors, nextFront, newDistance);

	// SA calls SetColVarsVehicle in here
	if (nextDirectionIsForward) {

		// LCS uses exactly the same collision code as FollowPedWithMouse, so we will do so.

		// This is only in LCS!
		float timestepFactor = Pow(0.99f, CTimer::GetTimeStep());
		dontCollideWithCars = (timestepFactor * dontCollideWithCars) + ((1.0f - timestepFactor) * car->m_vecMoveSpeed.Magnitude());

		// Clip Source and fix near clip
		CColPoint colPoint;
		CEntity* entity;
		CWorld::pIgnoreEntity = CamTargetEntity;
		if(CWorld::ProcessLineOfSight(TargetCoors, Source, colPoint, entity, true, dontCollideWithCars < 0.1f, false, true, false, true, true) && !IS_TRAFFIC_LIGHT(entity)){
			float PedColDist = (TargetCoors - colPoint.point).Magnitude();
			float ColCamDist = newDistance - PedColDist;
			if(entity->IsPed() && ColCamDist > DEFAULT_NEAR + 0.1f){
				// Ped in the way but not clipping through
				if(CWorld::ProcessLineOfSight(colPoint.point, Source, colPoint, entity, true, dontCollideWithCars < 0.1f, false, true, false, true, true) || IS_TRAFFIC_LIGHT(entity)){
					PedColDist = (TargetCoors - colPoint.point).Magnitude();
					Source = colPoint.point;
					if(PedColDist < DEFAULT_NEAR + 0.3f)
						RwCameraSetNearClipPlane(Scene.camera, Max(PedColDist-0.3f, 0.05f));
				}else{
					RwCameraSetNearClipPlane(Scene.camera, Min(ColCamDist-0.35f, DEFAULT_NEAR));
				}
			}else{
				Source = colPoint.point;
				if(PedColDist < DEFAULT_NEAR + 0.3f)
					RwCameraSetNearClipPlane(Scene.camera, Max(PedColDist-0.3f, 0.05f));
			}
		}

		CWorld::pIgnoreEntity = nil;

		// If we're seeing blue hell due to camera intersects some surface, fix it.
		// SA and LCS have this unrolled.

		MoveCamOutOfWalls(this, TargetCoors);
#undef IS_TRAFFIC_LIGHT
	}
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;

	// ------- LCS specific part starts

	RaiseCarCamInPlaces(this, camSetArrPos);

	SetFrontAndTurret(this, CameraTarget, TargetCoors, car);
}
#endif
