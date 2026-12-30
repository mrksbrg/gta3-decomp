#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "AnimBlendAssociation.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "General.h"
#include "Heli.h"
#include "Hud.h"
#include "ParticleObject.h"
#include "Phones.h"
#include "Pools.h"
#include "RpAnimBlend.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "World.h"
#include "Zones.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

struct CParticleArea
{
	float x1;
	float y1;
	float z1;
	float x2;
	float y2;
	float z2;
};

static void
RemoveParticleObjectsInArea(CParticleObject* tmp, const CParticleArea &area)
{
	while (tmp) {
		CParticleObject* next = tmp->m_pNext;
		if (tmp->IsWithinArea({ area.x1, area.y1, area.z1, area.x2, area.y2, area.z2 }))
			tmp->RemoveObject();
		tmp = next;
	}
}

int8 CRunningScript::RemoveParticleEffectsInArea()
{
	CollectParameters(&m_nIp, 6);
	float x1 = *(float*)&ScriptParams[0];
	float y1 = *(float*)&ScriptParams[1];
	float z1 = *(float*)&ScriptParams[2];
	float x2 = *(float*)&ScriptParams[3];
	float y2 = *(float*)&ScriptParams[4];
	float z2 = *(float*)&ScriptParams[5];
	RemoveParticleObjectsInArea(CParticleObject::pCloseListHead, { x1, y1, z1, x2, y2, z2 });
	RemoveParticleObjectsInArea(CParticleObject::pFarListHead, { x1, y1, z1, x2, y2, z2 });
	return 0;
}

int8 CRunningScript::AddMovingParticleEffect()
{
	CollectParameters(&m_nIp, 12);
	CVector pos = *(CVector*)&ScriptParams[1];
	PutOnGroundIfNoHeight(pos);
	float size = Max(0.0f, *(float*)&ScriptParams[7]);
	eParticleObjectType type = (eParticleObjectType)ScriptParams[0];
	RwRGBA color;
	if (type == POBJECT_SMOKE_TRAIL){
		color.alpha = -1;
		color.red = ScriptParams[8];
		color.green = ScriptParams[9];
		color.blue = ScriptParams[10];
	}else{
		color.alpha = color.red = color.blue = color.green = 0;
	}
	CVector target = *(CVector*)&ScriptParams[4];
	CParticleObject::AddObject(type, pos, target, size, ScriptParams[11], color, 1);
	return 0;
}
