#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessState.h"

// The state of peds, cars and other objects

namespace harness {

// What the trace's columns leave out of a thing that moves
static void
StateOfPhysical(StateHasher &hs, CPhysical *e)
{
	hs.Add("entity flags 1", (uint32)(e->bUsesCollision | e->bCollisionProcessed << 1 | e->bIsStatic << 2 | e->bHasContacted << 3 |
		e->bPedPhysics << 4 | e->bIsStuck << 5 | e->bIsInSafePosition << 6 | e->bUseCollisionRecords << 7 | e->bWasPostponed << 8 |
		e->bExplosionProof << 9 | e->bIsVisible << 10 | e->bHasCollided << 11 | e->bRenderScorched << 12 | e->bHasBlip << 13 |
		e->bIsBIGBuilding << 14 | e->bRenderDamaged << 15));
	hs.Add("entity flags 2", (uint32)(e->bBulletProof | e->bFireProof << 1 | e->bCollisionProof << 2 | e->bMeleeProof << 3 |
		e->bOnlyDamagedByPlayer << 4 | e->bStreamingDontDelete << 5 | e->bZoneCulled << 6 | e->bZoneCulled2 << 7 |
		e->bRemoveFromWorld << 8 | e->bHasHitWall << 9 | e->bImBeingRendered << 10 | e->bTouchingWater << 11 | e->bIsSubway << 12 |
		e->bDrawLast << 13 | e->bNoBrightHeadLights << 14 | e->bDoNotRender << 15 | e->bDistanceFade << 16));
	hs.Add("physical flags", (uint32)(e->bIsHeavy | e->bAffectedByGravity << 1 | e->bInfiniteMass << 2 | e->bIsInWater << 3 |
		e->bHitByTrain << 4 | e->bSkipLineCol << 5));
	PUTP(e, m_randomSeed); PUTP(e, m_audioEntityId); PUTP(e, m_nLastTimeCollided); PUTP(e, m_vecMoveFriction);
	PUTP(e, m_vecTurnFriction); PUTP(e, m_vecMoveSpeedAvg); PUTP(e, m_vecTurnSpeedAvg); PUTP(e, m_fMass); PUTP(e, m_fTurnMass);
	PUTP(e, m_fForceMultiplier); PUTP(e, m_fAirResistance); PUTP(e, m_fElasticity); PUTP(e, m_vecCentreOfMass);
	PUTP(e, m_nStaticFrames); PUTP(e, m_nCollisionRecords); PUTP(e, m_bIsVehicleBeingShifted); PUTP(e, m_fDistanceTravelled);
	PUTP(e, m_fDamageImpulse); PUTP(e, m_vecDamageNormal); PUTP(e, m_nDamagePieceType); PUTP(e, m_nSurfaceTouched); PUTP(e, m_nZoneLevel);
	PUTREF(e, m_pDamageEntity);
	if(!e->IsPed())
		PUTP(e, m_fBuoyancy);
	if(e->IsObject())
		PUTP(e, m_level);
	for(int32 i = 0; i < e->m_nCollisionRecords && i < PHYSICAL_MAX_COLLISIONRECORDS; i++)
		hs.Ref("m_aCollisionRecords", e->m_aCollisionRecords[i]);
}

static void
StateOfCollPoly(StateHasher &hs, const char *name, const CStoredCollPoly &poly)
{
	hs.Add("poly.valid", poly.valid);
	if(poly.valid)
		for(int32 i = 0; i < 3; i++)
			hs.Add(name, (const CVector&)poly.verts[i]);
}

static uint32
PedFlags(CPed *p, int32 part)
{
	uint32 f = 0;
#define B(flag) f = f << 1 | p->flag;
	if(part == 0){
		B(bIsStanding) B(bWasStanding) B(bIsAttacking) B(bIsPointingGunAt) B(bKeepTryingToLook) B(bIsRestoringLook) B(bIsAimingGun)
		B(bIsRestoringGun) B(bCanPointGunAtTarget) B(bIsTalking) B(bIsInTheAir) B(bIsLanding) B(bIsRunning) B(bHitSomethingLastFrame)
		B(bVehEnterDoorIsBlocked) B(bCanPedEnterSeekedCar) B(bRespondsToThreats) B(bRenderPedInCar) B(bChangedSeat)
		B(bUpdateAnimHeading) B(bBodyPartJustCameOff) B(bIsShooting) B(bFindNewNodeAfterStateRestore) B(bHasACamera)
		B(bGonnaInvestigateEvent) B(bPedIsBleeding) B(bStopAndShoot) B(bIsPedDieAnimPlaying) B(bUsePedNodeSeek)
		B(bObjectiveCompleted) B(bScriptObjectiveCompleted)
	}else if(part == 1){
		B(bKindaStayInSamePlace) B(bBeingChasedByPolice) B(bNotAllowedToDuck) B(bCrouchWhenShooting) B(bIsDucking)
		B(bGetUpAnimStarted) B(bDoBloodyFootprints) B(bFleeAfterExitingCar) B(bWanderPathAfterExitingCar) B(bIsLeader)
		B(bDontDragMeOutCar) B(m_ped_flagF8) B(bWillBeQuickJacked) B(bCancelEnteringCar) B(bObstacleShowedUpDuringKillObjective)
		B(bDuckAndCover) B(bStillOnValidPoly) B(bAllowMedicsToReviveMe) B(bResetWalkAnims) B(bStartWanderPathOnFoot) B(bOnBoat)
		B(bBusJacked) B(bGonnaKillTheCarJacker) B(bFadeOut) B(bKnockedUpIntoAir) B(bHitSteepSlope) B(bCullExtraFarAway)
		B(bClearObjective) B(bTryingToReachDryLand) B(bCollidedWithMyVehicle) B(bRichFromMugging)
	}else{
		B(bChrisCriminal) B(bShakeFist) B(bNoCriticalHits) B(bVehExitWillBeInstant) B(bHasAlreadyBeenRecorded) B(bFallenDown)
#ifdef PED_SKIN
		B(bDontAcceptIKLookAts)
#endif
		B(m_ped_flagI80)
	}
#undef B
	return f;
}

static void
StateOfPedIK(StateHasher &hs, CPed *p)
{
	const CPedIK &ik = p->m_pedIK;
	hs.Add("m_pedIK.m_headOrient", ik.m_headOrient.yaw); hs.Add("m_pedIK.m_headOrient", ik.m_headOrient.pitch);
	hs.Add("m_pedIK.m_torsoOrient", ik.m_torsoOrient.yaw); hs.Add("m_pedIK.m_torsoOrient", ik.m_torsoOrient.pitch);
	hs.Add("m_pedIK.m_upperArmOrient", ik.m_upperArmOrient.yaw); hs.Add("m_pedIK.m_upperArmOrient", ik.m_upperArmOrient.pitch);
	hs.Add("m_pedIK.m_lowerArmOrient", ik.m_lowerArmOrient.yaw); hs.Add("m_pedIK.m_lowerArmOrient", ik.m_lowerArmOrient.pitch);
	hs.Add("m_pedIK.m_flags", ik.m_flags);
}

static void
StateOfPedPath(StateHasher &hs, CPed *p)
{
	PUTP(p, m_actionX); PUTP(p, m_actionY); PUTP(p, m_nPedStateTimer); PUTP(p, m_nLastPedState); PUTP(p, m_nStoredMoveState);
	PUTP(p, m_nPrevMoveState); PUTP(p, m_nWaitState); PUTP(p, m_nWaitTimer); PUTP(p, m_nPathNodes); PUTP(p, m_nCurPathNode); PUTP(p, m_nPathDir);
	for(int32 j = 0; j < p->m_nPathNodes && j < 10; j++)
		hs.Add("m_stPathNodeStates", p->m_stPathNodeStates[j]);
	PUTREF(p, m_pLastPathNode); PUTREF(p, m_pNextPathNode);
	PUTP(p, m_routeLastPoint); PUTP(p, m_routeStartPoint); PUTP(p, m_routePointsPassed); PUTP(p, m_routeType); PUTP(p, m_routePointsBeingPassed);
}

static void
StateOfPedPlace(StateHasher &hs, CPed *p)
{
	PUTP(p, m_moved); PUTP(p, m_headingRate); PUTP(p, m_vehDoor); PUTP(p, m_walkAroundType); PUTREF(p, m_pCurrentPhysSurface);
	PUTP(p, m_vecOffsetFromPhysSurface); PUTREF(p, m_pCurSurface); PUTP(p, m_distanceToCountSeekDone); PUTP(p, bRunningToPhone);
	PUTP(p, m_phoneId);
	PUTP(p, m_phoneTalkTimer); hs.Add("m_lastAccident", AccidentIndex(p->m_lastAccident)); PUTP(p, m_nPedType);
	hs.Add("m_pedStats", p->m_pedStats ? (int32)p->m_pedStats->m_type : -1);
	PUTP(p, m_fleeFromPosX); PUTP(p, m_fleeFromPosY); PUTREF(p, m_fleeFrom); PUTP(p, m_fleeTimer); PUTREF(p, m_collidingEntityWhileFleeing);
	PUTP(p, m_collidingThingTimer); PUTREF(p, m_pCollidingEntity);
}

static void
StateOfPedWeapons(StateHasher &hs, CPed *p)
{
	for(int32 w = 0; w < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; w++){
		const CWeapon &weapon = p->m_weapons[w];
		hs.Add("m_weapons.m_eWeaponType", weapon.m_eWeaponType); hs.Add("m_weapons.m_eWeaponState", weapon.m_eWeaponState);
		hs.Add("m_weapons.m_nAmmoInClip", weapon.m_nAmmoInClip); hs.Add("m_weapons.m_nAmmoTotal", weapon.m_nAmmoTotal);
		hs.Add("m_weapons.m_nTimer", weapon.m_nTimer); hs.Add("m_weapons.m_bAddRotOffset", weapon.m_bAddRotOffset);
	}
}

static void
StateOfPedTimers(StateHasher &hs, CPed *p)
{
	PUTP(p, m_storedWeapon); PUTP(p, m_currentWeapon); PUTP(p, m_maxWeaponTypeAllowed); PUTP(p, m_wepSkills); PUTP(p, m_wepAccuracy);
	PUTREF(p, m_pPointGunAt); PUTP(p, m_vecHitLastPos); PUTP(p, m_curFightMove); PUTP(p, m_fightButtonPressure); PUTP(p, m_fightState);
	PUTP(p, m_takeAStepAfterAttack); PUTREF(p, m_pFire); PUTP(p, m_wepModelID); PUTP(p, m_leaveCarTimer); PUTP(p, m_getUpTimer);
	PUTP(p, m_lookTimer); PUTP(p, m_chatTimer); PUTP(p, m_attackTimer); PUTP(p, m_shootTimer); PUTP(p, m_carJackTimer);
	PUTP(p, m_objectiveTimer); PUTP(p, m_duckTimer); PUTP(p, m_duckAndCoverTimer); PUTP(p, m_bloodyFootprintCountOrDeathTime);
	PUTP(p, m_panicCounter); PUTP(p, m_deadBleeding); PUTP(p, m_bodyPartBleeding); PUTP(p, m_numNearPeds);
	for(int32 j = 0; j < p->m_numNearPeds && j < 10; j++)
		hs.Ref("m_nearPeds", p->m_nearPeds[j]);
	PUTP(p, m_lastWepDam); PUTP(p, m_lastSoundStart); PUTP(p, m_soundStart); PUTP(p, m_lastQueuedSound); PUTP(p, m_queuedSound);
	PUTP(p, m_vecSeekPosEx); PUTP(p, m_distanceToCountSeekDoneEx);
}

static void
StateOfPlayerPed(StateHasher &hs, CPlayerPed *q)
{
	PUTREF(q, m_pArrestingCop); PUTP(q, m_fMoveSpeed); PUTP(q, m_fCurrentStamina); PUTP(q, m_fMaxStamina); PUTP(q, m_fStaminaProgress);
	PUTP(q, m_nSelectedWepSlot); PUTP(q, m_bSpeedTimerFlag); PUTP(q, m_nEvadeAmount); PUTP(q, m_nSpeedTimer); PUTP(q, m_nHitAnimDelayTimer);
	PUTP(q, m_fAttackButtonCounter); PUTP(q, m_bHaveTargetSelected); PUTREF(q, m_pEvadingFrom); PUTP(q, m_nTargettableObjects);
	PUTP(q, m_bAdrenalineActive); PUTP(q, m_bHasLockOnTarget); PUTP(q, m_nAdrenalineTime); PUTP(q, m_bCanBeDamaged); PUTP(q, m_vecSafePos);
	for(int32 j = 0; j < 6; j++)
		hs.Ref("m_pPedAtSafePos", q->m_pPedAtSafePos[j]);
	PUTP(q, m_fWalkAngle); PUTP(q, m_fFPSMoveHeading);
}

static void
StateOfCop(StateHasher &hs, CCopPed *q)
{
	PUTP(q, m_nRoadblockNode); PUTP(q, m_fDistanceToTarget); PUTP(q, m_bIsInPursuit); PUTP(q, m_bIsDisabledCop); PUTP(q, m_bBeatingSuspect);
	PUTP(q, m_bStopAndShootDisabledZone); PUTP(q, m_bZoneDisabled); PUTP(q, m_nCopType);
}

static void
StateOfEmergencyPed(StateHasher &hs, CEmergencyPed *q)
{
	PUTREF(q, m_pRevivedPed); PUTP(q, m_nEmergencyPedState); hs.Add("m_pAttendedAccident", AccidentIndex(q->m_pAttendedAccident));
	PUTREF(q, m_pAttendedFire); PUTP(q, m_bStartedToCPR);
}

static void
StateOfPed(StateHasher &hs, CPed *p)
{
	StateOfPhysical(hs, p);
	StateOfCollPoly(hs, "m_collPoly", p->m_collPoly);
	hs.Add("ped flags 1", PedFlags(p, 0)); hs.Add("ped flags 2", PedFlags(p, 1)); hs.Add("ped flags 3", PedFlags(p, 2));
	PUTP(p, m_fCollisionSpeed); PUTP(p, CharCreatedBy); PUTP(p, m_prevObjective); PUTREF(p, m_pedInObjective);
	PUTREF(p, m_carInObjective); PUTP(p, m_nextRoutePointPos); PUTREF(p, m_leader); PUTP(p, m_pedFormation); PUTP(p, m_fearFlags);
	PUTREF(p, m_threatEntity); PUTP(p, m_eventOrThreat); PUTP(p, m_eventType); PUTREF(p, m_pEventEntity); PUTP(p, m_fAngleToEvent);
#ifdef PED_SKIN
	hs.Add("m_pWeaponModel", p->m_pWeaponModel != nil);
#endif
	hs.Add("m_pVehicleAnim", p->m_pVehicleAnim != nil);
	PUTP(p, m_vecAnimMoveDelta); PUTP(p, m_vecOffsetSeek);
	StateOfPedIK(hs, p);
	StateOfPedPath(hs, p);
	StateOfPedPlace(hs, p);
	StateOfPedWeapons(hs, p);
	StateOfPedTimers(hs, p);
	if(p->IsPlayer())
		StateOfPlayerPed(hs, (CPlayerPed*)p);
	else if(p->m_nPedType == PEDTYPE_COP)
		StateOfCop(hs, (CCopPed*)p);
	else if(p->m_nPedType == PEDTYPE_EMERGENCY || p->m_nPedType == PEDTYPE_FIREMAN)
		StateOfEmergencyPed(hs, (CEmergencyPed*)p);
}

void
StateOfPeds(StateHasher &hs)
{
	CPedPool *pool = CPools::GetPedPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CPed *p = pool->GetSlot(i);
		if(p == nil)
			continue;
		hs.Slot(i);
		StateOfPed(hs, p);
	}
}

static void
StateOfWanted(StateHasher &hs, const CWanted &w)
{
	PUT(w, m_nLastUpdateTime); PUT(w, m_nLastWantedLevelChange); PUT(w, m_fCrimeSensitivity); PUT(w, m_CurrentCops); PUT(w, m_MaxCops);
	PUT(w, m_MaximumLawEnforcerVehicles); PUT(w, m_CopsBeatingSuspect); PUT(w, m_RoadblockDensity);
	hs.Add("wanted flags", (uint32)(w.m_bIgnoredByCops | w.m_bIgnoredByEveryone << 1 | w.m_bSwatRequired << 2 | w.m_bFbiRequired << 3 |
		w.m_bArmyRequired << 4));
	for(int32 i = 0; i < 16; i++){
		const CCrimeBeingQd &c = w.m_aCrimes[i];
		if(c.m_nType == CRIME_NONE)
			continue;
		hs.Slot(i);
		hs.Add("m_aCrimes.m_nType", c.m_nType); hs.Id("m_aCrimes.m_nId", (uint32)c.m_nId); hs.Add("m_aCrimes.m_nTime", c.m_nTime);
		hs.Add("m_aCrimes.m_vecPosn", c.m_vecPosn); hs.Add("m_aCrimes.m_bReported", c.m_bReported);
		hs.Add("m_aCrimes.m_bPoliceDoesntCare", c.m_bPoliceDoesntCare);
	}
	for(int32 i = 0; i < 10; i++)
		hs.Ref("m_pCops", w.m_pCops[i]);
}

void
StateOfPolice(StateHasher &hs)
{
	PUTS(CWanted, MaximumWantedLevel); PUTS(CWanted, nMaximumWantedLevel);
	CPlayerPed *player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	if(player && player->m_pWanted)
		StateOfWanted(hs, *player->m_pWanted);
}

static void
StateOfDoor(StateHasher &hs, const CDoor &d)
{
	hs.Add("Doors.m_fMaxAngle", d.m_fMaxAngle); hs.Add("Doors.m_fMinAngle", d.m_fMinAngle); hs.Add("Doors.m_nDirn", d.m_nDirn);
	hs.Add("Doors.m_nAxis", d.m_nAxis); hs.Add("Doors.m_nDoorState", d.m_nDoorState); hs.Add("Doors.m_fPrevAngle", d.m_fPrevAngle);
	hs.Add("Doors.m_fAngVel", d.m_fAngVel); hs.Add("Doors.m_vecSpeed", d.m_vecSpeed);
}

static void
StateOfCar(StateHasher &hs, CAutomobile *c)
{
	const CDamageManager &d = c->Damage;
	hs.Add("Damage.m_fWheelDamageEffect", d.m_fWheelDamageEffect); hs.Add("Damage.m_engineStatus", d.m_engineStatus);
	hs.Add("Damage.m_wheelStatus", d.m_wheelStatus); hs.Add("Damage.m_doorStatus", d.m_doorStatus);
	hs.Add("Damage.m_lightStatus", d.m_lightStatus); hs.Add("Damage.m_panelStatus", d.m_panelStatus);
	for(int32 i = 0; i < 6; i++)
		StateOfDoor(hs, c->Doors[i]);
	PUTP(c, m_aSuspensionSpringRatioPrev); PUTP(c, m_aWheelTimer); PUTP(c, m_aWheelSkidmarkMuddy); PUTP(c, m_aWheelSkidmarkBloody);
	PUTP(c, m_aWheelPosition);
	hs.Add("car kind", (uint32)(c->bIsVan | c->bIsBus << 1 | c->bIsBig << 2 | c->bLowVehicle << 3));
	hs.Add("car flags", (uint32)(c->m_bombType | c->bTaxiLight << 3 | c->bDriverLastFrame << 4 | c->bFixedColour << 5 |
		c->bBigWheels << 6 | c->bWaterTight << 7 | c->bNotDamagedUpsideDown << 8 | c->bMoreResistantToDamage << 9));
	PUTREF(c, m_pBombRigger); PUTP(c, m_hydraulicState); PUTP(c, m_nBusDoorTimerEnd); PUTP(c, m_nBusDoorTimerStart);
	PUTP(c, m_aSuspensionSpringLength); PUTP(c, m_aSuspensionLineLength); PUTP(c, m_fHeightAboveRoad); PUTP(c, m_fTraction);
	PUTP(c, m_fVelocityChangeForAudio); PUTP(c, m_randomValues); PUTP(c, m_fFireBlowUpTimer);
	for(int32 i = 0; i < 4; i++)
		hs.Ref("m_aGroundPhysical", c->m_aGroundPhysical[i]);
	PUTP(c, m_aGroundOffset); PUTREF(c, m_pSetOnFireEntity); PUTP(c, m_weaponDoorTimerLeft); PUTP(c, m_weaponDoorTimerRight);
	PUTP(c, m_fCarGunLR); PUTP(c, m_fCarGunUD); PUTP(c, m_fPropellerRotation); PUTP(c, m_nWheelsOnGround); PUTP(c, m_nDriveWheelsOnGround);
	PUTP(c, m_nDriveWheelsOnGroundPrev); PUTP(c, m_fGasPedalAudio); PUTP(c, m_aWheelState);
}

static void
StateOfBoat(StateHasher &hs, CBoat *b)
{
	PUTP(b, m_fThrustZ); PUTP(b, m_fThrustY); PUTP(b, m_vecMoveRes); PUTP(b, m_vecTurnRes); PUTP(b, m_fMovingRotation);
	hs.Add("boat flags", (uint32)(b->bBoatInWater | b->bPropellerInWater << 1)); PUTP(b, m_bIsAnchored); PUTP(b, m_fOrientation);
	PUTP(b, m_fDamage); PUTREF(b, m_pSetOnFireEntity); PUTP(b, m_fAccelerate); PUTP(b, m_fBrake); PUTP(b, m_fSteeringLeftRight);
	PUTP(b, m_nPadID); PUTP(b, m_fVolumeUnderWater); PUTP(b, m_vecBuoyancePoint); PUTP(b, m_fPrevVolumeUnderWater);
	PUTP(b, m_nDeltaVolumeUnderWater); PUTP(b, m_nNumWakePoints);
	for(int32 i = 0; i < b->m_nNumWakePoints && i < 32; i++){
		hs.Add("m_avec2dWakePoints", b->m_avec2dWakePoints[i]);
		hs.Add("m_afWakePointLifeTime", b->m_afWakePointLifeTime[i]);
	}
}

static void
StateOfAutoPilot(StateHasher &hs, const CAutoPilot &a)
{
	PUT(a, m_nTimeEnteredCurve); PUT(a, m_nTimeToSpendOnCurrentCurve); PUT(a, m_nCurrentPathNodeInfo); PUT(a, m_nNextPathNodeInfo);
	PUT(a, m_nPreviousPathNodeInfo); PUT(a, m_nAntiReverseTimer); PUT(a, m_nTimeToStartMission); PUT(a, m_nPreviousDirection);
	PUT(a, m_nCurrentDirection); PUT(a, m_nNextDirection); PUT(a, m_nTempAction); PUT(a, m_nTimeTempAction);
	hs.Add("AutoPilot flags", (uint32)(a.m_bSlowedDownBecauseOfCars | a.m_bSlowedDownBecauseOfPeds << 1 | a.m_bStayInCurrentLevel << 2 |
		a.m_bStayInFastLane << 3 | a.m_bIgnorePathfinding << 4));
	PUT(a, m_vecDestinationCoors); PUT(a, m_nPathFindNodesCount); hs.Ref("m_pTargetCar", a.m_pTargetCar);
	for(int32 j = 0; j < a.m_nPathFindNodesCount && j < NUM_PATH_NODES_IN_AUTOPILOT; j++)
		hs.Ref("m_aPathFindNodesInfo", a.m_aPathFindNodesInfo[j]);
}

static void
StateOfOccupants(StateHasher &hs, CVehicle *v)
{
	PUTP(v, m_currentColour1); PUTP(v, m_currentColour2); PUTP(v, m_aExtras); PUTP(v, m_nAlarmState);
	PUTREF(v, pDriver); PUTP(v, m_nNumPassengers); PUTP(v, m_nNumGettingIn); PUTP(v, m_nGettingInFlags); PUTP(v, m_nGettingOutFlags);
	PUTP(v, m_nNumMaxPassengers);
	for(int32 j = 0; j < 8; j++)
		hs.Ref("pPassengers", v->pPassengers[j]);
	PUTREF(v, m_pCurGroundEntity); PUTREF(v, m_pCarFire); PUTP(v, VehicleCreatedBy);
}

static void
StateOfVehicleFlags(StateHasher &hs, CVehicle *v)
{
	hs.Add("vehicle flags", (uint32)(v->bIsLawEnforcer | v->bIsAmbulanceOnDuty << 1 | v->bIsFireTruckOnDuty << 2 | v->bIsLocked << 3 |
		v->bEngineOn << 4 | v->bIsHandbrakeOn << 5 | v->bLightsOn << 6 | v->bFreebies << 7 | v->bComedyControls << 12 | v->bWarnedPeds << 13 | v->bCraneMessageDone << 14 |
		v->bExtendedRange << 15 | v->bTakeLessDamage << 16 | v->bIsDamaged << 17 | v->bHasBeenOwnedByPlayer << 18 | v->bFadeOut << 19 |
		v->bIsBeingCarJacked << 20 | v->bCreateRoadBlockPeds << 21 | v->bCanBeDamaged << 22 | v->bUsingSpecialColModel << 23 |
		v->bOccupantsHaveBeenGenerated << 24 | v->bGunSwitchedOff << 25 | v->bVehicleColProcessed << 26 | v->bIsCarParkVehicle << 27 |
		v->bHasAlreadyBeenRecorded << 28));
	PUTP(v, m_numPedsUseItAsCover); PUTP(v, m_nAmmoInClip); PUTP(v, m_nPacManPickupsCarried); PUTP(v, m_nRoadblockType);
	PUTP(v, m_nRoadblockNode); PUTP(v, m_fChangeGearTime); PUTP(v, m_nGunFiringTime); PUTP(v, m_nTimeOfDeath); PUTP(v, m_nTimeBlocked);
	PUTP(v, m_nBombTimer); PUTREF(v, m_pBlowUpEntity); PUTP(v, m_fMapObjectHeightAhead); PUTP(v, m_fMapObjectHeightBehind);
	PUTP(v, m_nDoorLock); PUTP(v, m_nLastWeaponDamage); PUTP(v, m_nRadioStation); PUTP(v, m_bRainAudioCounter); PUTP(v, m_bRainSamplesCounter);
	PUTP(v, m_nCarHornTimer); PUTP(v, m_nCarHornPattern); PUTP(v, m_bSirenOrAlarm); PUTP(v, m_comedyControlState); PUTP(v, m_fSteerInput);
	PUTP(v, m_vehType);
}

static void
StateOfHeli(StateHasher &hs, CHeli *q)
{
	PUTP(q, m_heliStatus); PUTP(q, m_fSearchLightX); PUTP(q, m_fSearchLightY); PUTP(q, m_nExplosionTimer); PUTP(q, m_fRotation);
	PUTP(q, m_fAngularSpeed); PUTP(q, m_fTargetZ); PUTP(q, m_fSearchLightIntensity); PUTP(q, m_nHeliId); PUTP(q, m_heliType);
	PUTP(q, m_pathState); PUTP(q, m_aSearchLightHistoryX); PUTP(q, m_aSearchLightHistoryY); PUTP(q, m_nSearchLightTimer);
	PUTP(q, m_nShootTimer); PUTP(q, m_nLastShotTime); PUTP(q, m_nBulletDamage); PUTP(q, m_fRotorRotation); PUTP(q, m_fHeliDustZ);
	PUTP(q, m_nPoliceShoutTimer); PUTP(q, m_fTargetOffset); PUTP(q, m_bTestRight);
}

static void
StateOfPlane(StateHasher &hs, CPlane *q)
{
	PUTP(q, m_nPlaneId); PUTP(q, m_isFarAway); PUTP(q, m_nCurPathNode); PUTP(q, m_fSpeed); PUTP(q, m_nFrameWhenHit); PUTP(q, m_bHasBeenHit);
	PUTP(q, m_bIsDrugRunCesna); PUTP(q, m_bIsDropOffCesna);
}

static void
StateOfTrain(StateHasher &hs, CTrain *q)
{
	PUTP(q, m_fWagonPosition); PUTP(q, m_nWagonId); PUTP(q, m_isFarAway); PUTP(q, m_nCurTrackNode); PUTP(q, m_nWagonGroup); PUTP(q, m_fSpeed);
	PUTP(q, m_bProcessDoor); PUTP(q, m_bTrainStopping); PUTP(q, m_bIsFirstWagon); PUTP(q, m_bIsLastWagon); PUTP(q, m_nTrackId);
	PUTP(q, m_nDoorTimer); PUTP(q, m_nDoorState);
	for(int32 j = 0; j < 2; j++){
		const CTrainDoor &d = q->Doors[j];
		hs.Add("train door", d.m_fClosedPosn); hs.Add("train door", d.m_fOpenPosn); hs.Add("train door", d.m_nDirn);
		hs.Add("train door", d.m_nDoorState); hs.Add("train door", d.m_nAxis); hs.Add("train door", d.m_fPosn);
		hs.Add("train door", d.m_fPrevPosn);
	}
}

static void
StateOfVehicleKind(StateHasher &hs, CVehicle *v)
{
	if(v->IsCar())
		StateOfCar(hs, (CAutomobile*)v);
	else if(v->IsBoat())
		StateOfBoat(hs, (CBoat*)v);
	else if(v->IsHeli())
		StateOfHeli(hs, (CHeli*)v);
	else if(v->IsPlane())
		StateOfPlane(hs, (CPlane*)v);
	else if(v->IsTrain())
		StateOfTrain(hs, (CTrain*)v);
}

void
StateOfVehicles(StateHasher &hs)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *v = pool->GetSlot(i);
		if(v == nil)
			continue;
		hs.Slot(i);
		StateOfPhysical(hs, v);
		StateOfAutoPilot(hs, v->AutoPilot);
		StateOfOccupants(hs, v);
		StateOfVehicleFlags(hs, v);
		StateOfCollPoly(hs, "m_aCollPolys", v->m_aCollPolys[0]);
		StateOfCollPoly(hs, "m_aCollPolys", v->m_aCollPolys[1]);
		StateOfVehicleKind(hs, v);
	}
}

void
StateOfObjects(StateHasher &hs)
{
	PUTS(CObject, nNoTempObjects);
	CObjectPool *pool = CPools::GetObjectPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CObject *o = pool->GetSlot(i);
		if(o == nil)
			continue;
		hs.Slot(i);
		StateOfPhysical(hs, o);
		PUTP(o, m_objectMatrix); PUTP(o, m_fUprootLimit); PUTP(o, ObjectCreatedBy);
		hs.Add("object flags", (uint32)((o->bIsPickup & 1) | (o->bPickupObjWithMessage & 1) << 1 | (o->bOutOfStock & 1) << 2 |
			(o->bGlassCracked & 1) << 3 | (o->bGlassBroken & 1) << 4 | (o->bHasBeenDamaged & 1) << 5 | (o->bUseVehicleColours & 1) << 6));
		PUTP(o, m_nBonusValue); PUTP(o, m_fCollisionDamageMultiplier); PUTP(o, m_nCollisionDamageEffect);
		PUTP(o, m_nSpecialCollisionResponseCases); PUTP(o, m_bCameraToAvoidThisObject); PUTP(o, m_nEndOfLifeTime); PUTP(o, m_nRefModelIndex);
		PUTREF(o, m_pCurSurface); PUTREF(o, m_pCollidingEntity); PUTP(o, m_colour1); PUTP(o, m_colour2);
	}
}

template<class Pool> static void
StateOfFixed(StateHasher &hs, Pool *pool, int32 from)
{
	uint64 bits = 0;
	for(int32 i = 0; i < pool->GetSize(); i++){
		CEntity *e = pool->GetSlot(i);
		bits = bits << 16 | (e ? (uint16)(e->GetModelIndex() << 4 | e->bUsesCollision << 3 | e->bIsVisible << 2 | e->bRenderDamaged << 1 | 1) : 0);
		if(i % 4 == 3 || i == pool->GetSize() - 1){
			hs.slot = from + i;
			hs.Add("model,bUsesCollision,bIsVisible,bRenderDamaged", bits);
			bits = 0;
		}
	}
}

void
StateOfBuildings(StateHasher &hs)
{
	StateOfFixed(hs, CPools::GetBuildingPool(), 0);
	StateOfFixed(hs, CPools::GetTreadablePool(), 10000);
	StateOfFixed(hs, CPools::GetDummyPool(), 20000);
}

} // namespace harness

#endif
