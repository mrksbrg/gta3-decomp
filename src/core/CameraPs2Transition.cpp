#include "common.h"

#include "main.h"
#include "World.h"
#include "PlayerPed.h"
#include "General.h"
#include "Camera.h"
#include "CameraPs2Transition.h"

static bool
IsCamAtPlayer(CCamera *camera, int cam)
{
	return camera->Cams[cam].Mode == CCam::MODE_SYPHON ||
		camera->Cams[cam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
		camera->Cams[cam].Mode == CCam::MODE_FOLLOWPED ||
		camera->Cams[cam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
}

#ifdef PS2_CAM_TRANSITION
void
FindCamsAtPlayer(CCamera *camera, bool &lookingAtPlayerNow, bool &wasLookingAtPlayer)
{
	if(IsCamAtPlayer(camera, camera->ActiveCam))
		lookingAtPlayerNow = true;
	if(IsCamAtPlayer(camera, (camera->ActiveCam+1)%2))	// checked twice for some reason
		wasLookingAtPlayer = true;
}

bool
IsPedBeforeAndAfter(CCamera *camera)
{
	return !camera->m_vecDoingSpecialInterPolation &&
		(camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FOLLOWPED || camera->Cams[camera->ActiveCam].Mode == CCam::MODE_FIGHT_CAM) &&
		(camera->Cams[(camera->ActiveCam+1)%2].Mode == CCam::MODE_FOLLOWPED || camera->Cams[(camera->ActiveCam+1)%2].Mode == CCam::MODE_FIGHT_CAM);
}

void
KeepAwayFromPlayer(CCamera *camera, CVector &CamSource, float Beta)
{
	float PlayerDist = (camera->pTargetEntity->GetPosition() - CamSource).Magnitude2D();
	float MinDist = Min(camera->Cams[(camera->ActiveCam+1)%2].m_fMinDistAwayFromCamWhenInterPolating, camera->Cams[camera->ActiveCam].m_fMinDistAwayFromCamWhenInterPolating);
	if(PlayerDist < MinDist){
		CamSource.x = camera->pTargetEntity->GetPosition().x - MinDist*Cos(Beta - HALFPI);
		CamSource.y = camera->pTargetEntity->GetPosition().y - MinDist*Sin(Beta - HALFPI);
	}else{
		CamSource.x = camera->pTargetEntity->GetPosition().x - PlayerDist*Cos(Beta - HALFPI);
		CamSource.y = camera->pTargetEntity->GetPosition().y - PlayerDist*Sin(Beta - HALFPI);
	}
}

void
PullOutOfWall(CCamera *camera, CVector &CamSource)
{
	CColPoint colpoint;
	CEntity *entity = nil;
	if(CWorld::ProcessLineOfSight(camera->pTargetEntity->GetPosition(), CamSource, { &colpoint, &entity, true, false, false, true, false, true }, true)){
		CamSource = colpoint.point;
		RwCameraSetNearClipPlane(Scene.camera, 0.05f);
	}
}

void
KeepMinDistance(CCamera *camera, CVector &CamSource)
{
	CVector CamToTarget = camera->pTargetEntity->GetPosition() - CamSource;
	float tmpBeta = CGeneral::GetATanOfXY(CamToTarget.x, CamToTarget.y);
	float PlayerDist = (camera->pTargetEntity->GetPosition() - CamSource).Magnitude2D();
	float MinDist = Min(camera->Cams[(camera->ActiveCam+1)%2].m_fMinDistAwayFromCamWhenInterPolating, camera->Cams[camera->ActiveCam].m_fMinDistAwayFromCamWhenInterPolating);
	if(PlayerDist < MinDist){
		CamSource.x = camera->pTargetEntity->GetPosition().x - MinDist*Cos(tmpBeta - HALFPI);
		CamSource.y = camera->pTargetEntity->GetPosition().y - MinDist*Sin(tmpBeta - HALFPI);
	}
}

static bool
IsSyphonCamActive(CCamera *camera)
{
	return (camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON || camera->Cams[camera->ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT);
}

void
WaitWhenFar(CCamera *camera, bool &setWait)
{
	CVector playerDist;
	playerDist.x = FindPlayerPed()->GetPosition().x - camera->GetPosition().x;
	playerDist.y = FindPlayerPed()->GetPosition().y - camera->GetPosition().y;
	playerDist.z = FindPlayerPed()->GetPosition().z - camera->GetPosition().z;
	if(playerDist.Magnitude() > 17.5f &&
	   IsSyphonCamActive(camera))
		setWait = true;
}

void
SetAxesAcross(const CVector &CamFront, CVector &CamUp, CVector &CamRight)
{
	CamRight = CrossProduct(CamFront, CamUp);
	CamRight.Normalise();
	CamUp = CrossProduct(CamRight, CamFront);
	CamUp.Normalise();
}

static void
KeepWithinHalfTurn(float &DeltaBeta)
{
	while(DeltaBeta > PI) DeltaBeta -= TWOPI;
	while(DeltaBeta <= -PI) DeltaBeta += TWOPI;
}

static void
TurnUpToOldTurn(CCamera *camera, float &DeltaBeta)
{
	while(Abs(DeltaBeta - camera->m_fOldBetaDiff) > PI) DeltaBeta += TWOPI;
}

static void
TurnDownToOldTurn(CCamera *camera, float &DeltaBeta)
{
	while(Abs(DeltaBeta - camera->m_fOldBetaDiff) > PI) DeltaBeta -= TWOPI;
}

void
TurnTheShortWay(CCamera *camera, float &DeltaBeta)
{
	if(camera->m_uiTransitionJUSTStarted){
		KeepWithinHalfTurn(DeltaBeta);
		camera->m_uiTransitionJUSTStarted = false;
	}else{
		if(DeltaBeta < camera->m_fOldBetaDiff)
			TurnUpToOldTurn(camera, DeltaBeta);
		else
			TurnDownToOldTurn(camera, DeltaBeta);
	}
}
#endif
