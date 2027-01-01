#include "common.h"
#include "World.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "DMAudio.h"
#include "CarCtrl.h"
#include "Renderer.h"
#include "Camera.h"

static void
SayPursuit(CCopPed *cop)
{
	switch (cop->m_nCopType) {
		case COP_FBI:
			cop->Say(SOUND_PED_PURSUIT_FBI);
			break;
		case COP_SWAT:
			cop->Say(SOUND_PED_PURSUIT_SWAT);
			break;
		case COP_ARMY:
			cop->Say(SOUND_PED_PURSUIT_ARMY);
			break;
		default:
			cop->Say(SOUND_PED_PURSUIT_COP);
			break;
	}
}

static bool
IsReadyToPatrol(CCopPed *cop)
{
	return cop->m_pMyVehicle->pDriver == cop && cop->m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_NONE &&
		cop->CanPedDriveOff() && cop->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE;
}

static void
DriveOffOnPatrol(CCopPed *cop)
{
	if (IsReadyToPatrol(cop)) {

		CCarCtrl::JoinCarWithRoadSystem(cop->m_pMyVehicle);
		cop->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		cop->m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		cop->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 17;
	}
}

static bool
CanArrestNearPlayer(CCopPed *cop, CPlayerPed *player)
{
	return player->m_nPedState == PED_ARRESTED || player->m_nPedState == PED_ENTER_CAR ||
		(player->m_nPedState == PED_CARJACK && cop->m_fDistanceToTarget < 1.3f);
}

static bool
IsCloseToChasedPlayer(CCopPed *cop, CPlayerPed *player)
{
	return cop->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && cop->m_fDistanceToTarget < 2.5f && player;
}

static void
ArrestOrGiveUp(CCopPed *cop, CPlayerPed *player)
{
	if (IsCloseToChasedPlayer(cop, player)) {
		if (CanArrestNearPlayer(cop, player)) {
			cop->SetArrestPlayer(player);
		} else
			cop->RestorePreviousState();
	} else {
		cop->RestorePreviousState();
	}
}

static bool
RemoveIfNotSeen(CCopPed *cop)
{
	bool dontShoot = false;
	if (cop->GetIsOnScreen() && CRenderer::IsEntityCullZoneVisible(cop)) {
		if (((CTimer::GetFrameCounter() + cop->m_randomSeed) & 0x1F) == 17) {
			CEntity *foundBuilding = nil;
			CColPoint foundCol;
			CVector lookPos = cop->GetPosition() + CVector(0.0f, 0.0f, 0.7f);
			CVector camPos = TheCamera.GetGameCamPosition();
			CWorld::ProcessLineOfSight(camPos, lookPos, { &foundCol, &foundBuilding,
				true, false, false, false, false, false }, false);

			// He's at least 15.0 far, in disabled zone, collided into somewhere (that's why m_bStopAndShootDisabledZone set),
			// and now has building on front of him. He's stupid, we don't need him.
			if (foundBuilding) {
				cop->FlagToDestroyWhenNextProcessed();
				dontShoot = true;
			}
		}
	} else {
		cop->FlagToDestroyWhenNextProcessed();
		dontShoot = true;
	}
	return dontShoot;
}

static void
FollowSeekEntity(CCopPed *cop, CPlayerPed *player)
{
	if (!cop->m_pSeekTarget) {
		cop->RestorePreviousState();
	} else {
		cop->m_vecSeekPos = cop->m_pSeekTarget->GetPosition();
		if (cop->Seek()) {
			ArrestOrGiveUp(cop, player);

		}
	}
}

static bool
IsPlaceAtOtherHeight(CCopPed *cop)
{
	return 1.5f + cop->GetPosition().z <= cop->m_vecSeekPos.z || cop->GetPosition().z - 0.3f >= cop->m_vecSeekPos.z;
}

static bool
CanPullOutOfCar(CVehicle *playerVeh)
{
	return playerVeh && playerVeh->CanPedEnterCar() && playerVeh->m_nNumGettingIn == 0;
}

static bool
IsStillGettingIntoCar(CVehicle *playerVeh, CPlayerPed *player)
{
	return !playerVeh && player && player->EnteringCar();
}

static void
ArriveAtPlayer(CCopPed *cop, CPlayerPed *player)
{
	CVehicle *playerVeh = FindPlayerVehicle();
	if (IsStillGettingIntoCar(playerVeh, player)) {
		cop->SetArrestPlayer(player);
	} else if (IsPlaceAtOtherHeight(cop)) {
		cop->SetMoveState(PEDMOVE_STILL);
	} else if (CanPullOutOfCar(playerVeh)) {
		cop->SetCarJack(playerVeh);
	}
}

static bool
IsCarBeingEntered(CPlayerPed *player)
{
	return player->m_pMyVehicle && player->m_pMyVehicle->m_nNumGettingIn != 0;
}

static void
ComeCloseToCar(CCopPed *cop, CPlayerPed *player)
{
	if (IsCarBeingEntered(player)) {
		// This is 1.3f when arresting in car without seeking first (in above)
#if defined(VC_PED_PORTS) || defined(FIX_BUGS)
		cop->m_distanceToCountSeekDone = 1.3f;
#else
		cop->m_distanceToCountSeekDone = 2.0f;
#endif
	}
}

static void
FollowSeekPosition(CCopPed *cop, CPlayerPed *player)
{
	if (player->m_nPedState == PED_ARRESTED) {
		cop->SetIdle();
		cop->SetLookFlag(player, false);
		cop->SetLookTimer(1000);
		cop->RestorePreviousObjective();
	} else {
		ComeCloseToCar(cop, player);

		if (cop->bDuckAndCover) {
#if GTA_VERSION < GTA3_PC_11 && !defined(VC_PED_PORTS)
			if (!cop->bNotAllowedToDuck && cop->Seek()) {
				cop->SetMoveState(PEDMOVE_STILL);
				cop->SetMoveAnim();
				cop->SetPointGunAt(cop->m_pedInObjective);
			}
#endif
		} else if (cop->Seek()) {
			ArriveAtPlayer(cop, player);
		}
	}
}

static bool
IsPlayerStillFree(CPlayerPed *player)
{
	return player->m_nPedState != PED_ARRESTED && !player->DyingOrDead();
}

static bool
CanPullPlayerFromCar(CCopPed *cop, CPlayerPed *player)
{
	return cop->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT &&
		player && player->EnteringCar() && cop->m_fDistanceToTarget < 1.3f;
}

static void
FollowSeekTarget(CCopPed *cop, CPlayerPed *player)
{
	if (cop->m_nPedState == PED_SEEK_POS) {
		FollowSeekPosition(cop, player);
	} else if (cop->m_nPedState == PED_SEEK_ENTITY) {
		FollowSeekEntity(cop, player);
	}
}

static bool
IsOnOtherIsland(CCopPed *cop)
{
	return cop->m_nZoneLevel > LEVEL_GENERIC && cop->m_nZoneLevel != CCollision::ms_collisionInMemory;
}

static void
ArrestOrFollowPlayer(CCopPed *cop, CPlayerPed *player)
{
	if (cop->m_nPedState == PED_IDLE || cop->m_nPedState == PED_ATTACK) {
		if (CanPullPlayerFromCar(cop, player)) {
			cop->SetArrestPlayer(player);
		}
	} else {
		FollowSeekTarget(cop, player);
	}
}

static void
ChaseOrPatrol(CCopPed *cop)
{
	if (cop->IsPedInControl()) {
		cop->CopAI();
		/* switch (cop->m_nCopType)
		{
			case COP_FBI:
				CopAI();
				break;
			case COP_SWAT:
				CopAI();
				break;
			case COP_ARMY:
				CopAI();
				break;
			default:
				CopAI();
				break;
		} */
	} else if (cop->InVehicle()) {
		DriveOffOnPatrol(cop);
	}
	if (cop->IsPedInControl() || cop->m_nPedState == PED_DRIVING)
		cop->ScanForCrimes();
}

static void
ShootIfSeen(CCopPed *cop)
{
	bool dontShoot = RemoveIfNotSeen(cop);

	if (!dontShoot) {
		cop->bStopAndShoot = true;
		cop->bKindaStayInSamePlace = true;
		cop->bIsPointingGunAt = true;
		cop->SetAttack(cop->m_pedInObjective);
	}
}

static void
ShoutAtPlayer(CCopPed *cop, CPlayerPed *player)
{
	if (IsPlayerStillFree(player)) {
		SayPursuit(cop);
	}
}

static bool
IsPlayerCaught(CPlayerPed *player)
{
	return player->m_nPedState == PED_ARRESTED || player->DyingOrDead();
}

static void
AvoidWhileMoving(CCopPed *cop)
{
	if (cop->m_moved.Magnitude() > 0.0f)
		cop->Avoid();
}

static bool
EndsPursuitOrArrests(CCopPed *cop)
{
	if (cop->m_nPedState == PED_DEAD) {
		cop->ClearPursuit();
		cop->m_objective = OBJECTIVE_NONE;
		return true;
	}
	if (cop->m_nPedState == PED_DIE)
		return true;

	if (cop->m_nPedState == PED_ARREST_PLAYER) {
		cop->ArrestPlayer();
		return true;
	}
	return false;
}

static bool
ArrestsCaughtPlayer(CCopPed *cop, CPlayerPed *player)
{
	if (IsPlayerCaught(player)) {
		if (cop->m_fDistanceToTarget < 5.0f) {
			cop->SetArrestPlayer(player);
			return true;
		}
		if (cop->IsPedInControl())
			cop->SetIdle();
	}
	return false;
}

void
CCopPed::ProcessControl(void)
{
	if (IsOnOtherIsland(this))
		return;

	CPed::ProcessControl();
	if (bWasPostponed)
		return;

	if (EndsPursuitOrArrests(this))
		return;
	GetWeapon()->Update(m_audioEntityId);
	AvoidWhileMoving(this);

	CPhysical *playerOrHisVeh = FindPlayerVehicle() ? (CPhysical*)FindPlayerVehicle() : (CPhysical*)FindPlayerPed();
	CPlayerPed *player = FindPlayerPed();

	m_fDistanceToTarget = (playerOrHisVeh->GetPosition() - GetPosition()).Magnitude();
	if (ArrestsCaughtPlayer(this, player))
		return;
	if (m_bIsInPursuit) {
		ShoutAtPlayer(this, player);
	}

	ChaseOrPatrol(this);

	// They may have used goto to jump here in case of PED_ATTACK.
	ArrestOrFollowPlayer(this, player);
	if (!m_bStopAndShootDisabledZone)
		return;

	ShootIfSeen(this);
}
