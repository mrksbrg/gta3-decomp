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

// How far the text of the paths is read
struct PathReader
{
	bool reading;
	int i;
	int j;
	int n;
};

static void
EndPathValue(CCamera *cam, char c, char *token, PathReader &reader)
{
	switch(c){
	case '\0':
		reader.reading = false;
		break;

	case ',':
		StorePathValue(cam, reader.i, reader.j, token);
		reader.j++;
		memset(token, 0, 32);
		reader.n = 0;
		break;

	case ';':
		StorePathValue(cam, reader.i, reader.j, token);
		reader.i++;
		reader.j = 0;
		memset(token, 0, 32);
		reader.n = 0;
	}
}

void
CCamera::LoadPathSplines(int file)
{
	PathReader reader;
	reader.reading = true;
	char c, token[32] = { 0 };

	reader.n = 0;

	ClearPathSplines(this);

	m_bStartingSpline = false;

	reader.i = 0;
	reader.j = 0;
	while(reader.reading){
		CFileMgr::Read(file, &c, 1);
		if(IsOneOf(c, '+', '-', '.',
		              '0', '1', '2', '3', '4',
		              '5', '6', '7', '8', '9',
		              'e', 'E')){
			token[reader.n++] = c;
		}else
			EndPathValue(this, c, token, reader);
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
