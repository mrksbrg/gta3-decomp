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

float CRadar::m_radarRange;
sRadarTrace CRadar::ms_RadarTrace[NUMRADARBLIPS];
CVector2D vec2DRadarOrigin;
int32 gRadarTxdIds[64];

CSprite2d CRadar::AsukaSprite;
CSprite2d CRadar::BombSprite;
CSprite2d CRadar::CatSprite;
CSprite2d CRadar::CentreSprite;
CSprite2d CRadar::CopcarSprite;
CSprite2d CRadar::DonSprite;
CSprite2d CRadar::EightSprite;
CSprite2d CRadar::ElSprite;
CSprite2d CRadar::IceSprite;
CSprite2d CRadar::JoeySprite;
CSprite2d CRadar::KenjiSprite;
CSprite2d CRadar::LizSprite;
CSprite2d CRadar::LuigiSprite;
CSprite2d CRadar::NorthSprite;
CSprite2d CRadar::RaySprite;
CSprite2d CRadar::SalSprite;
CSprite2d CRadar::SaveSprite;
CSprite2d CRadar::SpraySprite;
CSprite2d CRadar::TonySprite;
CSprite2d CRadar::WeaponSprite;
#ifdef MENU_MAP
CSprite2d CRadar::WaypointSprite;
#endif

CSprite2d *CRadar::RadarSprites[RADAR_SPRITE_COUNT] = { 
	nil,
	&AsukaSprite,
	&BombSprite,
	&CatSprite,
	&CentreSprite,
	&CopcarSprite,
	&DonSprite,
	&EightSprite,
	&ElSprite,
	&IceSprite,
	&JoeySprite,
	&KenjiSprite,
	&LizSprite,
	&LuigiSprite,
	&NorthSprite,
	&RaySprite,
	&SalSprite,
	&SaveSprite,
	&SpraySprite,
	&TonySprite,
	&WeaponSprite,
#ifdef MENU_MAP
	&WaypointSprite
#endif
};

// Why this doesn't coincide with world coordinates i don't know
#define RADAR_MIN_X (-2000.0f)
#define RADAR_MIN_Y (-2000.0f)
#define RADAR_MAX_X (2000.0f)
#define RADAR_MAX_Y (2000.0f)
#define RADAR_SIZE_X (RADAR_MAX_X - RADAR_MIN_X)
#define RADAR_SIZE_Y (RADAR_MAX_Y - RADAR_MIN_Y)

#define RADAR_NUM_TILES (8)
#define RADAR_TILE_SIZE (RADAR_SIZE_X / RADAR_NUM_TILES)
static_assert(RADAR_TILE_SIZE == (RADAR_SIZE_Y / RADAR_NUM_TILES), "CRadar: not a square");

#define RADAR_MIN_RANGE (120.0f)
#define RADAR_MAX_RANGE (350.0f)
#define RADAR_MIN_SPEED (0.3f)
#define RADAR_MAX_SPEED (0.9f)

#ifdef MENU_MAP
int CRadar::TargetMarkerId = -1;
CVector CRadar::TargetMarkerPos;
#endif

// taken from VC
float CRadar::cachedCos;
float CRadar::cachedSin;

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

void CRadar::DrawBlips()
{
	if ((!TheCamera.m_WideScreenOn && CHud::m_Wants_To_Draw_Hud)
#ifdef MENU_MAP
		|| CMenuManager::bMenuMapActive
#endif
		) {
		SetBlipRenderStates();

		CVector2D out;
		CVector2D in = CVector2D(0.0f, 0.0f);
		TransformRadarPointToScreenSpace(out, in);

#ifdef MENU_MAP
		if (!CMenuManager::bMenuMapActive) {
#endif
			float angle;
			if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN)
				angle = PI + FindPlayerHeading();
#ifdef FIX_BUGS
			else if (TheCamera.GetLookDirection() != LOOKING_FORWARD)
				angle = FindPlayerHeading() - (PI + (TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity->GetPosition() - TheCamera.Cams[TheCamera.ActiveCam].SourceBeforeLookBehind).Heading());
#endif
			else
				angle = FindPlayerHeading() - (PI + TheCamera.GetForward().Heading());

			DrawRotatingRadarSprite(&CentreSprite, out.x, out.y, angle, 255);

			DrawNorthSprite(in, out);
#ifdef MENU_MAP
		}
#endif

		CEntity *blipEntity = nil;
		for(int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
#ifdef MENU_MAP
			// A little hack to reuse cleared blips in menu map. hehe
			if (!CMenuManager::bMenuMapActive || ms_RadarTrace[blipId].m_eBlipType == BLIP_CAR ||
				ms_RadarTrace[blipId].m_eBlipType == BLIP_CHAR || ms_RadarTrace[blipId].m_eBlipType == BLIP_OBJECT)
#endif
			if (!ms_RadarTrace[blipId].m_bInUse)
				continue;

			switch (ms_RadarTrace[blipId].m_eBlipType) {
				case BLIP_CAR:
				case BLIP_CHAR:
				case BLIP_OBJECT:
					if (HasPlaceSprite(blipId)) {

						switch (ms_RadarTrace[blipId].m_eBlipType) {
							case BLIP_CAR:
								blipEntity = CPools::GetVehiclePool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
								break;
							case BLIP_CHAR:
								blipEntity = CPools::GetPedPool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
								if (blipEntity != nil) {
									if (((CPed*)blipEntity)->InVehicle())
										blipEntity = ((CPed*)blipEntity)->m_pMyVehicle;
								}
								break;
							case BLIP_OBJECT:
								blipEntity = CPools::GetObjectPool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
								break;
							default:
								break;
						}
						if (blipEntity) {
							uint32 color = GetRadarTraceColour(ms_RadarTrace[blipId].m_nColor, ms_RadarTrace[blipId].m_bDim);
							ShowMarkerForDebugging(blipId, blipEntity->GetPosition(), color);
							if (ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY) {
								float dist = FindPlaceOnRadar(blipEntity->GetPosition(), in, out);
								if (ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_NONE) {
									DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, CalculateBlipAlpha(dist));
								} else {
#ifdef TRIANGULAR_BLIPS
								    const CVector &pos = FindPlayerCentreOfWorld_NoSniperShift();
									const CVector &blipPos = blipEntity->GetPosition();
									uint8 mode = BLIP_MODE_TRIANGULAR_UP;
									if (blipPos.z - pos.z <= 2.0f) {
										if (blipPos.z - pos.z < -4.0f) mode = BLIP_MODE_TRIANGULAR_DOWN;
										else mode = BLIP_MODE_SQUARE;
									}
									ShowRadarTraceWithHeight(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255, mode);
#else
									ShowRadarTrace(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255);
#endif
								}
							}
						}
					}
					break;
				case BLIP_COORD:
				case BLIP_CONTACT_POINT:
					if ((ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_BOMB || ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_SAVE
						|| ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_SPRAY || ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_WEAPON)
						&& IsShownNow(blipId)) {

						uint32 color = GetRadarTraceColour(ms_RadarTrace[blipId].m_nColor, ms_RadarTrace[blipId].m_bDim);
						ShowMarkerForDebugging(blipId, ms_RadarTrace[blipId].m_vecPos, color);
						if (ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY) {
							float dist = FindPlaceOnRadar(ms_RadarTrace[blipId].m_vec2DPos, in, out);
							if (ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_NONE) {
								DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, CalculateBlipAlpha(dist));
							} else {
#ifdef TRIANGULAR_BLIPS
							    const CVector &pos = FindPlayerCentreOfWorld_NoSniperShift();
							    const CVector &blipPos = ms_RadarTrace[blipId].m_vecPos;
								uint8 mode = BLIP_MODE_TRIANGULAR_UP;
								if (blipPos.z - pos.z <= 2.0f) {
									if (blipPos.z - pos.z < -4.0f) mode = BLIP_MODE_TRIANGULAR_DOWN;
									else mode = BLIP_MODE_SQUARE;
								}
								ShowRadarTraceWithHeight(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255, mode);
#else
								ShowRadarTrace(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255);
#endif
							}
						}
					}
					break;
				default:
					break;
			}
		}
		for(int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
			if (!ms_RadarTrace[blipId].m_bInUse)
				continue;

			switch (ms_RadarTrace[blipId].m_eBlipType) {
				case BLIP_CAR:
				case BLIP_CHAR:
				case BLIP_OBJECT:
					if (!HasPlaceSprite(blipId)) {

						switch (ms_RadarTrace[blipId].m_eBlipType) {
							case BLIP_CAR:
								blipEntity = CPools::GetVehiclePool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
								break;
							case BLIP_CHAR:
								blipEntity = CPools::GetPedPool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
								if (blipEntity != nil) {
									if (((CPed*)blipEntity)->InVehicle())
										blipEntity = ((CPed*)blipEntity)->m_pMyVehicle;
								}
								break;
							case BLIP_OBJECT:
								blipEntity = CPools::GetObjectPool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
								break;
							default:
								break;
						}

						if (blipEntity) {
							uint32 color = GetRadarTraceColour(ms_RadarTrace[blipId].m_nColor, ms_RadarTrace[blipId].m_bDim);
							ShowMarkerForDebugging(blipId, blipEntity->GetPosition(), color);
							if (ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY) {
								float dist = FindPlaceOnRadar(blipEntity->GetPosition(), in, out);
								if (ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_NONE)
									DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, CalculateBlipAlpha(dist));
								else
#ifdef TRIANGULAR_BLIPS
								{
								    const CVector &pos = FindPlayerCentreOfWorld_NoSniperShift();
									const CVector &blipPos = blipEntity->GetPosition();
									uint8 mode = BLIP_MODE_TRIANGULAR_UP;
									if (blipPos.z - pos.z <= 2.0f) {
										if (blipPos.z - pos.z < -4.0f) mode = BLIP_MODE_TRIANGULAR_DOWN;
										else mode = BLIP_MODE_SQUARE;
									}
									ShowRadarTraceWithHeight(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255, mode);
								}
#else
									ShowRadarTrace(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255);
#endif
							}
						}
					}
					break;
				default:
					break;
			}
		}
		for (int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
			if (!ms_RadarTrace[blipId].m_bInUse)
				continue;

			switch (ms_RadarTrace[blipId].m_eBlipType) {
				case BLIP_COORD:
				case BLIP_CONTACT_POINT:
					if (ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_BOMB && ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SAVE
						&& ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SPRAY && ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_WEAPON
						&& IsShownNow(blipId)) {

						uint32 color = GetRadarTraceColour(ms_RadarTrace[blipId].m_nColor, ms_RadarTrace[blipId].m_bDim);
						ShowMarkerForDebugging(blipId, ms_RadarTrace[blipId].m_vecPos, color);
						if (ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY) {
							float dist = FindPlaceOnRadar(ms_RadarTrace[blipId].m_vec2DPos, in, out);
							if (ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_NONE)
								DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, CalculateBlipAlpha(dist));
							else
#ifdef TRIANGULAR_BLIPS
							{
							    const CVector &pos = FindPlayerCentreOfWorld_NoSniperShift();
							    const CVector &blipPos = ms_RadarTrace[blipId].m_vecPos;
								uint8 mode = BLIP_MODE_TRIANGULAR_UP;
								if (blipPos.z - pos.z <= 2.0f) {
									if (blipPos.z - pos.z < -4.0f) mode = BLIP_MODE_TRIANGULAR_DOWN;
									else mode = BLIP_MODE_SQUARE;
								}
								ShowRadarTraceWithHeight(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255, mode);
							}
#else
								ShowRadarTrace(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255);
#endif
						}
					}
					break;
				default:
					break;
			}
		}
#ifdef MENU_MAP
		if (CMenuManager::bMenuMapActive) {
			CVector2D in, out;
			TransformRealWorldPointToRadarSpace(in, FindPlayerCentreOfWorld_NoSniperShift());
			LimitRadarPoint(in);
			TransformRadarPointToScreenSpace(out, in);
			DrawYouAreHereSprite(out.x, out.y);
		}
#endif
	}
}

const char* gRadarTexNames[] = {
	"radar00", "radar01", "radar02", "radar03", "radar04", "radar05", "radar06", "radar07",
	"radar08", "radar09", "radar10", "radar11", "radar12", "radar13", "radar14", "radar15",
	"radar16", "radar17", "radar18", "radar19", "radar20", "radar21", "radar22", "radar23",
	"radar24", "radar25", "radar26", "radar27", "radar28", "radar29", "radar30", "radar31",
	"radar32", "radar33", "radar34", "radar35", "radar36", "radar37", "radar38", "radar39",
	"radar40", "radar41", "radar42", "radar43", "radar44", "radar45", "radar46", "radar47",
	"radar48", "radar49", "radar50", "radar51", "radar52", "radar53", "radar54", "radar55",
	"radar56", "radar57", "radar58", "radar59", "radar60", "radar61", "radar62", "radar63",
};

void
CRadar::Initialise()
{
#ifdef MENU_MAP
	TargetMarkerId = -1;
#endif

	for (int i = 0; i < NUMRADARBLIPS; i++) {
		ms_RadarTrace[i].m_BlipIndex = 1;
		SetRadarMarkerState(i, false);
		ms_RadarTrace[i].m_bInUse = false;
		ms_RadarTrace[i].m_eBlipType = BLIP_NONE;
		ms_RadarTrace[i].m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		ms_RadarTrace[i].m_eRadarSprite = RADAR_SPRITE_NONE;
	}

	m_radarRange = 350.0f;
	for (int i = 0; i < 64; i++) 
		gRadarTxdIds[i] = CTxdStore::FindTxdSlot(gRadarTexNames[i]);
}

void CRadar::Shutdown()
{
	AsukaSprite.Delete();
	BombSprite.Delete();
	CatSprite.Delete();
	CentreSprite.Delete();
	CopcarSprite.Delete();
	DonSprite.Delete();
	EightSprite.Delete();
	ElSprite.Delete();
	IceSprite.Delete();
	JoeySprite.Delete();
	KenjiSprite.Delete();
	LizSprite.Delete();
	LuigiSprite.Delete();
	NorthSprite.Delete();
	RaySprite.Delete();
	SalSprite.Delete();
	SaveSprite.Delete();
	SpraySprite.Delete();
	TonySprite.Delete();
	WeaponSprite.Delete();
#ifdef MENU_MAP
	WaypointSprite.Delete();
#endif
	RemoveRadarSections();
}

#ifdef MENU_MAP
void
CRadar::InitFrontEndMap()
{
	CalculateCachedSinCos();
	vec2DRadarOrigin.x = 0.0f;
	vec2DRadarOrigin.y = 0.0f;
	m_radarRange = 1000.0f; // doesn't mean anything, just affects the calculation in TransformRadarPointToScreenSpace
}

static void
SwitchBlink(uint32 &lastChange, bool &show)
{
	if (CTimer::GetTimeInMillisecondsPauseMode() - lastChange > 500) {
		lastChange = CTimer::GetTimeInMillisecondsPauseMode();
		show = !show;
	}
}

void
CRadar::DrawYouAreHereSprite(float x, float y)
{
	static uint32 lastChange = 0;
	static bool show = true;

	if (show) {
		SwitchBlink(lastChange, show);
	} else {
		if (CTimer::GetTimeInMillisecondsPauseMode() - lastChange > 200) {
			lastChange = CTimer::GetTimeInMillisecondsPauseMode();
			show = !show;
		}
	}

	if (show) {
		float left = x - SCREEN_SCALE_X(12.0f);
		float top = y;
		float right = SCREEN_SCALE_X(12.0) + x;
		float bottom = y - SCREEN_SCALE_Y(24.0f);
		CentreSprite.Draw(CRect(left, top, right, bottom), CRGBA(255, 255, 255, 255));
	}
}

void
CRadar::ToggleTargetMarker(float x, float y)
{
	if (TargetMarkerId == -1) {
		int nextBlip;
		for (nextBlip = NUMRADARBLIPS-1; nextBlip >= 0; nextBlip--) {
			if (!ms_RadarTrace[nextBlip].m_bInUse)
				break;
		}
#ifdef FIX_BUGS
		if (nextBlip == 0)
			return;
#endif
		ms_RadarTrace[nextBlip].m_eBlipType = BLIP_COORD;
		ms_RadarTrace[nextBlip].m_nColor = RADAR_TRACE_GRAY;
		ms_RadarTrace[nextBlip].m_bDim = 0;
		ms_RadarTrace[nextBlip].m_bInUse = 1;
		ms_RadarTrace[nextBlip].m_Radius = 1.0f;
		CVector pos(x, y, CWorld::FindGroundZForCoord(x,y));
		TargetMarkerPos = pos;
		ms_RadarTrace[nextBlip].m_vec2DPos = pos;
		ms_RadarTrace[nextBlip].m_vecPos = pos;
		ms_RadarTrace[nextBlip].m_nEntityHandle = 0;
		ms_RadarTrace[nextBlip].m_wScale = 5;
		ms_RadarTrace[nextBlip].m_eBlipDisplay = BLIP_DISPLAY_BLIP_ONLY;
		ms_RadarTrace[nextBlip].m_eRadarSprite = RADAR_SPRITE_WAYPOINT;
		TargetMarkerId = CRadar::GetNewUniqueBlipIndex(nextBlip);
	} else {
		ClearBlip(TargetMarkerId);
		TargetMarkerId = -1;
	}
}
#endif
