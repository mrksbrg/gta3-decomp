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
#include "PedInAir.h"

static void
HitWallWhileRunning(CPed *ped)
{
	if ((ped->m_nStoredMoveState == PEDMOVE_RUN || ped->m_nStoredMoveState == PEDMOVE_SPRINT) && ped->m_vecDamageNormal.z < 0.3f) {
		CAnimBlendAssociation *runAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUN);
		if (!runAssoc)
			runAssoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_RUNFAST);

		if (runAssoc && runAssoc->blendAmount > 0.9f && runAssoc->IsRunning()) {
			ped->SetWaitState(WAITSTATE_HITWALL, nil);
		}
	}
}

static void
MeetObstacleOnWayToTarget(CPed *ped, CEntity *obstacle, float neededTurn)
{
	if (ped->m_pedInObjective->IsPlayer()
		&& (neededTurn < DEGTORAD(20.0f) || ped->m_panicCounter > 10)) {
		if (ped->CanPedJumpThis(obstacle)) {
			ped->SetJump();
		} else if (ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT) {
			ped->SetWaitState(WAITSTATE_LOOK_ABOUT, nil);
		} else {
			ped->SetWaitState(WAITSTATE_PLAYANIM_TAXI, nil);
			ped->m_headingRate = 0.0f;
			ped->SetLookFlag(ped->m_pedInObjective, true);
			ped->SetLookTimer(3000);
			ped->Say(SOUND_PED_TAXI_CALL);
		}
	} else {
		ped->m_pLookTarget = ped->m_pedInObjective;
		ped->m_pLookTarget->RegisterReference((CEntity **) &ped->m_pLookTarget);
		ped->TurnBody();
	}
}

static void
FleeFromObstacle(CPed *ped, CEntity *obstacle)
{
	CVector2D fleePos = obstacle->GetPosition();
	uint32 oldFleeTimer = ped->m_fleeTimer;
	ped->SetFlee(fleePos, 5000);
	if (oldFleeTimer != ped->m_fleeTimer)
		ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500;
}

static void
FleeAlongOtherPath(CPed *ped, CEntity *obstacle)
{
	ped->m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
	ped->m_collidingEntityWhileFleeing = obstacle;
	ped->m_collidingEntityWhileFleeing->RegisterReference((CEntity **) &ped->m_collidingEntityWhileFleeing);

	uint8 currentDir = Floor((PI + ped->m_fRotationCur) / DEGTORAD(45.0f));
	uint8 nextDir;
	ThePaths.FindNextNodeWandering(PATH_PED, ped->GetPosition(), &ped->m_pLastPathNode, &ped->m_pNextPathNode, currentDir, &nextDir);
}

static void
StopShootingAtWall(CPed *ped, float &angleToFace)
{
	if (ped->m_pedInObjective) {
		float angleToLookCriminal = CGeneral::GetRadianAngleBetweenPoints(
			ped->m_pedInObjective->GetPosition().x,
			ped->m_pedInObjective->GetPosition().y,
			ped->GetPosition().x,
			ped->GetPosition().y);

		angleToLookCriminal = CGeneral::LimitRadianAngle(angleToLookCriminal);
		angleToFace = CGeneral::LimitRadianAngle(angleToFace);

		if (angleToLookCriminal < angleToFace)
			angleToLookCriminal += TWOPI;

		float neededTurnToCriminal = angleToLookCriminal - angleToFace;

		if (neededTurnToCriminal > DEGTORAD(150.0f) && neededTurnToCriminal < DEGTORAD(210.0f)) {
			((CCopPed*)ped)->m_bStopAndShootDisabledZone = true;
		}
	}
}

static float
TurnAwayFromDamage(CPed *ped)
{
	float angleToFace;
	float angleToFaceAwayDamage = CGeneral::GetRadianAngleBetweenPoints(
		ped->m_vecDamageNormal.x,
		ped->m_vecDamageNormal.y,
		0.0f,
		0.0f);

	if (angleToFaceAwayDamage < ped->m_fRotationCur)
		angleToFaceAwayDamage += TWOPI;

	float neededTurn = angleToFaceAwayDamage - ped->m_fRotationCur;

	if (neededTurn <= PI) {
		angleToFace = 0.5f * neededTurn + ped->m_fRotationCur;
		ped->m_fRotationCur += DEGTORAD(ped->m_pedStats->m_headingChangeRate) * 2.0f;
	} else {
		angleToFace = ped->m_fRotationCur - (TWOPI - neededTurn) * 0.5f;
		ped->m_fRotationCur -= DEGTORAD(ped->m_pedStats->m_headingChangeRate) * 2.0f;
	}

	ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200;
	if (ped->m_nPedType == PEDTYPE_COP) {
		StopShootingAtWall(ped, angleToFace);
	}

	return angleToFace;
}

static float
GetAngleToPathNode(CPed *ped, CVector posToHead, int closestNodeId)
{
	float angleToFace;
	if (ped->m_nPedState == PED_WANDER_PATH) {
		ped->m_pNextPathNode = &ThePaths.m_pathNodes[closestNodeId];
		angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			ped->m_pNextPathNode->GetX(), ped->m_pNextPathNode->GetY(),
			ped->GetPosition().x, ped->GetPosition().y);
	} else {
		if (ThePaths.m_pathNodes[closestNodeId].GetX() == 0.0f
			|| ThePaths.m_pathNodes[closestNodeId].GetY() == 0.0f) {
			posToHead = (3.0f * ped->m_vecDamageNormal) + ped->GetPosition();
			posToHead.x += (CGeneral::GetRandomNumber() % 512) / 250.0f - 1.0f;
			posToHead.y += (CGeneral::GetRandomNumber() % 512) / 250.0f - 1.0f;
		} else {
			posToHead.x = ThePaths.m_pathNodes[closestNodeId].GetX();
			posToHead.y = ThePaths.m_pathNodes[closestNodeId].GetY();
		}
		angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			posToHead.x, posToHead.y,
			ped->GetPosition().x, ped->GetPosition().y);

		if (ped->m_nPedState != PED_FOLLOW_PATH)
			ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500;
	}

	return angleToFace;
}

static void
TurnAlongWall(CPed *ped, float angleToFace, float oldDestRot)
{
	ped->m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);

	if (ped->m_fRotationCur - PI > ped->m_fRotationDest) {
		ped->m_fRotationDest += TWOPI;
	} else if (PI + ped->m_fRotationCur < ped->m_fRotationDest) {
		ped->m_fRotationDest -= TWOPI;
	}

	if (oldDestRot == ped->m_fRotationDest && CTimer::GetTimeInMilliseconds() > ped->m_nPedStateTimer) {
		ped->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200;
		ped->m_fRotationDest += HALFPI;
	}
}

static bool
FindWayAlongObstacle(CPed *ped, float oldDestRot)
{
	CVector posToHead = ped->m_vecDamageNormal * 4.0f;
	posToHead.z = 0.0f;
	posToHead += ped->GetPosition();
	int closestNodeId = ThePaths.FindNodeClosestToCoors(posToHead, PATH_PED,
		999999.9f, false, false);
	float angleToFace;

	if (ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && ped->m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS) {
		if (ped->m_nPedState != PED_SEEK_POS && ped->m_nPedState != PED_SEEK_CAR) {
			angleToFace = GetAngleToPathNode(ped, posToHead, closestNodeId);
		} else {
			angleToFace = CGeneral::GetRadianAngleBetweenPoints(
				ThePaths.m_pathNodes[closestNodeId].GetX(),
				ThePaths.m_pathNodes[closestNodeId].GetY(),
				ped->GetPosition().x,
				ped->GetPosition().y);

			CVector2D distToNode = ThePaths.m_pathNodes[closestNodeId].GetPosition() - ped->GetPosition();
			CVector2D distToSeekPos = ped->m_vecSeekPos - ped->GetPosition();

			if (DotProduct2D(distToNode, distToSeekPos) < 0.0f) {
				ped->m_fRotationCur = ped->m_fRotationDest;
				return true;
			}
		}
	} else {
		angleToFace = TurnAwayFromDamage(ped);
	}
	TurnAlongWall(ped, angleToFace, oldDestRot);
	return false;
}

static bool
CanWalkAroundObstacle(CEntity *obstacle, CColModel *collidingCol)
{
	return obstacle->IsObject() && ((CObject*)obstacle)->m_nSpecialCollisionResponseCases != COLLRESPONSE_FENCEPART
		|| collidingCol->boundingBox.max.x < 3.0f
		&& collidingCol->boundingBox.max.y < 3.0f;
}

static bool
GoOnAfterCollision(CPed *ped, CEntity *obstacle, float neededTurn, float oldDestRot)
{
	if (ped->m_nPedType != PEDTYPE_COP && neededTurn < DEGTORAD(15.0f) && ped->m_nWaitState == WAITSTATE_FALSE) {
		HitWallWhileRunning(ped);
	}
	if (ped->m_nPedState == PED_FLEE_POS) {
		FleeFromObstacle(ped, obstacle);

	} else {
		if (ped->m_nPedState == PED_FLEE_ENTITY && (neededTurn < DEGTORAD(25.0f) || ped->m_panicCounter > 10)) {
			FleeAlongOtherPath(ped, obstacle);

		} else {
			if (neededTurn < DEGTORAD(60.0f)) {
				if (FindWayAlongObstacle(ped, oldDestRot))
					return true;
			}
		}
	}
	return false;
}

static bool
IsWalkingToSomebody(CPed *ped)
{
	return ped->m_pedInObjective &&
		(ped->m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT);
}

void
CPed::CollideWithObject(CEntity *collidingEnt)
{
	CBaseModelInfo *collidingModel = CModelInfo::GetModelInfo(collidingEnt->GetModelIndex());
	CColModel *collidingCol = collidingModel->GetColModel();
	if (CanWalkAroundObstacle(collidingEnt, collidingCol)) {

		if (!IsPlayer()) {
			SetDirectionToWalkAroundObject(collidingEnt);
			return;
		}
	}
	if (IsPlayer()) {
		bHitSomethingLastFrame = true;
		return;
	}

	float angleToFaceWhenHit = CGeneral::GetRadianAngleBetweenPoints(
		GetPosition().x,
		GetPosition().y,
		m_vecDamageNormal.x + GetPosition().x,
		m_vecDamageNormal.y + GetPosition().y);

	float neededTurn = Abs(m_fRotationCur - angleToFaceWhenHit);

	if (neededTurn > PI)
		neededTurn = TWOPI - neededTurn;

	float oldDestRot = CGeneral::LimitRadianAngle(m_fRotationDest);

	if (IsWalkingToSomebody(this)) {

		MeetObstacleOnWayToTarget(this, collidingEnt, neededTurn);
	} else {
		if (GoOnAfterCollision(this, collidingEnt, neededTurn, oldDestRot))
			return;
	}

	if (m_nPedState != PED_WANDER_PATH && m_nPedState != PED_FLEE_ENTITY)
		m_pNextPathNode = nil;

	bHitSomethingLastFrame = true;
}

void
CPed::CollideWithVehicle(CEntity *collidingEnt)
{
	CVehicle* collidingVeh = ((CVehicle*)collidingEnt);
	float collidingVehSpeedSqr = collidingVeh->m_vecMoveSpeed.MagnitudeSqr();

	if (collidingVeh == m_pMyVehicle)
		bCollidedWithMyVehicle = true;
#ifdef VC_PED_PORTS
	float oldHealth = m_fHealth;
	bool playerSufferSound = false;

	if (collidingVehSpeedSqr <= 1.0f / 400.0f) {
		if (IsPedInControl()
			&& (!IsPlayer()
				|| m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT
				|| m_objective == OBJECTIVE_RUN_TO_AREA
				|| m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)) {

			if (collidingVeh != m_pCurrentPhysSurface || IsPlayer()) {
				if (!bVehEnterDoorIsBlocked) {
					if (collidingVeh->GetStatus() != STATUS_PLAYER || CharCreatedBy == MISSION_CHAR) {

						// VC calls SetDirectionToWalkAroundVehicle instead if ped is in PED_SEEK_CAR.
						SetDirectionToWalkAroundObject(collidingVeh);
						CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = m_nPedStateTimer;
					} else {
						if (CTimer::GetTimeInMilliseconds() >= CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer
							|| m_nPedStateTimer >= CTimer::GetTimeInMilliseconds()) {

							// VC calls SetDirectionToWalkAroundVehicle instead if ped is in PED_SEEK_CAR.
							SetDirectionToWalkAroundObject(collidingVeh);
							CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = m_nPedStateTimer;

						} else if (m_fleeFrom != collidingVeh) {
							SetFlee(collidingVeh, 4000);
							bUsePedNodeSeek = false;
							SetMoveState(PEDMOVE_WALK);
						}
					}
				}
			} else {
				float angleLeftToCompleteTurn = Abs(m_fRotationCur - m_fRotationDest);
				if (angleLeftToCompleteTurn < 0.01f && CanPedJumpThis(collidingVeh)) {
					SetJump();
				}
			}
		} else if (IsPlayer() && !bIsInTheAir) {

			if (IsPedInControl() && ((CPlayerPed*)this)->m_fMoveSpeed == 0.0f
				&& !bIsLooking && CTimer::GetTimeInMilliseconds() > m_lookTimer && collidingVeh->pDriver) {

				((CPlayerPed*)this)->AnnoyPlayerPed(false);
				SetLookFlag(collidingVeh, true);
				SetLookTimer(1300);

				eWeaponType weaponType = GetWeapon()->m_eWeaponType;
				if (weaponType == WEAPONTYPE_UNARMED
					|| weaponType == WEAPONTYPE_BASEBALLBAT
					|| weaponType == WEAPONTYPE_COLT45
					|| weaponType == WEAPONTYPE_UZI) {
					bShakeFist = true;
				}
			} else {
				SetLookFlag(collidingVeh, true);
				SetLookTimer(500);
			}
		}
	} else {
		float adjustedImpulse = m_fDamageImpulse;
		if (IsPlayer()) {
			if (bIsStanding) {
				float forwardVecAndDamageDirDotProd = DotProduct(m_vecAnimMoveDelta.y * GetForward(), m_vecDamageNormal);
				if (forwardVecAndDamageDirDotProd < 0.0f) {
					adjustedImpulse = forwardVecAndDamageDirDotProd * m_fMass + m_fDamageImpulse;
					if (adjustedImpulse < 0.0f)
						adjustedImpulse = 0.0f;
				}
			}
		}
		if (m_fMass / 20.0f < adjustedImpulse)
			DMAudio.PlayOneShot(collidingVeh->m_audioEntityId, SOUND_CAR_PED_COLLISION, adjustedImpulse);

		if (IsPlayer()) {
			if (adjustedImpulse > 20.0f)
				adjustedImpulse = 20.0f;

			if (adjustedImpulse > 5.0f) {
				if (adjustedImpulse <= 13.0f)
					playerSufferSound = true;
				else
					Say(SOUND_PED_DAMAGE);
			}

			CColModel* collidingCol = CModelInfo::GetModelInfo(collidingVeh->m_modelIndex)->GetColModel();
			CVector colMinVec = collidingCol->boundingBox.min;
			CVector colMaxVec = collidingCol->boundingBox.max;

			CVector vehColCenterDist = collidingVeh->GetMatrix() * ((colMinVec + colMaxVec) * 0.5f) - GetPosition();

			// TLVC = To look vehicle center

			float angleToVehFront = collidingVeh->GetForward().Heading();
			float angleDiffFromLookingFrontTLVC = angleToVehFront - vehColCenterDist.Heading();
			angleDiffFromLookingFrontTLVC = CGeneral::LimitRadianAngle(angleDiffFromLookingFrontTLVC);

			// I don't know why do we use that
			float vehTopRightHeading = Atan2(colMaxVec.x - colMinVec.x, colMaxVec.y - colMinVec.y);

			CVector vehDist = GetPosition() - collidingVeh->GetPosition();
			vehDist.Normalise();

			float vehRightVecAndSpeedDotProd;

			if (Abs(angleDiffFromLookingFrontTLVC) >= vehTopRightHeading && Abs(angleDiffFromLookingFrontTLVC) < PI - vehTopRightHeading) {
				if (angleDiffFromLookingFrontTLVC <= 0.0f) {
					vehRightVecAndSpeedDotProd = DotProduct(collidingVeh->GetRight(), collidingVeh->m_vecMoveSpeed);

					// vehRightVecAndSpeedDotProd < 0.1f = Vehicle being overturned or spinning to it's right?
					if (collidingVehSpeedSqr > 1.0f / 100.0f && vehRightVecAndSpeedDotProd < 0.1f) {

						// Car's right faces towards us and isn't coming directly to us
						if (DotProduct(collidingVeh->GetRight(), GetForward()) < 0.0f
							&& DotProduct(vehDist, collidingVeh->m_vecMoveSpeed) > 0.0f) {
							SetEvasiveStep(collidingVeh, 1);
						}
					}
				} else {
					vehRightVecAndSpeedDotProd = DotProduct(-1.0f * collidingVeh->GetRight(), collidingVeh->m_vecMoveSpeed);

					if (collidingVehSpeedSqr > 1.0f / 100.0f && vehRightVecAndSpeedDotProd < 0.1f) {
						if (DotProduct(collidingVeh->GetRight(), GetForward()) > 0.0f
							&& DotProduct(vehDist, collidingVeh->m_vecMoveSpeed) > 0.0f) {
							SetEvasiveStep(collidingVeh, 1);
						}
					}
				}
			} else {
				vehRightVecAndSpeedDotProd = DotProduct(vehDist, collidingVeh->m_vecMoveSpeed);
			}

			if (vehRightVecAndSpeedDotProd <= 0.1f) {
				if (m_nPedState != PED_FIGHT) {
					SetLookFlag(collidingVeh, true);
					SetLookTimer(700);
				}
			} else {
				bIsStanding = false;
				CVector2D collidingEntMoveDir = -collidingVeh->m_vecMoveSpeed;
				int dir = GetLocalDirection(collidingEntMoveDir);
				SetFall(1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);

				float damage;
				if (collidingVeh->m_modelIndex == MI_TRAIN) {
					damage = 50.0f;
				} else {
					damage = 20.0f;
				}

				InflictDamage(collidingVeh, WEAPONTYPE_RAMMEDBYCAR, damage, PEDPIECE_TORSO, dir);
				Say(SOUND_PED_DAMAGE);
			}
		} else {
			KillPedWithCar(collidingVeh, m_fDamageImpulse);
		}
		
		/* VC specific
		if (m_pCollidingEntity != collidingEnt)
			bPushedAlongByCar = true;
		*/
	}
	if (m_fHealth < oldHealth && playerSufferSound)
		Say(SOUND_PED_HIT);
#else
	if (collidingVehSpeedSqr <= 1.0f / 400.0f) {
		if (!IsPedInControl()
			|| IsPlayer()
			&& m_objective != OBJECTIVE_GOTO_AREA_ON_FOOT
			&& m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER
			&& m_objective != OBJECTIVE_RUN_TO_AREA) {

			if (IsPlayer() && !bIsInTheAir) {

				if (IsPedInControl()
					&& ((CPlayerPed*)this)->m_fMoveSpeed == 0.0f
					&& !bIsLooking
					&& CTimer::GetTimeInMilliseconds() > m_lookTimer
					&& collidingVeh->pDriver) {

					((CPlayerPed*)this)->AnnoyPlayerPed(false);
					SetLookFlag(collidingVeh, true);
					SetLookTimer(1300);

					eWeaponType weaponType = GetWeapon()->m_eWeaponType;
					if (weaponType == WEAPONTYPE_UNARMED
						|| weaponType == WEAPONTYPE_BASEBALLBAT
						|| weaponType == WEAPONTYPE_COLT45
						|| weaponType == WEAPONTYPE_UZI) {
						bShakeFist = true;
					}
				} else {
					SetLookFlag(collidingVeh, true);
					SetLookTimer(500);
				}
			}

		} else if (!bVehEnterDoorIsBlocked) {
			if (collidingVeh->GetStatus() != STATUS_PLAYER || CharCreatedBy == MISSION_CHAR) {

				SetDirectionToWalkAroundObject(collidingVeh);

			} else if (CTimer::GetTimeInMilliseconds() >= CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer
				|| m_nPedStateTimer >= CTimer::GetTimeInMilliseconds()) {

				SetDirectionToWalkAroundObject(collidingVeh);
				CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = m_nPedStateTimer;

			} else if (m_fleeFrom != collidingVeh) {
				SetFlee(collidingVeh, 4000);
				bUsePedNodeSeek = false;
				SetMoveState(PEDMOVE_WALK);
			}
		}
	} else {
		DMAudio.PlayOneShot(collidingVeh->m_audioEntityId, SOUND_CAR_PED_COLLISION, m_fDamageImpulse);
		if (IsPlayer()) {
			CColModel *collidingCol = CModelInfo::GetColModel(collidingVeh->GetModelIndex());
			CVector colMinVec = collidingCol->boundingBox.min;
			CVector colMaxVec = collidingCol->boundingBox.max;

			CVector vehColCenterDist = collidingVeh->GetMatrix() * ((colMinVec + colMaxVec) * 0.5f) - GetPosition();

			// TLVC = To look vehicle center

			float angleToVehFront = collidingVeh->GetForward().Heading();
			float angleDiffFromLookingFrontTLVC = angleToVehFront - vehColCenterDist.Heading();
			angleDiffFromLookingFrontTLVC = CGeneral::LimitRadianAngle(angleDiffFromLookingFrontTLVC);

			// I don't know why do we use that
			float vehTopRightHeading = Atan2(colMaxVec.x - colMinVec.x, colMaxVec.y - colMinVec.y);

			CVector vehDist = GetPosition() - collidingVeh->GetPosition();
			vehDist.Normalise();

			float vehRightVecAndSpeedDotProd;

			if (Abs(angleDiffFromLookingFrontTLVC) >= vehTopRightHeading && Abs(angleDiffFromLookingFrontTLVC) < PI - vehTopRightHeading) {
				if (angleDiffFromLookingFrontTLVC <= 0.0f) {
					vehRightVecAndSpeedDotProd = DotProduct(collidingVeh->GetRight(), collidingVeh->m_vecMoveSpeed);

					// vehRightVecAndSpeedDotProd < 0.1f = Vehicle being overturned or spinning to it's right?
					if (collidingVehSpeedSqr > 1.0f / 100.0f && vehRightVecAndSpeedDotProd < 0.1f) {

						// Car's right faces towards us and isn't coming directly to us
						if (DotProduct(collidingVeh->GetRight(), GetForward()) < 0.0f
							&& DotProduct(vehDist, collidingVeh->m_vecMoveSpeed) > 0.0f) {
							SetEvasiveStep(collidingVeh, 1);
						}
					}
				} else {
					vehRightVecAndSpeedDotProd = DotProduct(-1.0f * collidingVeh->GetRight(), collidingVeh->m_vecMoveSpeed);

					if (collidingVehSpeedSqr > 1.0f / 100.0f && vehRightVecAndSpeedDotProd < 0.1f) {
						if (DotProduct(collidingVeh->GetRight(), GetForward()) > 0.0f
							&& DotProduct(vehDist, collidingVeh->m_vecMoveSpeed) > 0.0f) {
							SetEvasiveStep(collidingVeh, 1);
						}
					}
				}
			} else {
				vehRightVecAndSpeedDotProd = DotProduct(vehDist, collidingVeh->m_vecMoveSpeed);
			}

			if (vehRightVecAndSpeedDotProd <= 0.1f) {
				if (m_nPedState != PED_FIGHT) {
					SetLookFlag(collidingVeh, true);
					SetLookTimer(700);
				}
			} else {
				bIsStanding = false;
				CVector2D collidingEntMoveDir = -collidingVeh->m_vecMoveSpeed;
				int dir = GetLocalDirection(collidingEntMoveDir);
				SetFall(1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);
				CPed *driver = collidingVeh->pDriver;

				float damage;
				if (driver && driver->IsPlayer()) {
					damage = vehRightVecAndSpeedDotProd * 1000.0f;
				} else if (collidingVeh->GetModelIndex() == MI_TRAIN) {
					damage = 50.0f;
				} else {
					damage = 20.0f;
				}

				InflictDamage(collidingVeh, WEAPONTYPE_RAMMEDBYCAR, damage, PEDPIECE_TORSO, dir);
				Say(SOUND_PED_DAMAGE);
			}
		} else {
			KillPedWithCar(collidingVeh, m_fDamageImpulse);
		}
	}
#endif
}

void
CPed::BumpIntoPed(CEntity *collidingEnt)
{
	CollideWithPed((CPed*)collidingEnt);
	if (((CPed*)collidingEnt)->IsPlayer()) {
		CPlayerPed *player = ((CPlayerPed*)collidingEnt);
		Say(SOUND_PED_CHAT);
		if (m_nMoveState > PEDMOVE_STILL && player->IsPedInControl()) {
			if (player->m_fMoveSpeed < 1.0f) {
				if (!player->bIsLooking) {
					if (CTimer::GetTimeInMilliseconds() > player->m_lookTimer) {
						player->AnnoyPlayerPed(false);
						player->SetLookFlag(this, true);
						player->SetLookTimer(1300);
						eWeaponType weapon = player->GetWeapon()->m_eWeaponType;
						if (weapon == WEAPONTYPE_UNARMED
							|| weapon == WEAPONTYPE_BASEBALLBAT
							|| weapon == WEAPONTYPE_COLT45
							|| weapon == WEAPONTYPE_UZI) {
							player->bShakeFist = true;
						}
					}
				}
			}
		}
	}
}
