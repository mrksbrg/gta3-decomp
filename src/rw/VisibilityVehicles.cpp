#include "common.h"

#include "RwHelper.h"
#include "templates.h"
#include "main.h"
#include "Entity.h"
#include "ModelInfo.h"
#include "Lights.h"
#include "Renderer.h"
#include "Camera.h"
#include "VisibilityPlugins.h"
#include "World.h"
#include "custompipes.h"
#include "MemoryHeap.h"

#ifdef GTA_PS2
extern RpAtomic* PreInstanceRenderCB(RpAtomic *atomic);
#else
extern RpAtomic* DefaultRenderCB_pushid(RpAtomic *atomic);
#endif

#ifdef GTA_PS2	// maybe something else?

#define RENDERCALLBACK PreInstanceRenderCB
#else
#define RENDERCALLBACK DefaultRenderCB_pushid
#endif

// can't increase this yet unfortunately...
// probably have to fix fading for this so material alpha isn't overwritten
#if GTA_VERSION <= GTA3_PS2_160
#define VEHICLE_LODDIST_MULTIPLIER (1.0f)
#else
#define VEHICLE_LODDIST_MULTIPLIER (TheCamera.GenerationDistMultiplier)
#endif

RpAtomic*
CVisibilityPlugins::RenderWheelAtomicCB(RpAtomic *atomic)
{
	RpAtomic *lodatm;
	RwMatrix *m;
	RwV3d view;
	float len;
	CSimpleModelInfo *mi;

	mi = GetAtomicModelInfo(atomic);
	m = RwFrameGetLTM(RpAtomicGetFrame(atomic));
	RwV3dSub(&view, RwMatrixGetPos(m), ms_pCameraPosn);
	len = RwV3dLength(&view);
#ifdef FIX_BUGS
	// from VC
	lodatm = mi->GetAtomicFromDistance(len * TheCamera.LODDistMultiplier / VEHICLE_LODDIST_MULTIPLIER);
#else
	lodatm = mi->GetAtomicFromDistance(len);
#endif
	if(lodatm){
		if(RpAtomicGetGeometry(lodatm) != RpAtomicGetGeometry(atomic))
			RpAtomicSetGeometry(atomic, RpAtomicGetGeometry(lodatm), rpATOMICSAMEBOUNDINGSPHERE);
		RENDERCALLBACK(atomic);
	}
	return atomic;
}

static bool
IsFacingAway(float dot, float distsq, uint32 flags)
{
	return dot > 0.0f && ((flags & ATOMIC_FLAG_ANGLECULL) || 0.1f*distsq < dot*dot);
}

static RpAtomic*
RenderUnlessFacingAway(RpAtomic *atomic, float lodDist)
{
	RwFrame *clumpframe;
	float distsq, dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	distsq = CVisibilityPlugins::GetDistanceSquaredFromCamera(clumpframe);
	if(distsq < lodDist){
		flags = CVisibilityPlugins::GetAtomicId(atomic);
		if(distsq > CVisibilityPlugins::ms_cullCompsDist && (flags & ATOMIC_FLAG_NOCULL) == 0){
			dot = CVisibilityPlugins::GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
				RwFrameGetLTM(clumpframe), flags);
			if(IsFacingAway(dot, distsq, flags))
				return atomic;
		}
		RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
CVisibilityPlugins::RenderVehicleHiDetailCB(RpAtomic *atomic)
{
	return RenderUnlessFacingAway(atomic, ms_vehicleLod0Dist);
}

static void
SortOrRender(RpAtomic *atomic, float dist)
{
	if(!CVisibilityPlugins::InsertAtomicIntoSortedList(atomic, dist))
		RENDERCALLBACK(atomic);
}

RpAtomic*
CVisibilityPlugins::RenderVehicleHiDetailAlphaCB(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float distsq, dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	distsq = GetDistanceSquaredFromCamera(clumpframe);
	if(distsq < ms_vehicleLod0Dist){
		flags = GetAtomicId(atomic);
		dot = GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
			RwFrameGetLTM(clumpframe), flags);
		if(distsq > ms_cullCompsDist && (flags & ATOMIC_FLAG_NOCULL) == 0)
			if(IsFacingAway(dot, distsq, flags))
				return atomic;

		if(flags & ATOMIC_FLAG_DRAWLAST)
			SortOrRender(atomic, distsq - 0.0001f);	// sort before clump
		else
			SortOrRender(atomic, distsq + dot);
	}
	return atomic;
}

static void
RenderUnlessBehind(RpAtomic *atomic, RwFrame *clumpframe, float distsq)
{
	uint32 flags = CVisibilityPlugins::GetAtomicId(atomic);
	if(distsq > CVisibilityPlugins::ms_cullCompsDist && (flags & ATOMIC_FLAG_NOCULL) == 0){
		float dot = CVisibilityPlugins::GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
			RwFrameGetLTM(clumpframe), flags);
		if(dot > 0.0f)
			return;
	}
	RENDERCALLBACK(atomic);
}

RpAtomic*
CVisibilityPlugins::RenderVehicleHiDetailCB_BigVehicle(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float distsq;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	distsq = GetDistanceSquaredFromCamera(clumpframe);
	if(distsq < ms_bigVehicleLod0Dist){
		RenderUnlessBehind(atomic, clumpframe, distsq);
	}
	return atomic;
}

static void
SortUnlessBehind(RpAtomic *atomic, RwFrame *clumpframe, float distsq)
{
	float dot;
	uint32 flags;

	flags = CVisibilityPlugins::GetAtomicId(atomic);
	dot = CVisibilityPlugins::GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
		RwFrameGetLTM(clumpframe), flags);
	if(dot > 0.0f)
		if(distsq > CVisibilityPlugins::ms_cullCompsDist && (flags & ATOMIC_FLAG_NOCULL) == 0)
			return;

	if(!CVisibilityPlugins::InsertAtomicIntoSortedList(atomic, distsq + dot))
		RENDERCALLBACK(atomic);
}

RpAtomic*
CVisibilityPlugins::RenderVehicleHiDetailAlphaCB_BigVehicle(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float distsq;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	distsq = GetDistanceSquaredFromCamera(clumpframe);
	if(distsq < ms_bigVehicleLod0Dist){
		SortUnlessBehind(atomic, clumpframe, distsq);
	}
	return atomic;
}

static float
GetClumpDistanceSquared(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float distsq;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	distsq = CVisibilityPlugins::GetDistanceSquaredFromCamera(clumpframe);
	return distsq;
}

RpAtomic*
CVisibilityPlugins::RenderVehicleHiDetailCB_Boat(RpAtomic *atomic)
{
	float distsq = GetClumpDistanceSquared(atomic);
	if(distsq < ms_bigVehicleLod1Dist)
		RENDERCALLBACK(atomic);
	return atomic;
}

RpAtomic*
CVisibilityPlugins::RenderVehicleLowDetailCB_BigVehicle(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float distsq, dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	distsq = GetDistanceSquaredFromCamera(clumpframe);
	if(distsq >= ms_bigVehicleLod0Dist &&
	   distsq < ms_bigVehicleLod1Dist){
		flags = GetAtomicId(atomic);
		if(distsq > ms_cullCompsDist && (flags & ATOMIC_FLAG_NOCULL) == 0){
			dot = GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
				RwFrameGetLTM(clumpframe), flags);
			if(dot > 0.0f)
				return atomic;
		}
		RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
CVisibilityPlugins::RenderVehicleLowDetailAlphaCB_BigVehicle(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float distsq, dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	distsq = GetDistanceSquaredFromCamera(clumpframe);
	if(distsq >= ms_bigVehicleLod0Dist &&
	   distsq < ms_bigVehicleLod1Dist){
		flags = GetAtomicId(atomic);
		dot = GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
			RwFrameGetLTM(clumpframe), flags);
		if(dot > 0.0f)
			if(distsq > ms_cullCompsDist && (flags & ATOMIC_FLAG_NOCULL) == 0)
				return atomic;

		if(!InsertAtomicIntoSortedList(atomic, distsq + dot))
			RENDERCALLBACK(atomic);
	}
	return atomic;
}

static void
RenderByClumpAlpha(RpAtomic *atomic, RpClump *clump)
{
	int32 alpha = CVisibilityPlugins::GetClumpAlpha(clump);
	if(alpha == 255)
		RENDERCALLBACK(atomic);
	else
		CVisibilityPlugins::RenderAlphaAtomic(atomic, alpha);
}

RpAtomic*
CVisibilityPlugins::RenderVehicleReallyLowDetailCB(RpAtomic *atomic)
{
	RpClump *clump;
	float dist;

	clump = RpAtomicGetClump(atomic);
	dist = GetDistanceSquaredFromCamera(RpClumpGetFrame(clump));
	if(dist >= ms_vehicleLod0Dist){
		RenderByClumpAlpha(atomic, clump);
	}
	return atomic;

}

RpAtomic*
CVisibilityPlugins::RenderVehicleReallyLowDetailCB_BigVehicle(RpAtomic *atomic)
{
	float distsq = GetClumpDistanceSquared(atomic);
	if(distsq >= ms_bigVehicleLod1Dist)
		RENDERCALLBACK(atomic);
	return atomic;
}

RpAtomic*
CVisibilityPlugins::RenderTrainHiDetailCB(RpAtomic *atomic)
{
	return RenderUnlessFacingAway(atomic, ms_bigVehicleLod1Dist);
}

RpAtomic*
CVisibilityPlugins::RenderTrainHiDetailAlphaCB(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float distsq, dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	distsq = GetDistanceSquaredFromCamera(clumpframe);
	if(distsq < ms_bigVehicleLod1Dist){
		flags = GetAtomicId(atomic);
		dot = GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
			RwFrameGetLTM(clumpframe), flags);
		if(distsq > ms_cullCompsDist && (flags & ATOMIC_FLAG_NOCULL) == 0)
			if(IsFacingAway(dot, distsq, flags))
				return atomic;

		if(flags & ATOMIC_FLAG_DRAWLAST)
			SortOrRender(atomic, distsq);
		else
			SortOrRender(atomic, distsq + dot);
	}
	return atomic;
}

bool
CVisibilityPlugins::VehicleVisibilityCB(RpClump *clump)
{
	RwFrame *frame = RpClumpGetFrame(clump);
	if (ms_vehicleLod1Dist < GetDistanceSquaredFromCamera(frame))
		return false;
	return FrustumSphereCB(clump);
}

bool
CVisibilityPlugins::VehicleVisibilityCB_BigVehicle(RpClump *clump)
{
	return FrustumSphereCB(clump);
}
