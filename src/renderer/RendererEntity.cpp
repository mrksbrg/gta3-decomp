#define WITHD3D
#include "common.h"

#include "main.h"
#include "Lights.h"
#include "ModelInfo.h"
#include "Ped.h"
#include "Vehicle.h"
#include "Collision.h"
#include "VisibilityPlugins.h"
#include "PointLights.h"
#include "Renderer.h"
#include "custompipes.h"

void
CRenderer::RenderOneRoad(CEntity *e)
{
#ifndef MASTER
	if(gbDontRenderBuildings)
		return;
	if(gbShowCollisionPolys)
		CCollision::DrawColModel_Coloured(e->GetMatrix(), *CModelInfo::GetColModel(e->GetModelIndex()), e->GetModelIndex());
	else
#endif
	{
#ifdef EXTENDED_PIPELINES
		CustomPipes::AttachGlossPipe(e->GetAtomic());
#endif
		PUSH_RENDERGROUP(CModelInfo::GetModelInfo(e->GetModelIndex())->GetModelName());

#ifdef EXTRA_MODEL_FLAGS
	if(!e->IsBuilding() || CModelInfo::GetModelInfo(e->GetModelIndex())->RenderDoubleSided()){
		BACKFACE_CULLING_OFF;
		e->Render();
		BACKFACE_CULLING_ON;
	}else
#endif
		e->Render();

		POP_RENDERGROUP();
	}
}

static bool
IsPedDriving(CPed *ped)
{
	return ped && ped->m_nPedState == PED_DRIVING;
}

static void
RenderPedsInVehicle(CVehicle *veh)
{
	int i;

	if(IsPedDriving(veh->pDriver))
		veh->pDriver->Render();
	for(i = 0; i < 8; i++)
		if(veh->pPassengers[i] && veh->pPassengers[i]->m_nPedState == PED_DRIVING)
			veh->pPassengers[i]->Render();
}

static bool
PrepareToRenderEntity(CEntity *e)
{
	CVehicle *veh;
	bool resetLights;
	resetLights = e->SetupLighting();

	if(e->IsVehicle())
		CVisibilityPlugins::InitAlphaAtomicList();

	// Render Peds in vehicle before vehicle itself
	if(e->IsVehicle()){
		veh = (CVehicle*)e;
		RenderPedsInVehicle(veh);
		BACKFACE_CULLING_OFF;
	}
	return resetLights;
}

static void
RenderAlphaPartsOfVehicle(CEntity *e)
{
	if(e->IsVehicle()){
		BACKFACE_CULLING_OFF;
		e->bImBeingRendered = true;
		CVisibilityPlugins::RenderAlphaAtomics();
		e->bImBeingRendered = false;
		BACKFACE_CULLING_ON;
	}
}

static void
RenderWithSides(CEntity *e)
{
#ifdef EXTRA_MODEL_FLAGS
	if(!e->IsBuilding() || CModelInfo::GetModelInfo(e->GetModelIndex())->RenderDoubleSided()){
		BACKFACE_CULLING_OFF;
		e->Render();
		BACKFACE_CULLING_ON;
	}else
#endif
	e->Render();
}

#ifndef MASTER
static bool
IsBuildingSwitchedOff(CEntity *e)
{
	if(e->bIsBIGBuilding)
		return gbDontRenderBigBuildings;
	return gbDontRenderBuildings;
}

static bool
IsObjectOrDummy(CEntity *e)
{
	return e->IsObject() || e->IsDummy();
}

static bool
IsObjectOrVehicleSwitchedOff(CEntity *e)
{
	if(IsObjectOrDummy(e))
		return gbDontRenderObjects;
	// re3 addition
	return e->IsVehicle() && gbDontRenderVehicles;
}
#endif

static bool
IsPedNotDrawnHere(CEntity *e)
{
	CPed *ped;
#ifndef MASTER
	if(gbDontRenderPeds)
		return true;
#endif
	ped = (CPed*)e;
	if(ped->m_nPedState == PED_DRIVING)
		return true;
	return false;
}

static bool
IsEntityNotDrawn(CEntity *e)
{
#ifndef MASTER
	if(gbShowCollisionPolys){
		if(!e->IsVehicle()){
			CCollision::DrawColModel_Coloured(e->GetMatrix(), *CModelInfo::GetColModel(e->GetModelIndex()), e->GetModelIndex());
			return true;
		}
	}else if(e->IsBuilding()){
		if(IsBuildingSwitchedOff(e))
			return true;
	}else
#endif
	if(e->IsPed()){
		if(IsPedNotDrawnHere(e))
			return true;
	}
#ifndef MASTER
	else if(IsObjectOrVehicleSwitchedOff(e))
		return true;
#endif
	return false;
}

void
CRenderer::RenderOneNonRoad(CEntity *e)
{
	bool resetLights;

	if(IsEntityNotDrawn(e))
		return;

	PUSH_RENDERGROUP(CModelInfo::GetModelInfo(e->GetModelIndex())->GetModelName());

	resetLights = PrepareToRenderEntity(e);
	RenderWithSides(e);

	RenderAlphaPartsOfVehicle(e);

	e->RemoveLighting(resetLights);

	POP_RENDERGROUP();
}

void
CRenderer::RenderFirstPersonVehicle(void)
{
	if(m_pFirstPersonVehicle == nil)
		return;
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RenderOneNonRoad(m_pFirstPersonVehicle);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
}

void
CRenderer::RenderFadingInEntities(void)
{
	PUSH_RENDERGROUP("CRenderer::RenderFadingInEntities");
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	BACKFACE_CULLING_ON;
	DeActivateDirectional();
	SetAmbientColours();
	CVisibilityPlugins::RenderFadingEntities();
	POP_RENDERGROUP();
}

void
CRenderer::RenderCollisionLines(void)
{
	int i;

	// game doesn't draw fading in entities
	// this should probably be fixed
	for(i = 0; i < ms_nNoOfVisibleEntities; i++){
		CEntity *e = ms_aVisibleEntityPtrs[i];
		if(Abs(e->GetPosition().x - ms_vecCameraPosition.x) < 100.0f &&
		   Abs(e->GetPosition().y - ms_vecCameraPosition.y) < 100.0f)
			CCollision::DrawColModel(e->GetMatrix(), *e->GetColModel());
	}
}

bool
CEntity::SetupLighting(void)
{
	DeActivateDirectional();
	SetAmbientColours();
	return false;
}

void
CEntity::RemoveLighting(bool)
{
}

bool
CPed::SetupLighting(void)
{
	ActivateDirectional();
	SetAmbientColoursForPedsCarsAndObjects();

#ifndef MASTER
	// Originally this was being called through iteration of Sectors, but putting it here is better.
	if (GetDebugDisplay() != 0 && !IsPlayer())
		DebugRenderOnePedText();
#endif

	if (bRenderScorched) {
		WorldReplaceNormalLightsWithScorched(Scene.world, 0.1f);
	} else {
		// Note that this lightMult is only affected by LIGHT_DARKEN. If there's no LIGHT_DARKEN, it will be 1.0.
		float lightMult = CPointLights::GenerateLightsAffectingObject(&GetPosition());
		if (!bHasBlip && lightMult != 1.0f) {
			SetAmbientAndDirectionalColours(lightMult);
			return true;
		}
	}
	return false;
}

void
CPed::RemoveLighting(bool reset)
{
	CRenderer::RemoveVehiclePedLights(this, reset);
}

void
CRenderer::RemoveVehiclePedLights(CEntity *ent, bool reset)
{
	if(ent->bRenderScorched){
		WorldReplaceScorchedLightsWithNormal(Scene.world);
		return;
	}
	CPointLights::RemoveLightsAffectingObject();
	if(reset)
		ReSetAmbientAndDirectionalColours();
}
