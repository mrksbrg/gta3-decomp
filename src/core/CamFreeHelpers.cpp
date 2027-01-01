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

extern int nPreviousMode;
extern float fStickSens;
extern float fTweakFOV;
#define IS_TRAFFIC_LIGHT(ent) (ent->IsObject() && (IsStreetLight(ent->GetModelIndex())))

#ifdef FREE_CAM
void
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
	WellBufferMe(cam->m_fTargetBeta, { &cam->Beta, &cam->BetaSpeed }, { 0.1f, 0.06f }, true);
	float DeltaBeta = cam->m_fTargetBeta - cam->Beta;
	while(DeltaBeta >= PI) DeltaBeta -= 2*PI;
	while(DeltaBeta < -PI) DeltaBeta += 2*PI;
	if(Abs(DeltaBeta) < 0.06f)
		cam->Rotating = false;
}

void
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

	WellBufferMe(TargetAlpha, { &cam->Alpha, &cam->AlphaSpeed }, { 0.2f, 0.1f }, true);

	if(CPad::GetPad(0)->ForceCameraBehindPlayer() || Shooting){
		cam->m_fTargetBeta = TargetOrientation;
		cam->Rotating = true;
	}

	if(cam->Rotating){
		RotateBehindPlayer(cam);
	}
}

void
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

void
SetNearClipForPedCol(float PedColDist)
{
	if(PedColDist < DEFAULT_NEAR + 0.3f)
		RwCameraSetNearClipPlane(Scene.camera, Max(PedColDist-0.3f, 0.05f));
}

void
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

void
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

bool
IsShootingWithAim(CCam *cam)
{
	bool Shooting = IsFollowedPedShooting(cam);
	if(HasDetonatorOrBat(cam))
		Shooting = false;
	return Shooting;
}

void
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

CEntity *
MovePedCamOutOfWalls(CCam *cam, const CVector &TargetCoors)
{
	CEntity *entity;
	CWorld::pIgnoreEntity = nil;

	float ViewPlaneHeight = Tan(DEGTORAD(cam->FOV) / 2.0f);
	float ViewPlaneWidth = ViewPlaneHeight * CDraw::FindAspectRatio() * fTweakFOV;
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	float radius = ViewPlaneWidth*Near;
	entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, { true, true, false, true, false, false });
	int i = 0;
	while(entity){
		MoveCloserToPed(cam, Near, ViewPlaneWidth, TargetCoors);

		// Keep testing
		Near = RwCameraGetNearClipPlane(Scene.camera);
		radius = ViewPlaneWidth*Near;
		entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, { true, true, false, true, false, false });

		i++;
		if(i > 5)
			entity = nil;
	}

	cam->GetVectorsReadyForRW();
	return entity;
}

void
MovePedCamToCollision(CCam *cam, float PedColDist, const CColPoint &colPoint)
{
	cam->Source = colPoint.point;
	if(PedColDist < DEFAULT_NEAR + 0.3f)
		RwCameraSetNearClipPlane(Scene.camera, Max(PedColDist-0.3f, 0.05f));
}

bool
ShouldResetCarCam(CCam *cam)
{
	return cam->ResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront;
}

static bool
IsNearZoomOnRoad(uint8 camSetArrPos)
{
	return TheCamera.CarZoomIndicator == CAM_ZOOM_1 && (camSetArrPos < 2 || camSetArrPos == 7);
}

bool
ShouldLowerCarCam(uint8 camSetArrPos, const CCarCamAlpha &alpha, float carPosChange, float newDistance)
{
	return (camSetArrPos <= 1 || camSetArrPos == 7) && alpha.target < alpha.current && carPosChange >= newDistance;
}

#ifdef GTA_PC_CONTROLS
bool
IsMouseControllingCarCam(CPad *pad, uint8 nextDirectionIsForward)
{
	return /*bFreeMouseCam &&*/ CCamera::m_bUseMouse3rdPerson && !pad->ArePlayerControlsDisabled() && nextDirectionIsForward;
}

bool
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

bool
IsCamAboveCar(CCam *cam, CVehicle *car)
{
	CVector left = CrossProduct(car->GetForward(), CVector(0.0f, 0.0f, 1.0f));
	left.Normalise();
	CVector up = CrossProduct(left, car->GetForward());
	up.Normalise();
	float lookingUp = DotProduct(up, cam->Front);
	return lookingUp > 0.0f;
}

float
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

void
AddSteeringToCamMovement(CCam *cam, CPad *pad, CVehicle *car, float &yMovement)
{
	if (Abs(pad->GetSteeringUpDown()) > 120.0f) {
		if (car->pDriver && car->pDriver->m_objective != OBJECTIVE_LEAVE_CAR) {
			yMovement += Abs(pad->GetSteeringUpDown()) * (cam->FOV / 80.0f * 3.f / 70.f) * pad->GetSteeringUpDown() * 0.007f * 0.007f * 0.5;
		}
	}
}

void
MoveCamOutOfWalls(CCam *cam, const CVector &TargetCoors)
{
	float ViewPlaneHeight = Tan(DEGTORAD(cam->FOV) / 2.0f);
	float ViewPlaneWidth = ViewPlaneHeight * CDraw::FindAspectRatio() * fTweakFOV;
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	float radius = ViewPlaneWidth*Near;
	CEntity *entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, { true, true, false, true, false, true });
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
		entity = CWorld::TestSphereAgainstWorld(cam->Source + cam->Front*Near, radius, nil, { true, true, false, true, false, true });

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

float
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

uint8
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

float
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

void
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

void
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

bool
IsPlayerLookingAway(CPad *pad)
{
	return pad->GetLookBehindForCar() || pad->GetLookBehindForPed() || pad->GetLookLeft() || pad->GetLookRight();
}

void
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

void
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

void
RequestLookingBehind(CCam *cam, CPad *pad)
{
	if (pad->GetLookBehindForCar())
		if (cam->DirectionWasLooking == LOOKING_FORWARD || !cam->LookingBehind)
			TheCamera.m_bCamDirectlyInFront = true;
}

void
RequestLookingForward(CCam *cam, CPad *pad)
{
	if (!IsPlayerLookingAway(pad))
		if (cam->DirectionWasLooking != LOOKING_FORWARD)
			TheCamera.m_bCamDirectlyBehind = true;
}

float
ShortenDistForNearZoom(uint8 camSetArrPos, float minDistForVehType)
{
	if (IsNearZoomOnRoad(camSetArrPos)) {
		minDistForVehType = minDistForVehType * 0.65f;
	}
	return minDistForVehType;
}

float
WrapToPositiveAngle(float angle)
{
	angle = CGeneral::LimitRadianAngle(angle);
	if (angle < 0.0f)
		angle += TWOPI;
	return angle;
}

void
CorrectCarCamAlpha(CCam *cam, float zoomModeAlphaOffset, bool &alphaCorrected, float &yMovement)
{
	if (nPreviousMode != CCam::MODE_CAM_ON_A_STRING)
		alphaCorrected = false;

	if (!alphaCorrected && Abs(zoomModeAlphaOffset + cam->Alpha) > 0.05f) {
		yMovement = (-zoomModeAlphaOffset - cam->Alpha) * 0.05f;
	} else
		alphaCorrected = true;
}

void
TurnOutOfGarage(CCam *cam)
{
	float invHeading = Atan2(cam->Front.y, cam->Front.x);
	if (invHeading < 0.0f)
		invHeading += TWOPI;

	cam->Beta = invHeading + PI;
}

void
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

void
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

void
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

bool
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

void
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

void
ApplyCarCamAngles(CCam *cam, float &lastAlpha, float &lastBeta)
{
	// Prevent unsignificant angle changes
	IgnoreTinyAngleChange(cam->Alpha, lastAlpha);

	IgnoreTinyAngleChange(cam->Beta, lastBeta);

	SetFrontAndDirections(cam);
}

void
IgnoreMovementUnlessForward(uint8 nextDirectionIsForward, float &xMovement, float &yMovement)
{
	if (!nextDirectionIsForward) {
		yMovement = 0.0f;
		xMovement = 0.0f;
	}
}

CVector
FindPosBehind(const CVector &TargetCoors, const CVector &nextFront, float distance)
{
	return TargetCoors - nextFront * distance;
}

void
SlowDownUpwardMovement(float &yMovement)
{
	if (yMovement > 0.0)
		yMovement = yMovement * 0.5;
}

void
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

static bool
IsCarCamTooLowInPlace(CCam *cam)
{
	return cam->Source.y > -680.0f && cam->Source.y < -600.0f && cam->Source.z < 24.4f;
}

void
RaiseCarCamInPlaces(CCam *cam, uint8 camSetArrPos)
{
	if (camSetArrPos == 5 && cam->Source.z < 1.0f) // RC Bandit and Baron
		cam->Source.z = 1.0f;

	// Obviously some specific place in LC
	if (cam->Source.x > 11.0f && cam->Source.x < 91.0f) {
		if (IsCarCamTooLowInPlace(cam))
			cam->Source.z = 24.4f;
	}
}
#endif
