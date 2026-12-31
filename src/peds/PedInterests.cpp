#include "common.h"

#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

static bool
IsWorthMugging(CPed *ped)
{
	return (ped->m_nPedType == PEDTYPE_CIVFEMALE || ped->m_nPedType == PEDTYPE_CIVMALE
		|| ped->m_nPedType == PEDTYPE_CRIMINAL || ped->m_nPedType == PEDTYPE_UNUSED1
		|| ped->m_nPedType == PEDTYPE_PROSTITUTE)
		&& ped->CharCreatedBy != MISSION_CHAR
		&& ped->IsPedShootable()
		&& ped->m_objective != OBJECTIVE_MUG_CHAR;
}

static CPed*
FindCharToMug(CPed *ped)
{
	CPed *charToMug = nil;
	for (int i = 0; i < ped->m_numNearPeds; ++i) {
		CPed *nearPed = ped->m_nearPeds[i];

		if ((nearPed->GetPosition() - ped->GetPosition()).MagnitudeSqr() > sq(7.0f))
			break;

		if (IsWorthMugging(nearPed)) {
			charToMug = nearPed;
			break;
		}
	}
	return charToMug;
}

static bool
IsWorthStealing(CVehicle *veh, int bestMonetaryValue)
{
	return veh->m_vecMoveSpeed.Magnitude() <= 0.1f && veh->IsVehicleNormal()
		&& veh->IsCar() && bestMonetaryValue < veh->pHandling->nMonetaryValue;
}

static bool
IsCarToSteal(int bestMonetaryValue, int vehicle, CEntity **vehicles)
{
	return bestMonetaryValue > 2000 && vehicle != -1 && vehicles[vehicle];
}

static bool
StealMostExpensiveCar(CPed *ped)
{
	int mostExpensiveVehAround = -1;
	int bestMonetaryValue = 0;

	CVector pos = ped->GetPosition();
	int16 lastVehicle;
	CEntity *vehicles[8];
	CWorld::FindObjectsInRange(pos, 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

	for (int i = 0; i < lastVehicle; i++) {
		CVehicle* veh = (CVehicle*)vehicles[i];

		if (veh->VehicleCreatedBy != MISSION_VEHICLE) {
			if (IsWorthStealing(veh, bestMonetaryValue)) {
				mostExpensiveVehAround = i;
				bestMonetaryValue = veh->pHandling->nMonetaryValue;
			}
		}
	}
	if (IsCarToSteal(bestMonetaryValue, mostExpensiveVehAround, vehicles)) {
		ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, vehicles[mostExpensiveVehAround]);
		ped->m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
		return true;
	}
	return false;
}

static void
MugSomeone(CPed *ped)
{
	CPed *charToMug = FindCharToMug(ped);
	if (charToMug)
		ped->SetObjective(OBJECTIVE_MUG_CHAR, charToMug);

	ped->m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
}

static bool
CommitCrime(CPed *ped)
{
	if (ped->m_nPedType == PEDTYPE_CRIMINAL && ped->m_carJackTimer < CTimer::GetTimeInMilliseconds()) {
		// Find a car to steal or a ped to mug if we haven't already decided to steal a car
		if (CGeneral::GetRandomNumber() % 100 < 10) {
			if (StealMostExpensiveCar(ped))
				return true;
			ped->m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
		} else if (ped->m_objective != OBJECTIVE_MUG_CHAR && !(CGeneral::GetRandomNumber() & 7)) {
			MugSomeone(ped);
		}
	}
	return false;
}

#ifndef VC_PED_PORTS
static bool
IsReadyToChat(CPed *ped, CPed *nearPed)
{
	return nearPed->m_nPedState == PED_WANDER_PATH && ped->WillChat(nearPed);
}

static bool
ChatWithNearPed(CPed *ped)
{
	// += 2 is weird
	for (int i = 0; i < ped->m_numNearPeds; i += 2) {
		if (!IsReadyToChat(ped, ped->m_nearPeds[i]))
			continue;

		if (CGeneral::GetRandomNumberInRange(0, 100) >= 100) {
			ped->m_chatTimer = CTimer::GetTimeInMilliseconds() + 30000;
			continue;
		}
		if ((ped->GetPosition() - ped->m_nearPeds[i]->GetPosition()).Magnitude() >= 1.8f) {
			ped->m_chatTimer = CTimer::GetTimeInMilliseconds() + 30000;
		} else if (ped->CanSeeEntity(ped->m_nearPeds[i])) {
			int time = CGeneral::GetRandomNumber() % 4000 + 10000;
			ped->SetChat(ped->m_nearPeds[i], time);
			ped->m_nearPeds[i]->SetChat(ped, time);
			return true;
		}
	}
	return false;
}
#endif

#ifdef VC_PED_PORTS
static bool
IsCloseAndReadyToChat(CPed *ped, int i)
{
	return (ped->GetPosition() - ped->m_nearPeds[i]->GetPosition()).Magnitude() < 1.8f
		&& ped->CanSeeEntity(ped->m_nearPeds[i])
		&& ped->m_nearPeds[i]->CanSeeEntity(ped)
		&& ped->WillChat(ped->m_nearPeds[i]);
}

static bool
ChatWithSeeingPed(CPed *ped)
{
	for (int i = 0; i < ped->m_numNearPeds; i ++) {
		if (ped->m_nearPeds[i] && ped->m_nearPeds[i]->m_nPedState == PED_WANDER_PATH) {
			if (IsCloseAndReadyToChat(ped, i)) {

				int time = CGeneral::GetRandomNumber() % 4000 + 10000;
				ped->SetChat(ped->m_nearPeds[i], time);
				ped->m_nearPeds[i]->SetChat(ped, time);
				return true;
			}
		}
	}
	return false;
}
#endif

static bool
SolicitNearCar(CPed *ped)
{
	CVector pos = ped->GetPosition();
	int16 lastVehicle;
	CEntity* vehicles[8];
	CWorld::FindObjectsInRange(pos, CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

	for (int i = 0; i < lastVehicle; i++) {
		CVehicle* veh = (CVehicle*)vehicles[i];

		if (!veh->IsVehicleNormal() || !veh->IsCar())
			continue;

		if ((ped->GetPosition() - veh->GetPosition()).Magnitude() < 5.0f && veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, nil)) {
			ped->SetObjective(OBJECTIVE_SOLICIT_VEHICLE, veh);
			ped->Say(SOUND_PED_SOLICIT);
			return true;
		}
	}
	return false;
}

static bool
BuyIceCreamNearby(CPed *ped)
{
	CVector pos = ped->GetPosition();
	int16 lastVehicle;
	CEntity* vehicles[8];
	CWorld::FindObjectsInRange(pos, CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

	for (int i = 0; i < lastVehicle; i++) {
		CVehicle* veh = (CVehicle*)vehicles[i];

		if (veh->GetModelIndex() != MI_MRWHOOP)
			continue;
		if (veh->GetStatus() == STATUS_ABANDONED || veh->GetStatus() == STATUS_WRECKED)
			continue;

		if ((ped->GetPosition() - veh->GetPosition()).Magnitude() < 5.0f) {
			ped->SetObjective(OBJECTIVE_BUY_ICE_CREAM, veh);
			return true;
		}
	}
	return false;
}

static bool
IsLookingForCustomers(CPed *ped)
{
	return !CGame::noProstitutes && ped->m_nPedType == PEDTYPE_PROSTITUTE && ped->CharCreatedBy != MISSION_CHAR
		&& ped->m_objectiveTimer < CTimer::GetTimeInMilliseconds() && !CTheScripts::IsPlayerOnAMission();
}

static bool
ChatWhileWandering(CPed *ped)
{
#ifndef VC_PED_PORTS
	if (CTimer::GetTimeInMilliseconds() > ped->m_chatTimer) {

		if (ChatWithNearPed(ped))
			return true;
	}
#else
	if (CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.5f) {
		return CTimer::GetTimeInMilliseconds() > ped->m_chatTimer && ChatWithSeeingPed(ped);
	} else {
		ped->m_chatTimer = CTimer::GetTimeInMilliseconds() + 200;
	}
#endif
	return false;
}

static bool
LikesIceCream(CPed *ped)
{
	return ped->m_nPedType == PEDTYPE_CIVMALE || ped->m_nPedType == PEDTYPE_CIVFEMALE;
}

static bool
HasTimeToLookAround(CPed *ped)
{
	return ped->IsPedInControl() && ped->m_objective == OBJECTIVE_NONE && ped->CharCreatedBy != MISSION_CHAR;
}

static void
LookForTrade(CPed *ped)
{
	// Parts below aren't there in VC, they're in somewhere else.
	if (IsLookingForCustomers(ped) && SolicitNearCar(ped))
		return;
	if (LikesIceCream(ped) && BuyIceCreamNearby(ped))
		return;
}

void
CPed::ScanForInterestingStuff(void)
{
	if (!HasTimeToLookAround(this))
		return;

	LookForSexyPeds();
	LookForSexyCars();
	if (LookForInterestingNodes())
		return;

	if (CommitCrime(this))
		return;

	if (m_nPedState == PED_WANDER_PATH && ChatWhileWandering(this))
		return;

	LookForTrade(this);
}

static bool
IsSexierFemale(CPed *ped, CPed *nearPed)
{
	return (nearPed->m_pedStats->m_sexiness > ped->m_pedStats->m_sexiness)
#ifdef FIX_BUGS
		// react to prostitutes as well
		&& ((nearPed->m_nPedType == PEDTYPE_CIVFEMALE) || (nearPed->m_nPedType == PEDTYPE_PROSTITUTE));
#else
		&& nearPed->m_nPedType == PEDTYPE_CIVFEMALE;
#endif
}

static bool
HasNoEyeForSexyPeds(CPed *ped)
{
	return (!ped->IsPedInControl() && ped->m_nPedState != PED_DRIVING)
		|| ped->m_lookTimer >= CTimer::GetTimeInMilliseconds() ||
#ifdef FIX_BUGS
		// gang members have these lines too
		(!ped->IsGangMember() && ped->m_nPedType != PEDTYPE_CIVMALE)
#else
		ped->m_nPedType != PEDTYPE_CIVMALE
#endif
		;
}

void
CPed::LookForSexyPeds(void)
{
	if (HasNoEyeForSexyPeds(this)
		)
		return;

	for (int i = 0; i < m_numNearPeds; i++) {
		if (!CanSeeEntity(m_nearPeds[i]))
			continue;
		if (!((GetPosition() - m_nearPeds[i]->GetPosition()).Magnitude() < 10.0f))
			continue;

		CPed *nearPed = m_nearPeds[i];
		if (IsSexierFemale(this, nearPed)) {

			SetLookFlag(nearPed, true);
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 4000;
			Say(SOUND_PED_CHAT_SEXY);
			return;
		}
	}
	m_lookTimer = CTimer::GetTimeInMilliseconds() + 10000;
}

static void
InvestigateAttractor(CPed *ped, C2dEffect *effect, const CVector2D &effectPos, float angleToFace)
{
	switch (effect->attractor.type) {
		case ATTRACTORTYPE_ICECREAM:
			ped->SetInvestigateEvent(EVENT_ICECREAM, effectPos, 0.1f, 15000, angleToFace);
			break;
		case ATTRACTORTYPE_STARE:
			ped->SetInvestigateEvent(EVENT_SHOPSTALL, effectPos, 1.0f,
								CGeneral::GetRandomNumberInRange(8000, 10 * effect->attractor.probability + 8500),
								angleToFace);
			break;
		default:
			break;
	}
}

static int
GetFirstSector(int sector)
{
	if (sector < 0) sector = 0;
	return sector;
}

static bool
IsTooEarlyToLookForNodes(CPed *ped)
{
	return (CTimer::GetFrameCounter() + (ped->m_randomSeed % 256)) & 7 || CTimer::GetTimeInMilliseconds() <= ped->m_chatTimer;
}

static void
LimitToLastColumn(int &maxX)
{
#ifdef FIX_BUGS
	if (maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X - 1;
#else
	if (maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X;
#endif
}

static void
LimitToLastRow(int &maxY)
{
#ifdef FIX_BUGS
	if (maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y - 1;
#else
	if (maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y;
#endif
}

bool
CPed::LookForInterestingNodes(void)
{
	CBaseModelInfo *model;
	CPtrNode *ptrNode;
	CVector effectDist;
	C2dEffect *effect;
	CMatrix *objMat;

	if (IsTooEarlyToLookForNodes(this)) {
		return false;
	}
	bool found = false;
	uint8 randVal = CGeneral::GetRandomNumber() % 256;

	int minX = GetFirstSector(CWorld::GetSectorIndexX(GetPosition().x - CHECK_NEARBY_THINGS_MAX_DIST));
	int minY = GetFirstSector(CWorld::GetSectorIndexY(GetPosition().y - CHECK_NEARBY_THINGS_MAX_DIST));
	int maxX = CWorld::GetSectorIndexX(GetPosition().x + CHECK_NEARBY_THINGS_MAX_DIST);
	LimitToLastColumn(maxX);

	int maxY = CWorld::GetSectorIndexY(GetPosition().y + CHECK_NEARBY_THINGS_MAX_DIST);
	LimitToLastRow(maxY);

	for (int curY = minY; curY <= maxY && !found; curY++) {
		for (int curX = minX; curX <= maxX && !found; curX++) {
			CSector *sector = CWorld::GetSector(curX, curY);

			for (ptrNode = sector->m_lists[ENTITYLIST_VEHICLES].first; ptrNode && !found; ptrNode = ptrNode->next) {
				CVehicle *veh = (CVehicle*)ptrNode->item;
				model = veh->GetModelInfo();
				if (model->GetNum2dEffects() != 0) {
					for (int e = 0; e < model->GetNum2dEffects(); e++) {
						effect = model->Get2dEffect(e);
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							objMat = &veh->GetMatrix();
							CVector effectPos = veh->GetMatrix() * effect->pos;
							effectDist = effectPos - GetPosition();
							if (effectDist.MagnitudeSqr() < sq(8.0f)) {
								found = true;
								break;
							}
						}
					}
				}
			}
			for (ptrNode = sector->m_lists[ENTITYLIST_OBJECTS].first; ptrNode && !found; ptrNode = ptrNode->next) {
				CObject *obj = (CObject*)ptrNode->item;
				model = CModelInfo::GetModelInfo(obj->GetModelIndex());
				if (model->GetNum2dEffects() != 0) {
					for (int e = 0; e < model->GetNum2dEffects(); e++) {
						effect = model->Get2dEffect(e);
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							objMat = &obj->GetMatrix();
							CVector effectPos = obj->GetMatrix() * effect->pos;
							effectDist = effectPos - GetPosition();
							if (effectDist.MagnitudeSqr() < sq(8.0f)) {
								found = true;
								break;
							}
						}
					}
				}
			}
			for (ptrNode = sector->m_lists[ENTITYLIST_BUILDINGS].first; ptrNode && !found; ptrNode = ptrNode->next) {
				CBuilding *building = (CBuilding*)ptrNode->item;
				model = CModelInfo::GetModelInfo(building->GetModelIndex());
				if (model->GetNum2dEffects() != 0) {
					for (int e = 0; e < model->GetNum2dEffects(); e++) {
						effect = model->Get2dEffect(e);
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							objMat = &building->GetMatrix();
							CVector effectPos = building->GetMatrix() * effect->pos;
							effectDist = effectPos - GetPosition();
							if (effectDist.MagnitudeSqr() < sq(8.0f)) {
								found = true;
								break;
							}
						}
					}
				}
			}
			for (ptrNode = sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP].first; ptrNode && !found; ptrNode = ptrNode->next) {
				CBuilding *building = (CBuilding*)ptrNode->item;
				model = CModelInfo::GetModelInfo(building->GetModelIndex());
				if (model->GetNum2dEffects() != 0) {
					for (int e = 0; e < model->GetNum2dEffects(); e++) {
						effect = model->Get2dEffect(e);
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							objMat = &building->GetMatrix();
							CVector effectPos = building->GetMatrix() * effect->pos;
							effectDist = effectPos - GetPosition();
							if (effectDist.MagnitudeSqr() < sq(8.0f)) {
								found = true;
								break;
							}
						}
					}
				}
			}
		}
	}

	if (!found)
		return false;

	CVector effectFrontLocal = Multiply3x3(*objMat, effect->attractor.dir);
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(effectFrontLocal.x, effectFrontLocal.y, 0.0f, 0.0f);
	randVal = CGeneral::GetRandomNumber() % 256;
	if (randVal <= m_randomSeed % 256) {
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 2000;
		SetLookFlag(angleToFace, true);
		SetLookTimer(1000);
		return false;
	}

	CVector2D effectPos = *objMat * effect->pos;
	InvestigateAttractor(this, effect, effectPos, angleToFace);
	return true;
}
