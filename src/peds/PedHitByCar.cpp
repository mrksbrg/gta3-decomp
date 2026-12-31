#include "common.h"
#include "main.h"
#include "RpAnimBlend.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendAssociation.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "Darkel.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "General.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Stats.h"
#include "TempColModels.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "WaterLevel.h"
#include "World.h"

static void
ThrowBonnet(CVehicle *car)
{
	if (car->m_vehType == VEHICLE_TYPE_CAR) {
		CObject *bonnet = ((CAutomobile*)car)->RemoveBonnetInPedCollision();

		if (bonnet) {
			if (CGeneral::GetRandomNumber() & 1) {
				bonnet->m_vecMoveSpeed += Multiply3x3(car->GetMatrix(), CVector(0.1f, 0.0f, 0.5f));
			} else {
				bonnet->m_vecMoveSpeed += Multiply3x3(car->GetMatrix(), CVector(-0.1f, 0.0f, 0.5f));
			}
			CVector forceDir = car->GetUp() * 10.0f;
			bonnet->ApplyTurnForce(forceDir, car->GetForward());
		}
	}
}

static void
ShakePadOfDriver(CVehicle *car)
{
	float carSpeed = car->m_vecMoveSpeed.Magnitude();
	uint8 shakeFreq;
	if (100.0f * carSpeed * 2000.0f / car->m_fMass + 80.0f <= 250.0f) {
		shakeFreq = 100.0f * carSpeed * 2000.0f / car->m_fMass + 80.0f;
	} else {
		shakeFreq = 250.0f;
	}
	CPad::GetPad(0)->StartShake(40000 / shakeFreq, shakeFreq);
}

static bool
IsRunOver(CPed *ped, CVehicle *car, float impulse)
{
	return (impulse > 12.0f || car->GetModelIndex() == MI_TRAIN) && !ped->IsPlayer();
}

static bool
IsAlreadyFalling(CPed *ped)
{
	return ped->m_nPedState == PED_FALL || ped->m_nPedState == PED_DIE;
}

static bool
HitsFrontOfCar(float carFrontAndDistDotProd, uint8 randVal)
{
	return (carFrontAndDistDotProd <= 0.1 || randVal == 1) && randVal != 0;
}

static void
JumpOverCar(CVector &distVec, uint8 damageDir, float unknown)
{
	if (damageDir != 1 && damageDir != 3)
		distVec.z += unknown;
	else
		distVec.z += 1.5f * unknown;
}

static bool
SlowsDownWithCar(CPed *ped, CVehicle *car)
{
	return car->GetModelIndex() != MI_TRAIN && !ped->bHasHitWall;
}

static bool
DiesUnderCar(CPed *ped)
{
	return ped->DyingOrDead() && ped->bIsPedDieAnimPlaying && !ped->m_pCollidingEntity;
}

static void
TurnDamageAround(uint8 &damageDir)
{
	damageDir += 2;
	if (damageDir > 3)
		damageDir = damageDir - 4;
}

static void
MoveWithCarAndSplatter(CPed *ped, CVehicle *car, uint8 &damageDir)
{
	ped->m_vecMoveSpeed = 0.9f * car->m_vecMoveSpeed;
	ped->m_vecMoveSpeed.z = 0.0f;
	if (damageDir == 1 || damageDir == 3)
		damageDir = 2;
	if (CGame::nastyGame)
		DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_SPLATTER, 0.0f);
}

static bool
LiesFreely(CPed *ped)
{
	return ped->OnGround() && !ped->m_pCollidingEntity;
}

static float
FindDamageByCar(CPed *ped, CVehicle *car)
{
	float damage;

	if (ped->IsPlayer() && car->GetModelIndex() == MI_TRAIN)
		damage = 150.0f;
	else
		damage = 30.0f;
	return damage;
}

static bool
IsTrapped(CPed *ped, CVehicle *car)
{
	return ped->bHasHitWall || car->GetModelIndex() == MI_TRAIN || ped->m_vecDamageNormal.z < -0.8f;
}

static bool
CanBeRunOver(CPed *ped, CVehicle *car)
{
	if (!ped->IsPlayer() || IsTrapped(ped, car))
		return true;
	return false;
}

static void
BeKnockedOverByCar(CPed *ped, CVehicle *car, CVector &distVec)
{
	ped->bIsStanding = false;
	uint8 fallDirection = ped->GetLocalDirection(-car->m_vecMoveSpeed);
	float damage;
	damage = FindDamageByCar(ped, car);

	ped->InflictDamage(car, WEAPONTYPE_RAMMEDBYCAR, damage, PEDPIECE_TORSO, fallDirection);
	ped->SetFall(1000, (AnimationId)(fallDirection + ANIM_STD_HIGHIMPACT_FRONT), true);

	if (LiesFreely(ped) &&
	    CanBeRunOver(ped, car)) {

		ped->m_pCollidingEntity = car;
	}

	ped->bKnockedUpIntoAir = false;
	if (SlowsDownWithCar(ped, car)) {
		ped->m_vecMoveSpeed = car->m_vecMoveSpeed * 0.75f;
	}
	ped->m_vecMoveSpeed.z = 0.0f;
	distVec.Normalise();
}

static void
StayUnderCar(CPed *ped, CVehicle *car, PedNode nodeToDamage)
{
	if (DiesUnderCar(ped)) {
		ped->m_pCollidingEntity = car;
	}
	if (nodeToDamage == PED_MID)
		ped->bKnockedUpIntoAir = true;
	else
		ped->bKnockedUpIntoAir = false;
}

static bool
IsHardHit(CPed *ped, float impulse)
{
	return impulse > 6.0f && (!ped->IsPlayer() || impulse > 10.0f);
}

static bool
IsHitFromAbove(CPed *ped, float impulse)
{
	return ped->m_vecDamageNormal.z < -0.8f && impulse > 3.0f;
}

static void
FindPieceToDamage(PedNode nodeToDamage, ePedPieceTypes &pieceToDamage)
{
	switch (nodeToDamage) {
		case PED_HEAD:
			pieceToDamage = PEDPIECE_HEAD;
			break;
		case PED_UPPERARML:
			pieceToDamage = PEDPIECE_LEFTARM;
			break;
		case PED_UPPERARMR:
			pieceToDamage = PEDPIECE_RIGHTARM;
			break;
		default:
			pieceToDamage = PEDPIECE_MID;
			break;
	}
}

static void
ReportHitAndRun(CPed *ped, CVehicle *car)
{
	if (car->pDriver) {
		CEventList::RegisterEvent((ped->m_nPedType == PEDTYPE_COP ? EVENT_HIT_AND_RUN_COP : EVENT_HIT_AND_RUN), EVENT_ENTITY_PED, ped, car->pDriver, 1000);
	}
}

static void
LoseFooting(CPed *ped, CVehicle *car, uint8 &damageDir)
{
	if (car == FindPlayerVehicle()) {
		ShakePadOfDriver(car);
	}
	ped->bIsStanding = false;
	damageDir = ped->GetLocalDirection(-ped->m_vecMoveSpeed);
}

static void
FindThrowDirection(CVehicle *car, CVector &distVec, uint8 &damageDir, float unknown)
{
	// After this point, distVec isn't distVec anymore.
	distVec = car->m_vecMoveSpeed;
	distVec.Normalise();
	distVec *= 0.2 * unknown;

	JumpOverCar(distVec, damageDir, unknown);
}

static bool
IsCarriedByVehicle(CPed *ped)
{
	return ped->m_pCurSurface->IsVehicle() && (((CVehicle*)ped->m_pCurSurface)->m_vehType == VEHICLE_TYPE_BOAT || ped->IsPlayer());
}

static void
RiseAboveFront(CPed *ped, float &carHighestZ)
{
	float highestZDist = carHighestZ - ped->GetPosition().z;
	if (highestZDist > 0.0f) {
		ped->GetMatrix().GetPosition().z += 0.5f * highestZDist;
		carHighestZ += highestZDist * 0.25f;
	}
}

static float
FindSpeedToReachTop(CPed *ped, CVehicle *car, CColModel *vehColModel)
{
	float vehColMaxY = vehColModel->boundingBox.max.y;
	float vehColMinY = vehColModel->boundingBox.min.y;
	float vehColMaxZ = vehColModel->boundingBox.max.z;
	float carFrontZ = car->GetForward().z;
	float carHighestZ, carLength;

	if (carFrontZ < -0.2f) {
		// Highest point of car's back
		carHighestZ = (car->GetMatrix() * CVector(0.0f, vehColMinY, vehColMaxZ)).z;
		carLength = vehColMaxY - vehColMinY;

	} else if (carFrontZ > 0.1f) {
		// Highest point of car's front
		carHighestZ = (car->GetMatrix() * CVector(0.0f, vehColMaxY, vehColMaxZ)).z;
		RiseAboveFront(ped, carHighestZ);
		carLength = vehColMaxY;

	} else {
		// Highest point of car's front
		carHighestZ = (car->GetMatrix() * CVector(0.0f, vehColMaxY, vehColMaxZ)).z;
		carLength = vehColMaxY;
	}

	return (carHighestZ - ped->GetPosition().z) / (carLength / car->m_vecMoveSpeed.Magnitude());
}

#ifdef VC_PED_PORTS
static bool
IsThreatToGang(CPed *ped, CPed *driver)
{
	return driver && driver->IsPlayer()
#ifdef FIX_BUGS
		&& (ped->CharCreatedBy != MISSION_CHAR || ped->bRespondsToThreats) && (!ped->m_leader || ped->m_leader != driver)
#endif
		;
}

static void
AngerGangOfVictim(CPed *ped, CVehicle *car)
{
	if (ped->IsGangMember()) {
		CPed *driver = car->pDriver;
		if (IsThreatToGang(ped, driver)) {
			ped->RegisterThreatWithGangPeds(driver);
		}
	}
}
#endif

static PedNode
FindArmHitByCar(float carRightAndDistDotProd)
{
	if (carRightAndDistDotProd <= 0.0f)
		return PED_UPPERARML;
	else
		return PED_UPPERARMR;
}

static bool
RidesOnVehicle(CPed *ped)
{
	if (ped->m_pCurSurface) {
		if (IsCarriedByVehicle(ped))
			return true;
	}
	return false;
}

static bool
CannotBeHitByCar(CPed *ped)
{
	if (ped->m_nPedState == PED_DEAD)
		return true;

	if (RidesOnVehicle(ped))
		return true;
	return false;
}

static void
RememberCarThatHit(CPed *ped, CVehicle *car)
{
	if (!ped->m_pCollidingEntity || car->GetStatus() == STATUS_PLAYER)
		ped->m_pCollidingEntity = car;
}

static bool
IsHitByFront(CVehicle *car, const CVector &distVec, uint8 randVal)
{
	float carFrontAndDistDotProd = DotProduct(distVec, car->GetForward());

	// carFrontAndDistDotProd <= 0.0 car looks to us
	return HitsFrontOfCar(carFrontAndDistDotProd, randVal);
}

static void
BeRunOver(CPed *ped, CVehicle *car, CVector &distVec)
{
	CVehicleModelInfo *vehModel;
	CColModel *vehColModel;
	uint8 damageDir;
	PedNode nodeToDamage;
	eWeaponType killMethod;

	nodeToDamage = PED_TORSO;
	killMethod = WEAPONTYPE_RAMMEDBYCAR;
	uint8 randVal = CGeneral::GetRandomNumber() & 3;

	LoseFooting(ped, car, damageDir);
	vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(car->GetModelIndex());
	vehColModel = vehModel->GetColModel();
	float carRightAndDistDotProd = DotProduct(distVec, car->GetRight());

	if (car->GetModelIndex() == MI_TRAIN) {
		killMethod = WEAPONTYPE_RUNOVERBYCAR;
		nodeToDamage = PED_HEAD;
		MoveWithCarAndSplatter(ped, car, damageDir);

	// Car doesn't look to us
	} else if (DotProduct(car->m_vecMoveSpeed, car->GetForward()) >= 0.0f){

		if (0.99f * vehColModel->boundingBox.max.x < Abs(carRightAndDistDotProd)) {

			// We're at the right of the car
			nodeToDamage = FindArmHitByCar(carRightAndDistDotProd);

			if (Abs(DotProduct(distVec, car->GetForward())) < 0.85f * vehColModel->boundingBox.max.y) {
				killMethod = WEAPONTYPE_RUNOVERBYCAR;
				MoveWithCarAndSplatter(ped, car, damageDir);

			}
		} else {
			if (IsHitByFront(car, distVec, randVal)) {
				killMethod = WEAPONTYPE_RUNOVERBYCAR;
				nodeToDamage = PED_HEAD;
				MoveWithCarAndSplatter(ped, car, damageDir);

			} else {
				nodeToDamage = PED_MID;
				float pedJumpSpeedToReachHighestZ = FindSpeedToReachTop(ped, car, vehColModel);

				// TODO: What are we doing down here?
				float unknown = ((CGeneral::GetRandomNumber() % 256) * 0.002 + 1.5) * pedJumpSpeedToReachHighestZ;

				FindThrowDirection(car, distVec, damageDir, unknown);

				ped->m_vecMoveSpeed = distVec;
				TurnDamageAround(damageDir);

				ThrowBonnet(car);
			}
		}
	}

	ReportHitAndRun(ped, car);

	ePedPieceTypes pieceToDamage;
	FindPieceToDamage(nodeToDamage, pieceToDamage);
	ped->InflictDamage(car, killMethod, 1000.0f, pieceToDamage, damageDir);

	StayUnderCar(ped, car, nodeToDamage);
}

void
CPed::KillPedWithCar(CVehicle *car, float impulse)
{
	if (IsAlreadyFalling(this)) {
		RememberCarThatHit(this, car);
		return;
	}

	if (CannotBeHitByCar(this))
		return;

	CVector distVec = GetPosition() - car->GetPosition();

	if (IsRunOver(this, car, impulse)) {
		BeRunOver(this, car, distVec);

		distVec.Normalise();

#ifdef VC_PED_PORTS
		distVec *= Min(car->m_fMass / 1400.0f, 1.0f);
#endif
		car->ApplyMoveForce(distVec * -100.0f);
		Say(SOUND_PED_DEFEND);

	} else if (IsHitFromAbove(this, impulse)
		|| IsHardHit(this, impulse)) {

		BeKnockedOverByCar(this, car, distVec);
#ifdef VC_PED_PORTS
		distVec *= Min(car->m_fMass / 1400.0f, 1.0f);
#endif
		car->ApplyMoveForce(distVec * -60.0f);
		Say(SOUND_PED_DEFEND);
	}

#ifdef VC_PED_PORTS
	// Killing gang members with car wasn't triggering a fight, until now... Taken from VC.
	AngerGangOfVictim(this, car);
#endif
}
