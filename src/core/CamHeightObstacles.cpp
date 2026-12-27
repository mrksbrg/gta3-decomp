#include "common.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "Boat.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "RpAnimBlend.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "Frontend.h"
#include "General.h"
#include "Renderer.h"
#include "Shadows.h"
#include "Hud.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "MBlur.h"
#include "SceneEdit.h"
#include "Debug.h"
#include "Camera.h"
#include "DMAudio.h"
#include "CamHeightHelpers.h"
#include "CamHeightObstacles.h"

void
FindClosestPed(CPed *Player, bool &FoundPed, int &ClosestPed, float &ClosestPedDist)
{
	int i = 0;
	CVector CamToPed;

	while(i < Player->m_numNearPeds){
		if(Player->m_nearPeds[i] && Player->m_nearPeds[i]->GetPedState() != PED_DEAD){
			CamToPed = Player->m_nearPeds[i]->GetPosition() - TheCamera.GetGameCamPosition();
			if(FoundPed){
				if(CamToPed.Magnitude2D() < ClosestPedDist){
					ClosestPed = i;
					ClosestPedDist = CamToPed.Magnitude2D();
				}
			}else{
				FoundPed = true;
				ClosestPed = i;
				ClosestPedDist = CamToPed.Magnitude2D();
			}
		}
		i++;
	}
}

static void
RememberHighestCar(CCam *cam, CEntity *vehicle, bool &FoundCar, float &HighestCar)
{
	float height = vehicle->GetColModel()->boundingBox.GetSize().z;
	if(FoundCar){
		HighestCar = Max(HighestCar, height);
	}else{
		FoundCar = true;
		HighestCar = height;
	}
	if(((CVehicle*)vehicle)->IsTrain())
		cam->m_bTheHeightFixerVehicleIsATrain = true;
}

void
MoveUpForVehicles(CCam *cam, float DistOnGround, float BetaAngle, CColPoint &colPoint)
{
	bool FoundCar = false;
	CEntity *vehicle = nil;
	float TestDist = DistOnGround + 1.25f;
	float HighestCar = 0.0f;
	CVector TestBase = cam->CamTargetEntity->GetPosition();
	CVector TestPoint;
	TestBase.z -= 0.15f;

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle), Sin(BetaAngle), 0.0f);
	if(CWorld::ProcessLineOfSight(cam->CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true, false, false, false, false) &&
	   vehicle->IsVehicle()){
		float height = vehicle->GetColModel()->boundingBox.GetSize().z;
		FoundCar = true;
		HighestCar = height;
		if(((CVehicle*)vehicle)->IsTrain())
			cam->m_bTheHeightFixerVehicleIsATrain = true;
	}

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle+DEGTORAD(28.0f)), Sin(BetaAngle+DEGTORAD(28.0f)), 0.0f);
	if(CWorld::ProcessLineOfSight(cam->CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true, false, false, false, false) &&
	   vehicle->IsVehicle()){
		RememberHighestCar(cam, vehicle, FoundCar, HighestCar);
	}

	TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle-DEGTORAD(28.0f)), Sin(BetaAngle-DEGTORAD(28.0f)), 0.0f);
	if(CWorld::ProcessLineOfSight(cam->CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true, false, false, false, false) &&
	   vehicle->IsVehicle()){
		RememberHighestCar(cam, vehicle, FoundCar, HighestCar);
	}

	if(FoundCar){
		cam->m_fDimensionOfHighestNearCar = HighestCar + 0.1f;
		if(cam->Mode == CCam::MODE_FIGHT_CAM)
			cam->m_fDimensionOfHighestNearCar += 0.75f;
	}else
		cam->m_fDimensionOfHighestNearCar = 0.0f;
}
