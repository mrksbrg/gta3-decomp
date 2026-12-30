#include "common.h"
#include "Hud.h"
#include "Frontend.h"
#include "Script.h"
#include "HudNames.h"

#ifdef PS2_HUD
#define MONEY_X 100.0f
#define WEAPON_X 91.0f
#define AMMO_X 59.0f
#define HEALTH_X 100.0f
#define STARS_X 49.0f
#define ZONE_Y 61.0f
#define VEHICLE_Y 81.0f
#define CLOCK_X 101.0f
#define SUBS_Y 83.0f
#define WASTEDBUSTED_Y 122.0f
#define BIGMESSAGE_Y 80.0f
#else
#define MONEY_X 110.0f
#define WEAPON_X 99.0f
#define AMMO_X 66.0f
#define HEALTH_X 110.0f
#define STARS_X 60.0f
#define ZONE_Y 30.0f
#define VEHICLE_Y 55.0f
#define CLOCK_X 111.0f
#define SUBS_Y 68.0f
#define WASTEDBUSTED_Y 82.0f
#define BIGMESSAGE_Y 84.0f
#endif

#if defined(FIX_BUGS)
	#define SCREEN_SCALE_X_FIX(a) SCREEN_SCALE_X(a)
	#define SCREEN_SCALE_Y_FIX(a) SCREEN_SCALE_Y(a)
	#define SCALE_AND_CENTER_X_FIX(a) SCALE_AND_CENTER_X(a)
#else
	#define SCREEN_SCALE_X_FIX(a) (a)
	#define SCREEN_SCALE_Y_FIX(a) (a)
	#define SCALE_AND_CENTER_X_FIX(a) (a)
#endif

extern CRGBA ZONE_COLOR;
extern CRGBA VEHICLE_COLOR;

static void
PrintNameAtBottom(wchar *name, float y, const CRGBA &color)
{
	CFont::SetRightJustifyOn();
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetBackGroundOnlyTextOff();
	CFont::SetFontStyle(FONT_BANK);
	CFont::SetColor(CRGBA(0, 0, 0, color.a));
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(32.0f) + SCREEN_SCALE_X_FIX(1.0f), SCREEN_SCALE_FROM_BOTTOM(y) + SCREEN_SCALE_Y_FIX(1.0f), name);
	CFont::SetColor(color);
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(32.0f), SCREEN_SCALE_FROM_BOTTOM(y), name);
}

static void
FadeNameIn(uint32 &state, int32 &fadeTimer)
{
	fadeTimer += CTimer::GetTimeStepInMilliseconds();
	if (fadeTimer > 1000) {
		state = 1;
		fadeTimer = 1000;
	}
}

static void
ShowFirstVehicleName(void)
{
	CHud::m_VehicleState = 2;
	CHud::m_pVehicleNameToPrint = CHud::m_pVehicleName;
	CHud::m_VehicleNameTimer = 0;
	CHud::m_VehicleFadeTimer = 0;
}

static void
StartNewVehicleName()
{
	if (CHud::m_pVehicleName != CHud::m_pLastVehicleName) {
		switch (CHud::m_VehicleState) {
		case 0:
			ShowFirstVehicleName();
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			CHud::m_VehicleNameTimer = 0;
			CHud::m_VehicleState = 4;
			break;
		default:
			break;
		}
		CHud::m_pLastVehicleName = CHud::m_pVehicleName;
	}
}

static void
ForgetVehicleName()
{
	CHud::m_pLastVehicleName = nil;
	CHud::m_VehicleState = 0;
	CHud::m_VehicleFadeTimer = 0;
	CHud::m_VehicleNameTimer = 0;
}

static void
FadeNameOut(uint32 &state, int32 &fadeTimer)
{
	fadeTimer -= CTimer::GetTimeStepInMilliseconds();
	if (fadeTimer < 0) {
		state = 0;
		fadeTimer = 0;
	}
}

static void
FadeOldVehicleNameOut(float &fVehicleAlpha)
{
	CHud::m_VehicleFadeTimer -= CTimer::GetTimeStepInMilliseconds();
	if (CHud::m_VehicleFadeTimer < 0) {
		CHud::m_VehicleFadeTimer = 0;
		CHud::m_pVehicleNameToPrint = CHud::m_pLastVehicleName;
		CHud::m_VehicleNameTimer = 0;
		CHud::m_VehicleState = 2;
	}
	fVehicleAlpha = CHud::m_VehicleFadeTimer / 1000.0f * 255.0f;
}

static void
FadeOldZoneNameOut(float &fZoneAlpha)
{
	CHud::m_ZoneFadeTimer -= CTimer::GetTimeStepInMilliseconds();
	if (CHud::m_ZoneFadeTimer < 0) {
		CHud::m_ZoneFadeTimer = 0;
		CHud::m_ZoneToPrint = CHud::m_pLastZoneName;
		CHud::m_ZoneState = 2;
	}
	fZoneAlpha = CHud::m_ZoneFadeTimer / 1000.0f * 255.0f;
}

static void
FadeZoneName(float &fZoneAlpha)
{
	switch (CHud::m_ZoneState) {
	case 1:
		CHud::m_ZoneFadeTimer = 1000;
		if (CHud::m_ZoneNameTimer > 10000) {
			CHud::m_ZoneFadeTimer = 1000;
			CHud::m_ZoneState = 3;
		}
		fZoneAlpha = 255.0f;
		break;
	case 2:
		FadeNameIn(CHud::m_ZoneState, CHud::m_ZoneFadeTimer);
		fZoneAlpha = CHud::m_ZoneFadeTimer / 1000.0f * 255.0f;
		break;
	case 3:
		FadeNameOut(CHud::m_ZoneState, CHud::m_ZoneFadeTimer);
		fZoneAlpha = CHud::m_ZoneFadeTimer / 1000.0f * 255.0f;
		break;
	case 4:
		FadeOldZoneNameOut(fZoneAlpha);
		break;
	default:
		break;

	}
}

static void
SetStyleOfZoneName()
{
	CFont::SetJustifyOff();
	CFont::SetPropOn();
	CFont::SetBackgroundOff();

	if (FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_SPANISH)
		CFont::SetScale(SCREEN_SCALE_X(1.2f * 0.8f), SCREEN_SCALE_Y(1.2f));
	else
		CFont::SetScale(SCREEN_SCALE_X(1.2f), SCREEN_SCALE_Y(1.2f));
}

static void
StartNewZoneName()
{
	if (CHud::m_pZoneName != CHud::m_pLastZoneName) {
		switch (CHud::m_ZoneState) {
		case 0:
			CHud::m_ZoneState = 2;
			CHud::m_ZoneToPrint = CHud::m_pZoneName;
			CHud::m_ZoneNameTimer = 0;
			CHud::m_ZoneFadeTimer = 0;
			break;
		case 1:
		case 2:
		case 3:
		case 4:
			CHud::m_ZoneNameTimer = 5;
			CHud::m_ZoneState = 4;
			break;
		default:
			break;
		}
		CHud::m_pLastZoneName = CHud::m_pZoneName;
	}
}

static void
EndVehicleNameInTime(void)
{
	if (CHud::m_VehicleNameTimer > 10000) {
		CHud::m_VehicleFadeTimer = 1000;
		CHud::m_VehicleState = 3;
	}
}

static void
PrintVehicleName(float fVehicleAlpha)
{
	CHud::m_VehicleNameTimer += CTimer::GetTimeStepInMilliseconds();
	CFont::SetJustifyOff();
	CFont::SetPropOn();
	CFont::SetBackgroundOff();

	if (FrontEndMenuManager.m_PrefsLanguage != CMenuManager::LANGUAGE_ITALIAN && FrontEndMenuManager.m_PrefsLanguage != CMenuManager::LANGUAGE_SPANISH)
		CFont::SetScale(SCREEN_SCALE_X(1.2f), SCREEN_SCALE_Y(1.2f));
	else
		CFont::SetScale(SCREEN_SCALE_X(1.2f * 0.85f), SCREEN_SCALE_Y(1.2f));

	PrintNameAtBottom(CHud::m_pVehicleNameToPrint, VEHICLE_Y, CRGBA(VEHICLE_COLOR.r, VEHICLE_COLOR.g, VEHICLE_COLOR.b, fVehicleAlpha));
}

static void
FadeVehicleName(float &fVehicleAlpha)
{
	switch (CHud::m_VehicleState) {
	case 1:
		EndVehicleNameInTime();
		fVehicleAlpha = 255.0f;
		break;
	case 2:
		FadeNameIn(CHud::m_VehicleState, CHud::m_VehicleFadeTimer);
		fVehicleAlpha = CHud::m_VehicleFadeTimer / 1000.0f * 255.0f;
		break;
	case 3:
		FadeNameOut(CHud::m_VehicleState, CHud::m_VehicleFadeTimer);
		fVehicleAlpha = CHud::m_VehicleFadeTimer / 1000.0f * 255.0f;
		break;
	case 4:
		FadeOldVehicleNameOut(fVehicleAlpha);
		break;
	default:
		break;
	}
}

static void
ShowVehicleName(void)
{
	float fVehicleAlpha = 0.0f;

	FadeVehicleName(fVehicleAlpha);

#ifndef HUD_ENHANCEMENTS
	if (!CHud::m_Message[0])
#else
	if (!CHud::m_Message[0] && !CHud::m_BigMessage[2][0]) // Hide vehicle name if wasted/busted text is displaying
#endif
	{
		PrintVehicleName(fVehicleAlpha);
	}
}

void
DrawVehicleName(void)
{
	if (CHud::m_pVehicleName) {
		StartNewVehicleName();

		if (CHud::m_VehicleState) {
			ShowVehicleName();
		}
	}
	else {
		ForgetVehicleName();
	}
}

static void
PrintZoneName(float fZoneAlpha)
{
	CHud::m_ZoneNameTimer += CTimer::GetTimeStepInMilliseconds();
	SetStyleOfZoneName();

	PrintNameAtBottom(CHud::m_ZoneToPrint, ZONE_Y, CRGBA(ZONE_COLOR.r, ZONE_COLOR.g, ZONE_COLOR.b, fZoneAlpha));
}

void
DrawZoneName(void)
{
	if (CHud::m_pZoneName) {
		float fZoneAlpha = 255.0f;

		StartNewZoneName();

		if (CHud::m_ZoneState) {
			FadeZoneName(fZoneAlpha);

#ifndef HUD_ENHANCEMENTS
			if (!CHud::m_Message[0])
#else
			if (!CHud::m_Message[0] && !CHud::m_BigMessage[2][0]) // Hide zone name if wasted/busted text is displaying
#endif
			{
				PrintZoneName(fZoneAlpha);
			}
		}
	}
}
