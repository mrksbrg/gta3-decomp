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

bool
ShouldCheckRoadHeight(CCam *cam, bool Inside, bool OnRoad, bool PreviouslyFailedRoadHeightCheck)
{
	return (cam->m_bCollisionChecksOn || PreviouslyFailedRoadHeightCheck || OnRoad) &&
		cam->m_fCloseInPedHeightOffset < 0.0001f && !Inside;
}

bool
IsOnRoadSurface(CEntity *target)
{
	bool OnRoad = false;
	switch(((CPhysical*)target)->m_nSurfaceTouched)
	case SURFACE_GRASS:
	case SURFACE_GRAVEL:
	case SURFACE_MUD_DRY:
	case SURFACE_THICK_METAL_PLATE:
	case SURFACE_RUBBER:
	case SURFACE_STEEP_CLIFF:
		OnRoad = true;
	return OnRoad;
}

void
RaiseCamForZoom(CCam *cam)
{
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1)
		cam->m_fRoadOffSet += 0.2f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_2)
		cam->m_fRoadOffSet += 0.5f;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_3)
		cam->m_fRoadOffSet += 0.95f;
}

float
FindHeightAbovePlayer(CPed *Ped, CPed *Player)
{
	float PedZDist = 0.0f;
	if(Ped->bIsStanding)
		PedZDist = Ped->GetPosition().z - Player->GetPosition().z;
	// Ignore if too distant
	if(PedZDist > 1.2f || PedZDist < -1.2f)
		PedZDist = 0.0f;
	return PedZDist;
}

bool
IsPlayerOnBoat(void)
{
	return FindPlayerPed()->m_pCurSurface && FindPlayerPed()->m_pCurSurface->IsVehicle() &&
	       ((CVehicle*)FindPlayerPed()->m_pCurSurface)->IsBoat();
}

bool
MovesUpForVehicles(CCam *cam)
{
	return cam->m_bCollisionChecksOn && (cam->Mode == CCam::MODE_FOLLOWPED || cam->Mode == CCam::MODE_FIGHT_CAM);
}

bool
MovesUpForRoad(int mode)
{
	return mode == CCam::MODE_FOLLOWPED || mode == CCam::MODE_FIGHT_CAM ||
	       mode == CCam::MODE_SYPHON || mode == CCam::MODE_SYPHON_CRIM_IN_FRONT || mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
}

void
GetOffsetOverClosePed(float PedZDist, float &Offset, float DistScale)
{
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1)
		Offset = 0.45f*DistScale + PedZDist;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_2)
		Offset = 0.35f*DistScale + PedZDist;
	if(TheCamera.PedZoomIndicator == CAM_ZOOM_3)
		Offset = 0.25f*DistScale + PedZDist;
}
