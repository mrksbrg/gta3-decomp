#include "common.h"
#include "Radar.h"
#include "Camera.h"
#include "Hud.h"
#include "World.h"
#include "Frontend.h"
#include "Pools.h"
#include "Script.h"

// defined in Radar.cpp
extern CVector2D vec2DRadarOrigin;

static void
SetBlipRenderStates()
{
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
}

static bool
IsShownNow(int blipId)
{
	return CRadar::ms_RadarTrace[blipId].m_eBlipType != BLIP_CONTACT_POINT || !CTheScripts::IsPlayerOnAMission();
}

static bool
HasPlaceSprite(int blipId)
{
	return CRadar::ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_BOMB ||
		CRadar::ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_SAVE ||
		CRadar::ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_SPRAY ||
		CRadar::ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_WEAPON;
}

static float
FindPlaceOnRadar(const CVector2D &pos, CVector2D &in, CVector2D &out)
{
	CRadar::TransformRealWorldPointToRadarSpace(in, pos);
	float dist = CRadar::LimitRadarPoint(in);
	CRadar::TransformRadarPointToScreenSpace(out, in);
	return dist;
}

static void
DrawNorthSprite(CVector2D &in, CVector2D &out)
{
	CVector2D vec2d;
	vec2d.x = vec2DRadarOrigin.x;
	vec2d.y = M_SQRT2 * CRadar::m_radarRange + vec2DRadarOrigin.y;
	CRadar::TransformRealWorldPointToRadarSpace(in, vec2d);
	CRadar::LimitRadarPoint(in);
	CRadar::TransformRadarPointToScreenSpace(out, in);
	CRadar::DrawRadarSprite(RADAR_SPRITE_NORTH, out.x, out.y, 255);
}

static void
ShowMarkerForDebugging(int blipId, const CVector &pos, uint32 color)
{
	if (CRadar::ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || CRadar::ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
		if (CTheScripts::IsDebugOn()) {
			CRadar::ShowRadarMarker(pos, color, CRadar::ms_RadarTrace[blipId].m_Radius);
			CRadar::ms_RadarTrace[blipId].m_Radius = CRadar::ms_RadarTrace[blipId].m_Radius - 0.1f;
			if (CRadar::ms_RadarTrace[blipId].m_Radius < 1.0f)
				CRadar::ms_RadarTrace[blipId].m_Radius = 5.0f;
		}
	}
}

static bool
HasVisibleBlip(int blipId)
{
	return CRadar::ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || CRadar::ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY;
}

static void
FindBlipEntity(int blipId, CEntity *&blipEntity)
{
	switch (CRadar::ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_CAR:
			blipEntity = CPools::GetVehiclePool()->GetAt(CRadar::ms_RadarTrace[blipId].m_nEntityHandle);
			break;
		case BLIP_CHAR:
			blipEntity = CPools::GetPedPool()->GetAt(CRadar::ms_RadarTrace[blipId].m_nEntityHandle);
			if (blipEntity != nil) {
				if (((CPed*)blipEntity)->InVehicle())
					blipEntity = ((CPed*)blipEntity)->m_pMyVehicle;
			}
			break;
		case BLIP_OBJECT:
			blipEntity = CPools::GetObjectPool()->GetAt(CRadar::ms_RadarTrace[blipId].m_nEntityHandle);
			break;
		default:
			break;
	}
}

#ifdef TRIANGULAR_BLIPS
static uint8
GetBlipMode(const CVector &blipPos)
{
	const CVector &pos = FindPlayerCentreOfWorld_NoSniperShift();
	uint8 mode = BLIP_MODE_TRIANGULAR_UP;
	if (blipPos.z - pos.z <= 2.0f) {
		if (blipPos.z - pos.z < -4.0f) mode = BLIP_MODE_TRIANGULAR_DOWN;
		else mode = BLIP_MODE_SQUARE;
	}
	return mode;
}
#endif

static float
GetRadarCentreAngle(void)
{
	float angle;
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN)
		angle = PI + FindPlayerHeading();
#ifdef FIX_BUGS
	else if (TheCamera.GetLookDirection() != LOOKING_FORWARD)
		angle = FindPlayerHeading() - (PI + (TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity->GetPosition() - TheCamera.Cams[TheCamera.ActiveCam].SourceBeforeLookBehind).Heading());
#endif
	else
		angle = FindPlayerHeading() - (PI + TheCamera.GetForward().Heading());
	return angle;
}

#ifdef MENU_MAP
static void
DrawPlayerOnMap(void)
{
	CVector2D in, out;
	CRadar::TransformRealWorldPointToRadarSpace(in, FindPlayerCentreOfWorld_NoSniperShift());
	CRadar::LimitRadarPoint(in);
	CRadar::TransformRadarPointToScreenSpace(out, in);
	CRadar::DrawYouAreHereSprite(out.x, out.y);
}
#endif

static void
ShowBlipTrace(int blipId, const CVector2D &out, uint32 color, const CVector &blipPos)
{
#ifdef TRIANGULAR_BLIPS
	uint8 mode = GetBlipMode(blipPos);
	CRadar::ShowRadarTraceWithHeight(CVector2D(out.x, out.y), CRadar::ms_RadarTrace[blipId].m_wScale, { (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255 }, mode);
#else
	CRadar::ShowRadarTrace(CVector2D(out.x, out.y), CRadar::ms_RadarTrace[blipId].m_wScale, { (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255 });
#endif
}

static void
DrawEntityBlip(int blipId, CEntity *blipEntity, CVector2D &in, CVector2D &out)
{
	uint32 color = CRadar::GetRadarTraceColour(CRadar::ms_RadarTrace[blipId].m_nColor, CRadar::ms_RadarTrace[blipId].m_bDim);
	ShowMarkerForDebugging(blipId, blipEntity->GetPosition(), color);
	if (HasVisibleBlip(blipId)) {
		float dist = FindPlaceOnRadar(blipEntity->GetPosition(), in, out);
		if (CRadar::ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_NONE) {
			CRadar::DrawRadarSprite(CRadar::ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, CRadar::CalculateBlipAlpha(dist));
		} else {
			ShowBlipTrace(blipId, out, color, blipEntity->GetPosition());
		}
	}
}

static void
DrawPointBlip(int blipId, CVector2D &in, CVector2D &out)
{
	uint32 color = CRadar::GetRadarTraceColour(CRadar::ms_RadarTrace[blipId].m_nColor, CRadar::ms_RadarTrace[blipId].m_bDim);
	ShowMarkerForDebugging(blipId, CRadar::ms_RadarTrace[blipId].m_vecPos, color);
	if (HasVisibleBlip(blipId)) {
		float dist = FindPlaceOnRadar(CRadar::ms_RadarTrace[blipId].m_vec2DPos, in, out);
		if (CRadar::ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_NONE) {
			CRadar::DrawRadarSprite(CRadar::ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, CRadar::CalculateBlipAlpha(dist));
		} else {
			ShowBlipTrace(blipId, out, color, CRadar::ms_RadarTrace[blipId].m_vecPos);
		}
	}
}

static void
DrawPointBlipWithoutSprite(int blipId, CVector2D &in, CVector2D &out)
{
	if (!HasPlaceSprite(blipId) && IsShownNow(blipId)) {

		DrawPointBlip(blipId, in, out);
	}
}

static void
DrawPointBlips(CVector2D &in, CVector2D &out)
{
	for (int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!CRadar::ms_RadarTrace[blipId].m_bInUse)
			continue;

		switch (CRadar::ms_RadarTrace[blipId].m_eBlipType) {
			case BLIP_COORD:
			case BLIP_CONTACT_POINT:
				DrawPointBlipWithoutSprite(blipId, in, out);
				break;
			default:
				break;
		}
	}
}

static void
FindAndDrawEntityBlip(int blipId, CEntity *&blipEntity, CVector2D &in, CVector2D &out)
{
	FindBlipEntity(blipId, blipEntity);
	if (blipEntity) {
		DrawEntityBlip(blipId, blipEntity, in, out);
	}
}

static void
DrawBlipWithoutSprite(int blipId, CEntity *&blipEntity, CVector2D &in, CVector2D &out)
{
	switch (CRadar::ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
			if (!HasPlaceSprite(blipId)) {

				FindAndDrawEntityBlip(blipId, blipEntity, in, out);
			}
			break;
		default:
			break;
	}
}

static void
DrawEntityBlips(CVector2D &in, CVector2D &out)
{
	CEntity *blipEntity = nil;
	for(int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!CRadar::ms_RadarTrace[blipId].m_bInUse)
			continue;

		DrawBlipWithoutSprite(blipId, blipEntity, in, out);
	}
}

#ifdef MENU_MAP
static bool
IsEntityBlip(int blipId)
{
	return CRadar::ms_RadarTrace[blipId].m_eBlipType == BLIP_CAR ||
		CRadar::ms_RadarTrace[blipId].m_eBlipType == BLIP_CHAR || CRadar::ms_RadarTrace[blipId].m_eBlipType == BLIP_OBJECT;
}
#endif

static void
DrawPointBlipWithSprite(int blipId, CVector2D &in, CVector2D &out)
{
	if (HasPlaceSprite(blipId) && IsShownNow(blipId)) {

		DrawPointBlip(blipId, in, out);
	}
}

static void
DrawPlaceBlip(int blipId, CEntity *&blipEntity, CVector2D &in, CVector2D &out)
{
	switch (CRadar::ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
			if (HasPlaceSprite(blipId)) {

				FindAndDrawEntityBlip(blipId, blipEntity, in, out);
			}
			break;
		case BLIP_COORD:
		case BLIP_CONTACT_POINT:
			DrawPointBlipWithSprite(blipId, in, out);
			break;
		default:
			break;
	}
}

static void
DrawPlaceBlips(CVector2D &in, CVector2D &out)
{
	CEntity *blipEntity = nil;
	for(int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
#ifdef MENU_MAP
		// A little hack to reuse cleared blips in menu map. hehe
		if (!CMenuManager::bMenuMapActive || IsEntityBlip(blipId))
#endif
		if (!CRadar::ms_RadarTrace[blipId].m_bInUse)
			continue;

		DrawPlaceBlip(blipId, blipEntity, in, out);
	}
}

static bool
IsRadarShown(void)
{
	return (!TheCamera.m_WideScreenOn && CHud::m_Wants_To_Draw_Hud)
#ifdef MENU_MAP
		|| CMenuManager::bMenuMapActive
#endif
		;
}

void CRadar::DrawBlips()
{
	if (IsRadarShown()) {
		SetBlipRenderStates();

		CVector2D out;
		CVector2D in = CVector2D(0.0f, 0.0f);
		TransformRadarPointToScreenSpace(out, in);

#ifdef MENU_MAP
		if (!CMenuManager::bMenuMapActive) {
#endif
			float angle = GetRadarCentreAngle();

			DrawRotatingRadarSprite(&CentreSprite, CVector2D(out.x, out.y), angle, 255);

			DrawNorthSprite(in, out);
#ifdef MENU_MAP
		}
#endif

		DrawPlaceBlips(in, out);
		DrawEntityBlips(in, out);
		DrawPointBlips(in, out);
#ifdef MENU_MAP
		if (CMenuManager::bMenuMapActive) {
			DrawPlayerOnMap();
		}
#endif
	}
}
