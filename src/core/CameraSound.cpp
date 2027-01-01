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

const float SOUND_DIST = 20.0f;

static bool
IsRunaboutView(int16 mode)
{
	return mode == CCam::MODE_SNIPER_RUNABOUT ||
	       mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
	       mode == CCam::MODE_1STPERSON_RUNABOUT ||
	       mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
	       mode == CCam::MODE_FIGHT_CAM_RUNABOUT;
}

static bool
IsFirstPersonView(int16 mode)
{
	return mode == CCam::MODE_1STPERSON ||
	       mode == CCam::MODE_SNIPER ||
	       IsRunaboutView(mode) ||
	       mode == CCam::MODE_HELICANNON_1STPERSON ||
	       mode == CCam::MODE_M16_1STPERSON ||
	       mode == CCam::MODE_ROCKETLAUNCHER;
}

struct tSoundLine
{
	CVector center;
	CVector end;
};

static void
FindSoundDistTowards(const tSoundLine &line, CColPoint &colPoint, CEntity *&entity, float &soundDist)
{
	if(CWorld::ProcessLineOfSight(line.center, line.end, { &colPoint, &entity, true, false, false, false, true, true }, true))
		soundDist = (colPoint.point - line.center).Magnitude();
	else
		soundDist = SOUND_DIST;
}

void
CCamera::UpdateSoundDistances(void)
{
	CVector center, end;
	CEntity *entity;
	CColPoint colPoint;
	float f;
	int n;

	if(IsFirstPersonView(Cams[ActiveCam].Mode) && pTargetEntity->IsPed())
		center = GetPosition() + 0.5f*GetForward();
	else
		center = GetPosition() + 5.0f*GetForward();

	// check up
	n = CTimer::GetFrameCounter() % 12;
	if(n == 0){
		SoundDistUpAsReadOld = SoundDistUpAsRead;
		if(CWorld::ProcessVerticalLine(center, center.z+SOUND_DIST, { &colPoint, &entity, true, false, false, false, true, false }, nil))
			SoundDistUpAsRead = colPoint.point.z - center.z;
		else
			SoundDistUpAsRead = SOUND_DIST;
	}
	f = (n + 1) / 6.0f;
	SoundDistUp = (1.0f-f)*SoundDistUpAsReadOld + f*SoundDistUpAsRead;

	// check left
	n = (CTimer::GetFrameCounter()+2) % 12;
	if(n == 0){
		SoundDistLeftAsReadOld = SoundDistLeftAsRead;
		end = center + SOUND_DIST*GetRight();
		FindSoundDistTowards({ center, end }, colPoint, entity, SoundDistLeftAsRead);
	}
	f = (n + 1) / 6.0f;
	SoundDistLeft = (1.0f-f)*SoundDistLeftAsReadOld + f*SoundDistLeftAsRead;

	// check right
	// end = center - SOUND_DIST*GetRight();	// useless
	n = (CTimer::GetFrameCounter()+4) % 12;
	if(n == 0){
		SoundDistRightAsReadOld = SoundDistRightAsRead;
		end = center - SOUND_DIST*GetRight();
		FindSoundDistTowards({ center, end }, colPoint, entity, SoundDistRightAsRead);
	}
	f = (n + 1) / 6.0f;
	SoundDistRight = (1.0f-f)*SoundDistRightAsReadOld + f*SoundDistRightAsRead;
}
