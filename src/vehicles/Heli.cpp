#include "common.h"
#include "main.h"

#include "General.h"
#include "Darkel.h"
#include "Stats.h"
#include "SurfaceTable.h"
#include "ModelIndices.h"
#include "Streaming.h"
#include "Camera.h"
#include "VisibilityPlugins.h"
#include "ZoneCull.h"
#include "Particle.h"
#include "Shadows.h"
#include "Coronas.h"
#include "Explosion.h"
#include "Timecycle.h"
#include "TempColModels.h"
#include "World.h"
#include "WaterLevel.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Object.h"
#include "HandlingMgr.h"
#include "Heli.h"
#ifdef FIX_BUGS
#include "Replay.h"
#endif
#include "HeliShared.h"

CHeli *CHeli::pHelis[NUM_HELIS];
int16 CHeli::NumRandomHelis;
uint32 CHeli::TestForNewRandomHelisTimer;
int16 CHeli::NumScriptHelis;	// unused
bool CHeli::CatalinaHeliOn;
bool CHeli::CatalinaHasBeenShotDown;
bool CHeli::ScriptHeliOn;

CHeli::CHeli(int32 id, uint8 CreatedBy)
 : CVehicle(CreatedBy)
{
	int i;

	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(id);
	m_vehType = VEHICLE_TYPE_HELI;
	pHandling = mod_HandlingManager.GetHandlingData((tVehicleType)mi->m_handlingId);
	SetModelIndex(id);
	m_heliStatus = HELI_STATUS_HOVER;
	m_pathState = 0;

	m_fMass = 100000000.0f;
	m_fTurnMass = 100000000.0f;
	m_fAirResistance = 0.9994f;
	m_fElasticity = 0.05f;

	m_nHeliId = 0;
	m_fRotorRotation = 0.0f;
	m_nBulletDamage = 0;
	m_fAngularSpeed = 0.0f;
	m_fRotation = 0.0f;
	m_nSearchLightTimer = CTimer::GetTimeInMilliseconds();
	for(i = 0; i < 6; i++){
		m_aSearchLightHistoryX[i] = 0.0f;
		m_aSearchLightHistoryY[i] = 0.0f;
	}

	for(i = 0; i < 8; i++)
		m_fHeliDustZ[i] = -50.0f;

	m_nPoliceShoutTimer = CTimer::GetTimeInMilliseconds();
	SetStatus(STATUS_HELI);
	m_bTestRight = true;
	m_fTargetOffset = 0.0f;
	m_fSearchLightX = m_fSearchLightY = 0.0f;

	// BUG: not in game but gets initialized to CDCDCDCD in debug
	m_nLastShotTime = 0;
}

void
CHeli::SetModelIndex(uint32 id)
{
	int i;

	CVehicle::SetModelIndex(id);
	for(i = 0; i < NUM_HELI_NODES; i++)
		m_aHeliNodes[i] = nil;
	CClumpModelInfo::FillFrameArray(GetClump(), m_aHeliNodes);
}

static float CatalinaTargetX[7] = { -478.0, -677.0, -907.0, -1095.0, -1152.0, -1161.0, -1161.0 };
static float CatalinaTargetY[7] = { 227.0, 206.0, 210.0, 242.0, 278.0, 341.0, 341.0 };
static float CatalinaTargetZ[7] = { 77.0, 66.0, 60.0, 53.0, 51.0, 46.0, 30.0 };
static float DamPathX[6] = { -1191.0, -1176.0, -1128.0, -1072.0, -1007.0, -971.0 };
static float DamPathY[6] = { 350.0, 388.0, 429.0, 447.0, 449.0, 416.0 };
static float DamPathZ[6] = { 42.0, 37.0, 28.0, 28.0, 31.0, 33.0 };
static float ShortPathX[4] = { -974.0, -1036.0, -1112.0, -1173.0 };
static float ShortPathY[4] = { 340.0, 312.0, 317.0, 294.0 };
static float ShortPathZ[4] = { 41.0, 38.0, 32.0, 39.0 };
static float LongPathX[7] = { -934.0, -905.0, -906.0, -1063.0, -1204.0, -1233.0, -1207.0 };
static float LongPathY[7] = { 371.0, 362.0, 488.0, 548.0, 451.0, 346.0, 308.0 };
static float LongPathZ[7] = { 57.0, 90.0, 105.0, 100.0, 81.0, 79.0, 70.0 };

static int PathPoint;

static void
AddBombSplash(const CVector &bombPos)
{
	int i;

	CVector dir;
	for(i = 0; i < 16; i++){
		dir.x = ((CGeneral::GetRandomNumber()&0xFF)-127)*0.001f;
		dir.y = ((CGeneral::GetRandomNumber()&0xFF)-127)*0.001f;
		dir.z = 0.5f;
		CParticle::AddParticle(PARTICLE_BOAT_SPLASH, bombPos, dir, nil, 0.2f);
	}
}

static void
UpdateHeight(CHeli *heli)
{
	if(heli->m_heliStatus == HELI_STATUS_FLY_AWAY)
		heli->m_fTargetZ = 1000.0f;
	if((CTimer::GetTimeInMilliseconds() + 800*heli->m_nHeliId) & 0x800)
		heli->m_fTargetZ += 2.0f;
	heli->m_fTargetZ += heli->m_nHeliId*5.0f;

	// Find z speed
	float targetSpeedZ = (heli->m_fTargetZ - heli->GetPosition().z)*0.01f;
	float speedDiffZ = targetSpeedZ - heli->m_vecMoveSpeed.z;
	float speedIncZ = CTimer::GetTimeStep()*0.001f;
	if(heli->m_heliStatus == HELI_STATUS_FLY_AWAY)
		speedIncZ *= 1.5f;
	if(Abs(speedDiffZ) < speedIncZ)
		heli->m_vecMoveSpeed.z = targetSpeedZ;
	else if(speedDiffZ < 0.0f)
		heli->m_vecMoveSpeed.z -= speedIncZ;
	else
		heli->m_vecMoveSpeed.z += speedIncZ*1.5f;
	heli->GetMatrix().GetPosition().z += heli->m_vecMoveSpeed.z*CTimer::GetTimeStep();
}

static void
TargetPathNode(CHeli *heli, CVector &target)
{
	target.x = CatalinaTargetX[heli->m_pathState];
	target.y = CatalinaTargetY[heli->m_pathState];
	target.z = CatalinaTargetZ[heli->m_pathState];
	if((target - heli->GetPosition()).Magnitude() < 9.0f)
		heli->m_pathState++;
}

static void
MoveRight(CHeli *heli, const CVector2D &vTargetDist, CVector2D &targetSpeed)
{
	if(heli->m_heliStatus == HELI_STATUS_SHOT_DOWN){
		heli->m_fTargetOffset -= CTimer::GetTimeStep()*0.05f;
		targetSpeed.x -= -vTargetDist.x*0.15f;
		targetSpeed.y -= vTargetDist.y*0.15f;
	}else{
		targetSpeed.x -= -vTargetDist.x*0.05f;
		targetSpeed.y -= vTargetDist.y*0.05f;
	}
}

static void
MoveLeft(CHeli *heli, const CVector2D &vTargetDist, CVector2D &targetSpeed)
{
	if(heli->m_heliStatus == HELI_STATUS_SHOT_DOWN){
		heli->m_fTargetOffset -= CTimer::GetTimeStep()*0.05f;
		targetSpeed.x += -vTargetDist.x*0.15f;
		targetSpeed.y += vTargetDist.y*0.15f;
	}else{
		targetSpeed.x += -vTargetDist.x*0.05f;
		targetSpeed.y += vTargetDist.y*0.05f;
	}
}

static void
ChooseTargetAngularSpeed(float rotationDiff, float &targetAngularSpeed)
{
	while(rotationDiff < -3.14f) rotationDiff += 6.28f;
	while(rotationDiff > 3.14f) rotationDiff -= 6.28f;
	if(Abs(rotationDiff) > 0.4f){
		if(rotationDiff < 0.0f)
			targetAngularSpeed = -0.2f;
		else
			targetAngularSpeed = 0.2f;
	}else
		targetAngularSpeed = 0.0f;
}

static void
ChooseShootTimeout(int &shootTimeout)
{
	switch (FindPlayerPed()->m_pWanted->GetWantedLevel()) {
	case 0:
	case 1:
	case 2: shootTimeout = 999999; break;
	case 3: shootTimeout = 10000; break;
	case 4: shootTimeout = 5000; break;
	case 5: shootTimeout = 3500; break;
	case 6: shootTimeout = 2000; break;
	}
}

static void
TargetPlayerOrFlyAway(CHeli *heli, CVector2D &vTargetDist)
{
	vTargetDist = FindPlayerCoors() - heli->GetPosition();
	heli->m_fTargetZ = FindPlayerCoors().z;

	// Heli flies away to (0, 0)
	if(heli->m_heliStatus == HELI_STATUS_FLY_AWAY && heli->GetPosition().z > 20.0f){
		vTargetDist.x = 0.0f - heli->GetPosition().x;
		vTargetDist.y = 0.0f - heli->GetPosition().y;
	}
}

static void
SetHeliMatrix(CHeli *heli)
{
	CVector up(3.0f*heli->m_vecMoveSpeed.x, 3.0f*heli->m_vecMoveSpeed.y, 1.0f);
	up.Normalise();
	CVector fwd(-Cos(heli->m_fRotation), -Sin(heli->m_fRotation), 0.0f);	// not really forward
	CVector right = CrossProduct(up, fwd);
	fwd = CrossProduct(up, right);
	heli->GetRight() = right;
	heli->GetForward() = fwd;
	heli->GetUp() = up;
}

static void
DropBomb(CHeli *heli, float groundZ, CVector &bombPos)
{
	float waterZ;
	if(!CWaterLevel::GetWaterLevelNoWaves(bombPos.x, bombPos.y, bombPos.z, &waterZ))
		waterZ = 0.0f;
	if(groundZ > waterZ){
		bombPos.z = groundZ + 2.0f;
		CExplosion::AddExplosion(nil, heli, EXPLOSION_HELI_BOMB, bombPos, 0);
	}else{
		bombPos.z = waterZ;
		AddBombSplash(bombPos);
	}
}

static void
FindShootTimeout(CHeli *heli, int &shootTimeout)
{
	if (heli->m_heliType == HELI_TYPE_RANDOM) {
		ChooseShootTimeout(shootTimeout);
		if (CCullZones::NoPolice())
			shootTimeout /= 2;
	}
	else
		shootTimeout = 1500;
}

static void
ApproachAngularSpeed(CHeli *heli, float targetAngularSpeed, float angularSpeedDiff, float angularSpeedInc)
{
	if(Abs(angularSpeedDiff) < angularSpeedInc)
		heli->m_fAngularSpeed = targetAngularSpeed;
	else if(angularSpeedDiff < 0.0f)
		heli->m_fAngularSpeed -= angularSpeedInc;
	else
		heli->m_fAngularSpeed += angularSpeedInc;
}

static void
ChooseChaseDistance(CHeli *heli, float &targetHeight)
{
	if(heli->m_heliType == HELI_TYPE_CATALINA)
		targetHeight = 4.0f;
	else
		targetHeight = 30.0f - heli->m_nHeliId*7.5f;
}

static void
ApproachSpeed(CHeli *heli, const CVector2D &targetSpeed, const CVector2D &speedDir, float speedDiff)
{
	float speedInc = CTimer::GetTimeStep()*0.002f;
	if(speedDiff < speedInc){
		heli->m_vecMoveSpeed.x = targetSpeed.x;
		heli->m_vecMoveSpeed.y = targetSpeed.y;
	}else{
		heli->m_vecMoveSpeed.x += speedDir.x*speedInc;
		heli->m_vecMoveSpeed.y += speedDir.y*speedInc;
	}
}

static void
FlyToNextDamPoint(CHeli *heli, const CVector &target)
{
	if((target - heli->GetPosition()).Magnitude() < 9.0f){
		PathPoint++;
		if(PathPoint >= 6){
			heli->m_pathState = 10;
			PathPoint = 0;
		}
	}
}

static bool
HasSearchLightOff(CHeli *heli)
{
	return heli->m_heliStatus == HELI_STATUS_FLY_AWAY || heli->m_heliType == HELI_TYPE_CATALINA || CCullZones::PlayerNoRain();
}

static bool
IsHoldingPosition(CHeli *heli)
{
	return heli->m_heliStatus == HELI_STATUS_HOVER || heli->m_heliStatus == HELI_STATUS_HOVER2 || heli->m_heliStatus == HELI_STATUS_SHOT_DOWN;
}

static void
MoveSearchLight(CHeli *heli)
{
	// Update search light history once every 1000ms
	int timeDiff = CTimer::GetTimeInMilliseconds() - heli->m_nSearchLightTimer;
	while (timeDiff > 1000) {
		for (int i = 5; i > 0; i--) {
			heli->m_aSearchLightHistoryX[i] = heli->m_aSearchLightHistoryX[i - 1];
			heli->m_aSearchLightHistoryY[i] = heli->m_aSearchLightHistoryY[i - 1];
		}
		heli->m_aSearchLightHistoryX[0] = FindPlayerCoors().x + FindPlayerSpeed().x * 50.0f * (heli->m_nHeliId + 2);
		heli->m_aSearchLightHistoryY[0] = FindPlayerCoors().y + FindPlayerSpeed().y * 50.0f * (heli->m_nHeliId + 2);

		timeDiff -= 1000;
		heli->m_nSearchLightTimer += 1000;
	}
	assert(timeDiff <= 1000);
	float f1 = timeDiff / 1000.0f;
	float f2 = 1.0f - f1;
	heli->m_fSearchLightX = heli->m_aSearchLightHistoryX[heli->m_nHeliId + 2] * f2 + heli->m_aSearchLightHistoryX[heli->m_nHeliId + 2 - 1] * f1;
	heli->m_fSearchLightY = heli->m_aSearchLightHistoryY[heli->m_nHeliId + 2] * f2 + heli->m_aSearchLightHistoryY[heli->m_nHeliId + 2 - 1] * f1;
}

static void
MoveTowardsSpeed(CHeli *heli, const CVector2D &targetSpeed)
{
	CVector2D speedDir = targetSpeed - heli->m_vecMoveSpeed;
	float speedDiff = speedDir.Magnitude();
	if(speedDiff != 0.0f)
		speedDir /= speedDiff;
	else
		speedDir.x = 1.0f;
	ApproachSpeed(heli, targetSpeed, speedDir, speedDiff);
	heli->GetMatrix().GetPosition().x += heli->m_vecMoveSpeed.x*CTimer::GetTimeStep();
	heli->GetMatrix().GetPosition().y += heli->m_vecMoveSpeed.y*CTimer::GetTimeStep();
}

static void
ChooseSpeed(CHeli *heli, float fTargetDist, float &speed)
{
	if(fTargetDist > 100.0f)
		speed = 1.0f;
	else if(fTargetDist > 75.0f)
		speed = 0.7f;
	else
		speed = 0.4f;
	if(IsHoldingPosition(heli))
		speed = 0.0f;
}

static void
TurnTowardsTarget(CHeli *heli, const CVector2D &vTargetDist, float fTargetDist)
{
	float targetAngularSpeed;
	heli->m_fAngularSpeed *= Pow(0.995f, CTimer::GetTimeStep());
	if(fTargetDist < 8.0f)
		targetAngularSpeed = 0.0f;
	else{
		float rotationDiff = CGeneral::GetATanOfXY(vTargetDist.x, vTargetDist.y) - heli->m_fRotation;
		ChooseTargetAngularSpeed(rotationDiff, targetAngularSpeed);
	}
	float angularSpeedDiff = targetAngularSpeed - heli->m_fAngularSpeed;
	float angularSpeedInc = CTimer::GetTimeStep()*0.0001f;
	ApproachAngularSpeed(heli, targetAngularSpeed, angularSpeedDiff, angularSpeedInc);
	heli->m_fRotation += heli->m_fAngularSpeed * CTimer::GetTimeStep();
}

static void
ShootAtPlayer(CHeli *heli)
{
	CVector shotTarget = FindPlayerCoors();
	// some inaccuracy
	shotTarget.x += ((CGeneral::GetRandomNumber() & 0xFF) - 128) / 50.0f;
	shotTarget.y += ((CGeneral::GetRandomNumber() & 0xFF) - 128) / 50.0f;
	CVector direction = FindPlayerCoors() - heli->GetPosition();
	direction.Normalise();
	shotTarget += 3.0f * direction;
	CVector shotSource = heli->GetPosition();
	shotSource += 3.0f * direction;
	FireOneInstantHitRound(&shotSource, &shotTarget, 20);
	DMAudio.PlayOneShot(heli->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
	heli->m_nLastShotTime = CTimer::GetTimeInMilliseconds();
}

static void
StayAboveGround(CHeli *heli)
{
	float groundZ;
	switch(heli->m_heliStatus){
	case HELI_STATUS_HOVER:
		groundZ = CWorld::FindGroundZFor3DCoord(heli->GetPosition().x, heli->GetPosition().y, 1000.0f, nil);
		heli->m_fTargetZ = Max(groundZ, heli->m_fTargetZ) + 8.0f;
		break;
	case HELI_STATUS_SHOT_DOWN:
		groundZ = CWorld::FindGroundZFor3DCoord(heli->GetPosition().x, heli->GetPosition().y, 1000.0f, nil);
		heli->m_fTargetZ = Max(groundZ, heli->m_fTargetZ) + 8.0f + heli->m_fTargetOffset;
		break;
	case HELI_STATUS_HOVER2:
		groundZ = CWorld::FindGroundZFor3DCoord(heli->GetPosition().x, heli->GetPosition().y, 1000.0f, nil);
		heli->m_fTargetZ = Max(groundZ, heli->m_fTargetZ) + 8.0f + heli->m_fTargetOffset;
		break;
	default:
		groundZ = CWorld::FindGroundZFor3DCoord(heli->GetPosition().x, heli->GetPosition().y, 1000.0f, nil);
		heli->m_fTargetZ = Max(groundZ, heli->m_fTargetZ) + 12.0f;
		break;
	}

	// Move up if too low
	if(heli->GetPosition().z - 2.0f < groundZ && heli->m_heliStatus != HELI_STATUS_SHOT_DOWN)
		heli->m_vecMoveSpeed.z += CTimer::GetTimeStep()*0.01f;
	heli->m_vecMoveSpeed.z = Clamp(heli->m_vecMoveSpeed.z, -0.3f, 0.3f);
}

static void
SearchForPlayer(CHeli *heli)
{
	MoveSearchLight(heli);

	float searchLightDist = (CVector2D(heli->m_fSearchLightX, heli->m_fSearchLightY) - heli->GetPosition()).Magnitude();
	if (searchLightDist > 60.0f)
		heli->m_fSearchLightIntensity = 0.0f;
	else if (searchLightDist < 40.0f)
		heli->m_fSearchLightIntensity = 1.0f;
	else
		heli->m_fSearchLightIntensity = 1.0f - (40.0f - searchLightDist) / (60.0f-40.0f);

	if (heli->m_fSearchLightIntensity < 0.9f || sq(FindPlayerCoors().x - heli->m_fSearchLightX) + sq(FindPlayerCoors().y - heli->m_fSearchLightY) > sq(7.0f))
		heli->m_nShootTimer = CTimer::GetTimeInMilliseconds();
	else if (CTimer::GetTimeInMilliseconds() > heli->m_nPoliceShoutTimer) {
		DMAudio.PlayOneShot(heli->m_audioEntityId, SOUND_PED_HELI_PLAYER_FOUND, 0.0f);
		heli->m_nPoliceShoutTimer = CTimer::GetTimeInMilliseconds() + 4500 + (CGeneral::GetRandomNumber() & 0xFFF);
	}
}

static bool
IsCloseEnoughToHover(CHeli *heli, float fTargetDist, float targetHeight)
{
	return fTargetDist < 1.0f ||
	       fTargetDist < targetHeight && CWorld::GetIsLineOfSightClear(heli->GetPosition(), FindPlayerCoors(), true, false, false, false, false, false);
}

static bool
IsCirclingDam(CHeli *heli)
{
	return heli->m_pathState == 9 || heli->m_pathState == 11 || heli->m_pathState == 10;
}

static void
SlowDownAroundDam(CHeli *heli)
{
	if(heli->m_heliType == HELI_TYPE_CATALINA)
		if(IsCirclingDam(heli)){
			float f = Pow(0.997f, CTimer::GetTimeStep());
			heli->m_vecMoveSpeed.x *= f;
			heli->m_vecMoveSpeed.y *= f;
		}
}

static bool
IsTimeForNextBomb(CHeli *heli)
{
	return heli->m_heliType == HELI_TYPE_CATALINA && heli->m_pathState > 8 && (CTimer::GetTimeInMilliseconds()>>9) != (CTimer::GetPreviousTimeInMilliseconds()>>9);
}

static void
DropBombsNearPlayer(CHeli *heli)
{
	if(IsTimeForNextBomb(heli)){
		CVector bombPos = heli->GetPosition() - 60.0f*heli->m_vecMoveSpeed;
		if(sq(FindPlayerCoors().x-bombPos.x) + sq(FindPlayerCoors().y-bombPos.y) < sq(35.0f)){
			bool found;
			float groundZ = CWorld::FindGroundZFor3DCoord(bombPos.x, bombPos.y, bombPos.z, &found);
			DropBomb(heli, groundZ, bombPos);
		}
	}
}

static void
FlyToNextPathPoint(CHeli *heli, const CVector &target, int numPoints, int firstDamPoint)
{
	if((target - heli->GetPosition()).Magnitude() < 9.0f){
		PathPoint++;
		if(PathPoint >= numPoints){
			heli->m_pathState = 9;
			PathPoint = firstDamPoint;
		}
	}
}

static void
LandNearMansion(CHeli *heli, CVector &target)
{
	target.x = CatalinaTargetX[heli->m_pathState];
	target.y = CatalinaTargetY[heli->m_pathState];
	target.z = CatalinaTargetZ[heli->m_pathState];
	if(heli->GetPosition().z > 31.55f)
		return;
	heli->m_pathState = 7;
	heli->GetMatrix().GetPosition().z = 31.55f;
	heli->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
}

static void
TakeOff(CHeli *heli, CVector &target)
{
	target.x = heli->GetPosition().x;
	target.y = heli->GetPosition().y;
	target.z = 74.0f;
	if(heli->GetPosition().z < 40.0f)
		return;
	PathPoint = 2;
	heli->m_pathState = 9;
}

static void
FindTargetOfCatalina(CHeli *heli, CVector &target)
{
	switch(heli->m_pathState){
	case 0:
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
		TargetPathNode(heli, target);
		break;
	case 6:
		LandNearMansion(heli, target);
		break;
	case 7:
		heli->GetMatrix().GetPosition().z = 31.55f;
		target = heli->GetPosition();
		break;


	// Take off
	case 8:
		TakeOff(heli, target);
		break;
	// Circle around dam
	case 9:
		target.x = DamPathX[PathPoint];
		target.y = DamPathY[PathPoint];
		target.z = DamPathZ[PathPoint];
		FlyToNextDamPoint(heli, target);
		break;
	case 10:
		target.x = ShortPathX[PathPoint];
		target.y = ShortPathY[PathPoint];
		target.z = ShortPathZ[PathPoint];
		FlyToNextPathPoint(heli, target, 3, 1);
		break;
	// how do we get here?
	case 11:
		target.x = LongPathX[PathPoint];
		target.y = LongPathY[PathPoint];
		target.z = LongPathZ[PathPoint];
		FlyToNextPathPoint(heli, target, 7, 0);
		break;


	// Fly away
	case 12:
		target.x = heli->GetPosition().x;
		target.y = heli->GetPosition().y;
		target.z = 200.0f;
		break;
	}
}

static void
FindTarget(CHeli *heli, CVector2D &vTargetDist)
{
	CVector target(0.0f, 0.0f, 0.0f);
	if(heli->m_heliType == HELI_TYPE_CATALINA && heli->m_heliStatus != HELI_STATUS_SHOT_DOWN){
		FindTargetOfCatalina(heli, target);

		vTargetDist = target - heli->GetPosition();
		heli->m_fTargetZ = target.z;
		if(heli->m_pathState == 6){
			heli->GetMatrix().GetPosition().x = heli->GetMatrix().GetPosition().x*0.99f + target.x*0.01f;
			heli->GetMatrix().GetPosition().y = heli->GetMatrix().GetPosition().y*0.99f + target.y*0.01f;
		}
	}else{
		TargetPlayerOrFlyAway(heli, vTargetDist);

		StayAboveGround(heli);
	}
}

static CVector2D
FindTargetSpeed(CHeli *heli, float fTargetDist, CVector2D &vTargetDist)
{
	// Find xy speed
	float speed;
	ChooseSpeed(heli, fTargetDist, speed);

	if(fTargetDist != 0.0f)
		vTargetDist /= fTargetDist;
	else
		vTargetDist.x = 1.0f;
	return vTargetDist * speed;
}

static void
ChangeTargetOffset(CHeli *heli)
{
	if(heli->m_heliStatus == HELI_STATUS_HOVER2)
		heli->m_fTargetOffset += 5.0f;
	else
		heli->m_fTargetOffset -= 5.0f;
}

static void
ExplodeNearWall(CHeli *heli, bool force)
{
	if(heli->m_heliStatus == HELI_STATUS_SHOT_DOWN && force){
		if(CWorld::TestSphereAgainstWorld(heli->GetPosition() + 1.5f*heli->GetForward(), 2.0f, heli, true, false, false, false, false, false) ||
		   CWorld::TestSphereAgainstWorld(heli->GetPosition() - 1.5f*heli->GetForward(), 2.0f, heli, true, false, false, false, false, false))
			heli->m_nExplosionTimer = CTimer::GetPreviousTimeInMilliseconds();
	}
}

static bool
IsReadyToShootSinceNow(CHeli *heli, int shootTimeout)
{
	return CTimer::GetTimeInMilliseconds() > heli->m_nShootTimer + shootTimeout &&
		CTimer::GetPreviousTimeInMilliseconds() <= heli->m_nShootTimer + shootTimeout;
}

static void
WaitUntilPlayerIsSeen(CHeli *heli)
{
	heli->m_nShootTimer = CTimer::GetTimeInMilliseconds();
	if (heli->m_heliStatus == HELI_STATUS_HOVER)
		heli->m_heliStatus = HELI_STATUS_HOVER2;
}

static void
CheckLineOfSight(CHeli *heli, int shootTimeout)
{
	// Check if line of sight is clear
	if (IsReadyToShootSinceNow(heli, shootTimeout)) {
		if (CWorld::GetIsLineOfSightClear(heli->GetPosition(), FindPlayerCoors(), true, false, false, false, false, false)) {
			if (heli->m_heliStatus == HELI_STATUS_HOVER2)
				heli->m_heliStatus = HELI_STATUS_HOVER;
		}
		else {
			WaitUntilPlayerIsSeen(heli);
		}
	}
}

static void
ShootWhenInSight(CHeli *heli)
{
	// Shoot
	int shootTimeout;
	FindShootTimeout(heli, shootTimeout);

	if (FindPlayerPed()->m_pWanted->IsIgnored())
		heli->m_nShootTimer = CTimer::GetTimeInMilliseconds();
	else {
		CheckLineOfSight(heli, shootTimeout);

		// Shoot!
		if (CTimer::GetTimeInMilliseconds() > heli->m_nShootTimer + shootTimeout &&
			CTimer::GetTimeInMilliseconds() > heli->m_nLastShotTime + 200) {
			ShootAtPlayer(heli);
		}
	}
}

static void
HoverOrChase(CHeli *heli, float fTargetDist)
{
	switch(heli->m_heliStatus){
	case HELI_STATUS_HOVER:
	case HELI_STATUS_HOVER2:{
		float targetHeight;
		if(heli->m_heliType == HELI_TYPE_CATALINA)
			targetHeight = 8.0f;
		else
			targetHeight = 40.0f - heli->m_nHeliId*10.0f;
		if(fTargetDist > targetHeight)
			heli->m_heliStatus = HELI_STATUS_CHASE_PLAYER;
		}
#ifdef FIX_BUGS
		break;
#endif
	case HELI_STATUS_CHASE_PLAYER:{
		float targetHeight;
		ChooseChaseDistance(heli, targetHeight);
		if(IsCloseEnoughToHover(heli, fTargetDist, targetHeight))
			heli->m_heliStatus = HELI_STATUS_HOVER;
		}
	}
}

static void
MoveRightUntilWall(CHeli *heli, bool force, CVector2D &vTargetDist, CVector2D &targetSpeed)
{
	if(force || CWorld::TestSphereAgainstWorld(heli->GetPosition() + 4.0f*heli->GetRight(), 2.0f, heli, true, false, false, false, false, false) == nil){
		MoveRight(heli, vTargetDist, targetSpeed);
	}else{
		heli->m_bTestRight = false;
		ChangeTargetOffset(heli);
	}
}

static void
MoveAroundWalls(CHeli *heli, bool force, CVector2D &vTargetDist, CVector2D &targetSpeed)
{
	if(heli->m_bTestRight){
		MoveRightUntilWall(heli, force, vTargetDist, targetSpeed);
	}else{
		if(force || CWorld::TestSphereAgainstWorld(heli->GetPosition() - 4.0f*heli->GetRight(), 2.0f, heli, true, false, false, false, false, false) == nil){
			MoveLeft(heli, vTargetDist, targetSpeed);
		}else{
			heli->m_bTestRight = true;
			ChangeTargetOffset(heli);
		}
	}
}

static void
SearchAndShoot(CHeli *heli)
{
	if(HasSearchLightOff(heli))
		heli->m_fSearchLightIntensity = 0.0f;
	else {
		SearchForPlayer(heli);
#ifdef FIX_BUGS
		if (!CReplay::IsPlayingBack())
#endif
		{
			ShootWhenInSight(heli);
		}
	}
}

void
CHeli::ProcessControl(void)
{
	if(gbModelViewer)
		return;

	// Find target
	CVector2D vTargetDist;
	FindTarget(this, vTargetDist);

	float fTargetDist = vTargetDist.Magnitude();

	HoverOrChase(this, fTargetDist);

	CVector2D targetSpeed = FindTargetSpeed(this, fTargetDist, vTargetDist);

	if(m_heliStatus == HELI_STATUS_HOVER2 || m_heliStatus == HELI_STATUS_SHOT_DOWN){
		bool force = !!((CTimer::GetFrameCounter() + m_randomSeed) & 8);
		MoveAroundWalls(this, force, vTargetDist, targetSpeed);

		if(m_fTargetOffset > 30.0f)
			m_fTargetOffset = 30.0f;

		ExplodeNearWall(this, force);
	}else
		if(m_fTargetOffset >= 2.0f)
			m_fTargetOffset -= 2.0f;

	SlowDownAroundDam(this);

	MoveTowardsSpeed(this, targetSpeed);

	// Find z target
	UpdateHeight(this);

	// Find angular speed
	TurnTowardsTarget(this, vTargetDist, fTargetDist);

	// Set matrix
	SetHeliMatrix(this);

	// Search light and shooting
	SearchAndShoot(this);

	// Drop Catalina's bombs
	DropBombsNearPlayer(this);

	RemoveAndAdd();
	bIsInSafePosition = true;
	GetMatrix().UpdateRW();
	UpdateRwFrame();
}

void CHeli::StartCatalinaFlyBy(void)
{
	CatalinaHeliOn = true;
	CatalinaHasBeenShotDown = false;
}

void
CHeli::RemoveCatalinaHeli(void)
{
	CatalinaHeliOn = false;
	if(pHelis[HELI_CATALINA]){
		CWorld::Remove(pHelis[HELI_CATALINA]);
		delete pHelis[HELI_CATALINA];
		pHelis[HELI_CATALINA] = nil;
	}
}

CHeli *CHeli::FindPointerToCatalinasHeli(void) { return pHelis[HELI_CATALINA]; }
void CHeli::CatalinaTakeOff(void) { pHelis[HELI_CATALINA]->m_pathState = 8; }
void CHeli::MakeCatalinaHeliFlyAway(void) { pHelis[HELI_CATALINA]->m_pathState = 12; }
bool CHeli::HasCatalinaBeenShotDown(void) { return CatalinaHasBeenShotDown; }

void CHeli::ActivateHeli(bool activate) { ScriptHeliOn = activate; }
