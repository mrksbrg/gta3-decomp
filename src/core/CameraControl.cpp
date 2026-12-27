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
SmoothCarZoom(CCamera *cam, float zoomValue)
{
	if(cam->CarZoomValueSmooth < zoomValue){
		cam->CarZoomValueSmooth += 0.12f * CTimer::GetTimeStep();
		cam->CarZoomValueSmooth = Min(cam->CarZoomValueSmooth, zoomValue);
	}else{
		cam->CarZoomValueSmooth -= 0.12f * CTimer::GetTimeStep();
		cam->CarZoomValueSmooth = Max(cam->CarZoomValueSmooth, zoomValue);
	}
}

#ifdef FREE_CAM
static void
SetFreeCamZoomValue(CCamera *cam)
{
	if (cam->CarZoomIndicator == CAM_ZOOM_1)
		cam->CarZoomValue = ((CVehicle*)cam->pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_1 : FREE_CAR_ZOOM_VALUE_1;
	else if (cam->CarZoomIndicator == CAM_ZOOM_2)
		cam->CarZoomValue = ((CVehicle*)cam->pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_2 : FREE_CAR_ZOOM_VALUE_2;
	else if (cam->CarZoomIndicator == CAM_ZOOM_3)
		cam->CarZoomValue = ((CVehicle*)cam->pTargetEntity)->IsBoat() ? FREE_BOAT_ZOOM_VALUE_3 : FREE_CAR_ZOOM_VALUE_3;
}
#endif

static void
GoIntoFirstPersonInTunnel(CCamera *cam, int16 &ReqMode)
{
	if(IsBigVehicleInTunnel(cam)){
		ReqMode = CCam::MODE_1STPERSON;
		cam->m_bInATunnelAndABigVehicle = true;
	}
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
CheckJumpCutToMode(CCamera *cam, int16 ReqMode, bool &switchByJumpCut)
{
	if(IsTopDownOrFirstPersonMode(ReqMode)){
		switchByJumpCut = true;
	}
	// Going from top down to vehicle
	else if(ReqMode == CCam::MODE_CAM_ON_A_STRING || ReqMode == CCam::MODE_BEHINDBOAT){
		if(IsTopDownOrFirstPersonMode(cam->Cams[cam->ActiveCam].Mode))
			switchByJumpCut = true;
	}else if(ReqMode == CCam::MODE_FIXED){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_TOPDOWN)
			switchByJumpCut = true;
	}
}

static void
InterpolateBetweenTopDownModes(CCamera *cam, int16 ReqMode, bool &switchByJumpCut)
{
	if(ReqMode == CCam::MODE_TOPDOWN){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || cam->Cams[cam->ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = false;
	}else if(ReqMode == CCam::MODE_TOP_DOWN_PED){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_TOPDOWN || cam->Cams[cam->ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = false;
	}
}

static void
CheckJumpCutToTarget(CCamera *cam, int16 ReqMode, bool stairs, bool &switchByJumpCut)
{
	if(IsFirstPersonOrArrestMode(ReqMode)){
		// Going into any 1st person mode is a jump cut
		if(cam->pTargetEntity->IsPed())
			switchByJumpCut = true;
	}else if(ReqMode == CCam::MODE_FIXED && cam->m_bPlayerIsInGarage){
		// Going from 1st peron mode into garage
		if(NeedsJumpCutToGarage(cam->Cams[cam->ActiveCam].Mode, stairs)){
			if(cam->pTargetEntity && cam->pTargetEntity->IsVehicle())
				switchByJumpCut = true;
		}
	}else if(ReqMode == CCam::MODE_FOLLOWPED){
		CheckJumpCutToFollowPed(cam, switchByJumpCut);
	}else if(ReqMode == CCam::MODE_FIGHT_CAM){
		if(cam->Cams[cam->ActiveCam].Mode == CCam::MODE_1STPERSON)
			switchByJumpCut = true;
	}
}

static void
TurnOnObbeCam(CCamera *cam)
{
	if(cam->pTargetEntity){
		if(cam->pTargetEntity->IsVehicle()){
			if(cam->CarZoomIndicator == CAM_ZOOM_CINEMATIC)
				cam->m_bObbeCinematicCarCamOn = true;
		}else{
			if(cam->PedZoomIndicator == CAM_ZOOM_CINEMATIC)
				cam->m_bObbeCinematicPedCamOn = true;
		}
	}
}

static void
ResetFlagsOfFrame(CCamera *cam)
{
	cam->m_bObbeCinematicPedCamOn = false;
	cam->m_bObbeCinematicCarCamOn = false;
	cam->m_bUseTransitionBeta = false;
	cam->m_bUseSpecialFovTrain = false;
	cam->m_bJustCameOutOfGarage = false;
	cam->m_bTargetJustCameOffTrain = false;
	cam->m_bInATunnelAndABigVehicle = false;
}

static void
ChangeCarZoom(CCamera *cam)
{
	if(WantsPreviousCarZoom(cam))
		cam->CarZoomIndicator--;
	if(WantsNextCarZoom(cam))
		cam->CarZoomIndicator++;
	KeepCarZoomInRange(cam);
}

static void
SmoothZoomOfCar(CCamera *cam, float &CloseInCarHeightTarget)
{
	if(cam->m_bUseScriptZoomValueCar){
		SmoothCarZoom(cam, cam->m_fCarZoomValueScript);
	}else if(cam->m_bFailedCullZoneTestPreviously){
		CloseInCarHeightTarget = 0.65f;
		SmoothCarZoom(cam, -0.65f);
	}else{
		SmoothCarZoom(cam, cam->CarZoomValue);
	}
}

static void
ChooseModeByCarZoom(CCamera *cam, int16 &ReqMode)
{
	if(cam->CarZoomIndicator == CAM_ZOOM_TOPDOWN && !cam->m_bPlayerIsInGarage){
		cam->CarZoomValue = 1.0f;
		ReqMode = CCam::MODE_TOPDOWN;
	}

	// Check if we have to go into first person
	if(((CVehicle*)cam->pTargetEntity)->IsCar() && !cam->m_bPlayerIsInGarage){
		GoIntoFirstPersonInTunnel(cam, ReqMode);
	}
	if(IsTopDownBlocked(ReqMode))
		ReqMode = CCam::MODE_1STPERSON;
}

static void
ChooseModeOfPedByPlace(CCamera *cam, int16 &ReqMode)
{
	if(cam->Cams[cam->ActiveCam].IsTargetInWater(cam->Cams[cam->ActiveCam].Source) &&
	   cam->Cams[cam->ActiveCam].CamTargetEntity->IsPed())
		ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;

	// Set top down
	if(IsTopDownPedModeWanted(cam))
		ReqMode = CCam::MODE_TOP_DOWN_PED;
}

static void
ChooseModeOfPlayer(CCamera *cam, int16 &ReqMode)
{
	if(!CPad::GetPad(0)->GetTarget() && cam->PlayerWeaponMode.Mode != CCam::MODE_HELICANNON_1STPERSON)
		cam->ClearPlayerWeaponMode();
	if(cam->m_PlayerMode.Mode != CCam::MODE_NONE)
		ReqMode = cam->m_PlayerMode.Mode;
}

static void
FixCameraForSyphon(int16 &ReqMode, float &fixedModeDist)
{
	if(ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
		fixedModeDist = 5.0f;
	else
		fixedModeDist = 3.0f;
	ReqMode = CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
}

static void
PlaceFixedCamOnce(CCamera *cam, float fixedModeDist, float camAngle, bool &PlaceForFixedWhenSniperFound)
{
	if(!PlaceForFixedWhenSniperFound){
		PlaceFixedCamForSniper(cam, fixedModeDist, camAngle);
		PlaceForFixedWhenSniperFound = true;
	}
}

static void
CheckArrestOfPlayer(CCamera *cam, int LastPedState, bool &startArrestCam)
{
	if(LastPedState != PED_ARRESTED && PLAYER->GetPedState() == PED_ARRESTED){
		if(cam->CarZoomIndicator != CAM_ZOOM_1STPRS && cam->pTargetEntity->IsVehicle())
			startArrestCam = true;
	}else
		startArrestCam = false;
}

static void
KeepCarCamOnString(CCamera *cam, int16 &ReqMode)
{
	if(cam->m_bFailedCullZoneTestPreviously)
		if(cam->CarZoomIndicator != CAM_ZOOM_1STPRS && cam->CarZoomIndicator != CAM_ZOOM_TOPDOWN)
			ReqMode = CCam::MODE_CAM_ON_A_STRING;
}

static void
ChooseCarZoomValue(CCamera *cam, int16 &ReqMode)
{
	if(cam->CarZoomIndicator == CAM_ZOOM_1STPRS && !cam->m_bPlayerIsInGarage){
		cam->CarZoomValue = 0.0f;
		ReqMode = CCam::MODE_1STPERSON;
	}
#ifdef FREE_CAM
	else if (cam->bFreeCam) {
		SetFreeCamZoomValue(cam);
	}
#endif
	else if(cam->CarZoomIndicator == CAM_ZOOM_1)
		cam->CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_1;
	else if(cam->CarZoomIndicator == CAM_ZOOM_2)
		cam->CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_2;
	else if(cam->CarZoomIndicator == CAM_ZOOM_3)
		cam->CarZoomValue = DEFAULT_CAR_ZOOM_VALUE_3;
}

#ifdef GTA_PC_CONTROLS
static void
ToggleTopDownZoomOfPed(CCamera *cam)
{
	if(cam->PedZoomIndicator == CAM_ZOOM_TOPDOWN)
		cam->PedZoomIndicator = CAM_ZOOM_1;
	else
		cam->PedZoomIndicator = CAM_ZOOM_TOPDOWN;
}
#endif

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
						float ground;
						bool foundGround;

						if(pToGarageWeAreIn){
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
						}else{
							whichDoor = 1;
							garageDoorPos1 = Cams[ActiveCam].Source;
						}

						if(pToGarageWeAreIn){
							garageCenter.x = (pToGarageWeAreIn->m_fX1 + pToGarageWeAreIn->m_fX2)/2.0f;
							garageCenter.y = (pToGarageWeAreIn->m_fY1 + pToGarageWeAreIn->m_fY2)/2.0f;
							garageCenter.z = 0.0f;
						}else{
							garageDoorPos1.z = 0.0f;
							if(stairs){
								CAttributeZone *az = CCullZones::FindZoneWithStairsAttributeForPlayer();
								garageCenter.x = (az->minx + az->maxx)/2.0f;
								garageCenter.y = (az->miny + az->maxy)/2.0f;
								garageCenter.z = 0.0f;
							}else
								garageCenter = CVector(pTargetEntity->GetPosition().x, pTargetEntity->GetPosition().y, 0.0f);
						}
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
						if(whichDoor == 1){
							if(pToGarageWeAreIn == nil && stairs)
								garageCamPos = garageDoorPos1 + 3.75f*garageCenterToDoor;
							else
								garageCamPos = garageDoorPos1 + 13.0f*garageCenterToDoor;
						}else{
							garageCamPos = garageDoorPos2 + 13.0f*garageCenterToDoor;
						}
						if(PedZoomIndicator == CAM_ZOOM_TOPDOWN && !stairs){
							garageCamPos = garageCenter;
							garageCamPos.z += FindPlayerPed()->GetPosition().z + 2.1f;
							if(pToGarageWeAreIn && garageCamPos.z > pToGarageWeAreIn->m_fX2)	// What?
								garageCamPos.z = pToGarageWeAreIn->m_fX2;
						}else
							garageCamPos.z = ground + 3.1f;
						SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
						m_bGarageFixedCamPositionSet = true;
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
