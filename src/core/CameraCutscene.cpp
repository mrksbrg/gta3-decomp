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
#include "OneOf.h"

static void
StorePathValue(CCamera *camera, int i, int j, const char *token)
{
#ifdef FIX_BUGS
	if(i < MAX_NUM_OF_SPLINETYPES && j < CCamPathSplines::MAXPATHLENGTH)
#endif
	camera->m_arrPathArray[i].m_arr_PathData[j] = atof(token);
}

static void
ClearPathSplines(CCamera *camera)
{
	int i, j;

	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		for(j = 0; j < CCamPathSplines::MAXPATHLENGTH; j++)
			camera->m_arrPathArray[i].m_arr_PathData[j] = 0.0f;
}

// Which value comes next, and the part of its text that was read
struct PathValueReader
{
	int i;
	int j;
	int n;
	char token[32];

	void StartToken(void) { memset(token, 0, 32); n = 0; }
};

static bool
IsPartOfNumber(char c)
{
	return IsOneOf(c, '+', '-', '.',
	                  '0', '1', '2', '3', '4',
	                  '5', '6', '7', '8', '9',
	                  'e', 'E');
}

// false at the end of the text
static bool
TakePathCharacter(CCamera *cam, PathValueReader &reader, char c)
{
	if(IsPartOfNumber(c)){
		reader.token[reader.n++] = c;
		return true;
	}
	if(c == ',' || c == ';'){
		StorePathValue(cam, reader.i, reader.j, reader.token);
		if(c == ','){
			reader.j++;
		}else{
			reader.i++;
			reader.j = 0;
		}
		reader.StartToken();
	}
	return c != '\0';
}

void
CCamera::LoadPathSplines(int file)
{
	bool reading = true;
	char c;
	PathValueReader reader;

	reader.i = 0;
	reader.j = 0;
	reader.StartToken();

	ClearPathSplines(this);

	m_bStartingSpline = false;

	while(reading){
		CFileMgr::Read(file, &c, 1);
		reading = TakePathCharacter(this, reader, c);
	}
}

void
CCamera::FinishCutscene(void)
{
	SetPercentAlongCutScene(100.0f);
	m_fPositionAlongSpline = 1.0f;
	m_bcutsceneFinished = true;
}

uint32
CCamera::GetCutSceneFinishTime(void)
{
	int cam = ActiveCam;
	if (Cams[cam].Mode == CCam::MODE_FLYBY)
		return Cams[cam].m_uiFinishTime;
	cam = (cam + 1) % 2;
	if (Cams[cam].Mode == CCam::MODE_FLYBY)
		return Cams[cam].m_uiFinishTime;

	return 0;
}

void
CCamera::SetCamCutSceneOffSet(const CVector &pos)
{
	m_vecCutSceneOffset = pos;
};

void
CCamera::SetPercentAlongCutScene(float percent)
{
	if(Cams[ActiveCam].Mode == CCam::MODE_FLYBY)
		Cams[ActiveCam].m_fTimeElapsedFloat = percent/100.0f * Cams[ActiveCam].m_uiFinishTime;
	else if(Cams[(ActiveCam+1)%2].Mode == CCam::MODE_FLYBY)
		Cams[(ActiveCam+1)%2].m_fTimeElapsedFloat = percent/100.0f * Cams[(ActiveCam+1)%2].m_uiFinishTime;
}

CCamPathSplines::CCamPathSplines(void)
{
	int i;
	for(i = 0; i < MAXPATHLENGTH; i++)
		m_arr_PathData[i] = 0.0f;
}
