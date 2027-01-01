#include "common.h"

#include "main.h"
#include "General.h"
#include "Timecycle.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "RwHelper.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Particle.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "World.h"
#include "Pools.h"
#include "Pad.h"
#include "Boat.h"
#include "SaveBuf.h"

#define INVALID_ORIENTATION (-9999.99f)

float MAX_WAKE_LENGTH = 50.0f;
float MIN_WAKE_INTERVAL = 1.0f;
float WAKE_LIFETIME = 400.0f;

float fShapeLength = 0.4f;
float fShapeTime = 0.05f;
float fRangeMult = 0.75f;
float fTimeMult = 1.0f/WAKE_LIFETIME;

CBoat *CBoat::apFrameWakeGeneratingBoats[4];

static void
SetWhetherInWater(CBoat *boat, const CVector &buoyanceImpulse)
{
	if(0.1f * boat->m_fMass * GRAVITY*CTimer::GetTimeStep() < buoyanceImpulse.z){
		boat->bBoatInWater = true;
		boat->bIsInWater = true;
	}else{
		boat->bBoatInWater = false;
		boat->bIsInWater = false;
	}
}

static void
ControlDrivenBoat(CBoat *boat)
{
	boat->m_bIsAnchored = false;
	boat->m_fOrientation = INVALID_ORIENTATION;
	boat->ProcessControlInputs(0);
	if(boat->GetModelIndex() == MI_PREDATOR)
		boat->DoFixedMachineGuns();
}

static bool
FloatsUpright(CBoat *boat, bool onLand)
{
	return !onLand && boat->bBoatInWater && boat->GetUp().z > 0.0f;
}

static void
SlowDownTurning(CBoat *boat)
{
	float fx = Pow(boat->m_vecTurnRes.x, CTimer::GetTimeStep());
	float fy = Pow(boat->m_vecTurnRes.y, CTimer::GetTimeStep());
	float fz = Pow(boat->m_vecTurnRes.z, CTimer::GetTimeStep());
	boat->m_vecTurnSpeed = Multiply3x3(boat->m_vecTurnSpeed, boat->GetMatrix());	// invert - to local space
	// TODO: figure boat out
	float magic = 1.0f/(1000.0f * SQR(boat->m_vecTurnSpeed.x) + 1.0f) * fx;
	boat->m_vecTurnSpeed.y *= fy;
	boat->m_vecTurnSpeed.z *= fz;
	float forceUp = (magic - 1.0f) * boat->m_vecTurnSpeed.x * boat->m_fTurnMass;
	boat->m_vecTurnSpeed = Multiply3x3(boat->GetMatrix(), boat->m_vecTurnSpeed);	// back to world
	CVector com = Multiply3x3(boat->GetMatrix(), boat->m_vecCentreOfMass);
	boat->ApplyTurnForce(CVector(0.0f, 0.0f, forceUp), com + boat->GetForward());
}

static void
FallIntoWater(CBoat *boat, const CVector &buoyancePoint)
{
	DMAudio.PlayOneShot(boat->m_audioEntityId, SOUND_CAR_SPLASH, boat->m_nDeltaVolumeUnderWater);

	float speedUp = boat->m_vecMoveSpeed.MagnitudeSqr() * boat->m_nDeltaVolumeUnderWater * 0.0004f;
	if(speedUp + boat->m_vecMoveSpeed.z > boat->pHandling->fBrakeDeceleration)
		speedUp = boat->pHandling->fBrakeDeceleration - boat->m_vecMoveSpeed.z;
	if(speedUp < 0.0f) speedUp = 0.0f;
	float speedFwd = DotProduct(boat->m_vecMoveSpeed, boat->GetForward());
	speedFwd *= -boat->m_nDeltaVolumeUnderWater * 0.01f * boat->pHandling->fTractionLoss;
	CVector speed = speedFwd*boat->GetForward() + CVector(0.0f, 0.0f, speedUp);
	CVector splashImpulse = speed * boat->m_fMass;
	boat->ApplyMoveForce(splashImpulse);
	boat->ApplyTurnForce(splashImpulse, buoyancePoint);
}

static void
LiftWithSpeed(CBoat *boat, const CVector &buoyanceImpulse, const CVector &buoyancePoint)
{
	float impulse;
	if(boat->m_fGasPedal > 0.05f)
		impulse = boat->m_vecMoveSpeed.MagnitudeSqr()*boat->pHandling->fSuspensionForceLevel*buoyanceImpulse.z*CTimer::GetTimeStep()*0.5f*boat->m_fGasPedal;
	else
		impulse = 0.0f;
	impulse = Min(impulse, GRAVITY*boat->pHandling->fSuspensionDampingLevel*boat->m_fMass*CTimer::GetTimeStep());
	boat->ApplyMoveForce(impulse*boat->GetUp());
	boat->ApplyTurnForce(impulse*boat->GetUp(), buoyancePoint - boat->pHandling->fSuspensionBias*boat->GetForward());
}

static void
SteerWithoutGas(CBoat *boat, float propellerDepth, float steerSin, const CVector &propeller)
{
	float force = 50.0f*DotProduct(boat->m_vecMoveSpeed, boat->GetForward());
	force = Min(force, 10.0f);
	CVector propellerForce = propellerDepth * Multiply3x3(boat->GetMatrix(), force*CVector(-steerSin, 0.0f, 0.0f));
	boat->ApplyMoveForce(propellerForce * CTimer::GetTimeStep()*0.5f);
	boat->ApplyTurnForce(propellerForce * CTimer::GetTimeStep()*0.5f, propeller);
}

static float
GetPropellerDepth(float waterLevel, const CVector &propellerWorld)
{
	float propellerDepth = waterLevel - (propellerWorld.z - 0.5f);
	if(propellerDepth > 1.0f)
		propellerDepth = 1.0f;
	else
		propellerDepth = SQR(propellerDepth);
	return propellerDepth;
}

static void
PushWithPropeller(CBoat *boat, CVector &force, const CVector &propeller, bool onLand)
{
	if(onLand){
		if(boat->m_fGasPedal < 0.0f){
			force.x *= 5.0f;
			force.y *= 5.0f;
		}
		if(force.z < 0.0f)
			force.z = 0.0f;
		boat->ApplyMoveForce(force * CTimer::GetTimeStep());
	}else{
		boat->ApplyMoveForce(force * CTimer::GetTimeStep());
		boat->ApplyTurnForce(force * CTimer::GetTimeStep(), propeller - boat->pHandling->fTractionBias*boat->GetUp());
		float rightForce = DotProduct(boat->GetRight(), force);
		boat->ApplyTurnForce(-rightForce*boat->GetRight() * CTimer::GetTimeStep(), boat->GetUp());
	}
}

static void
ShowFlames(const CVector &smokePos)
{
	CParticle::AddParticle(PARTICLE_CARFLAME, smokePos,
		CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(2.25f/200.0f, 0.09f)),
		nil, 0.9f);
	CVector smokePos2 = smokePos;
	smokePos2.x += CGeneral::GetRandomNumberInRange(-2.25f/4.0f, 2.25f/4.0f);
	smokePos2.y += CGeneral::GetRandomNumberInRange(-2.25f/4.0f, 2.25f/4.0f);
	smokePos2.z += CGeneral::GetRandomNumberInRange(2.25f/4.0f, 2.25f);
	CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, smokePos2, CVector(0.0f, 0.0f, 0.0f));
}

static void
ShowSmoke(CBoat *boat, float speedSq, const CVector &smokePos, const CVector &smokeDir)
{
	if(speedSq < 0.25f && (CTimer::GetFrameCounter() + boat->m_randomSeed) & 1)
		CParticle::AddParticle(PARTICLE_ENGINE_STEAM, smokePos, smokeDir);
	if(speedSq < 0.25f && boat->m_fHealth <= 350.0f)
		CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, smokePos, 1.25f*smokeDir);
}

static void
DriftWithoutDriver(CBoat *boat)
{
	boat->bBoatInWater = true;
	boat->bPropellerInWater = true;
	boat->bIsInWater = true;
	boat->m_fSteerAngle = 0.0;
	boat->bIsHandbrakeOn = false;
	boat->m_fBrakePedal = 0.5f;
	boat->m_fGasPedal = 0.0f;
}

static bool
IsNearCamera(CBoat *boat)
{
	return Abs(boat->GetPosition().x - TheCamera.GetPosition().x) < 200.0f &&
	   Abs(boat->GetPosition().y - TheCamera.GetPosition().y) < 200.0f;
}

static bool
IsSeenFromAbove(void)
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN ||
		TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE;
}

static bool
IsUnderWay(CBoat *boat)
{
	return Abs(boat->m_fGasPedal) > 0.05f || boat->m_vecMoveSpeed.Magnitude2D() > 0.01f;
}

static bool
IsFarFromPlayer(CBoat *boat)
{
	return (boat->GetPosition() - CWorld::Players[CWorld::PlayerInFocus].GetPos()).Magnitude() > 150.0f;
}

static void
FloatOnWater(CBoat *boat, const CVector &buoyanceImpulse, const CVector &buoyancePoint, bool onLand)
{
	boat->m_fVolumeUnderWater = mod_Buoyancy.m_volumeUnderWater;
	boat->m_vecBuoyancePoint = buoyancePoint;
	boat->ApplyMoveForce(buoyanceImpulse);
	if(!onLand)
		boat->ApplyTurnForce(buoyanceImpulse, buoyancePoint);
}

static CVector
GetPropellerForce(CBoat *boat, float propellerDepth, float steerSin, float steerCos)
{
	CVector forceDir = Multiply3x3(boat->GetMatrix(), CVector(-steerSin, steerCos, -Abs(boat->m_fSteerAngle)));
	CVector force = propellerDepth * boat->m_fGasPedal * 40.0f * boat->pHandling->Transmission.fEngineAcceleration * boat->pHandling->fMass * forceDir;
	if(force.z > 0.2f)
		force.z = SQR(1.2f - force.z) + 0.2f;
	return force;
}

static CVector
GetSternOffset(CBoat *boat)
{
	CVector sternPos = boat->GetColModel()->boundingBox.min;
	sternPos.x = 0.0f;
	sternPos.z = 0.0f;
	sternPos = Multiply3x3(boat->GetMatrix(), sternPos);
	return sternPos;
}

static void
SlowDownAtWorldLimits(CBoat *boat)
{
	boat->m_vecMoveSpeed.x = Min(boat->m_vecMoveSpeed.x, -(boat->GetPosition().x - 1900.0f)*0.01f);	// east
	boat->m_vecMoveSpeed.x = Max(boat->m_vecMoveSpeed.x, -(boat->GetPosition().x - -1515.0f)*0.01f);	// west
	boat->m_vecMoveSpeed.y = Min(boat->m_vecMoveSpeed.y, -(boat->GetPosition().y - 600.0f)*0.01f);	// north
	boat->m_vecMoveSpeed.y = Max(boat->m_vecMoveSpeed.y, -(boat->GetPosition().y - -1900.0f)*0.01f);	// south
}

static bool
ShowsDamage(CBoat *boat)
{
	return boat->m_fHealth <= 600.0f && boat->GetStatus() != STATUS_WRECKED &&
		IsNearCamera(boat);
}

static void
SetToDaylight(RwRGBA &color, float strength)
{
	int r, g, b;
	r = strength*(CTimeCycle::GetAmbientRed() + 0.5f*CTimeCycle::GetDirectionalRed());
	g = strength*(CTimeCycle::GetAmbientGreen() + 0.5f*CTimeCycle::GetDirectionalGreen());
	b = strength*(CTimeCycle::GetAmbientBlue() + 0.5f*CTimeCycle::GetDirectionalBlue());
	r = Clamp(r, 0, 255);
	g = Clamp(g, 0, 255);
	b = Clamp(b, 0, 255);
	color.red = r;
	color.green = g;
	color.blue = b;
}

static CVector
GetPropellerOffset(CBoat *boat)
{
	CVector propeller(0.0f, -boat->pHandling->Dimension.y*boat->m_fThrustY, -boat->pHandling->Dimension.z*boat->m_fThrustZ);
	propeller = Multiply3x3(boat->GetMatrix(), propeller);
	return propeller;
}

#ifdef FIX_BUGS
static bool
IsDamagedByCollision(CBoat *boat, float collisionDamage)
{
	return collisionDamage > 25.0f && boat->GetStatus() != STATUS_WRECKED && boat->m_fHealth >= 150.0f;
}
#endif

static void
LeaveWake(CBoat *boat)
{
	if(boat->bBoatInWater)
		boat->AddWakePoint(boat->GetPosition());
}

static void
SlowDownInWater(CBoat *boat, bool onLand)
{
	if(!onLand && boat->bBoatInWater)
		boat->ApplyWaterResistance();
}

static void
FindSmokeOfModel(CBoat *boat, CVector &smokePos, CVector &smokeDir)
{
	switch(boat->GetModelIndex()){
	case MI_SPEEDER:
		smokePos = CVector(0.4f, -2.4f, 0.8f);
		smokeDir += 0.05f*boat->GetRight();
		smokeDir.z += 0.2f*boat->m_vecMoveSpeed.z;
		break;
	case MI_REEFER:
		smokePos = CVector(2.0f, -1.0f, 0.5f);
		smokeDir += 0.07f*boat->GetRight();
		break;
	case MI_PREDATOR:
	default:
		smokePos = CVector(-1.5f, -0.5f, 1.2f);
		smokeDir += -0.08f*boat->GetRight();
		break;
	}
}

static void
HurtBoatOfPlayer(CBoat *boat, float collisionDamage)
{
	if(boat->bTakeLessDamage)
		boat->m_fHealth -= (collisionDamage-25.0f)/6.0f;
	else
		boat->m_fHealth -= (collisionDamage-25.0f)/2.0f;
}

static void
HurtOtherBoat(CBoat *boat, float collisionDamage)
{
	if(collisionDamage > 60.0f && boat->pDriver)
		boat->pDriver->Say(SOUND_PED_ANNOYED_DRIVER);
	if(boat->bTakeLessDamage)
		boat->m_fHealth -= (collisionDamage-25.0f)/12.0f;
	else
		boat->m_fHealth -= (collisionDamage-25.0f)/4.0f;
}

static void
Burn(CBoat *boat, const CVector &smokePos)
{
	ShowFlames(smokePos);

	boat->m_fDamage += CTimer::GetTimeStepInMilliseconds();
	if(boat->m_fDamage > 5000.0f)
		boat->BlowUpCar(boat->m_pSetOnFireEntity);
}

static void
HoldAtAnchor(CBoat *boat)
{
	boat->m_vecMoveSpeed.x = 0.0f;
	boat->m_vecMoveSpeed.y = 0.0f;

	if(boat->m_fOrientation == INVALID_ORIENTATION){
		boat->m_fOrientation = boat->GetForward().Heading();
	}else{
		// is boat some inlined CPlaceable method?
		CVector pos = boat->GetPosition();
		boat->GetMatrix().RotateZ(boat->m_fOrientation - boat->GetForward().Heading());
		boat->GetMatrix().SetTranslateOnly(pos);
	}
}

static void
TakeCollisionDamage(CBoat *boat, float collisionDamage)
{
	float prevHealth = boat->m_fHealth;
	if(boat == FindPlayerVehicle()){
		HurtBoatOfPlayer(boat, collisionDamage);
	}else{
		HurtOtherBoat(boat, collisionDamage);
	}

	if(boat->m_fHealth <= 0.0f && prevHealth > 0.0f){
		boat->m_fHealth = 1.0f;
		boat->m_pSetOnFireEntity = boat->m_pDamageEntity;
	}
}

static void
ShowDamage(CBoat *boat)
{
	float speedSq = boat->m_vecMoveSpeed.MagnitudeSqr();
	CVector smokeDir = 0.8f*boat->m_vecMoveSpeed;
	CVector smokePos;
	FindSmokeOfModel(boat, smokePos, smokeDir);

	smokePos = boat->GetMatrix() * smokePos;

	// On fire
	if(boat->m_fHealth < 150.0f){
		Burn(boat, smokePos);
	}

	ShowSmoke(boat, speedSq, smokePos, smokeDir);
}

static void
SpraySides(CBoat *boat, const RwRGBA &splashColor, const RwRGBA &jetColor)
{
	float speed = boat->m_vecMoveSpeed.Magnitude();
	float splash1Size = speed;
	float splash2Size = float(boat->m_nDeltaVolumeUnderWater) * 0.005f * 0.2f;
	float front = 0.9f * boat->GetColModel()->boundingBox.max.y;
	if(splash1Size > 0.75f) splash1Size = 0.75f;

	CVector dir, pos;

	// right
#ifdef PC_PARTICLE
	dir = -0.5f*boat->m_vecMoveSpeed;
	dir.z += 0.1f*speed;
	dir += 0.5f*boat->GetRight()*speed;
	pos = front*boat->GetForward() + 0.5f*boat->GetRight() + boat->GetPosition() + boat->m_vecBuoyancePoint;
	CWaterLevel::GetWaterLevel(pos, &pos.z, true);
#else
	dir = 0.3f*boat->m_vecMoveSpeed;
	dir.z += 0.05f*speed;
	dir += 0.5f*boat->GetRight()*speed;
	pos = (boat->GetPosition() + boat->m_vecBuoyancePoint) + (1.5f*boat->GetRight());
#endif
			
#ifdef PC_PARTICLE
	CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, 0.75f * dir, nil, splash1Size, splashColor,
		CGeneral::GetRandomNumberInRange(0, 30),
		CGeneral::GetRandomNumberInRange(0, 90), 1);
	CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, splash2Size, jetColor);
#else
	CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, splash2Size);
#endif
			

	// left
#ifdef PC_PARTICLE
	dir = -0.5f*boat->m_vecMoveSpeed;
	dir.z += 0.1f*speed;
	dir -= 0.5f*boat->GetRight()*speed;
	pos = front*boat->GetForward() - 0.5f*boat->GetRight() + boat->GetPosition() + boat->m_vecBuoyancePoint;
	CWaterLevel::GetWaterLevel(pos, &pos.z, true);
#else
	dir = 0.3f*boat->m_vecMoveSpeed;
	dir.z += 0.05f*speed;
	dir -= 0.5f*boat->GetRight()*speed;
	pos = (boat->GetPosition() + boat->m_vecBuoyancePoint) - (1.5f*boat->GetRight());
#endif
			
#ifdef PC_PARTICLE
	CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, 0.75f * dir, nil, splash1Size, splashColor,
		CGeneral::GetRandomNumberInRange(0, 30),
		CGeneral::GetRandomNumberInRange(0, 90), 1);
	CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, splash2Size, jetColor);
#else
	CParticle::AddParticle(PARTICLE_BOAT_SPLASH, pos, dir, nil, splash2Size);
#endif
}

static void
SprayJet(CBoat *boat, const CVector &jetDir, const RwRGBA &splashColor, const RwRGBA &jetColor)
{
	bool cameraHack = IsSeenFromAbove();
	CVector sternPos = GetSternOffset(boat);

	CVector jetPos = boat->GetPosition() + sternPos;
	if(cameraHack)
		jetPos.z = 1.0f;
	else
		jetPos.z = 0.0f;

#ifdef PC_PARTICLE
	CVector wakePos = boat->GetPosition() + sternPos;
	wakePos.z -= 0.65f;
#else
	CVector wakePos = boat->GetPosition() + sternPos;
	wakePos.z = -0.3f;
#endif

	CVector wakeDir = 0.75f * jetDir;

	CParticle::AddParticle(PARTICLE_BOAT_THRUSTJET, jetPos, jetDir, nil, 0.0f, jetColor);
#ifdef PC_PARTICLE
	CParticle::AddParticle(PARTICLE_CAR_SPLASH, jetPos, 0.25f * jetDir, nil, 1.0f, splashColor,
		CGeneral::GetRandomNumberInRange(0, 30),
		CGeneral::GetRandomNumberInRange(0, 90), 3);
#endif
	if(!cameraHack)
		CParticle::AddParticle(PARTICLE_BOAT_WAKE, wakePos, wakeDir, nil, 0.0f, jetColor);
}

static void
SplashPropeller(CVector &jetDir, CVector &propellerWorld, const RwRGBA &splashColor, const RwRGBA &jetColor)
{
#ifdef PC_PARTICLE
	jetDir.z = 0.018f;
	jetDir.x *= 0.01f;
	jetDir.y *= 0.01f;
	propellerWorld.z += 1.5f;
							
	CParticle::AddParticle(PARTICLE_BOAT_SPLASH, propellerWorld, jetDir, nil, 1.5f, jetColor);
#else
	jetDir.z = 0.018f;
	jetDir.x *= 0.03f;
	jetDir.y *= 0.03f;
	propellerWorld.z += 1.0f;
							
	CParticle::AddParticle(PARTICLE_BOAT_SPLASH, propellerWorld, jetDir, nil, 0.0f, jetColor);
#endif
							
#ifdef PC_PARTICLE
	CParticle::AddParticle(PARTICLE_CAR_SPLASH, propellerWorld, 0.1f * jetDir, nil, 0.5f, splashColor,
		CGeneral::GetRandomNumberInRange(0, 30),
		CGeneral::GetRandomNumberInRange(0, 90), 3);
#endif
}

static float
GetSteerFactor(CBoat *boat)
{
	float steerFactor = 1.0f - DotProduct(boat->m_vecMoveSpeed, boat->GetForward());
	if (boat->GetModelIndex() == MI_GHOST)
		steerFactor = 1.0f - DotProduct(boat->m_vecMoveSpeed, boat->GetForward())*0.3f;
	if(steerFactor < 0.0f) steerFactor = 0.0f;
	return steerFactor;
}

// Where the propeller sprays water to, and in which colours
struct BoatSpray
{
	CVector *jetDir;
	CVector *propellerWorld;
	const RwRGBA *splashColor;
	const RwRGBA *jetColor;
};

static void
SprayParticles(CBoat *boat, const BoatSpray &spray)
{
	if(boat->GetStatus() == STATUS_PLAYER){
		SprayJet(boat, *spray.jetDir, *spray.splashColor, *spray.jetColor);
	}else if((CTimer::GetFrameCounter() + boat->m_randomSeed) & 1){
		SplashPropeller(*spray.jetDir, *spray.propellerWorld, *spray.splashColor, *spray.jetColor);
	}
}

static void
DriveWithPropeller(CBoat *boat, const RwRGBA &splashColor, const RwRGBA &jetColor, bool onLand)
{
	LeaveWake(boat);

	float steerFactor = GetSteerFactor(boat);

	CVector propeller = GetPropellerOffset(boat);
	CVector propellerWorld = boat->GetPosition() + propeller;

	float steerSin = Sin(-boat->m_fSteerAngle * steerFactor);
	float steerCos = Cos(-boat->m_fSteerAngle * steerFactor);
	float waterLevel;
	CWaterLevel::GetWaterLevel(propellerWorld, &waterLevel, true);
	if(propellerWorld.z-0.5f < waterLevel){
		float propellerDepth = GetPropellerDepth(waterLevel, propellerWorld);
		boat->bPropellerInWater = true;

		if(Abs(boat->m_fGasPedal) > 0.05f){
			CVector force = GetPropellerForce(boat, propellerDepth, steerSin, steerCos);
			PushWithPropeller(boat, force, propeller, onLand);

			// Spray some particles
			CVector jetDir = -0.04f * force;
			if(boat->m_fGasPedal > 0.0f)
				SprayParticles(boat, { &jetDir, &propellerWorld, &splashColor, &jetColor });
		}else if(!onLand){
			SteerWithoutGas(boat, propellerDepth, steerSin, propeller);
		}
	}else
		boat->bPropellerInWater = false;
}

static void
MoveThroughWater(CBoat *boat, const RwRGBA &splashColor, const RwRGBA &jetColor, bool onLand)
{
	CVector buoyanceImpulse(0.0f, 0.0f, 0.0f);
	CVector buoyancePoint(0.0f, 0.0f, 0.0f);
	if(mod_Buoyancy.ProcessBuoyancy(boat, boat->pHandling->fBuoyancy, &buoyancePoint, &buoyanceImpulse)){
		// Process boat in water
		SetWhetherInWater(boat, buoyanceImpulse);

		FloatOnWater(boat, buoyanceImpulse, buoyancePoint, onLand);

		if(FloatsUpright(boat, onLand)){
			LiftWithSpeed(boat, buoyanceImpulse, buoyancePoint);
		}

		// Handle boat moving forward
		if(IsUnderWay(boat)){
			DriveWithPropeller(boat, splashColor, jetColor, onLand);
		}

		// Slow down or push down boat as it approaches the world limits
		SlowDownAtWorldLimits(boat);

		SlowDownInWater(boat, onLand);

		// No idea what exactly is going on here besides drag in YZ
		SlowDownTurning(boat);

		boat->m_nDeltaVolumeUnderWater = (boat->m_fVolumeUnderWater-boat->m_fPrevVolumeUnderWater)*10000;

		// Falling into water
		if(FloatsUpright(boat, onLand) && boat->m_nDeltaVolumeUnderWater > 200){
			FallIntoWater(boat, buoyancePoint);
		}

		// Spray particles on sides of boat
#ifdef PC_PARTICLE
		if(boat->m_nDeltaVolumeUnderWater > 75)
#else
		if(boat->m_nDeltaVolumeUnderWater > 120)
#endif
		{
			SpraySides(boat, splashColor, jetColor);
		}

		boat->m_fPrevVolumeUnderWater = boat->m_fVolumeUnderWater;
	}else{
		boat->bBoatInWater = false;
		boat->bIsInWater = false;
	}
}

static void
HurtByCollision(CBoat *boat)
{
	float collisionDamage = boat->pHandling->fCollisionDamageMultiplier * boat->m_fDamageImpulse;
#ifdef FIX_BUGS
	if (IsDamagedByCollision(boat, collisionDamage) && !boat->bCollisionProof) {
#else
	if(collisionDamage > 25.0f && boat->GetStatus() != STATUS_WRECKED && boat->m_fHealth >= 150.0f){
#endif
		TakeCollisionDamage(boat, collisionDamage);
	}
}

static bool
IsControlledByStatus(CBoat *boat)
{
	switch(boat->GetStatus()){
	case STATUS_PLAYER:
		ControlDrivenBoat(boat);
		break;
	case STATUS_SIMPLE:
		boat->m_bIsAnchored = false;
		boat->m_fOrientation = INVALID_ORIENTATION;
		boat->CPhysical::ProcessControl();
		boat->bBoatInWater = true;
		boat->bPropellerInWater = true;
		boat->bIsInWater = true;
		return true;
	case STATUS_PHYSICS:
		boat->m_bIsAnchored = false;
		boat->m_fOrientation = INVALID_ORIENTATION;
		CCarCtrl::SteerAIBoatWithPhysics(boat);
		break;
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		DriftWithoutDriver(boat);
		if(IsFarFromPlayer(boat)){
			boat->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			boat->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			return true;
		}
		break;
	default: break;
	}
	return false;
}

void
CBoat::ProcessControl(void)
{
	if(m_nZoneLevel > LEVEL_GENERIC && m_nZoneLevel != CCollision::ms_collisionInMemory)
		return;

	bool onLand = m_fDamageImpulse > 0.0f && m_vecDamageNormal.z > 0.1f;

	PruneWakeTrail();

	RwRGBA splashColor, jetColor;
	SetToDaylight(splashColor, 114.75f);
	splashColor.alpha = CGeneral::GetRandomNumberInRange(128, 150);

	SetToDaylight(jetColor, 242.25f);
	jetColor.alpha = CGeneral::GetRandomNumberInRange(96, 128);

	CGeneral::GetRandomNumber();	// unused

	ProcessCarAlarm();

	if(IsControlledByStatus(this))
		return;

	HurtByCollision(this);

	// Damage particles
	if(ShowsDamage(this)){
		ShowDamage(this);
	}

	CPhysical::ProcessControl();

	MoveThroughWater(this, splashColor, jetColor, onLand);

	if(m_bIsAnchored){
		HoldAtAnchor(this);
	}

	ProcessDelayedExplosion();
}

void
CBoat::ApplyWaterResistance(void)
{
	float fwdSpeed = DotProduct(GetMoveSpeed(), GetForward());
	// TODO: figure out how this works
	float resistance = 0.001f * SQR(m_fVolumeUnderWater) * m_fMass;
	float magic = (SQR(fwdSpeed) + 0.05f) * resistance + 1.0f;
	magic = Abs(magic);
	float fx = Pow(m_vecMoveRes.x/magic, 0.5f*CTimer::GetTimeStep());
	float fy = Pow(m_vecMoveRes.y/magic, 0.5f*CTimer::GetTimeStep());
	float fz = Pow(m_vecMoveRes.z/magic, 0.5f*CTimer::GetTimeStep());

	m_vecMoveSpeed = Multiply3x3(m_vecMoveSpeed, GetMatrix());	// invert - to local space
	m_vecMoveSpeed.x *= fx;
	m_vecMoveSpeed.y *= fy;
	m_vecMoveSpeed.z *= fz;
	float force = (fy - 1.0f) * m_vecMoveSpeed.y * m_fMass;
	m_vecMoveSpeed = Multiply3x3(GetMatrix(), m_vecMoveSpeed);	// back to world

	ApplyTurnForce(force*GetForward(), -GetUp());

	if(m_vecMoveSpeed.z > 0.0f)
		m_vecMoveSpeed.z *= fz;
	else
		m_vecMoveSpeed.z *= (1.0f - fz)*0.5f + fz;
}

void
CBoat::PruneWakeTrail(void)
{
	int i;

	for(i = 0; i < ARRAY_SIZE(m_afWakePointLifeTime); i++){
		if(m_afWakePointLifeTime[i] <= 0.0f)
			break;
		if(m_afWakePointLifeTime[i] <= CTimer::GetTimeStep()){
			m_afWakePointLifeTime[i] = 0.0f;
			break;
		}
		m_afWakePointLifeTime[i] -= CTimer::GetTimeStep();
	}
	m_nNumWakePoints = i;
}

void
CBoat::AddWakePoint(CVector point)
{
	int i;
	if(m_afWakePointLifeTime[0] > 0.0f){
		if((CVector2D(GetPosition()) - m_avec2dWakePoints[0]).MagnitudeSqr() < SQR(1.0f)){
			for(i = Min(m_nNumWakePoints, ARRAY_SIZE(m_afWakePointLifeTime)-1); i != 0; i--){
				m_avec2dWakePoints[i] = m_avec2dWakePoints[i-1];
				m_afWakePointLifeTime[i] = m_afWakePointLifeTime[i-1];
			}
			m_avec2dWakePoints[0] = point;
			m_afWakePointLifeTime[0] = 400.0f;
			if(m_nNumWakePoints < ARRAY_SIZE(m_afWakePointLifeTime))
				m_nNumWakePoints++;
		}
	}else{
		m_avec2dWakePoints[0] = point;
		m_afWakePointLifeTime[0] = 400.0f;
		m_nNumWakePoints = 1;
	}
}
