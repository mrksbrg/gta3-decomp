#define WITHD3D
#include "common.h"

#include "Heli.h"
#include "Object.h"
#include "VisibilityPlugins.h"
#include "Clock.h"
#include "World.h"
#include "Camera.h"
#include "Renderer.h"
#include "RendererShared.h"


// Time Objects can be time culled if
//   other == -1 || CModelInfo::GetModelInfo(other)->GetRwObject()
// i.e. we have to draw even at the wrong time if
//   other != -1 && CModelInfo::GetModelInfo(other)->GetRwObject() == nil

#define OTHERUNAVAILABLE (other != -1 && CModelInfo::GetModelInfo(other)->GetRwObject() == nil)
#define CANTIMECULL (!OTHERUNAVAILABLE)

static void
SetEntityGeometry(CEntity *ent, RpAtomic *a)
{
	if(ent->m_rwObject == nil)
		ent->CreateRwObject();
	assert(ent->m_rwObject);
	RpAtomic *rwobj = (RpAtomic*)ent->m_rwObject;
	// Make sure our atomic uses the right geometry and not
	// that of an atomic for another draw distance.
	if(RpAtomicGetGeometry(a) != RpAtomicGetGeometry(rwobj))
		RpAtomicSetGeometry(rwobj, RpAtomicGetGeometry(a), rpATOMICSAMEBOUNDINGSPHERE); // originally 5 (mistake?)
}

static bool
IsHiddenInFirstPerson(CEntity *ent)
{
	return TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_FORWARD ||
	       ent->GetModelIndex() == MI_RHINO ||
	       ent->GetModelIndex() == MI_COACH ||
	       TheCamera.m_bInATunnelAndABigVehicle;
}

static bool
IsInvisible(CEntity *ent)
{
	return ent->m_rwObject == nil || !ent->bIsVisible;
}

static void
PrepareDistanceAndDamage(float &dist, CSimpleModelInfo *mi, CEntity *ent)
{
	if(LOD_DISTANCE + STREAM_DISTANCE < dist && dist < mi->GetLargestLodDistance())
		dist = mi->GetLargestLodDistance();

	if(ent->IsObject() && ent->bRenderDamaged)
		mi->m_isDamaged = true;
}

static bool
IsPlayerVehicleInFirstPerson(CEntity *ent)
{
	return FindPlayerVehicle() == ent &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON;
}

static bool
IsTemporaryObject(CEntity *ent)
{
	return ent->IsObject() &&
		((CObject*)ent)->ObjectCreatedBy == TEMP_OBJECT;
}

static int32
SetupTemporaryObject(CEntity *ent)
{
	if(IsInvisible(ent))
		return VIS_INVISIBLE;
	return ent->GetIsOnScreen() ? VIS_VISIBLE : VIS_OFFSCREEN;
}

int32
CRenderer::SetupClumpVisibility(CEntity *ent)
{
	float dist;

	if(IsPlayerVehicleInFirstPerson(ent)){
		// Player's vehicle in first person mode
		if(IsHiddenInFirstPerson(ent)){
			ent->bNoBrightHeadLights = true;
		}else{
			m_pFirstPersonVehicle = (CVehicle*)ent;
			ent->bNoBrightHeadLights = false;
		}
		return VIS_OFFSCREEN;
	}
	// All sorts of Clumps
	if(IsInvisible(ent))
		return VIS_INVISIBLE;
	if(!ent->GetIsOnScreen())
		return VIS_OFFSCREEN;
	if(ent->bDrawLast){
		dist = (ent->GetPosition() - ms_vecCameraPosition).Magnitude();
		CVisibilityPlugins::InsertEntityIntoSortedList(ent, dist);
		ent->bDistanceFade = false;
		return VIS_INVISIBLE;
	}
	return VIS_VISIBLE;
}

static bool
IsDrawnLast(CSimpleModelInfo *mi, CEntity *ent)
{
	return mi->m_drawLast || ent->bDrawLast;
}

static bool
IsModelWorthRequesting(float dist, CSimpleModelInfo *mi, bool request)
{
	return dist - STREAM_DISTANCE < mi->GetLargestLodDistance() && request;
}

static void
ShowAtFullAlpha(CTimeModelInfo *ti, int32 other)
{
	if(CANTIMECULL)
		ti->m_alpha = 255;
}

static int32
SetupLoadedEntity(CEntity *ent, CSimpleModelInfo *mi, RpAtomic *a, float dist)
{
	mi->m_isDamaged = false;
	SetEntityGeometry(ent, a);
	mi->IncreaseAlpha();
	if(IsInvisible(ent))
		return VIS_INVISIBLE;

	if(!ent->GetIsOnScreen()){
		mi->m_alpha = 255;
		return VIS_OFFSCREEN;
	}

	if(mi->m_alpha != 255){
		CVisibilityPlugins::InsertEntityIntoSortedList(ent, dist);
		ent->bDistanceFade = true;
		return VIS_INVISIBLE;
	}

	if(IsDrawnLast(mi, ent)){
		CVisibilityPlugins::InsertEntityIntoSortedList(ent, dist);
		ent->bDistanceFade = false;
		return VIS_INVISIBLE;
	}
	return VIS_VISIBLE;
}

static int32
SetupFadingEntity(CEntity *ent, CSimpleModelInfo *mi, RpAtomic *a, float dist)
{
	SetEntityGeometry(ent, a);
	mi->IncreaseAlpha();
	if(IsInvisible(ent))
		return VIS_INVISIBLE;

	if(!ent->GetIsOnScreen()){
		mi->m_alpha = 255;
		return VIS_OFFSCREEN;
	}else{
		CVisibilityPlugins::InsertEntityIntoSortedList(ent, dist);
		ent->bDistanceFade = true;
		return VIS_OFFSCREEN;	// Why this?
	}
}

static int32
RequestModel(float dist, CSimpleModelInfo *mi, bool request)
{
	if(IsModelWorthRequesting(dist, mi, request))
		return VIS_STREAMME;
	return VIS_INVISIBLE;
}

static int32
SetupMissingEntity(CEntity *ent, CSimpleModelInfo *mi, float dist, bool request)
{
	// Object is not loaded, figure out what to do

	if(mi->m_noFade){
		mi->m_isDamaged = false;
		// request model
		return RequestModel(dist, mi, request);
	}

	// We might be fading

	RpAtomic *a = mi->GetAtomicFromDistance(dist - FADE_DISTANCE);
	mi->m_isDamaged = false;
	if(a == nil){
		// request model
		return RequestModel(dist - FADE_DISTANCE, mi, request);
	}

	return SetupFadingEntity(ent, mi, a, dist);
}

int32
CRenderer::SetupEntityVisibility(CEntity *ent)
{
	CSimpleModelInfo *mi = (CSimpleModelInfo*)CModelInfo::GetModelInfo(ent->m_modelIndex);
	CTimeModelInfo *ti;
	int32 other;
	float dist;

	bool request = true;
	if (mi->GetModelType() == MITYPE_TIME) {
 		ti = (CTimeModelInfo*)mi;
		other = ti->GetOtherTimeModel();
		if(CClock::GetIsTimeInRange(ti->GetTimeOn(), ti->GetTimeOff())){
			// don't fade in, or between time objects
			ShowAtFullAlpha(ti, other);
		}else{
			// Hide if possible
			if(CANTIMECULL)
				return VIS_INVISIBLE;
			// can't cull, so we'll try to draw this one, but don't request
			// it since what we really want is the other one.
			request = false;
		}
	}else{
		if (mi->GetModelType() != MITYPE_SIMPLE) {
			return SetupClumpVisibility(ent);
		}
		if(IsTemporaryObject(ent)){
			return SetupTemporaryObject(ent);
		}
	}

	// Simple ModelInfo

	dist = (ent->GetPosition() - ms_vecCameraPosition).Magnitude();

	// This can only happen with multi-atomic models (e.g. railtracks)
	// but why do we bump up the distance? can only be fading...
	PrepareDistanceAndDamage(dist, mi, ent);

	RpAtomic *a = mi->GetAtomicFromDistance(dist);
	if(a){
		return SetupLoadedEntity(ent, mi, a, dist);
	}

	return SetupMissingEntity(ent, mi, dist, request);
}

static bool
IsNonLODMissingOrVisible(CSimpleModelInfo *nonLOD)
{
	return nonLOD == nil ||
	       nonLOD->GetRwObject() && nonLOD->m_alpha == 255;
}

static void
FadeBigBuilding(CEntity *ent, CSimpleModelInfo *mi, float dist)
{
	// get faded atomic
	RpAtomic *a = mi->GetAtomicFromDistance(dist - FADE_DISTANCE);
	if(a == nil){
		ent->DeleteRwObject();
		return;
	}

	// Fade...
	SetEntityGeometry(ent, a);
	if (ent->IsVisible() && ent->GetIsOnScreenComplex())
		CVisibilityPlugins::InsertEntityIntoSortedList(ent, dist);
}

static bool
IsOtherTimeModelLoaded(CTimeModelInfo *ti)
{
	int32 other = ti->GetOtherTimeModel();
	return other != -1 && CModelInfo::GetModelInfo(other)->GetRwObject();
}

static bool
IsHiddenOrOffScreen(CEntity *ent)
{
	return !ent->IsVisible() || !ent->GetIsOnScreenComplex();
}

static int32
SetupLoadedBigBuilding(CEntity *ent, CSimpleModelInfo *mi, float dist)
{
	if (IsHiddenOrOffScreen(ent))
		return VIS_INVISIBLE;
	if(mi->m_drawLast){
		CVisibilityPlugins::InsertEntityIntoSortedList(ent, dist);
		ent->bDistanceFade = false;
		return VIS_INVISIBLE;
	}
	return VIS_VISIBLE;
}

static bool
IsNonLODDrawnInstead(CSimpleModelInfo *nonLOD)
{
	// No non-LOD or non-LOD is completely visible.
	if(IsNonLODMissingOrVisible(nonLOD))
		return true;

	// But if it is a time object, we'd rather draw the wrong
	// non-LOD than the right LOD.
	if (nonLOD->GetModelType() == MITYPE_TIME) {
		if(IsOtherTimeModelLoaded((CTimeModelInfo*)nonLOD))
			return true;
	}
	return false;
}

static int32
SetupBigBuildingModel(CEntity *ent, CSimpleModelInfo *mi, float dist)
{
	RpAtomic *a = mi->GetAtomicFromDistance(dist);
	if(a){
		SetEntityGeometry(ent, a);
		return SetupLoadedBigBuilding(ent, mi, dist);
	}

	if(mi->m_noFade){
		ent->DeleteRwObject();
		return VIS_INVISIBLE;
	}


	FadeBigBuilding(ent, mi, dist);
	return VIS_INVISIBLE;
}

static bool
IsHiddenBelowNearDistance(float dist, CSimpleModelInfo *mi, CSimpleModelInfo *nonLOD)
{
	return dist < mi->GetNearDistance() && dist < LOD_DISTANCE + STREAM_DISTANCE && IsNonLODDrawnInstead(nonLOD);
}

int32
CRenderer::SetupBigBuildingVisibility(CEntity *ent)
{
	CSimpleModelInfo *mi = (CSimpleModelInfo *)CModelInfo::GetModelInfo(ent->GetModelIndex());
	CTimeModelInfo *ti;
	int32 other;

	if (mi->GetModelType() == MITYPE_TIME) {
 		ti = (CTimeModelInfo*)mi;
		other = ti->GetOtherTimeModel();
		// Hide objects not in time range if possible
		if(CANTIMECULL)
			if(!CClock::GetIsTimeInRange(ti->GetTimeOn(), ti->GetTimeOff()))
				return VIS_INVISIBLE;
		// Draw like normal
	} else if (mi->GetModelType() == MITYPE_VEHICLE)
		return ent->IsVisible() ? VIS_VISIBLE : VIS_INVISIBLE;

	float dist = (ms_vecCameraPosition-ent->GetPosition()).Magnitude();
	CSimpleModelInfo *nonLOD = mi->GetRelatedModel();

	// Find out whether to draw below near distance.
	// This is only the case if there is a non-LOD which is either not
	// loaded or not completely faded in yet.
	if(IsHiddenBelowNearDistance(dist, mi, nonLOD))
		return VIS_INVISIBLE;

	return SetupBigBuildingModel(ent, mi, dist);
}
