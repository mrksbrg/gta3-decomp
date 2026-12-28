#include "common.h"
#include "main.h"

#include "General.h"
#include "Timer.h"
#include "Pad.h"
#include "Vehicle.h"
#include "Pools.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "Population.h"
#include "ModelIndices.h"
#include "World.h"
#include "Lights.h"
#include "PointLights.h"
#include "Renderer.h"
#include "DMAudio.h"
#include "Radar.h"
#include "Fire.h"
#include "Darkel.h"
#include "SaveBuf.h"
#include "ValueTable.h"

bool CVehicle::bWheelsOnlyCheat;
bool CVehicle::bAllDodosCheat;
bool CVehicle::bCheat3;
bool CVehicle::bCheat4;
bool CVehicle::bCheat5;
#ifdef ALT_DODO_CHEAT
bool CVehicle::bAltDodoCheat;
#endif
bool CVehicle::m_bDisableMouseSteering = true;

void *CVehicle::operator new(size_t sz) throw() { return CPools::GetVehiclePool()->New();  }
void *CVehicle::operator new(size_t sz, int handle) throw() { return CPools::GetVehiclePool()->New(handle); }
void CVehicle::operator delete(void *p, size_t sz) throw() { CPools::GetVehiclePool()->Delete((CVehicle*)p); }
void CVehicle::operator delete(void *p, int handle) throw() { CPools::GetVehiclePool()->Delete((CVehicle*)p); }

#ifdef FIX_BUGS
// I think they meant that
#define DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE (MYRAND_MAX * 35 / 100)
#define DAMAGE_FLEE_ON_FOOT_PROBABILITY_VALUE (MYRAND_MAX * 70 / 100)
#else
#define DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE (35000)
#define DAMAGE_FLEE_ON_FOOT_PROBABILITY_VALUE (70000)
#endif
#define DAMAGE_HEALTH_TO_FLEE_ALWAYS (200.0f)
#define DAMAGE_HEALTH_TO_CATCH_FIRE (250.0f)


static void
ResetAutoPilot(CVehicle *vehicle)
{
	if(vehicle->m_audioEntityId >= 0)
		DMAudio.SetEntityStatus(vehicle->m_audioEntityId, TRUE);
	vehicle->m_nRadioStation = CGeneral::GetRandomNumber() % USERTRACK;
	vehicle->m_pCurGroundEntity = nil;
	vehicle->m_bRainAudioCounter = 0;
	vehicle->m_bRainSamplesCounter = 0;
	vehicle->m_comedyControlState = 0;
	vehicle->m_aCollPolys[0].valid = false;
	vehicle->m_aCollPolys[1].valid = false;
	vehicle->AutoPilot.m_nCarMission = MISSION_NONE;
	vehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	vehicle->AutoPilot.m_nTimeToStartMission = CTimer::GetTimeInMilliseconds();
	vehicle->AutoPilot.m_bStayInCurrentLevel = false;
	vehicle->AutoPilot.m_bIgnorePathfinding = false;
}

CVehicle::CVehicle(uint8 CreatedBy)
{
	int i;

	m_nCurrentGear = 1;
	m_fChangeGearTime = 0.0f;
	m_fSteerInput = 0.0f;
	m_type = ENTITY_TYPE_VEHICLE;
	VehicleCreatedBy = CreatedBy;
	bIsLocked = false;
	bIsLawEnforcer = false;
	bIsAmbulanceOnDuty = false;
	bIsFireTruckOnDuty = false;
#ifdef FIX_BUGS
	bIsHandbrakeOn = false;
#endif
	CCarCtrl::UpdateCarCount(this, false);
	m_fHealth = 1000.0f;
	bEngineOn = true;
	bFreebies = true;
	pDriver = nil;
	m_nNumPassengers = 0;
	m_nNumGettingIn = 0;
	m_nGettingInFlags = 0;
	m_nGettingOutFlags = 0;
	m_nNumMaxPassengers = ARRAY_SIZE(pPassengers);
	for(i = 0; i < m_nNumMaxPassengers; i++)
		pPassengers[i] = nil;
	m_nBombTimer = 0;
	m_pBlowUpEntity = nil;
	m_nPacManPickupsCarried = 0;
	bComedyControls = false;
	bCraneMessageDone = false;
	bExtendedRange = false;
	bTakeLessDamage = false;
	bIsDamaged = false;
	bFadeOut = false;
	bIsBeingCarJacked = false;
	m_nTimeOfDeath = 0;
	m_pCarFire = nil;
	bHasBeenOwnedByPlayer = false;
	bCreateRoadBlockPeds = false;
	bCanBeDamaged = true;
	bUsingSpecialColModel = false;
	bOccupantsHaveBeenGenerated = false;
	bGunSwitchedOff = false;
	m_nGunFiringTime = 0;
	m_nTimeBlocked = 0;
	bLightsOn = false;
	bVehicleColProcessed = false;
	m_numPedsUseItAsCover = 0;
	bIsCarParkVehicle = false;
	bHasAlreadyBeenRecorded = false;
	m_bSirenOrAlarm = false;
	m_nCarHornTimer = 0;
	m_nCarHornPattern = 0;
	m_nAlarmState = 0;
	m_nDoorLock = CARLOCK_UNLOCKED;
	m_nLastWeaponDamage = -1;
	m_fMapObjectHeightAhead = m_fMapObjectHeightBehind = 0.0f;
	m_audioEntityId = DMAudio.CreateEntity(AUDIOTYPE_PHYSICAL, this);
	ResetAutoPilot(this);
}

CVehicle::~CVehicle()
{
	m_nAlarmState = 0;
	if (m_audioEntityId >= 0){
		DMAudio.DestroyEntity(m_audioEntityId);
		m_audioEntityId = -5;
	}
	CRadar::ClearBlipForEntity(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(this));
	if (pDriver)
		pDriver->FlagToDestroyWhenNextProcessed();
	for (int i = 0; i < m_nNumMaxPassengers; i++){
		if (pPassengers[i])
			pPassengers[i]->FlagToDestroyWhenNextProcessed();
	}
	if (m_pCarFire)
		m_pCarFire->Extinguish();
	CCarCtrl::UpdateCarCount(this, true);
	if (bIsAmbulanceOnDuty){
		CCarCtrl::NumAmbulancesOnDuty--;
		bIsAmbulanceOnDuty = false;
	}
	if (bIsFireTruckOnDuty){
		CCarCtrl::NumFiretrucksOnDuty--;
		bIsFireTruckOnDuty = false;
	}
}

void
CVehicle::SetModelIndex(uint32 id)
{
	CEntity::SetModelIndex(id);
	m_aExtras[0] = CVehicleModelInfo::ms_compsUsed[0];
	m_aExtras[1] = CVehicleModelInfo::ms_compsUsed[1];
	m_nNumMaxPassengers = CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(id);
}

bool
CVehicle::SetupLighting(void)
{
	ActivateDirectional();
	SetAmbientColoursForPedsCarsAndObjects();

	if(bRenderScorched){
		WorldReplaceNormalLightsWithScorched(Scene.world, 0.1f);
	}else{
		CVector coors = GetPosition();
		float lighting = CPointLights::GenerateLightsAffectingObject(&coors);
		if(!bHasBlip && lighting != 1.0f){
			SetAmbientAndDirectionalColours(lighting);
			return true;
		}
	}

	return false;
}

void
CVehicle::RemoveLighting(bool reset)
{
	CRenderer::RemoveVehiclePedLights(this, reset);
}

bool
CVehicle::IsLawEnforcementVehicle(void)
{
	switch(GetModelIndex()){
	case MI_FBICAR:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_PREDATOR:
	case MI_RHINO:
	case MI_BARRACKS:
		return true;
	default:
		return false;
	}
}

static const ValueRow<uint32, bool> VehiclesWithSiren[] = {
	{ MI_FIRETRUCK, true },
	{ MI_AMBULAN, true },
	{ MI_FBICAR, true },
	{ MI_MRWHOOP, true },
	{ MI_POLICE, true },
	{ MI_ENFORCER, true },
	{ MI_PREDATOR, true },
};

bool
CVehicle::UsesSiren(uint32 id)
{
	return FindValue<uint32, bool>(VehiclesWithSiren, id, false);
}

bool
CVehicle::CarHasRoof(void)
{
	if((pHandling->Flags & HANDLING_HAS_NO_ROOF) == 0)
		return true;
	if(m_aExtras[0] && m_aExtras[1])
		return false;
	return true;
}

bool
CVehicle::IsUpsideDown(void)
{
	if(GetUp().z > -0.9f)
		return false;
	return true;
}

bool
CVehicle::IsOnItsSide(void)
{
	if(GetRight().z < 0.8f && GetRight().z > -0.8f)
		return false;
	return true;
}

static void
StartEnforcingLaw(CVehicle *vehicle)
{
	if (!vehicle->bIsLawEnforcer) {
		vehicle->bIsLawEnforcer = true;
		CCarCtrl::NumLawEnforcerCars++;
	}
}

void
CVehicle::ChangeLawEnforcerState(uint8 enable)
{
	if (enable) {
		StartEnforcingLaw(this);
	} else {
		if (bIsLawEnforcer) {
			bIsLawEnforcer = false;
			CCarCtrl::NumLawEnforcerCars--;
		}
	}
}

void
CVehicle::ProcessCarAlarm(void)
{
	uint32 step;

	if(m_nAlarmState == 0 || m_nAlarmState == -1)
		return;

	step = CTimer::GetTimeStepInMilliseconds();
	if((uint16)m_nAlarmState < step)
		m_nAlarmState = 0;
	else
		m_nAlarmState -= step;
}

bool
CVehicle::IsSphereTouchingVehicle(float sx, float sy, float sz, float radius)
{
	float x, y, z;
	// sphere relative to vehicle
	CVector sph = CVector(sx, sy, sz) - GetPosition();
	CColModel *colmodel = GetColModel();

	x = DotProduct(sph, GetRight());
	if(colmodel->boundingBox.min.x - radius > x ||
	   colmodel->boundingBox.max.x + radius < x)
		return false;
	y = DotProduct(sph, GetForward());
	if(colmodel->boundingBox.min.y - radius > y ||
	   colmodel->boundingBox.max.y + radius < y)
		return false;
	z = DotProduct(sph, GetUp());
	if(colmodel->boundingBox.min.z - radius > z ||
	   colmodel->boundingBox.max.z + radius < z)
		return false;

	return true;
}

#ifdef COMPATIBLE_SAVES
void
CVehicle::Save(uint8*& buf)
{
	ZeroSaveBuf(buf, 4);
	WriteSaveBuf(buf, GetRight().x);
	WriteSaveBuf(buf, GetRight().y);
	WriteSaveBuf(buf, GetRight().z);
	ZeroSaveBuf(buf, 4);
	WriteSaveBuf(buf, GetForward().x);
	WriteSaveBuf(buf, GetForward().y);
	WriteSaveBuf(buf, GetForward().z);
	ZeroSaveBuf(buf, 4);
	WriteSaveBuf(buf, GetUp().x);
	WriteSaveBuf(buf, GetUp().y);
	WriteSaveBuf(buf, GetUp().z);
	ZeroSaveBuf(buf, 4);
	WriteSaveBuf(buf, GetPosition().x);
	WriteSaveBuf(buf, GetPosition().y);
	WriteSaveBuf(buf, GetPosition().z);
	ZeroSaveBuf(buf, 16);
	SaveEntityFlags(buf);
	ZeroSaveBuf(buf, 212);
	AutoPilot.Save(buf);
	WriteSaveBuf(buf, m_currentColour1);
	WriteSaveBuf(buf, m_currentColour2);
	ZeroSaveBuf(buf, 2);
	WriteSaveBuf(buf, m_nAlarmState);
	ZeroSaveBuf(buf, 43);
	WriteSaveBuf(buf, m_nNumMaxPassengers);
	ZeroSaveBuf(buf, 2);
	WriteSaveBuf(buf, field_1D0[0]);
	WriteSaveBuf(buf, field_1D0[1]);
	WriteSaveBuf(buf, field_1D0[2]);
	WriteSaveBuf(buf, field_1D0[3]);
	ZeroSaveBuf(buf, 8);
	WriteSaveBuf(buf, m_fSteerAngle);
	WriteSaveBuf(buf, m_fGasPedal);
	WriteSaveBuf(buf, m_fBrakePedal);
	WriteSaveBuf(buf, VehicleCreatedBy);
	uint8 flags = 0;
	if (bIsLawEnforcer) flags |= BIT(0);
	if (bIsLocked) flags |= BIT(3);
	if (bEngineOn) flags |= BIT(4);
	if (bIsHandbrakeOn) flags |= BIT(5);
	if (bLightsOn) flags |= BIT(6);
	if (bFreebies) flags |= BIT(7);
	WriteSaveBuf(buf, flags);
	ZeroSaveBuf(buf, 10);
	WriteSaveBuf(buf, m_fHealth);
	WriteSaveBuf(buf, m_nCurrentGear);
	ZeroSaveBuf(buf, 3);
	WriteSaveBuf(buf, m_fChangeGearTime);
	ZeroSaveBuf(buf, 4);
	WriteSaveBuf(buf, m_nTimeOfDeath);
	ZeroSaveBuf(buf, 2);
	WriteSaveBuf(buf, m_nBombTimer);
	ZeroSaveBuf(buf, 12);
	WriteSaveBuf(buf, m_nDoorLock);
	ZeroSaveBuf(buf, 96);
}

void
CVehicle::Load(uint8*& buf)
{
	CMatrix tmp;
	SkipSaveBuf(buf, 4);
	ReadSaveBuf(&tmp.GetRight().x, buf);
	ReadSaveBuf(&tmp.GetRight().y, buf);
	ReadSaveBuf(&tmp.GetRight().z, buf);
	SkipSaveBuf(buf, 4);
	ReadSaveBuf(&tmp.GetForward().x, buf);
	ReadSaveBuf(&tmp.GetForward().y, buf);
	ReadSaveBuf(&tmp.GetForward().z, buf);
	SkipSaveBuf(buf, 4);
	ReadSaveBuf(&tmp.GetUp().x, buf);
	ReadSaveBuf(&tmp.GetUp().y, buf);
	ReadSaveBuf(&tmp.GetUp().z, buf);
	SkipSaveBuf(buf, 4);
	ReadSaveBuf(&tmp.GetPosition().x, buf);
	ReadSaveBuf(&tmp.GetPosition().y, buf);
	ReadSaveBuf(&tmp.GetPosition().z, buf);
	m_matrix = tmp;
	SkipSaveBuf(buf, 16);
	LoadEntityFlags(buf);
	SkipSaveBuf(buf, 212);
	AutoPilot.Load(buf);
	ReadSaveBuf(&m_currentColour1, buf);
	ReadSaveBuf(&m_currentColour2, buf);
	SkipSaveBuf(buf, 2);
	ReadSaveBuf(&m_nAlarmState, buf);
	SkipSaveBuf(buf, 43);
	ReadSaveBuf(&m_nNumMaxPassengers, buf);
	SkipSaveBuf(buf, 2);
	ReadSaveBuf(&field_1D0[0], buf);
	ReadSaveBuf(&field_1D0[1], buf);
	ReadSaveBuf(&field_1D0[2], buf);
	ReadSaveBuf(&field_1D0[3], buf);
	SkipSaveBuf(buf, 8);
	ReadSaveBuf(&m_fSteerAngle, buf);
	ReadSaveBuf(&m_fGasPedal, buf);
	ReadSaveBuf(&m_fBrakePedal, buf);
	ReadSaveBuf(&VehicleCreatedBy, buf);
	uint8 flags;
	ReadSaveBuf(&flags, buf);
	bIsLawEnforcer = !!(flags & BIT(0));
	bIsLocked = !!(flags & BIT(3));
	bEngineOn = !!(flags & BIT(4));
	bIsHandbrakeOn = !!(flags & BIT(5));
	bLightsOn = !!(flags & BIT(6));
	bFreebies = !!(flags & BIT(7));
	SkipSaveBuf(buf, 10);
	ReadSaveBuf(&m_fHealth, buf);
	ReadSaveBuf(&m_nCurrentGear, buf);
	SkipSaveBuf(buf, 3);
	ReadSaveBuf(&m_fChangeGearTime, buf);
	SkipSaveBuf(buf, 4);
	ReadSaveBuf(&m_nTimeOfDeath, buf);
	SkipSaveBuf(buf, 2);
	ReadSaveBuf(&m_nBombTimer, buf);
	SkipSaveBuf(buf, 12);
	ReadSaveBuf(&m_nDoorLock, buf);
	SkipSaveBuf(buf, 96);
}
#endif
