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

void CRadar::DrawRadarSprite(uint16 sprite, float x, float y, uint8 alpha)
{
#ifdef MENU_MAP
	if(sprite == RADAR_SPRITE_WAYPOINT) alpha = 255;
#endif
	RadarSprites[sprite]->Draw(CRect(x - SCREEN_SCALE_X(8.0f), y - SCREEN_SCALE_Y(8.0f), x + SCREEN_SCALE_X(8.0f), y + SCREEN_SCALE_Y(8.0f)), CRGBA(255, 255, 255, alpha));
}

void CRadar::DrawRotatingRadarSprite(CSprite2d* sprite, const CVector2D &position, float angle, int32 alpha)
{
	CVector curPosn[4];
	const float sizeX = SCREEN_SCALE_X(8.0f);
	const float correctedAngle = angle - PI / 4.f;
	const float sizeY = SCREEN_SCALE_Y(8.0f);

	for (uint32 i = 0; i < 4; i++) {
		const float cornerAngle = i * HALFPI + correctedAngle;
		curPosn[i].x = position.x + (0.0f * Cos(cornerAngle) + 1.0f * Sin(cornerAngle)) * sizeX;
		curPosn[i].y = position.y - (0.0f * Sin(cornerAngle) - 1.0f * Cos(cornerAngle)) * sizeY;
	}

	sprite->Draw(curPosn[3].x, curPosn[3].y, curPosn[2].x, curPosn[2].y, curPosn[0].x, curPosn[0].y, curPosn[1].x, curPosn[1].y, CRGBA(255, 255, 255, alpha));
}

static uint32
ChooseByBrightness(bool bright, uint32 brightColour, uint32 darkColour)
{
	if (bright)
		return brightColour;
	else
		return darkColour;
}

uint32 CRadar::GetRadarTraceColour(uint32 color, bool bright)
{
	uint32 c;
	switch (color) {
	case RADAR_TRACE_RED:
		c = ChooseByBrightness(bright, 0x712B49FF, 0x7F0000FF);
		break;
	case RADAR_TRACE_GREEN:
		c = ChooseByBrightness(bright, 0x5FA06AFF, 0x007F00FF);
		break;
	case RADAR_TRACE_LIGHT_BLUE:
		c = ChooseByBrightness(bright, 0x80A7F3FF, 0x00007FFF);
		break;
	case RADAR_TRACE_GRAY:
		c = ChooseByBrightness(bright, 0xE1E1E1FF, 0x7F7F7FFF);
		break;
	case RADAR_TRACE_YELLOW:
		c = ChooseByBrightness(bright, 0xFFFF00FF, 0x7F7F00FF);
		break;
	case RADAR_TRACE_MAGENTA:
		c = ChooseByBrightness(bright, 0xFF00FFFF, 0x7F007FFF);
		break;
	case RADAR_TRACE_CYAN:
		c = ChooseByBrightness(bright, 0x00FFFFFF, 0x007F7FFF);
		break;
	default:
		c = color;
		break;
	};
	return c;
}

#ifdef MENU_MAP
static bool
IsWaypointPixelClear(int x2, int y2)
{
	return (y2 >= 4 && x2 >= 4) // square in the center is transparent
		|| (x2 < 2 && y2 == 0) // two pixels on each side of first/last line are transparent
		|| (x2 < 1 && y2 == 1); // one pixel on each side of second to first/last line is transparent
}
#endif

#ifdef MENU_MAP
static bool
IsWaypointPixelColored(int x2, int y2)
{
	return (x2 == 2 && y2 >= 2) || (y2 == 2 && x2 >= 2);
}
#endif

#ifdef MENU_MAP
static void
CreateWaypointTexture()
{
	// create the texture if it's missing in TXD
#define WAYPOINT_R (255)
#define WAYPOINT_G (72)
#define WAYPOINT_B (77)

	RwRaster *raster = RwRasterCreate(16, 16, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);

	RwUInt32 *pixels = (RwUInt32 *)RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
	for(int x = 0; x < 16; x++)
		for(int y = 0; y < 16; y++)
		{
			int x2 = x < 8 ? x : 7 - (x & 7);
			int y2 = y < 8 ? y : 7 - (y & 7);
			if (IsWaypointPixelClear(x2, y2))
				pixels[x + y * 16] = 0;
			else if(IsWaypointPixelColored(x2, y2))// colored square inside
#ifdef RW_GL3
				pixels[x + y * 16] = WAYPOINT_R | (WAYPOINT_G << 8) | (WAYPOINT_B << 16) | (255 << 24);
#else
				pixels[x + y * 16] = WAYPOINT_B | (WAYPOINT_G << 8) | (WAYPOINT_R << 16) | (255 << 24);
#endif
			else
				pixels[x + y * 16] = 0xFF000000; // black
		}
	RwRasterUnlock(raster);
	CRadar::WaypointSprite.m_pTexture = RwTextureCreate(raster);
	RwTextureSetFilterMode(CRadar::WaypointSprite.m_pTexture, rwFILTERLINEAR);
#undef WAYPOINT_R
#undef WAYPOINT_G
#undef WAYPOINT_B
}
#endif

void
CRadar::LoadTextures()
{
	CTxdStore::PushCurrentTxd();
	CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("hud"));
	AsukaSprite.SetTexture("radar_asuka");
	BombSprite.SetTexture("radar_bomb");
	CatSprite.SetTexture("radar_cat");
	CentreSprite.SetTexture("radar_centre");
	CopcarSprite.SetTexture("radar_copcar");
	DonSprite.SetTexture("radar_don");
	EightSprite.SetTexture("radar_eight");
	ElSprite.SetTexture("radar_el");
	IceSprite.SetTexture("radar_ice");
	JoeySprite.SetTexture("radar_joey");
	KenjiSprite.SetTexture("radar_kenji");
	LizSprite.SetTexture("radar_liz");
	LuigiSprite.SetTexture("radar_luigi");
	NorthSprite.SetTexture("radar_north");
	RaySprite.SetTexture("radar_ray");
	SalSprite.SetTexture("radar_sal");
	SaveSprite.SetTexture("radar_save");
	SpraySprite.SetTexture("radar_spray");
	TonySprite.SetTexture("radar_tony");
	WeaponSprite.SetTexture("radar_weapon");
#ifdef MENU_MAP
	WaypointSprite.SetTexture("radar_waypoint");
	if(!WaypointSprite.m_pTexture) {
		CreateWaypointTexture();
	}
#endif
	CTxdStore::PopCurrentTxd();
}

void CRadar::ShowRadarMarker(CVector pos, uint32 color, float radius) {
	float f1 = radius * 1.4f;
	float f2 = radius * 0.5f;
	CVector p1, p2;

	p1 = pos + TheCamera.GetUp()*f1;
	p2 = pos + TheCamera.GetUp()*f2;
	CTheScripts::ScriptDebugLine3D(p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, color, color);

	p1 = pos - TheCamera.GetUp()*f1;
	p2 = pos - TheCamera.GetUp()*f2;
	CTheScripts::ScriptDebugLine3D(p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, color, color);

	p1 = pos + TheCamera.GetRight()*f1;
	p2 = pos + TheCamera.GetRight()*f2;
	CTheScripts::ScriptDebugLine3D(p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, color, color);

	p1 = pos - TheCamera.GetRight()*f1;
	p2 = pos - TheCamera.GetRight()*f2;
	CTheScripts::ScriptDebugLine3D(p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, color, color);
}

static bool
IsHudHidden(void)
{
	return TheCamera.m_WideScreenOn || !CHud::m_Wants_To_Draw_Hud;
}

static bool
IsRadarTraceHidden(void)
{
	return IsHudHidden()
#ifdef MENU_MAP
	       && !CMenuManager::bMenuMapActive
#endif
	       ;
}

void CRadar::ShowRadarTrace(const CVector2D &position, uint32 size, const CTraceColour &colour)
{
	if (IsRadarTraceHidden())
		return;

	CSprite2d::DrawRect(CRect(position.x - SCREEN_SCALE_X(size + 1.0f), position.y - SCREEN_SCALE_Y(size + 1.0f), SCREEN_SCALE_X(size + 1.0f) + position.x, SCREEN_SCALE_Y(size + 1.0f) + position.y), CRGBA(0, 0, 0, colour.alpha));
	CSprite2d::DrawRect(CRect(position.x - SCREEN_SCALE_X(size), position.y - SCREEN_SCALE_Y(size), SCREEN_SCALE_X(size) + position.x, SCREEN_SCALE_Y(size) + position.y), CRGBA(colour.red, colour.green, colour.blue, colour.alpha));
}

void CRadar::ShowRadarTraceWithHeight(const CVector2D &position, uint32 size, const CTraceColour &colour, uint8 mode)
{
	if (IsRadarTraceHidden())
		return;

	switch (mode)
	{
	case BLIP_MODE_TRIANGULAR_UP:
		// size++; // VC does size + 1 for triangles
		CSprite2d::Draw2DPolygon(position.x + SCREEN_SCALE_X(size + 3.0f), position.y + SCREEN_SCALE_Y(size + 2.0f), position.x - (SCREEN_SCALE_X(size + 3.0f)), position.y + SCREEN_SCALE_Y(size + 2.0f), position.x, position.y - (SCREEN_SCALE_Y(size + 3.0f)), position.x, position.y - (SCREEN_SCALE_Y(size + 3.0f)), CRGBA(0, 0, 0, colour.alpha));
		CSprite2d::Draw2DPolygon(position.x + SCREEN_SCALE_X(size + 1.0f), position.y + SCREEN_SCALE_Y(size + 1.0f), position.x - (SCREEN_SCALE_X(size + 1.0f)), position.y + SCREEN_SCALE_Y(size + 1.0f), position.x, position.y - (SCREEN_SCALE_Y(size + 1.0f)), position.x, position.y - (SCREEN_SCALE_Y(size + 1.0f)), CRGBA(colour.red, colour.green, colour.blue, colour.alpha));
		break;
	case BLIP_MODE_TRIANGULAR_DOWN:
		// size++; // VC does size + 1 for triangles
		CSprite2d::Draw2DPolygon(position.x, position.y + SCREEN_SCALE_Y(size + 2.0f), position.x, position.y + SCREEN_SCALE_Y(size + 3.0f), position.x + SCREEN_SCALE_X(size + 3.0f), position.y - (SCREEN_SCALE_Y(size + 2.0f)), position.x - (SCREEN_SCALE_X(size + 3.0f)), position.y - (SCREEN_SCALE_Y(size + 2.0f)), CRGBA(0, 0, 0, colour.alpha));
		CSprite2d::Draw2DPolygon(position.x, position.y + SCREEN_SCALE_Y(size + 1.0f), position.x, position.y + SCREEN_SCALE_Y(size + 1.0f), position.x + SCREEN_SCALE_X(size + 1.0f), position.y - (SCREEN_SCALE_Y(size + 1.0f)), position.x - (SCREEN_SCALE_X(size + 1.0f)), position.y - (SCREEN_SCALE_Y(size + 1.0f)), CRGBA(colour.red, colour.green, colour.blue, colour.alpha));
		break;
	case BLIP_MODE_SQUARE:
		CSprite2d::DrawRect(CRect(position.x - SCREEN_SCALE_X(size + 1.0f), position.y - SCREEN_SCALE_Y(size + 1.0f), SCREEN_SCALE_X(size + 1.0f) + position.x, SCREEN_SCALE_Y(size + 1.0f) + position.y), CRGBA(0, 0, 0, colour.alpha));
		CSprite2d::DrawRect(CRect(position.x - SCREEN_SCALE_X(size), position.y - SCREEN_SCALE_Y(size), SCREEN_SCALE_X(size) + position.x, SCREEN_SCALE_Y(size) + position.y), CRGBA(colour.red, colour.green, colour.blue, colour.alpha));
		break;
	}
}
