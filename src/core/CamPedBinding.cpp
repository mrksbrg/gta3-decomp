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
#include "CamPedBinding.h"

void
StopRotatingAtTarget(CCam *cam, float DeltaBeta)
{
	while(DeltaBeta >= PI) DeltaBeta -= 2*PI;
	while(DeltaBeta < -PI) DeltaBeta += 2*PI;
	if(Abs(DeltaBeta) < 0.06f)
		cam->Rotating = false;
}

void
KeepDistance(CCam *cam, const CVector &Dist, float Length, const CVector &TargetCoors)
{
	if(Length > 2.5f){
		cam->Source.x = TargetCoors.x + Dist.x/Length * 2.5f;
		cam->Source.y = TargetCoors.y + Dist.y/Length * 2.5f;
	}else if(Length < 2.4f){
		cam->Source.x = TargetCoors.x + Dist.x/Length * 2.4f;
		cam->Source.y = TargetCoors.y + Dist.y/Length * 2.4f;
	}
}

static bool
IsStickMoved(float StickX, float StickY)
{
	return StickX != 0.0 || StickY != 0.0f;
}

void
FindStickAngle(float StickX, float StickY, float &StickAngle)
{
	if(IsStickMoved(StickX, StickY)){
		StickAngle = CGeneral::GetATanOfXY(StickX, StickY);
		while(StickAngle >= PI) StickAngle -= 2*PI;
		while(StickAngle < -PI) StickAngle += 2*PI;
	}else
		StickAngle = 1000.0f;
}
