#include "common.h"

#include "SpecialFX.h"
#include "Timer.h"
#include "TxdStore.h"
#include "FileMgr.h"
#include "FileLoader.h"
#include "Lights.h"
#include "VisibilityPlugins.h"
#include "World.h"
#include "main.h"

RpAtomic *
MarkerAtomicCB(RpAtomic *atomic, void *data)
{
	*(RpAtomic**)data = atomic;
	return atomic;
}

bool
C3dMarker::AddMarker(uint32 identifier, uint16 type, float fSize, const CMarkerLook &look)
{
	m_nIdentifier = identifier;

	m_Matrix.SetUnity();

	RpAtomic *origAtomic;
	origAtomic = nil;
	RpClumpForAllAtomics(C3dMarkers::m_pRpClumpArray[type], MarkerAtomicCB, &origAtomic);

	RpAtomic *atomic = RpAtomicClone(origAtomic);
	RwFrame *frame = RwFrameCreate();
	RpAtomicSetFrame(atomic, frame);
	CVisibilityPlugins::SetAtomicRenderCallback(atomic, nil);
	
	RpGeometry *geometry = RpAtomicGetGeometry(atomic);
	RpGeometrySetFlags(geometry, RpGeometryGetFlags(geometry) | rpGEOMETRYMODULATEMATERIALCOLOR);

	m_pAtomic = atomic;
	m_Matrix.Attach(RwFrameGetMatrix(RpAtomicGetFrame(m_pAtomic)));
	m_pMaterial = RpGeometryGetMaterial(geometry, 0);
	m_fSize = fSize;
	m_fStdSize = m_fSize;
	m_Color.red = look.r;
	m_Color.green = look.g;
	m_Color.blue = look.b;
	m_Color.alpha = look.a;
	m_nPulsePeriod = look.pulsePeriod;
	m_fPulseFraction = look.pulseFraction;
	m_nRotateRate = look.rotateRate;
	m_nStartTime = CTimer::GetTimeInMilliseconds();
	m_nType = type;
	return m_pAtomic != nil;
}

void
C3dMarker::DeleteMarkerObject()
{
	RwFrame *frame;

	m_nIdentifier = 0;
	m_nStartTime = 0;
	m_bIsUsed = false;
	m_nType = MARKERTYPE_INVALID;

	frame = RpAtomicGetFrame(m_pAtomic);
	RpAtomicDestroy(m_pAtomic);
	RwFrameDestroy(frame);
	m_pAtomic = nil;
}

void
C3dMarker::Render()
{
	if (m_pAtomic == nil) return;

	RpMaterialSetColor(m_pMaterial, &m_Color);

	m_Matrix.UpdateRW();

	CMatrix matrix;
	matrix.Attach(m_Matrix.m_attachment);
	matrix.Scale(m_fSize);
	matrix.UpdateRW();

	RwFrameUpdateObjects(RpAtomicGetFrame(m_pAtomic));
	SetBrightMarkerColours(m_fBrightness);
	if (m_nType != MARKERTYPE_ARROW)
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RpAtomicRender(m_pAtomic);
	if (m_nType != MARKERTYPE_ARROW)
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	ReSetAmbientAndDirectionalColours();
}

void
C3dMarkers::Init()
{
	for (int i = 0; i < NUM3DMARKERS; i++) {
		m_aMarkerArray[i].m_pAtomic = nil;
		m_aMarkerArray[i].m_nType = MARKERTYPE_INVALID;
		m_aMarkerArray[i].m_bIsUsed = false;
		m_aMarkerArray[i].m_nIdentifier = 0;
		m_aMarkerArray[i].m_Color.red = 255;
		m_aMarkerArray[i].m_Color.green = 255;
		m_aMarkerArray[i].m_Color.blue = 255;
		m_aMarkerArray[i].m_Color.alpha = 255;
		m_aMarkerArray[i].m_nPulsePeriod = 1024;
		m_aMarkerArray[i].m_nRotateRate = 5;
		m_aMarkerArray[i].m_nStartTime = 0;
		m_aMarkerArray[i].m_fPulseFraction = 0.25f;
		m_aMarkerArray[i].m_fStdSize = 1.0f;
		m_aMarkerArray[i].m_fSize = 1.0f;
		m_aMarkerArray[i].m_fBrightness = 1.0f;
		m_aMarkerArray[i].m_fCameraRange = 0.0f;
	}
	NumActiveMarkers = 0;
	int txdSlot = CTxdStore::FindTxdSlot("particle");
	CTxdStore::PushCurrentTxd();
	CTxdStore::SetCurrentTxd(txdSlot);
	CFileMgr::ChangeDir("\\");
	m_pRpClumpArray[MARKERTYPE_ARROW] = CFileLoader::LoadAtomicFile2Return("models/generic/arrow.dff");
	m_pRpClumpArray[MARKERTYPE_CYLINDER] = CFileLoader::LoadAtomicFile2Return("models/generic/zonecylb.dff");
	CTxdStore::PopCurrentTxd();
}

static void
DestroyMarkerClumps(RpClump **clumps)
{
	for (int i = 0; i < NUMMARKERTYPES; i++) {
		if (clumps[i] != nil)
			RpClumpDestroy(clumps[i]);
	}
}

void
C3dMarkers::Shutdown()
{
	for (int i = 0; i < NUM3DMARKERS; i++) {
		if (m_aMarkerArray[i].m_pAtomic != nil)
			m_aMarkerArray[i].DeleteMarkerObject();
	}

	DestroyMarkerClumps(m_pRpClumpArray);
}

void
C3dMarkers::Render()
{
	NumActiveMarkers = 0;
	ActivateDirectional();
	for (int i = 0; i < NUM3DMARKERS; i++) {
		if (m_aMarkerArray[i].m_bIsUsed) {
			if (m_aMarkerArray[i].m_fCameraRange < 120.0f)
				m_aMarkerArray[i].Render();
			NumActiveMarkers++;
			m_aMarkerArray[i].m_bIsUsed = false;
		} else if (m_aMarkerArray[i].m_pAtomic != nil) {
			m_aMarkerArray[i].DeleteMarkerObject();
		}
	}
}

static void
SetArrowSize(float dist, C3dMarker *pMarker, float size)
{
	if (dist < 25.0f) {
		if (dist > 5.0f)
			pMarker->m_fStdSize = size - (25.0f - dist) * (0.3f * size) / 20.0f;
		else
			pMarker->m_fStdSize = size - 0.3f * size;
	} else {
		pMarker->m_fStdSize = size;
	}
}

struct CMarkerExtent
{
	float dist;
	float size;
};

static void
SetMarkerSizeAndAlpha(C3dMarker *pMarker, uint16 type, const CMarkerExtent &extent, uint8 a)
{
	if (type == MARKERTYPE_ARROW) {
		SetArrowSize(extent.dist, pMarker, extent.size);
	} else if (type == MARKERTYPE_CYLINDER) {
		if (extent.dist < extent.size + 12.0f) {
			if (extent.dist > extent.size + 1.0f)
				pMarker->m_Color.alpha = (1.0f - (extent.size + 12.0f - extent.dist) * 0.7f / 11.0f) * (float)a;
			else
				pMarker->m_Color.alpha = (float)a * 0.3f;
		} else {
			pMarker->m_Color.alpha = a;
		}
	}
}

static bool
IsReplaceableArrow(const C3dMarker &marker, float dist, const C3dMarker *pMarker)
{
	return dist < marker.m_fCameraRange && marker.m_nType == MARKERTYPE_ARROW && (pMarker == nil || marker.m_fCameraRange > pMarker->m_fCameraRange);
}

static C3dMarker*
FindMarkerByIdentifier(uint32 identifier)
{
	C3dMarker *pMarker = nil;

	for (int i = 0; i < NUM3DMARKERS; i++) {
		if (!C3dMarkers::m_aMarkerArray[i].m_bIsUsed && C3dMarkers::m_aMarkerArray[i].m_nIdentifier == identifier) {
			pMarker = &C3dMarkers::m_aMarkerArray[i];
			break;
		}
	}
	return pMarker;
}

static void
SetPulsingAlpha(C3dMarker *pMarker, uint8 a, float someSin)
{
	if (someSin > 0.0f)
		pMarker->m_Color.alpha = (float)a * 0.7f * someSin + a;
	else
		pMarker->m_Color.alpha = (float)a * 0.4f * someSin + a;
}

static void
PutOnGround(CVector &pos, float size)
{
	float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, nil);
	if (z != 0.0f)
		pos.z = z - 0.05f * size;
}

static bool
IsMarkerOf(const C3dMarker *pMarker, uint32 identifier, uint16 type)
{
	return pMarker->m_nIdentifier == identifier && pMarker->m_nType == type;
}

static bool
StandsOnGround(uint16 type)
{
	return type == MARKERTYPE_CYLINDER || type == MARKERTYPE_0 || type == MARKERTYPE_2;
}

static void
FindOrTakeFreeMarker(C3dMarker *&pMarker, uint32 identifier)
{
	pMarker = FindMarkerByIdentifier(identifier);

	if (pMarker == nil) {
		for (int i = 0; i < NUM3DMARKERS; i++) {
			if (C3dMarkers::m_aMarkerArray[i].m_nType == MARKERTYPE_INVALID) {
				pMarker = &C3dMarkers::m_aMarkerArray[i];
				break;
			}
		}
	}
}

static void
TakeReplaceableArrow(C3dMarker *&pMarker, uint16 type, float dist)
{
	if (pMarker == nil && type == MARKERTYPE_ARROW) {
		for (int i = 0; i < NUM3DMARKERS; i++) {
			if (IsReplaceableArrow(C3dMarkers::m_aMarkerArray[i], dist, pMarker)) {
				pMarker = &C3dMarkers::m_aMarkerArray[i];
				break;
			}
		}

		if (pMarker != nil)
			pMarker->m_nType = MARKERTYPE_INVALID;
	}
}

struct CMarkerMotion
{
	float pulseFraction;
	uint16 type;
};

static void
AnimateMarker(C3dMarker *pMarker, const CMarkerMotion &motion, CVector &pos, uint8 a)
{
	float someSin = Sin(TWOPI * (float)((pMarker->m_nPulsePeriod - 1) & (CTimer::GetTimeInMilliseconds() - pMarker->m_nStartTime)) / (float)pMarker->m_nPulsePeriod);
	pMarker->m_fSize = pMarker->m_fStdSize - motion.pulseFraction * pMarker->m_fStdSize * someSin;

	if (motion.type == MARKERTYPE_ARROW) {
		pos.z += 0.25f * pMarker->m_fStdSize * someSin;
	} else if (motion.type == MARKERTYPE_0) {
		SetPulsingAlpha(pMarker, a, someSin);
	}
	if (pMarker->m_nRotateRate) {
		CVector pos = pMarker->m_Matrix.GetPosition();
		pMarker->m_Matrix.RotateZ(DEGTORAD(pMarker->m_nRotateRate * CTimer::GetTimeStep()));
		pMarker->m_Matrix.GetPosition() = pos;
	}
	if (motion.type == MARKERTYPE_ARROW)
		pMarker->m_Matrix.GetPosition() = pos;
}

C3dMarker *
C3dMarkers::PlaceMarker(const CMarkerName &name, CVector &pos, float size, const CMarkerLook &look)
{
	C3dMarker *pMarker;

	float dist = Sqrt((pos.x - FindPlayerCentreOfWorld(0).x) * (pos.x - FindPlayerCentreOfWorld(0).x) + (pos.y - FindPlayerCentreOfWorld(0).y) * (pos.y - FindPlayerCentreOfWorld(0).y));

	if (name.type != MARKERTYPE_ARROW && name.type != MARKERTYPE_CYLINDER) return nil;

	FindOrTakeFreeMarker(pMarker, name.identifier);

	TakeReplaceableArrow(pMarker, name.type, dist);

	if (pMarker == nil) return pMarker;

	pMarker->m_fCameraRange = dist;
	if (IsMarkerOf(pMarker, name.identifier, name.type)) {
		SetMarkerSizeAndAlpha(pMarker, name.type, { dist, size }, look.a);
		AnimateMarker(pMarker, { look.pulseFraction, name.type }, pos, look.a);
		pMarker->m_bIsUsed = true;
		return pMarker;
	}

	if (pMarker->m_nIdentifier != 0)
		pMarker->DeleteMarkerObject();

	pMarker->AddMarker(name.identifier, name.type, size, { look.r, look.g, look.b, look.a, look.pulsePeriod, look.pulseFraction, look.rotateRate });
	if (StandsOnGround(name.type)) {
		PutOnGround(pos, size);
	}
	pMarker->m_Matrix.SetTranslate(pos.x, pos.y, pos.z);
	if (name.type == MARKERTYPE_2) {
		pMarker->m_Matrix.RotateX(PI);
		pMarker->m_Matrix.GetPosition() = pos;
	}
	pMarker->m_Matrix.UpdateRW();
	SetMarkerSizeAndAlpha(pMarker, name.type, { dist, size }, look.a);
	pMarker->m_bIsUsed = true;
	return pMarker;
}

void
C3dMarkers::PlaceMarkerSet(const CMarkerName &name, CVector &pos, float size, const CMarkerLook &look)
{
	PlaceMarker(CMarkerName(name.identifier, name.type), pos, size, { look.r, look.g, look.b, look.a, look.pulsePeriod, look.pulseFraction, 1 });
	PlaceMarker(CMarkerName(name.identifier, name.type), pos, size * 0.93f, { look.r, look.g, look.b, look.a, look.pulsePeriod, look.pulseFraction, 2 });
	PlaceMarker(CMarkerName(name.identifier, name.type), pos, size * 0.86f, { look.r, look.g, look.b, look.a, look.pulsePeriod, look.pulseFraction, -1 });
}

void
C3dMarkers::Update()
{
}
