#include "common.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Train.h"
#include "Automobile.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "General.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "World.h"
#include "Garages.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "Renderer.h"
#include "MBlur.h"
#include "Text.h"
#include "Hud.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Frontend.h"
#include "SceneEdit.h"
#include "Pools.h"
#include "Debug.h"
#include "GenericGameStorage.h"
#include "MemoryCard.h"
#include "Camera.h"
#include "CameraControlHelpers.h"
#include "CameraControlModes.h"

#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)

static bool
IsAimingInFirstPerson(CCamera *camera)
{
	return camera->PlayerWeaponMode.Mode == CCam::MODE_SNIPER ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
	       camera->PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON ||
	       camera->Cams[camera->ActiveCam].GetWeaponFirstPersonOn();
}

static void
ChooseFirstPersonWeaponMode(CCamera *cam, int16 &ReqMode)
{
	if(PLAYER->GetPedState() == PED_SEEK_CAR){
		if(ReqMode == CCam::MODE_TOP_DOWN_PED || cam->Cams[cam->ActiveCam].GetWeaponFirstPersonOn())
			ReqMode = cam->PlayerWeaponMode.Mode;
		else
			ReqMode = CCam::MODE_FOLLOWPED;
	}else
		ReqMode = cam->PlayerWeaponMode.Mode;
}

static void
FixCameraInGarageOnFoot(CCamera *cam, bool stairs)
{
	CVector targetPos;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	CVector garageCenterToDoor, garageCamPos;
	int whichDoor;
	float ground;
	bool foundGround;

	if(cam->pToGarageWeAreIn){
		// targetPos = cam->pTargetEntity->GetPosition();	// unused
		if(cam->pToGarageWeAreIn->m_pDoor1){
			whichDoor = 1;
			garageDoorPos1.x = cam->pToGarageWeAreIn->m_fDoor1X;
			garageDoorPos1.y = cam->pToGarageWeAreIn->m_fDoor1Y;
			garageDoorPos1.z = 0.0f;
			// targetPos.z = 0.0f;	// unused
			// (targetPos - doorPos1).Magnitude();	// unused
		}else if(cam->pToGarageWeAreIn->m_pDoor2){
			whichDoor = 2;
#ifdef FIX_BUGS
			garageDoorPos2.x = cam->pToGarageWeAreIn->m_fDoor2X;
			garageDoorPos2.y = cam->pToGarageWeAreIn->m_fDoor2Y;
			garageDoorPos2.z = 0.0f;
#endif
		}else{
			whichDoor = 1;
			garageDoorPos1.x = cam->pTargetEntity->GetPosition().x;
			garageDoorPos1.y = cam->pTargetEntity->GetPosition().y;
#ifdef FIX_BUGS
			garageDoorPos1.z = 0.0f;
#else
			garageDoorPos2.z = 0.0f;
#endif
		}
	}else{
		whichDoor = 1;
		garageDoorPos1 = cam->Cams[cam->ActiveCam].Source;
	}

	if(cam->pToGarageWeAreIn){
		garageCenter.x = (cam->pToGarageWeAreIn->m_fX1 + cam->pToGarageWeAreIn->m_fX2)/2.0f;
		garageCenter.y = (cam->pToGarageWeAreIn->m_fY1 + cam->pToGarageWeAreIn->m_fY2)/2.0f;
		garageCenter.z = 0.0f;
	}else{
		garageDoorPos1.z = 0.0f;
		if(stairs){
			CAttributeZone *az = CCullZones::FindZoneWithStairsAttributeForPlayer();
			garageCenter.x = (az->minx + az->maxx)/2.0f;
			garageCenter.y = (az->miny + az->maxy)/2.0f;
			garageCenter.z = 0.0f;
		}else
			garageCenter = CVector(cam->pTargetEntity->GetPosition().x, cam->pTargetEntity->GetPosition().y, 0.0f);
	}
	if(whichDoor == 1)
		garageCenterToDoor = garageDoorPos1 - garageCenter;
	else
		garageCenterToDoor = garageDoorPos2 - garageCenter;
	targetPos = cam->pTargetEntity->GetPosition();
	ground = CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
	if(!foundGround)
		ground = targetPos.z - 0.2f;
	garageCenterToDoor.z = 0.0f;
	garageCenterToDoor.Normalise();
	if(whichDoor == 1){
		if(cam->pToGarageWeAreIn == nil && stairs)
			garageCamPos = garageDoorPos1 + 3.75f*garageCenterToDoor;
		else
			garageCamPos = garageDoorPos1 + 13.0f*garageCenterToDoor;
	}else{
		garageCamPos = garageDoorPos2 + 13.0f*garageCenterToDoor;
	}
	if(cam->PedZoomIndicator == CAM_ZOOM_TOPDOWN && !stairs){
		garageCamPos = garageCenter;
		garageCamPos.z += FindPlayerPed()->GetPosition().z + 2.1f;
		if(cam->pToGarageWeAreIn && garageCamPos.z > cam->pToGarageWeAreIn->m_fX2)	// What?
			garageCamPos.z = cam->pToGarageWeAreIn->m_fX2;
	}else
		garageCamPos.z = ground + 3.1f;
	cam->SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
	cam->m_bGarageFixedCamPositionSet = true;
}

void
CCamera::CamControl(void)
{
	static bool PlaceForFixedWhenSniperFound = false;
	static int16 ReqMode;
	bool disableGarageCam = false;
	bool switchByJumpCut = false;
	bool stairs = false;
	bool boatTarget = false;
	CVector targetPos;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	CVector garageCenterToDoor, garageCamPos;
	int whichDoor;

	ResetFlagsOfFrame(this);

	if(Cams[ActiveCam].CamTargetEntity == nil && pTargetEntity == nil)
		pTargetEntity = PLAYER;

#ifdef PS2_CAM_TRANSITION
	// Stop transition when it's done
	if(m_uiTransitionState != 0)
		if(CTimer::GetTimeInMilliseconds() > m_uiTransitionDuration+m_uiTimeTransitionStart){
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			m_bWaitForInterpolToFinish = false;
		}
#endif

	UpdateCullZoneCheck(this);

	ShowPlayer(this);

	if(!CTimer::GetIsPaused()){
		float CloseInCarHeightTarget = 0.0f;
		float CloseInPedHeightTarget = 0.0f;

		RestoreAfterTrain(this);

		// Vehicle target
		if(pTargetEntity->IsVehicle()){
			if(((CVehicle*)pTargetEntity)->IsTrain()){
				ControlOnTrain(this);
			}else{
				if(((CVehicle*)pTargetEntity)->IsBoat())
					boatTarget = true;

				// Change user selected mode
				ChangeCarZoom(this);

				KeepCarCamOnString(this, ReqMode);

				switch(((CVehicle*)pTargetEntity)->m_vehType){
				case VEHICLE_TYPE_CAR:
				case VEHICLE_TYPE_BIKE:
					if(CGarages::IsPointInAGarageCameraZone(pTargetEntity->GetPosition())){
						if(IsGarageCamPositionNeeded(this)){
							if(pToGarageWeAreIn){
								float ground;
								bool foundGround;

								// This is all very strange....
								// targetPos = pTargetEntity->GetPosition();	// unused
								if(pToGarageWeAreIn->m_pDoor1){
									whichDoor = 1;
									garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
									garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
									garageDoorPos1.z = 0.0f;
									// targetPos.z = 0.0f;	// unused
									// (targetPos - doorPos1).Magnitude();	// unused
								}else if(pToGarageWeAreIn->m_pDoor2){
									whichDoor = 2;
#ifdef FIX_BUGS
									garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
									garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
									garageDoorPos2.z = 0.0f;
#endif
								}else{
									whichDoor = 1;
									garageDoorPos1.x = pTargetEntity->GetPosition().x;
									garageDoorPos1.y = pTargetEntity->GetPosition().y;
#ifdef FIX_BUGS
									garageDoorPos1.z = 0.0f;
#else
									garageDoorPos2.z = 0.0f;
#endif
								}
								garageCenter.x = (pToGarageWeAreIn->m_fX1 + pToGarageWeAreIn->m_fX2)/2.0f;
								garageCenter.y = (pToGarageWeAreIn->m_fY1 + pToGarageWeAreIn->m_fY2)/2.0f;
								garageCenter.z = 0.0f;
								if(whichDoor == 1)
									garageCenterToDoor = garageDoorPos1 - garageCenter;
								else
									garageCenterToDoor = garageDoorPos2 - garageCenter;
								targetPos = pTargetEntity->GetPosition();
								ground = CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
								if(!foundGround)
									ground = targetPos.z - 0.2f;
								garageCenterToDoor.z = 0.0f;
								garageCenterToDoor.Normalise();
								if(whichDoor == 1)
									garageCamPos = garageDoorPos1 + 13.0f*garageCenterToDoor;
								else
									garageCamPos = garageDoorPos2 + 13.0f*garageCenterToDoor;
								garageCamPos.z = ground + 3.1f;
								SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
								m_bGarageFixedCamPositionSet = true;
							}
						}

						ChooseModeInVehicleInGarage(this, ReqMode);
					}else{
						LeaveGarage(this);
						m_bGarageFixedCamPositionSet = false;
						ReqMode = CCam::MODE_CAM_ON_A_STRING;
					}
					break;
				case VEHICLE_TYPE_BOAT:
					ReqMode = CCam::MODE_BEHINDBOAT;
					break;
				default: break;
				}

				// Car zoom value
				ChooseCarZoomValue(this, ReqMode);

				ChooseModeByCarZoom(this, ReqMode);

				// Smooth zoom value - ugly code
				SmoothZoomOfCar(this, CloseInCarHeightTarget);

				WellBufferMe(CloseInCarHeightTarget, &Cams[ActiveCam].m_fCloseInCarHeightOffset, &Cams[ActiveCam].m_fCloseInCarHeightOffsetSpeed, 0.1f, 0.25f, false);

				// Fallen into water
				if(HasVehicleFallenIntoWater(this, boatTarget))
					ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;
			}
		}

		// Ped target
		else if(pTargetEntity->IsPed()){
			// Change user selected mode
			if(WantsNextPedZoom(this)){
#ifdef GTA_PC_CONTROLS
				if(FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD){
					ToggleTopDownZoomOfPed(this);
				}else
#endif
					PedZoomIndicator--;
			}
			if(WantsNextCarZoom(this) && !m_bFailedCullZoneTestPreviously){
#ifdef GTA_PC_CONTROLS
				if(FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD){
					ToggleTopDownZoomOfPed(this);
				}else
#endif
					PedZoomIndicator++;
			}
			// disabled obbe's cam here
			KeepPedZoomInRange(this);

			ReqMode = CCam::MODE_FOLLOWPED;

			UpdateFirstPersonMode(this, ReqMode);

			UpdatePedZoom(this, CloseInPedHeightTarget);

			// Check if entering fight cam
			CheckFightCam(this, ReqMode);

			// Garage cam
			if(CCullZones::CamStairsForPlayer() && CCullZones::FindZoneWithStairsAttributeForPlayer())
				stairs = true;
			// Some hack for Mr Whoopee in a bomb shop
			CheckDisabledGarageCam(this, disableGarageCam);
			if(IsInGarageCamZone(this, disableGarageCam, stairs)){
				if(!m_bGarageFixedCamPositionSet && m_bLookingAtPlayer){
					if(pToGarageWeAreIn || stairs){
						FixCameraInGarageOnFoot(this, stairs);
					}
				}

				ChooseModeOnFootInGarage(this, ReqMode, stairs);
			}else{
				LeaveGarage(this);
				m_bGarageFixedCamPositionSet = false;
			}

			// Fallen into water
			ChooseModeOfPedByPlace(this, ReqMode);

			// Weapon mode
			ChooseModeOfPlayer(this, ReqMode);
			if(PlayerWeaponMode.Mode != CCam::MODE_NONE && !stairs){
				if(IsAimingInFirstPerson(this)){
					// First person weapon mode
					ChooseFirstPersonWeaponMode(this, ReqMode);
				}else if(ReqMode != CCam::MODE_TOP_DOWN_PED){
					// Syphon mode
					float playerTargetDist;
					float deadPedDist = 4.0f;
					static float alivePedDist = 2.0f;	// original name lost
					float pedDist;		// actually only used on dead target
					bool targetDead = false;
					float camAngle, targetAngle;
					CVector playerToTarget = m_cvecAimingTargetCoors - pTargetEntity->GetPosition();
					CVector playerToCam = Cams[ActiveCam].Source - pTargetEntity->GetPosition();

					if(PedZoomIndicator == CAM_ZOOM_1)
						deadPedDist = 2.25f;
					if(FindPlayerPed()->m_pPointGunAt){
						// BUG: this need not be a ped!
						if(((CPed*)FindPlayerPed()->m_pPointGunAt)->DyingOrDead()){
							targetDead = true;
							pedDist = deadPedDist;
						}else
							pedDist = alivePedDist;
						playerTargetDist = playerToTarget.Magnitude2D();
						camAngle = CGeneral::GetATanOfXY(playerToCam.x, playerToCam.y);
						targetAngle = CGeneral::GetATanOfXY(playerToTarget.x, playerToTarget.y);
						ReqMode = PlayerWeaponMode.Mode;

						// Check whether to start aiming in crim-in-front mode
						if(Cams[ActiveCam].Mode != CCam::MODE_SYPHON){
							float angleDiff = FindAngleDiff(camAngle, targetAngle);
							if(IsTargetInFrontOfPlayer(angleDiff, playerTargetDist, playerToTarget))
								ReqMode = CCam::MODE_SYPHON_CRIM_IN_FRONT;
						}

						// Check whether to go to special fixed mode
						float fixedModeDist = 0.0f;
						if(MayFixCameraOnDeadTarget(this, ReqMode, playerTargetDist < pedDist, targetDead)){
							FixCameraForSyphon(ReqMode, fixedModeDist);
						}
						if(ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON){
							PlaceFixedCamOnce(this, fixedModeDist, camAngle, PlaceForFixedWhenSniperFound);
						}else
							PlaceForFixedWhenSniperFound = false;
					}
				}
			}
		}
	}

	m_bIdleOn = false;

	if(DebugCamMode)
		ReqMode = DebugCamMode;


	// Process arrested player
	static int ThePickedArrestMode;
	static int LastPedState;
	bool startArrestCam = false;

	CheckArrestOfPlayer(this, LastPedState, startArrestCam);
	LastPedState = PLAYER->GetPedState();
	if(startArrestCam){
		StartArrestCam(this, ReqMode);
	}
	ThePickedArrestMode = ReqMode;
	if(PLAYER->GetPedState() == PED_ARRESTED)
		ReqMode = ThePickedArrestMode;	// this is rather useless...

	// Process dead player
	if(PLAYER->GetPedState() == PED_DEAD){
		ChooseModeOfDeadPlayer(this, ReqMode);
	}

	// Restore with a jump cut
	RestoreByJumpCut(this, ReqMode);

	if(gbModelViewer)
		ReqMode = CCam::MODE_MODELVIEW;

	// Turn on Obbe's cam
	bool canUseObbeCam = true;
	TurnOnObbeCam(this);
	if(IsObbeCamForbidden(this, ReqMode))
		canUseObbeCam = false;

	ProcessObbeCam(this, canUseObbeCam, switchByJumpCut);

	// Start the transition or do a jump cut
	if(m_bLookingAtPlayer){
		// Going into top down modes normally needs a jump cut (but see below)
		CheckJumpCutToMode(this, ReqMode, switchByJumpCut);

		// Top down modes can interpolate between each other
		InterpolateBetweenTopDownModes(this, ReqMode, switchByJumpCut);

		CheckJumpCutToTarget(this, ReqMode, stairs, switchByJumpCut);

		if(ReqMode != Cams[ActiveCam].Mode && Cams[ActiveCam].CamTargetEntity == nil)
			switchByJumpCut = true;
		CheckJumpCutInBombShop(this, ReqMode, switchByJumpCut);
#ifdef GTA_SCENE_EDIT
		if(CSceneEdit::m_bEditOn)
			ReqMode = CCam::MODE_EDITOR;
#endif

		if(MaySwitchModeAtOnce(this, ReqMode, switchByJumpCut)){
			SwitchToMode(this, ReqMode, switchByJumpCut);
		}else if(m_uiTransitionState != 0 && ReqMode != Cams[ActiveCam].Mode){
			StartTransitionIfAllowed(this, ReqMode);
		}else if(HasFixedCameraNewTarget(this, ReqMode)){
#ifdef PS2_CAM_TRANSITION
			StartTransitionWhenNotFinishedInter(ReqMode);
#else
			if(m_uiTransitionState != 0)
				StartTransitionWhenNotFinishedInter(ReqMode);
			else
				StartTransition(ReqMode);
#endif
			pTargetEntity->RegisterReference(&pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		}
	}else{
		// not following player
		StartTransitionOfScript(this, ReqMode);
	}

	m_bStartInterScript = false;

	if(Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;

	// Ped visibility
	SetPlayerVisibility(this);

	if(!canUseObbeCam && WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)
		Restore();
}
