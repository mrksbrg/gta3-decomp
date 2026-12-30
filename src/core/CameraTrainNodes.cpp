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

static void
ClearTrainCamNodes(CCamera *camera)
{
	int i;
	for(i = 0; i < MAX_NUM_OF_NODES; i++){
		camera->m_arrTrainCamNode[i].m_cvecPointToLookAt = CVector(0.0f, 0.0f, 0.0f);
		camera->m_arrTrainCamNode[i].m_cvecMinPointInRange = CVector(0.0f, 0.0f, 0.0f);
		camera->m_arrTrainCamNode[i].m_cvecMaxPointInRange = CVector(0.0f, 0.0f, 0.0f);
		camera->m_arrTrainCamNode[i].m_fDesiredFOV = 0.0f;
		camera->m_arrTrainCamNode[i].m_fNearClip = 0.0f;
	}
}

static void
StoreMaxPointInRange(CCamera *camera, int column, const char *token)
{
	switch(column){
	case 9:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.x = atof(token);
		break;
	case 10:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.y = atof(token);
		break;
	case 11:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.z = atof(token);
		break;
	}
}

static void
StoreTrainCamRange(CCamera *camera, int column, const char *token)
{
	switch(column){
	case 6:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.x = atof(token);
		break;
	case 7:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.y = atof(token);
		break;
	case 8:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.z = atof(token);
		break;
	case 12:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_fDesiredFOV = atof(token);
		break;
	case 13:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_fNearClip = atof(token);
		camera->m_uiNumberOfTrainCamNodes++;
		break;
	default:
		StoreMaxPointInRange(camera, column, token);
		break;
	}
}

static void
StoreTrainCamValue(CCamera *camera, int column, const char *token)
{
	switch(column){
	case 0:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecCamPosition.x = atof(token);
		break;
	case 1:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecCamPosition.y = atof(token);
		break;
	case 2:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecCamPosition.z = atof(token);
		break;
	case 3:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.x = atof(token);
		break;
	case 4:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.y = atof(token);
		break;
	case 5:
		camera->m_arrTrainCamNode[camera->m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.z = atof(token);
		break;
	default:
		StoreTrainCamRange(camera, column, token);
		break;
	}
}

void
CCamera::LoadTrainCamNodes(char const *name)
{
	CFileMgr::SetDir("data");

	char token[16] = { 0 };
	char filename[16] = { 0 };
	uint8 *buf;
	ssize_t bufpos = 0;
	int field = 0;
	int tokpos = 0;
	char c;
	ssize_t len;

	strcpy(filename, name);
	len = (int)strlen(filename);
	filename[len] = '.';
	filename[len+1] = 'd';
	filename[len+2] = 'a';
	filename[len+3] = 't';

	m_uiNumberOfTrainCamNodes = 0;

	buf = new uint8[20000];
	len = CFileMgr::LoadFile(filename, buf, 20000, "r");

	ClearTrainCamNodes(this);

	while(bufpos <= len){
		c = buf[bufpos];
		switch(c){
		case '-':
		case '.':
		case '0': case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
//		case '10': case '11': case '12': case '13':	// ahem...
			token[tokpos++] = c;
			bufpos++;
			break;

		case ',':
		case ';':	// game has the code for this duplicated but we handle both under the same case
			StoreTrainCamValue(this, (field+14)%14, token);
			field++;
			bufpos++;
			memset(token, 0, sizeof(token));
			tokpos = 0;
			break;

		default:
			bufpos++;
			break;
		}
	}

	delete[] buf;
	CFileMgr::SetDir("");
}
