#include "common.h"
#include "World.h"
#include "Timer.h"
#include "ModelIndices.h"
#include "Treadable.h"
#include "Vehicle.h"
#include "Ped.h"
#include "Object.h"
#include "Glass.h"
#include "ParticleObject.h"
#include "Particle.h"
#include "SurfaceTable.h"
#include "PathFind.h"
#include "CarCtrl.h"
#include "DMAudio.h"
#include "Automobile.h"
#include "Physical.h"
#include "Bike.h"

void
CPhysical::Remove(void)
{
	CEntryInfoNode *node, *next;
	for(node = m_entryInfoList.first; node; node = next){
		next = node->next;
		node->list->DeleteNode(node->listnode);
		m_entryInfoList.DeleteNode(node);
	}
}

static void
FindOverlapList(uint8 type, CSector *s, CPtrList *&list)
{
	switch(type){
	case ENTITY_TYPE_VEHICLE:
		list = &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP];
		break;
	case ENTITY_TYPE_PED:
		list = &s->m_lists[ENTITYLIST_PEDS_OVERLAP];
		break;
	case ENTITY_TYPE_OBJECT:
		list = &s->m_lists[ENTITYLIST_OBJECTS_OVERLAP];
		break;
	}
}

void
CPhysical::FindSectorList(CSector *s, bool isMiddle, CPtrList *&list)
{
	if(isMiddle) switch(m_type){
	case ENTITY_TYPE_VEHICLE:
		list = &s->m_lists[ENTITYLIST_VEHICLES];
		break;
	case ENTITY_TYPE_PED:
		list = &s->m_lists[ENTITYLIST_PEDS];
		break;
	case ENTITY_TYPE_OBJECT:
		list = &s->m_lists[ENTITYLIST_OBJECTS];
		break;
	}else
		FindOverlapList(m_type, s, list);
}

CRect
CPhysical::GetBoundRect(void)
{
	CVector center;
	float radius;
	center = GetBoundCentre();
	radius = GetBoundRadius();
	return CRect(center.x-radius, center.y-radius, center.x+radius, center.y+radius);
}
