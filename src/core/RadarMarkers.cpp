#if (!defined(GTA_PS2_STUFF) && defined(RWLIBS)) || defined(__MWERKS__)
#define WITHD3D
#endif
#include "config.h"
#include "common.h"

#include "RwHelper.h"
#include "Radar.h"
#include "Camera.h"
#include "Hud.h"
#include "World.h"
#include "Frontend.h"
#include "General.h"
#include "Vehicle.h"
#include "Pools.h"
#include "Script.h"
#include "TxdStore.h"
#include "World.h"
#include "SaveBuf.h"
#include "Streaming.h"
#include "SpecialFX.h"

static void
PlaceCarMarker(int i)
{
	CEntity *entity = CPools::GetVehiclePool()->GetAt(CRadar::ms_RadarTrace[i].m_nEntityHandle);
	if (CRadar::ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH || CRadar::ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
		CVector pos = entity->GetPosition();
		pos.z += 1.2f * CModelInfo::GetColModel(entity->GetModelIndex())->boundingBox.max.z + 2.5f;
		C3dMarkers::PlaceMarker(CMarkerName(i | (CRadar::ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW), pos, 2.5f, { 0, 128, 255, 255, 1024, 0.2f, 5 });
	}
}

static void
PlacePedMarker(int i)
{
	CEntity *entity = CPools::GetPedPool()->GetAt(CRadar::ms_RadarTrace[i].m_nEntityHandle);
	if (entity != nil) {
		if (((CPed*)entity)->InVehicle())
			entity = ((CPed * )entity)->m_pMyVehicle;
	}
	if (CRadar::ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH || CRadar::ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
		CVector pos = entity->GetPosition();
		pos.z += 3.0f;
		C3dMarkers::PlaceMarker(CMarkerName(i | (CRadar::ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW), pos, 1.5f, { 0, 128, 255, 255, 1024, 0.2f, 5 });
	}
}

static void
PlaceObjectMarker(int i)
{
	CEntity *entity = CPools::GetObjectPool()->GetAt(CRadar::ms_RadarTrace[i].m_nEntityHandle);
	if (CRadar::ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH || CRadar::ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
		CVector pos = entity->GetPosition();
		pos.z += CModelInfo::GetColModel(entity->GetModelIndex())->boundingBox.max.z + 1.0f + 1.0f;
		C3dMarkers::PlaceMarker(CMarkerName(i | (CRadar::ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW), pos, 1.0f, { 0, 128, 255, 255, 1024, 0.2f, 5 });
	}
}

static void
PlaceContactPointMarker(int i)
{
	if (!CTheScripts::IsPlayerOnAMission()) {
		if (CRadar::ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH || CRadar::ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY)
			C3dMarkers::PlaceMarkerSet(CMarkerName(i | (CRadar::ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_CYLINDER), CRadar::ms_RadarTrace[i].m_vecPos, 2.0f, { 0, 128, 255, 128, 2048, 0.2f, 0 });
	}
}

void CRadar::Draw3dMarkers()
{
	for (int i = 0; i < NUMRADARBLIPS; i++) {
		if (ms_RadarTrace[i].m_bInUse) {
			switch (ms_RadarTrace[i].m_eBlipType) {
			case BLIP_CAR:
			{
				PlaceCarMarker(i);
				break;
			}
			case BLIP_CHAR:
			{
				PlacePedMarker(i);
				break;
			}
			case BLIP_OBJECT:
			{
				PlaceObjectMarker(i);
				break;
			}
			case BLIP_COORD:
				break;
			case BLIP_CONTACT_POINT:
				PlaceContactPointMarker(i);
				break;
			}
		}
	}
}
