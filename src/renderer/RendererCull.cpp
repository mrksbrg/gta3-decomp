#define WITHD3D
#include "common.h"

#include "main.h"
#include "Ped.h"
#include "Vehicle.h"
#include "Object.h"
#include "Renderer.h"

extern int32 TestedBigBuildings;
extern int32 TestedBuildings;
extern int32 TestedCars;
extern int32 TestedPeds;
extern int32 TestedObjects;
extern int32 TestedDummies;

#ifndef MASTER
static void
CountTestedEntity(CEntity *ent)
{
	switch(ent->GetType()){
	case ENTITY_TYPE_BUILDING:
		if(ent->bIsBIGBuilding)
			TestedBigBuildings++;
		else
			TestedBuildings++;
		break;
	case ENTITY_TYPE_VEHICLE:
		TestedCars++;
		break;
	case ENTITY_TYPE_PED:
		TestedPeds++;
		break;
	case ENTITY_TYPE_OBJECT:
		TestedObjects++;
		break;
	case ENTITY_TYPE_DUMMY:
		TestedDummies++;
		break;
	}
}
#endif

static bool
IsPedCullZoneVisible(CPed *ped)
{
	if (ped->bInVehicle) {
		if (ped->m_pMyVehicle)
			return CRenderer::IsVehicleCullZoneVisible(ped->m_pMyVehicle);
		else
			return true;
	}
	return !(ped->m_pCurSurface && ped->m_pCurSurface->bZoneCulled2);
}

static bool
IsObjectCullZoneVisible(CObject *obj)
{
	if(!obj->GetIsStatic())
		return true;
	return !(obj->m_pCurSurface && obj->m_pCurSurface->bZoneCulled2);
}

bool
CRenderer::IsEntityCullZoneVisible(CEntity *ent)
{
	CObject *obj;

	CPed *ped;
	if(gbDisableZoneCull) return true;

#ifndef MASTER
	CountTestedEntity(ent);
#endif
	if(ent->bZoneCulled)
		return false;


	switch(ent->GetType()){
	case ENTITY_TYPE_VEHICLE:
		return IsVehicleCullZoneVisible(ent);
	case ENTITY_TYPE_PED:
		ped = (CPed*)ent;
		return IsPedCullZoneVisible(ped);
	case ENTITY_TYPE_OBJECT:
		obj = (CObject*)ent;
		return IsObjectCullZoneVisible(obj);
	default: break;
	}
	return true;
}

bool
CRenderer::IsVehicleCullZoneVisible(CEntity *ent)
{
	CVehicle *v = (CVehicle*)ent;
	switch(v->GetStatus()) {
	case STATUS_SIMPLE:
	case STATUS_PHYSICS:
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		return !(v->m_pCurGroundEntity && v->m_pCurGroundEntity->bZoneCulled2);
	default: break;
	}
	return true;
}
