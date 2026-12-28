#include "common.h"

#include "main.h"
#include "Pools.h"
#include "Particle.h"
#include "RpAnimBlend.h"
#include "Bones.h"
#include "Ped.h"
#include "AnimBlendAssociation.h"
#include "Fire.h"
#include "DMAudio.h"
#include "General.h"
#include "VisibilityPlugins.h"
#include "HandlingMgr.h"
#include "Replay.h"
#include "Radar.h"
#include "PedPlacement.h"
#include "Shadows.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "Population.h"
#include "Pad.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "CopPed.h"
#include "Script.h"
#include "CarCtrl.h"
#include "Garages.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "ParticleObject.h"
#include "Floater.h"
#include "Range2D.h"
#include "Wanted.h"
#include "SaveBuf.h"

#ifdef PED_SKIN
static void
HideLostHead(CPed *ped)
{
	if(ped->bBodyPartJustCameOff && ped->m_bodyPartBleeding == PED_HEAD){
		// scale head to 0 if shot off
		RpHAnimHierarchy *hier = GetAnimHierarchyFromSkinClump(ped->GetClump());
		int32 idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_HEAD));
		RwMatrix *head = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwV3d zero = { 0.0f, 0.0f, 0.0f };
		RwMatrixScale(head, &zero, rwCOMBINEPRECONCAT);
	}
}
#endif

static void
SetBloodDirection(CPed *ped, CVector &bloodDir)
{
	switch (ped->m_bodyPartBleeding) {
		case PED_HEAD:
			bloodDir = 0.1f * ped->GetUp();
			break;
		case PED_UPPERARML:
			bloodDir = 0.04f * ped->GetUp() - 0.04f * ped->GetRight();
			break;
		case PED_UPPERARMR:
			bloodDir = 0.04f * ped->GetUp() - 0.04f * ped->GetRight();
			break;
		case PED_UPPERLEGL:
			bloodDir = 0.04f * ped->GetUp() + 0.05f * ped->GetForward();
			break;
		case PED_UPPERLEGR:
			bloodDir = 0.04f * ped->GetUp() + 0.05f * ped->GetForward();
			break;
		default:
			bloodDir = CVector(0.0f, 0.0f, 0.0f);
			break;
	}
}

static void
SprayBlood(CPed *ped)
{
	CVector bloodDir(0.0f, 0.0f, 0.0f);
	CVector bloodPos(0.0f, 0.0f, 0.0f);

	ped->TransformToNode(bloodPos, ped->m_bodyPartBleeding);

	SetBloodDirection(ped, bloodDir);

	for(int i = 0; i < 4; i++)
		CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, bloodDir, nil, 0.0f, 0, 0, 0, 0);
}

static bool
IsBleedingFromLostPart(CPed *ped)
{
	return ped->bBodyPartJustCameOff && ped->bIsPedDieAnimPlaying && ped->m_bodyPartBleeding != -1 && (CTimer::GetFrameCounter() & 7) > 3;
}

static bool
IsAlmostStandingStill(const CVector &speed)
{
	return Abs(speed.x) <= 0.05f && Abs(speed.y) <= 0.05f;
}

static bool
IsStandingWithoutFighting(CPed *ped)
{
	return !ped->OnGround() && ped->m_nPedState != PED_ATTACK && ped->m_nPedState != PED_FIGHT;
}

static void
CheckRainSplashUp(CPed *ped, const CVector &speed, bool &doSplashUp)
{
	if (IsAlmostStandingStill(speed)) {
		if (IsStandingWithoutFighting(ped)) {
			if (!ped->IsPedHeadAbovePos(0.3f) || RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_IDLE_TIRED)) {
				doSplashUp = false;
			}
		} else
			doSplashUp = false;
	} else
		doSplashUp = false;
}

static void
SplashRainOnSphere(CPed *ped, CColModel *ourCol, CColSphere *sphere, int i)
{
	CVector splashPos;
	switch (sphere->piece) {
		case PEDPIECE_LEFTARM:
		case PEDPIECE_RIGHTARM:
		case PEDPIECE_HEAD:
			splashPos = ped->GetMatrix() * ourCol->spheres[i].center;
			splashPos.z += 0.7f * sphere->radius;
			splashPos.x += CGeneral::GetRandomNumberInRange(-0.15f, 0.15f);
			splashPos.y += CGeneral::GetRandomNumberInRange(-0.15f, 0.15f);
			CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, splashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, CGeneral::GetRandomNumber() & 1, 0);
			break;
		default:
			break;
	}
}

static void
SplashRain(CPed *ped)
{
	bool doSplashUp = true;
	CColModel *ourCol = CModelInfo::GetColModel(ped->GetModelIndex());
	CVector speed = FindPlayerSpeed();

	CheckRainSplashUp(ped, speed, doSplashUp);

	if (doSplashUp && ourCol->numSpheres > 0) {
		for(int i = 0; i < ourCol->numSpheres; i++) {
			CColSphere *sphere = &ourCol->spheres[i];
			SplashRainOnSphere(ped, ourCol, sphere, i);
		}
	}
}

static bool
IsInRainNearCamera(CPed *ped)
{
	return CWeather::Rain > 0.3f && TheCamera.SoundDistUp > 15.0f &&
		(TheCamera.GetPosition() - ped->GetPosition()).Magnitude() < 25.0f;
}

void
CPed::PreRender(void)
{
	CShadows::StoreShadowForPed(this,
		{ CTimeCycle::m_fShadowDisplacementX[CTimeCycle::m_CurrentStoredValue], CTimeCycle::m_fShadowDisplacementY[CTimeCycle::m_CurrentStoredValue] },
		{ CTimeCycle::m_fShadowFrontX[CTimeCycle::m_CurrentStoredValue], CTimeCycle::m_fShadowFrontY[CTimeCycle::m_CurrentStoredValue],
		CTimeCycle::m_fShadowSideX[CTimeCycle::m_CurrentStoredValue], CTimeCycle::m_fShadowSideY[CTimeCycle::m_CurrentStoredValue] });

#ifdef PED_SKIN
	if(IsClumpSkinned(GetClump())){
		UpdateRpHAnim();

		HideLostHead(this);
	}
#endif

	if (IsBleedingFromLostPart(this)) {
		SprayBlood(this);
	}
	if (IsInRainNearCamera(this))
		SplashRain(this);
}

static bool
IsSittingInVehicle(CPed *ped)
{
	return ped->bInVehicle && ped->m_nPedState != PED_EXIT_CAR && ped->m_nPedState != PED_DRAG_FROM_CAR;
}

void
CPed::Render(void)
{
	if (IsSittingInVehicle(this)) {
		if (!bRenderPedInCar)
			return;

		float camDistSq = (TheCamera.GetPosition() - GetPosition()).MagnitudeSqr();
		if (camDistSq > SQR(25.0f * TheCamera.LODDistMultiplier))
			return;
	}

	CEntity::Render();

#ifdef PED_SKIN
	if(IsClumpSkinned(GetClump())){
		renderLimb(PED_HEAD);
		renderLimb(PED_HANDL);
		renderLimb(PED_HANDR);
	}
	if(m_pWeaponModel && IsClumpSkinned(GetClump())){
		RpHAnimHierarchy *hier = GetAnimHierarchyFromSkinClump(GetClump());
		int idx = RpHAnimIDGetIndex(hier, m_pFrames[PED_HANDR]->nodeID);
		RwMatrix *mat = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwFrame *frame = RpAtomicGetFrame(m_pWeaponModel);
		*RwFrameGetMatrix(frame) = *mat;
		RwFrameUpdateObjects(frame);
		RpAtomicRender(m_pWeaponModel);
	}
#endif
}

#ifdef PED_SKIN
static RpMaterial*
SetLimbAlphaCB(RpMaterial *material, void *data)
{
	((RwRGBA*)RpMaterialGetColor(material))->alpha = *(uint8*)data;
	return material;
}

void
CPed::renderLimb(int node)
{
	RpHAnimHierarchy *hier = GetAnimHierarchyFromSkinClump(GetClump());
	int idx = RpHAnimIDGetIndex(hier, m_pFrames[node]->nodeID);
	RwMatrix *mat = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
	CPedModelInfo *mi = (CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	RpAtomic *atomic;
	switch(node){
	case PED_HEAD:
		atomic = mi->getHead();
		break;
	case PED_HANDL:
		atomic = mi->getLeftHand();
		break;
	case PED_HANDR:
		atomic = mi->getRightHand();
		break;
	default:
		return;
	}
	if(atomic == nil)
		return;

	RwFrame *frame = RpAtomicGetFrame(atomic);
	*RwFrameGetMatrix(frame) = *mat;
	RwFrameUpdateObjects(frame);
	int alpha = CVisibilityPlugins::GetClumpAlpha(GetClump());
	RpGeometryForAllMaterials(RpAtomicGetGeometry(atomic), SetLimbAlphaCB, &alpha);
	RpAtomicRender(atomic);
}
#endif
