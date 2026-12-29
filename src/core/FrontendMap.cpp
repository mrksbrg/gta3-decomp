#define FORCE_PC_SCALING
#define WITHWINDOWS
#define WITHDINPUT
#include "common.h"
#include "harness.h"
#ifndef PS2_MENU
#include "crossplatform.h"
#include "platform.h"
#include "Frontend.h"
#include "Font.h"
#include "Pad.h"
#include "Text.h"
#include "main.h"
#include "RwHelper.h"
#include "Timer.h"
#include "Game.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "General.h"
#include "GenericGameStorage.h"
#include "Script.h"
#include "Camera.h"
#include "ControllerConfig.h"
#include "Vehicle.h"
#include "MBlur.h"
#include "PlayerSkin.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Renderer.h"
#include "CdStream.h"
#include "Radar.h"
#include "Stats.h"
#include "Messages.h"
#include "FileLoader.h"
#include "frontendoption.h"

const CRGBA HEADER_COLOR(0, 0, 0, 255);

#ifdef ASPECT_RATIO_SCALE
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)
#else
#define MENU_X(x) StretchX(x)
#define MENU_Y(y) StretchY(y)
#endif

#ifdef MENU_MAP

#define ZOOM(x, y, in) \
	do { \
		if(fMapSize > SCREEN_HEIGHT * 3.0f && in) \
			break; \
		float z2 = in? 1.1f : 1.f/1.1f; \
		fMapCenterX += (x - fMapCenterX) * (1.0f - z2); \
		fMapCenterY += (y - fMapCenterY) * (1.0f - z2); \
		\
		if (fMapSize < SCREEN_HEIGHT / 2 && !in) \
			break; \
		\
		fMapSize *= z2; \
	} while(0) \

static void
MoveCrosshair(CMenuManager *menu, CVector2D &crosshair)
{
	if (menu->m_nMenuFadeAlpha != 255 && !menu->m_bShowMouse) {
		crosshair.x = SCREEN_WIDTH / 2;
		crosshair.y = SCREEN_HEIGHT / 2;
	} else if (menu->m_bShowMouse) {
		crosshair.x = menu->m_nMousePosX;
		crosshair.y = menu->m_nMousePosY;
	}
}

static bool
IsCrosshairOnMap(const CVector2D &crosshair)
{
	return crosshair.y > CMenuManager::fMapCenterY - CMenuManager::fMapSize && crosshair.y < CMenuManager::fMapCenterY + CMenuManager::fMapSize &&
		crosshair.x > CMenuManager::fMapCenterX - CMenuManager::fMapSize && crosshair.x < CMenuManager::fMapCenterX + CMenuManager::fMapSize;
}

static void
PlaceMarker(CVector2D &crosshair)
{
	if (IsCrosshairOnMap(crosshair)) {

		float diffX = CMenuManager::fMapCenterX - CMenuManager::fMapSize, diffY = CMenuManager::fMapCenterY - CMenuManager::fMapSize;
		float x = ((crosshair.x - diffX) / (CMenuManager::fMapSize * 2)) * 4000.0f - 2000.0f;
		float y = 2000.0f - ((crosshair.y - diffY) / (CMenuManager::fMapSize * 2)) * 4000.0f;
		CRadar::ToggleTargetMarker(x, y);
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_SETTING_CHANGE, 0);
	}
}

static void
CenterMapOnPlayer(void)
{
	CVector2D radarSpacePlayer;
	CVector2D screenSpacePlayer;
	CRadar::TransformRealWorldPointToRadarSpace(radarSpacePlayer, CVector2D(FindPlayerCoors()));
	CRadar::TransformRadarPointToScreenSpace(screenSpacePlayer, radarSpacePlayer);
	CMenuManager::fMapCenterX = (-screenSpacePlayer.x) + SCREEN_WIDTH / 2;
	CMenuManager::fMapCenterY = (-screenSpacePlayer.y) + SCREEN_HEIGHT / 2;
}

static void
DrawTopOfMap(CMenuManager *menuManager, float halfTile)
{
	if (SCREEN_WIDTH >= CMenuManager::fMapCenterX - CMenuManager::fMapSize || SCREEN_HEIGHT >= CMenuManager::fMapCenterY - CMenuManager::fMapSize) {
		CMenuManager::m_aMapSprites[MAPTOP1].Draw(CRect(CMenuManager::fMapCenterX - CMenuManager::fMapSize, CMenuManager::fMapCenterY - CMenuManager::fMapSize,
			CMenuManager::fMapCenterX - halfTile, CMenuManager::fMapCenterY - halfTile), CRGBA(255, 255, 255, menuManager->FadeIn(255)));
	}

	if (SCREEN_WIDTH >= CMenuManager::fMapCenterX - halfTile || SCREEN_HEIGHT >= CMenuManager::fMapCenterY - CMenuManager::fMapSize) {
		CMenuManager::m_aMapSprites[MAPTOP2].Draw(CRect(CMenuManager::fMapCenterX - halfTile, CMenuManager::fMapCenterY - CMenuManager::fMapSize,
			CMenuManager::fMapCenterX + halfTile, CMenuManager::fMapCenterY - halfTile), CRGBA(255, 255, 255, menuManager->FadeIn(255)));
	}

	if (SCREEN_WIDTH >= CMenuManager::fMapCenterX + halfTile || SCREEN_HEIGHT >= CMenuManager::fMapCenterY - CMenuManager::fMapSize) {
		CMenuManager::m_aMapSprites[MAPTOP3].Draw(CRect(CMenuManager::fMapCenterX + halfTile, CMenuManager::fMapCenterY - CMenuManager::fMapSize,
			CMenuManager::fMapCenterX + CMenuManager::fMapSize, CMenuManager::fMapCenterY - halfTile), CRGBA(255, 255, 255, menuManager->FadeIn(255)));
	}
}

static void
DrawMiddleOfMap(CMenuManager *menuManager, float halfTile)
{
	if (SCREEN_WIDTH >= CMenuManager::fMapCenterX - CMenuManager::fMapSize || SCREEN_HEIGHT >= CMenuManager::fMapCenterY - halfTile) {
		CMenuManager::m_aMapSprites[MAPMID1].Draw(CRect(CMenuManager::fMapCenterX - CMenuManager::fMapSize, CMenuManager::fMapCenterY - halfTile,
			CMenuManager::fMapCenterX - halfTile, CMenuManager::fMapCenterY + halfTile), CRGBA(255, 255, 255, menuManager->FadeIn(255)));
	}

	if (SCREEN_WIDTH >= CMenuManager::fMapCenterX - halfTile || SCREEN_HEIGHT >= CMenuManager::fMapCenterY - halfTile) {
		CMenuManager::m_aMapSprites[MAPMID2].Draw(CRect(CMenuManager::fMapCenterX - halfTile, CMenuManager::fMapCenterY - halfTile,
			CMenuManager::fMapCenterX + halfTile, CMenuManager::fMapCenterY + halfTile), CRGBA(255, 255, 255, menuManager->FadeIn(255)));
	}

	if (SCREEN_WIDTH >= CMenuManager::fMapCenterX + halfTile || SCREEN_HEIGHT >= CMenuManager::fMapCenterY - halfTile) {
		CMenuManager::m_aMapSprites[MAPMID3].Draw(CRect(CMenuManager::fMapCenterX + halfTile, CMenuManager::fMapCenterY - halfTile,
			CMenuManager::fMapCenterX + CMenuManager::fMapSize, CMenuManager::fMapCenterY + halfTile), CRGBA(255, 255, 255, menuManager->FadeIn(255)));
	}
}

static void
PlaceMarkerIfPressed(CMenuManager *menu, CVector2D &mapCrosshair)
{
	if (menu->m_nMenuFadeAlpha >= 255) {
		if (CPad::GetPad(0)->GetRightMouseJustDown() || CPad::GetPad(0)->GetCrossJustDown()) {
			PlaceMarker(mapCrosshair);
		}
	}
}

static void
MoveMapSideways(CMenuManager *menu)
{
	if (CPad::GetPad(0)->GetLeftMouse()) {
		menu->fMapCenterX += menu->m_nMousePosX - menu->m_nMouseOldPosX;
		menu->fMapCenterY += menu->m_nMousePosY - menu->m_nMouseOldPosY;
	} else if (CPad::GetPad(0)->GetLeft() || CPad::GetPad(0)->GetDPadLeft()) {
		menu->fMapCenterX += 15.0f;
	} else if (CPad::GetPad(0)->GetRight() || CPad::GetPad(0)->GetDPadRight()) {
		menu->fMapCenterX -= 15.0f;
	} else if (CPad::GetPad(0)->GetLeftStickX()) {
		menu->fMapCenterX -= CPad::GetPad(0)->GetLeftStickX() / 128.0f * 20.0f;
	}
}

static void
MoveMapUpOrDown(CMenuManager *menu)
{
	if (CPad::GetPad(0)->GetUp() || CPad::GetPad(0)->GetDPadUp()) {
		menu->fMapCenterY += 15.0f;
	} else if (CPad::GetPad(0)->GetDown() || CPad::GetPad(0)->GetDPadDown()) {
		menu->fMapCenterY -= 15.0f;
	} else if (CPad::GetPad(0)->GetLeftStickY()) {
		menu->fMapCenterY -= CPad::GetPad(0)->GetLeftStickY() / 128.0f * 20.0f;
	}
}

static bool
IsZoomingOut(void)
{
	return CPad::GetPad(0)->GetMouseWheelDown() || CPad::GetPad(0)->GetPageDown() || CPad::GetPad(0)->GetRightShoulder2();
}

static bool
IsZoomingIn(void)
{
	return CPad::GetPad(0)->GetMouseWheelUp() || CPad::GetPad(0)->GetPageUp() || CPad::GetPad(0)->GetRightShoulder1();
}

static bool
HasJustEnteredMap(CMenuManager *menu)
{
	return menu->m_nMenuFadeAlpha < 255 && menu->fMapCenterX == 0.f && menu->fMapCenterY == 0.f;
}

static void
DrawBottomOfMap(CMenuManager *menu, float halfTile)
{
	if (SCREEN_WIDTH >= menu->fMapCenterX - menu->fMapSize || SCREEN_HEIGHT >= menu->fMapCenterY + halfTile) {
		menu->m_aMapSprites[MAPBOT1].Draw(CRect(menu->fMapCenterX - menu->fMapSize, menu->fMapCenterY + halfTile,
			menu->fMapCenterX - halfTile, menu->fMapCenterY + menu->fMapSize), CRGBA(255, 255, 255, menu->FadeIn(255)));
	}

	if (SCREEN_WIDTH >= menu->fMapCenterX - halfTile || SCREEN_HEIGHT >= menu->fMapCenterY + halfTile) {
		menu->m_aMapSprites[MAPBOT2].Draw(CRect(menu->fMapCenterX - halfTile, menu->fMapCenterY + halfTile,
			menu->fMapCenterX + halfTile, menu->fMapCenterY + menu->fMapSize), CRGBA(255, 255, 255, menu->FadeIn(255)));
	}

	if (SCREEN_WIDTH >= menu->fMapCenterX + halfTile || SCREEN_HEIGHT >= menu->fMapCenterY + halfTile) {
		menu->m_aMapSprites[MAPBOT3].Draw(CRect(menu->fMapCenterX + halfTile, menu->fMapCenterY + halfTile,
			menu->fMapCenterX + menu->fMapSize, menu->fMapCenterY + menu->fMapSize), CRGBA(255, 255, 255, menu->FadeIn(255)));
	}
}

void
CMenuManager::ZoomOutOfMap(const CVector2D &mapCrosshair)
{
	if (CPad::GetPad(0)->GetMouseWheelDown())
		ZOOM(mapCrosshair.x, mapCrosshair.y, false);
	else
		ZOOM(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, false);
}

void
CMenuManager::ZoomIntoMap(const CVector2D &mapCrosshair)
{
	if (CPad::GetPad(0)->GetMouseWheelUp())
		ZOOM(mapCrosshair.x, mapCrosshair.y, true);
	else
		ZOOM(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, true);
}

void
CMenuManager::ZoomMap(const CVector2D &mapCrosshair)
{
	if (IsZoomingOut()) {
		ZoomOutOfMap(mapCrosshair);
	} else if (IsZoomingIn()) {
		ZoomIntoMap(mapCrosshair);
	}
}

void
CMenuManager::KeepMapOnScreen()
{
	if (fMapCenterX - fMapSize > SCREEN_WIDTH / 2)
		fMapCenterX = fMapSize + SCREEN_WIDTH / 2;

	if (fMapCenterX + fMapSize < SCREEN_WIDTH / 2)
		fMapCenterX = SCREEN_WIDTH / 2 - fMapSize;

	if (fMapCenterY + fMapSize < SCREEN_HEIGHT - MENU_Y(60.0f))
		fMapCenterY = SCREEN_HEIGHT - MENU_Y(60.0f) - fMapSize;
	
	fMapCenterY = Min(fMapCenterY, fMapSize); // To not show beyond north border
}

void
CMenuManager::DrawHelpBar()
{
	CSprite2d::DrawRect(CRect(MENU_X(14.0f), SCREEN_STRETCH_FROM_BOTTOM(95.0f),
		SCREEN_STRETCH_FROM_RIGHT(11.0f), SCREEN_STRETCH_FROM_BOTTOM(59.0f)),
		CRGBA(235, 170, 50, 255));

	CFont::SetScale(MENU_X(0.4f), MENU_Y(0.7f));
	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
	CFont::SetColor(CRGBA(HEADER_COLOR.r, HEADER_COLOR.g, HEADER_COLOR.b, FadeIn(255)));
}

void
CMenuManager::PrintMap(void)
{
	CFont::SetJustifyOn();
	bMenuMapActive = true;
	CRadar::InitFrontEndMap();

	if (HasJustEnteredMap(this)) {
		// Just entered. We need to do these transformations in here, because Radar knows whether map is active or not
		CenterMapOnPlayer();
	}

	// Because fMapSize is half of the map length, and map consists of 3x3 tiles.
	float halfTile = fMapSize / 3.0f;

	// Darken background a bit
	CSprite2d::DrawRect(CRect(0, 0,
		SCREEN_WIDTH, SCREEN_HEIGHT),
		CRGBA(0, 0, 0, FadeIn(128)));

	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);

	DrawTopOfMap(this, halfTile);

	DrawMiddleOfMap(this, halfTile);

	DrawBottomOfMap(this, halfTile);

	CRadar::DrawBlips();
	static CVector2D mapCrosshair;

	MoveCrosshair(this, mapCrosshair);

	CSprite2d::DrawRect(CRect(mapCrosshair.x - MENU_X(1.0f), 0.0f,
		mapCrosshair.x + MENU_X(1.0f), SCREEN_HEIGHT),
		CRGBA(0, 0, 0, 150));
	CSprite2d::DrawRect(CRect(0.0f, mapCrosshair.y + MENU_X(1.0f),
		SCREEN_WIDTH, mapCrosshair.y - MENU_X(1.0f)),
		CRGBA(0, 0, 0, 150));

	// Adding marker
	PlaceMarkerIfPressed(this, mapCrosshair);

	MoveMapSideways(this);

	MoveMapUpOrDown(this);

	ZoomMap(mapCrosshair);
	
	KeepMapOnScreen();

	bMenuMapActive = false;

	DrawHelpBar();

	float nextX = MENU_X(30.0f), nextY = 95.0f;
	wchar *text;
#ifdef MORE_LANGUAGES
#define TEXT_PIECE(key,extraSpace) \
	text = TheText.Get(key);\
	CFont::PrintString(nextX, SCREEN_SCALE_FROM_BOTTOM(nextY), text);\
	if (CFont::IsJapanese())\
		nextX += CFont::GetStringWidth_Jap(text) + MENU_X(extraSpace);\
	else\
		nextX += CFont::GetStringWidth(text, true) + MENU_X(extraSpace);
#else
#define TEXT_PIECE(key,extraSpace) \
	text = TheText.Get(key); CFont::PrintString(nextX, SCREEN_SCALE_FROM_BOTTOM(nextY), text); nextX += CFont::GetStringWidth(text, true) + MENU_X(extraSpace);
#endif

	TEXT_PIECE("FEC_MWF", 3.0f);
	TEXT_PIECE("FEC_PGU", 1.0f);
	TEXT_PIECE("FEC_IBT", 1.0f);
	TEXT_PIECE("FEC_ZIN", 20.0f);
	TEXT_PIECE("FEC_MWB", 3.0f);
	TEXT_PIECE("FEC_PGD", 1.0f);
	TEXT_PIECE("FEC_IBT", 1.0f);
	CFont::PrintString(nextX, SCREEN_SCALE_FROM_BOTTOM(nextY), TheText.Get("FEC_ZOT")); nextX = MENU_X(30.0f); nextY -= 11.0f;
	TEXT_PIECE("FEC_UPA", 2.0f);
	TEXT_PIECE("FEC_DWA", 2.0f);
	TEXT_PIECE("FEC_LFA", 2.0f);
	TEXT_PIECE("FEC_RFA", 2.0f);
	TEXT_PIECE("FEC_MSL", 1.0f);
	TEXT_PIECE("FEC_IBT", 1.0f);
	CFont::PrintString(nextX, SCREEN_SCALE_FROM_BOTTOM(nextY), TheText.Get("FEC_MOV")); nextX = MENU_X(30.0f); nextY -= 11.0f;
	TEXT_PIECE("FEC_MSR", 2.0f);
	TEXT_PIECE("FEC_IBT", 1.0f);
	CFont::PrintString(nextX, SCREEN_SCALE_FROM_BOTTOM(nextY), TheText.Get("FEM_TWP"));
#undef TEXT_PIECE
}

#undef ZOOM
#endif

#endif
