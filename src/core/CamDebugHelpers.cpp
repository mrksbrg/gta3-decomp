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
#include "CamDebugHelpers.h"

#ifdef GTA_SCENE_EDIT
void
ChooseTargetOfEditor(CCam *cam, CVector &TargetCoors)
{
	if(cam->CamTargetEntity && CSceneEdit::m_bCameraFollowActor){
		TargetCoors = cam->CamTargetEntity->GetPosition();
	}else if(CSceneEdit::m_bRecording){
		TargetCoors.x = cam->Source.x + Cos(cam->Alpha) * Sin(cam->Beta) * 7.0f;
		TargetCoors.y = cam->Source.y + Cos(cam->Alpha) * Cos(cam->Beta) * 7.0f;
		TargetCoors.z = cam->Source.z + Sin(cam->Alpha) * 7.0f;
	}else
		TargetCoors = CSceneEdit::m_vecCamHeading + cam->Source;
	CSceneEdit::m_vecCurrentPosition = TargetCoors;
	CSceneEdit::m_vecCamHeading = TargetCoors - cam->Source;
}
#endif
