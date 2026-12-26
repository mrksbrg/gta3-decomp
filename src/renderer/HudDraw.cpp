#include "common.h"
#include "Camera.h"
#include "DMAudio.h"
#include "Clock.h"
#include "Darkel.h"
#include "Hud.h"
#include "Messages.h"
#include "Frontend.h"
#include "Font.h"
#include "Pad.h"
#include "Radar.h"
#include "Replay.h"
#include "Wanted.h"
#include "Sprite.h"
#include "Sprite2d.h"
#include "Text.h"
#include "Timer.h"
#include "Script.h"
#include "TxdStore.h"
#include "User.h"
#include "World.h"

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

#ifdef FIX_BUGS
#define TIMER_RIGHT_OFFSET 34.0f // Taken from VC frenzy timer
#define BIGMESSAGE_Y_OFFSET 18.0f
#else
#define TIMER_RIGHT_OFFSET 27.0f
#define BIGMESSAGE_Y_OFFSET 20.0f
#endif

#if defined(PS2_HUD) && !defined(FIX_BUGS)
	#define SCREEN_SCALE_X_PC(a) (a)
	#define SCREEN_SCALE_Y_PC(a) (a)
	#define SCALE_AND_CENTER_X_PC(a) (a)
#else
	#define SCREEN_SCALE_X_PC(a) SCREEN_SCALE_X(a)
	#define SCREEN_SCALE_Y_PC(a) SCREEN_SCALE_Y(a)
	#define SCALE_AND_CENTER_X_PC(a) SCALE_AND_CENTER_X(a)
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

#ifdef FIX_BUGS
#define FRAMECOUNTER CTimer::GetLogicalFrameCounter()
#else
#define FRAMECOUNTER CTimer::GetFrameCounter()
#endif

extern CRGBA MONEY_COLOR;
extern CRGBA AMMO_COLOR;
extern CRGBA HEALTH_COLOR;
extern CRGBA ARMOUR_COLOR;
extern CRGBA WANTED_COLOR;
extern CRGBA ZONE_COLOR;
extern CRGBA VEHICLE_COLOR;
extern CRGBA CLOCK_COLOR;
extern CRGBA TIMER_COLOR;
extern CRGBA COUNTER_COLOR;
extern CRGBA PAGER_COLOR;
extern CRGBA RADARDISC_COLOR;
extern CRGBA BIGMESSAGE_COLOR;
extern CRGBA WASTEDBUSTED_COLOR;
extern float BigMessageInUse[6];
extern float BigMessageX[6];
extern float BigMessageAlpha[6];
extern int16 PagerOn;
extern float PagerXOffset;
extern int16 PagerSoundPlayed;
extern bool CounterOnLastFrame;
extern uint16 CounterFlashTimer;
extern bool TimerOnLastFrame;
extern uint16 TimerFlashTimer;
extern RwTexture *gpRocketSightTex;

static void
SlidePagerIn(void)
{
	if (PagerXOffset > 0.0f) {
		float fStep = PagerXOffset * 0.1f;
		if (fStep > 10.0f)
			fStep = 10.0f;
		PagerXOffset -= fStep * CTimer::GetTimeStep();
	}
	if (!PagerSoundPlayed) {
		DMAudio.PlayFrontEndSound(SOUND_PAGER, 0);
		PagerSoundPlayed = 1;
	}
}

static void
PrintCounterNumber(wchar *sTimer)
{
	AsciiToUnicode(CUserDisplay::OnscnTimer.m_sEntries[0].m_bCounterBuffer, sTimer);
	CFont::SetPropOn();
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
	CFont::SetCentreOff();
	CFont::SetRightJustifyOn();
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
	CFont::SetColor(CRGBA(244, 20, 20, 255));
	CFont::SetWrapx(SCREEN_STRETCH_X(DEFAULT_SCREEN_WIDTH));
	CFont::SetPropOff();
	CFont::SetBackGroundOnlyTextOn();
	CFont::SetColor(CRGBA(0, 0, 0, 255));
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) + SCREEN_SCALE_X_FIX(2.0f), SCREEN_SCALE_Y(132.0f) + SCREEN_SCALE_Y_FIX(2.0f), sTimer);
	CFont::SetColor(COUNTER_COLOR);
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET), SCREEN_SCALE_Y(132.0f), sTimer);
}

static void
StepPager(void)
{
	if (!PagerOn) {
		PagerOn = 1;
		PagerXOffset = 150.0f;
	}
	if (PagerOn == 1) {
		SlidePagerIn();
	}
	else if (PagerOn == 2) {
		float fStep = PagerXOffset * 0.1f;
		if (fStep < 2.0f)
			fStep = 2.0f;
		PagerXOffset += fStep;
		if (PagerXOffset > 150.0f) {
			PagerXOffset = 150.0f;
			PagerOn = 0;
		}
	}
}

static bool
CanDraw3dMarkers()
{
	return CHud::m_Wants_To_Draw_3dMarkers && !TheCamera.m_WideScreenOn && !CHud::m_BigMessage[0][0] && !CHud::m_BigMessage[2][0];
}

static void
FadeOutBigMessage()
{
	if (BigMessageInUse[0] >= 120.0f) {
		BigMessageInUse[0] = 120.0f;
		BigMessageAlpha[0] -= (CTimer::GetTimeStepInMilliseconds() * 0.3f);
	}

	if (BigMessageAlpha[0] <= 0.0f) {
		CHud::m_BigMessage[0][0] = 0;
		BigMessageAlpha[0] = 0.0f;
	}
}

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
DrawMoney(char *sTemp, wchar *sPrint)
{
	sprintf(sTemp, "$%08d", CWorld::Players[CWorld::PlayerInFocus].m_nVisibleMoney);
	AsciiToUnicode(sTemp, sPrint);

	CFont::SetPropOff();
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
	CFont::SetCentreOff();
	CFont::SetRightJustifyOn();
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetBackGroundOnlyTextOff();
	CFont::SetFontStyle(FONT_HEADING);
	CFont::SetPropOff();
	CFont::SetColor(CRGBA(0, 0, 0, 255));
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(MONEY_X) + SCREEN_SCALE_X_FIX(2.0f), SCREEN_SCALE_Y(43.0f) + SCREEN_SCALE_Y_FIX(2.0f), sPrint);
	CFont::SetColor(MONEY_COLOR);
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(MONEY_X), SCREEN_SCALE_Y(43.0f), sPrint);
}

static void
PrintAmmoToString(int32 WeaponType, char *sTemp)
{
	int32 AmmoAmount = CWeaponInfo::GetWeaponInfo(FindPlayerPed()->GetWeapon()->m_eWeaponType)->m_nAmountofAmmunition;
	int32 AmmoInClip = FindPlayerPed()->m_weapons[FindPlayerPed()->m_currentWeapon].m_nAmmoInClip;
	int32 TotalAmmo = FindPlayerPed()->m_weapons[FindPlayerPed()->m_currentWeapon].m_nAmmoTotal;
	int32 Ammo, Clip;

	if (AmmoAmount <= 1 || AmmoAmount >= 1000)
		sprintf(sTemp, "%d", TotalAmmo);
	else {
		if (WeaponType == WEAPONTYPE_FLAMETHROWER) {
			Clip = AmmoInClip / 10;

			Ammo = Min((TotalAmmo - AmmoInClip) / 10, 9999);
		}
		else {
			Clip = AmmoInClip;

			Ammo = Min(TotalAmmo - AmmoInClip, 9999);
		}

		sprintf(sTemp, "%d-%d", Ammo, Clip);
	}
}

static void
DrawWeaponIcon(int32 WeaponType)
{
	CHud::Sprites[WeaponType].Draw(
		CRect(
			SCREEN_SCALE_FROM_RIGHT(WEAPON_X),
			SCREEN_SCALE_Y(27.0f),
			SCREEN_SCALE_FROM_RIGHT(WEAPON_X)+SCREEN_SCALE_X(64.0f),
			SCREEN_SCALE_Y(27.0f)+SCREEN_SCALE_Y(64.0f)),
		CRGBA(255, 255, 255, 255),
		0.015f,
		0.015f,
		1.0f,
		0.0f,
		0.015f,
		1.0f,
		1.0f,
		1.0f);
}

static bool
IsAmmoShown(int32 WeaponType)
{
	return !CDarkel::FrenzyOnGoing() && WeaponType != WEAPONTYPE_UNARMED && WeaponType != WEAPONTYPE_BASEBALLBAT;
}

static void
DrawAmmo(int32 WeaponType, wchar *sPrint)
{
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.4f), SCREEN_SCALE_Y(0.6f));
	CFont::SetJustifyOff();
	CFont::SetCentreOn();
	CFont::SetCentreSize(SCREEN_WIDTH);
	CFont::SetPropOn();
	CFont::SetFontStyle(FONT_BANK);

	if (IsAmmoShown(WeaponType)) {
		CFont::SetColor(AMMO_COLOR);
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(AMMO_X), SCREEN_SCALE_Y(73.0f), sPrint);
	}
}

static bool
IsStarLit(int i)
{
	return FindPlayerPed()->m_pWanted->GetWantedLevel() > i
		&& (CTimer::GetTimeInMilliseconds() > FindPlayerPed()->m_pWanted->m_nLastWantedLevelChange
			+ 2000 || FRAMECOUNTER & 4);
}

static void
DrawWantedLevel(wchar *sPrintIcon)
{
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
	CFont::SetJustifyOff();
	CFont::SetCentreOff();
	CFont::SetRightJustifyOff();
	CFont::SetPropOn();
	CFont::SetFontStyle(FONT_HEADING);

	AsciiToUnicode("]", sPrintIcon);
	
	float fStarsX = SCREEN_SCALE_FROM_RIGHT(STARS_X);

	for (int i = 0; i < 6; i++) {
		CFont::SetColor(CRGBA(0, 0, 0, 255));
		CFont::PrintString(fStarsX + SCREEN_SCALE_X_FIX(2.0f), SCREEN_SCALE_Y(87.0f) + SCREEN_SCALE_Y_FIX(2.0f), sPrintIcon);

		if (IsStarLit(i)) {

			CFont::SetColor(WANTED_COLOR);
			CFont::PrintString(fStarsX, SCREEN_SCALE_Y(87.0f), sPrintIcon);
		}
		
		fStarsX -= SCREEN_SCALE_X(23.0f);
	}
}

static void
DrawClock(char *sTemp, wchar *sPrint)
{
	CFont::SetJustifyOff();
	CFont::SetCentreOff();
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
	CFont::SetBackGroundOnlyTextOff();
	CFont::SetPropOff();
	CFont::SetFontStyle(FONT_HEADING);
	CFont::SetRightJustifyOn();
	CFont::SetRightJustifyWrap(0.0f);

	sprintf(sTemp, "%02d:%02d", CClock::GetHours(), CClock::GetMinutes());
	AsciiToUnicode(sTemp, sPrint);

	CFont::SetColor(CRGBA(0, 0, 0, 255));
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(CLOCK_X) + SCREEN_SCALE_X_FIX(2.0f), SCREEN_SCALE_Y(22.0f) + SCREEN_SCALE_Y_FIX(2.0f), sPrint);
	CFont::SetColor(CLOCK_COLOR);
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(CLOCK_X), SCREEN_SCALE_Y(22.0f), sPrint);
}

static void
DrawCounterBar(int counter)
{
	CSprite2d::DrawRect
	(
		CRect
		(
			SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) - SCREEN_SCALE_X(100.0f) / 2 + SCREEN_SCALE_X_FIX(4.0f),
			SCREEN_SCALE_Y(132.0f) + SCREEN_SCALE_Y(8.0f),
			SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) + SCREEN_SCALE_X_FIX(4.0f),
			SCREEN_SCALE_Y(132.0f) + SCREEN_SCALE_Y_PC(11.0f) + SCREEN_SCALE_Y(8.0f)
		),
		CRGBA(0, 106, 164, 80)
	);
	
	CSprite2d::DrawRect
	(
		CRect
		(
			SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) - SCREEN_SCALE_X(100.0f) / 2 + SCREEN_SCALE_X_FIX(4.0f), 
			SCREEN_SCALE_Y(132.0f) + SCREEN_SCALE_Y(8.0f),
			SCREEN_SCALE_X_PC((float)counter) / 2.0f + SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) - SCREEN_SCALE_X(100.0f) / 2.0f + SCREEN_SCALE_X_FIX(4.0f),
			SCREEN_SCALE_Y(132.0f) + SCREEN_SCALE_Y_PC(11.0f) + SCREEN_SCALE_Y(8.0f)
		),
		CRGBA(0, 106, 164, 255)
	);
}

static void
DrawPager()
{
	StepPager();
	CHud::Sprites[HUD_PAGER].Draw(CRect(SCREEN_SCALE_X(26.0f) - SCREEN_SCALE_X_FIX(PagerXOffset), SCREEN_SCALE_Y(27.0f), SCREEN_SCALE_X(160.0f) + SCREEN_SCALE_X(26.0f) - SCREEN_SCALE_X_FIX(PagerXOffset), SCREEN_SCALE_Y(80.0f) + SCREEN_SCALE_Y(27.0f)), CRGBA(255, 255, 255, 255));		
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.84f), SCREEN_SCALE_Y(1.0f));
	CFont::SetColor(PAGER_COLOR);
	CFont::SetRightJustifyOff();
	CFont::SetBackgroundOff();
	CFont::SetCentreOff();
	CFont::SetWrapx(SCREEN_STRETCH_X(DEFAULT_SCREEN_WIDTH));
	CFont::SetJustifyOff();
	CFont::SetPropOff();
	CFont::SetFontStyle(FONT_PAGER);
	CFont::PrintString(SCREEN_SCALE_X(52.0f) - SCREEN_SCALE_X_FIX(PagerXOffset), SCREEN_SCALE_Y(54.0f), CHud::m_PagerMessage);
}

static void
PrintWastedBusted()
{
	CFont::SetPropOn();
	CFont::SetRightJustifyOn();
	CFont::SetFontStyle(FONT_HEADING);

	CFont::SetColor(CRGBA(0, 0, 0, BigMessageAlpha[2]*0.75f));
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(20.0f) + SCREEN_SCALE_X_FIX(4.0f), SCREEN_SCALE_FROM_BOTTOM(WASTEDBUSTED_Y) + SCREEN_SCALE_Y(4.0f), CHud::m_BigMessage[2]);
	CFont::SetColor(CRGBA(WASTEDBUSTED_COLOR.r, WASTEDBUSTED_COLOR.g, WASTEDBUSTED_COLOR.b, BigMessageAlpha[2]));
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(20.0f), SCREEN_SCALE_FROM_BOTTOM(WASTEDBUSTED_Y), CHud::m_BigMessage[2]);
}

static void
DrawSniperSight(CRect &rect)
{
	// Sniper
	rect.left = SCREEN_WIDTH/2 - SCREEN_SCALE_X(210.0f);
	rect.top = SCREEN_HEIGHT/2 - SCREEN_SCALE_Y(210.0f);
	rect.right = SCREEN_WIDTH/2;
	rect.bottom = SCREEN_HEIGHT/2;
	CHud::Sprites[HUD_SITESNIPER].Draw(CRect(rect), CRGBA(255, 255, 255, 255),
		0.01f, 0.01f,  1.0f, 0.0f,  0.01f, 1.0f,  1.0f, 1.0f);

	rect.left = SCREEN_WIDTH/2;
	rect.top = SCREEN_HEIGHT/2 - SCREEN_SCALE_Y(210.0f);
	rect.right = SCREEN_WIDTH/2 + SCREEN_SCALE_X(210.0f);
	rect.bottom = SCREEN_HEIGHT/2;
	CHud::Sprites[HUD_SITESNIPER].Draw(CRect(rect), CRGBA(255, 255, 255, 255),
		0.99f, 0.0f,  0.01f, 0.01f,  0.99f, 1.0f,  0.01f, 1.0f);

	rect.left = SCREEN_WIDTH/2 - SCREEN_SCALE_X(210.0f);
	rect.top = SCREEN_HEIGHT/2;
	rect.right = SCREEN_WIDTH/2;
	rect.bottom = SCREEN_HEIGHT/2 + SCREEN_SCALE_Y(210.0f);
	CHud::Sprites[HUD_SITESNIPER].Draw(CRect(rect), CRGBA(255, 255, 255, 255),
		0.01f, 0.99f,  1.0f, 0.99f,  0.01f, 0.01f,  1.0f, 0.01f);

	rect.left = SCREEN_WIDTH/2;
	rect.top = SCREEN_HEIGHT/2;
	rect.right = SCREEN_WIDTH/2 + SCREEN_SCALE_X(210.0f);
	rect.bottom = SCREEN_HEIGHT/2 + SCREEN_SCALE_Y(210.0f);
	CHud::Sprites[HUD_SITESNIPER].Draw(CRect(rect), CRGBA(255, 255, 255, 255),
		0.99f, 0.99f,  0.01f, 0.99f,  0.99f, 0.01f,  0.01f, 0.01f);
}

static void
SetStyleOfIntroText(intro_text_line &line)
{
	if (line.m_bJustify)
		CFont::SetJustifyOn();
	else
		CFont::SetJustifyOff();

	if (line.m_bRightJustify)
		CFont::SetRightJustifyOn();
	else
		CFont::SetRightJustifyOff();

	if (line.m_bCentered)
		CFont::SetCentreOn();
	else
		CFont::SetCentreOff();

	CFont::SetWrapx(SCALE_AND_CENTER_X_PC(line.m_fWrapX));
	
	CFont::SetCentreSize(SCREEN_SCALE_X_PC(line.m_fCenterSize));
	
	if (line.m_bBackground)
		CFont::SetBackgroundOn();
	else
		CFont::SetBackgroundOff();

	CFont::SetBackgroundColor(line.m_sBackgroundColor);

	if (line.m_bBackgroundOnly)
		CFont::SetBackGroundOnlyTextOn();
	else
		CFont::SetBackGroundOnlyTextOff();

	if (line.m_bTextProportional)
		CFont::SetPropOn();
	else
		CFont::SetPropOff();

	CFont::SetFontStyle(FONT_LOCALE(line.m_nFont));
}

static void
SlideBigMessageIn()
{
	BigMessageX[0] += SCREEN_SCALE_X_FIX(CTimer::GetTimeStepInMilliseconds() * 0.3f);
	BigMessageAlpha[0] += (CTimer::GetTimeStepInMilliseconds() * 0.3f);

	if (BigMessageAlpha[0] > 255.0f)
		BigMessageAlpha[0] = 255.0f;
}

static void
StepFlash(bool &wasOnLastFrame, uint16 &flashTimer)
{
	if (!wasOnLastFrame)
		flashTimer = 1;

	wasOnLastFrame = true;

	if (flashTimer) {
		if (++flashTimer > 50)
			flashTimer = 0;
	}
}

static void
DrawTimer(wchar *sTimer)
{
	StepFlash(TimerOnLastFrame, TimerFlashTimer);

	if (FRAMECOUNTER & 4 || !TimerFlashTimer) {
		AsciiToUnicode(CUserDisplay::OnscnTimer.m_sEntries[0].m_bTimerBuffer, sTimer);
		CFont::SetPropOn();
		CFont::SetBackgroundOff();
		CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
		CFont::SetRightJustifyOn();
		CFont::SetRightJustifyWrap(0.0f);
		CFont::SetFontStyle(FONT_LOCALE(FONT_HEADING));
		CFont::SetPropOff();
		CFont::SetBackGroundOnlyTextOn();
		CFont::SetColor(CRGBA(0, 0, 0, 255));
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) + SCREEN_SCALE_X_FIX(2.0f), SCREEN_SCALE_Y(110.0f) + SCREEN_SCALE_Y_FIX(2.0f), sTimer);
		CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
		CFont::SetColor(TIMER_COLOR);
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET), SCREEN_SCALE_Y(110.0f), sTimer);

		if (CUserDisplay::OnscnTimer.m_sEntries[0].m_aTimerText[0]) {
			CFont::SetPropOn();
			CFont::SetColor(CRGBA(0, 0, 0, 255));
			CFont::SetScale(SCREEN_SCALE_X(0.8f * 0.8f), SCREEN_SCALE_Y(1.35f));
			CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) - SCREEN_SCALE_X(80.0f) + SCREEN_SCALE_X(2.0f), SCREEN_SCALE_Y(110.0f) + SCREEN_SCALE_Y_FIX(2.0f), TheText.Get(CUserDisplay::OnscnTimer.m_sEntries[0].m_aTimerText));
			CFont::SetColor(TIMER_COLOR);
			CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) - SCREEN_SCALE_X(80.0f), SCREEN_SCALE_Y(110.0f), TheText.Get(CUserDisplay::OnscnTimer.m_sEntries[0].m_aTimerText));
		}
	}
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

static bool
IsRadarVisible()
{
	return CHud::m_ItemToFlash == ITEM_RADAR && FRAMECOUNTER & 8 || CHud::m_ItemToFlash != ITEM_RADAR;
}

static void
StartNewVehicleName()
{
	if (CHud::m_pVehicleName != CHud::m_pLastVehicleName) {
		switch (CHud::m_VehicleState) {
		case 0:
			CHud::m_VehicleState = 2;
			CHud::m_pVehicleNameToPrint = CHud::m_pVehicleName;
			CHud::m_VehicleNameTimer = 0;
			CHud::m_VehicleFadeTimer = 0;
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
FadeInWastedBusted()
{
	BigMessageAlpha[2] += (CTimer::GetTimeStepInMilliseconds() * 0.4f);

	if (BigMessageAlpha[2] > 255.0f)
		BigMessageAlpha[2] = 255.0f;
}

static void
SetStyleOfHealth()
{
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
	CFont::SetJustifyOff();
	CFont::SetCentreOff();
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetRightJustifyOn();
	CFont::SetPropOff();
	CFont::SetFontStyle(FONT_HEADING);
}

static void
ResetTimerFlash()
{
	if (!CUserDisplay::OnscnTimer.m_sEntries[0].m_bTimerProcessed)
		TimerOnLastFrame = false;
	if (!CUserDisplay::OnscnTimer.m_sEntries[0].m_bCounterProcessed)
		CounterOnLastFrame = false;
}

static void
PrintCounterText()
{
	if (CUserDisplay::OnscnTimer.m_sEntries[0].m_aCounterText[0]) {
		CFont::SetPropOn();
		CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
		CFont::SetColor(CRGBA(0, 0, 0, 255));
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) - SCREEN_SCALE_X(61.0f) + SCREEN_SCALE_X(2.0f), SCREEN_SCALE_Y(132.0f) + SCREEN_SCALE_Y_FIX(2.0f), TheText.Get(CUserDisplay::OnscnTimer.m_sEntries[0].m_aCounterText));
		CFont::SetColor(COUNTER_COLOR);
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(TIMER_RIGHT_OFFSET) - SCREEN_SCALE_X(61.0f), SCREEN_SCALE_Y(132.0f), TheText.Get(CUserDisplay::OnscnTimer.m_sEntries[0].m_aCounterText));
	}
}

static bool
IsTextBeforeFade(int i)
{
	return CTheScripts::IntroTextLines[i].m_Text[0] && CTheScripts::IntroTextLines[i].m_bTextBeforeFade;
}

static void
SetStyleOfSubtitles()
{
	CFont::SetJustifyOff();
	CFont::SetBackgroundOff();
	CFont::SetBackgroundColor(CRGBA(0, 0, 0, 128));
	CFont::SetScale(SCREEN_SCALE_X_PC(0.48f), SCREEN_SCALE_Y_PC(1.12f));
	CFont::SetCentreOn();
	CFont::SetPropOn();
	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
}

static void
SetStyleOfMissionResult()
{
	CFont::SetPropOn();
	CFont::SetCentreOn();
	CFont::SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH - 25));
	CFont::SetColor(CRGBA(255, 255, 0, 255));
	CFont::SetFontStyle(FONT_HEADING);
}

static void
RestoreAfterCrossHair()
{
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
}

static void
BlendRocketSight()
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpRocketSightTex));
}

static void
StartMissionResult()
{
	BigMessageAlpha[0] = 0.0f;
	BigMessageX[0] = SCALE_AND_CENTER_X_FIX(-60.0f);
	BigMessageInUse[0] = 1.0f;
}

static void
DrawM16Sight(CRect &rect)
{
	rect.left = (SCREEN_WIDTH / 2) - SCREEN_SCALE_X(32.0f);
	rect.top = (SCREEN_HEIGHT / 2) - SCREEN_SCALE_Y(32.0f);
	rect.right = (SCREEN_WIDTH / 2) + SCREEN_SCALE_X(32.0f);
	rect.bottom = (SCREEN_HEIGHT / 2) + SCREEN_SCALE_Y(32.0f);
	CHud::Sprites[HUD_SITEM16].Draw(CRect(rect), CRGBA(255, 255, 255, 255),
		0.0f, 0.0f,  1.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f);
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
StepPagerState()
{
	if (!CHud::m_PagerMessage[0] && PagerOn == 1) {
		PagerSoundPlayed = false;
		PagerOn = 2;
	}
}

static bool
IsIconShownAfterLoss(uint32 timeOfLoss, uint32 blinkFrames)
{
	return !timeOfLoss || CTimer::GetTimeInMilliseconds() > timeOfLoss + 2000 || FRAMECOUNTER & blinkFrames;
}

static bool
IsItemShown(int32 item)
{
	return CHud::m_ItemToFlash == item && FRAMECOUNTER & 8 || CHud::m_ItemToFlash != item;
}

static bool
IsHealthShown()
{
	return FindPlayerPed()->m_fHealth >= 10
		|| FindPlayerPed()->m_fHealth < 10 && FRAMECOUNTER & 8;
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

#ifdef GTA_PC
static bool
HasCrossHair(int32 WeaponType)
{
	return (WeaponType >= WEAPONTYPE_COLT45 && WeaponType <= WEAPONTYPE_M16) || WeaponType == WEAPONTYPE_FLAMETHROWER;
}
#endif

#ifdef GTA_PC
static bool
IsFirstPersonRunabout(int32 Mode)
{
	return Mode == CCam::MODE_M16_1STPERSON_RUNABOUT || Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT || Mode == CCam::MODE_SNIPER_RUNABOUT;
}
#endif

static bool
IsLowHealthBlinking()
{
	return FindPlayerPed()->m_fHealth < 10 && FRAMECOUNTER & 8;
}


#ifdef GTA_PC
static bool
CanAimWithMouse(int32 Mode)
{
	return TheCamera.Cams[TheCamera.ActiveCam].Using3rdPersonMouseCam() &&
		(!CPad::GetPad(0)->GetLookBehindForPed() || TheCamera.m_bPlayerIsInGarage) || Mode == CCam::MODE_1STPERSON_RUNABOUT;
}
#endif


static void
PrintHealth(wchar *sPrint, wchar *sPrintIcon)
{
	CFont::SetColor(CRGBA(0, 0, 0, 255));
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(HEALTH_X) + SCREEN_SCALE_X_FIX(2.0f), SCREEN_SCALE_Y(65.0f) + SCREEN_SCALE_Y_FIX(2.0f), sPrint);

	if (IsIconShownAfterLoss(CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastHealthLoss, 4))
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(HEALTH_X) + SCREEN_SCALE_X_FIX(2.0f) - SCREEN_SCALE_X(56.0f) + SCREEN_SCALE_X(2.0f), SCREEN_SCALE_Y(65.0f) + SCREEN_SCALE_Y_FIX(2.0f), sPrintIcon);
				
	CFont::SetColor(HEALTH_COLOR);

	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(HEALTH_X), SCREEN_SCALE_Y(65.0f), sPrint);

	if (IsIconShownAfterLoss(CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastHealthLoss, 4))
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(HEALTH_X) + SCREEN_SCALE_X_FIX(2.0f) - SCREEN_SCALE_X(56.0f), SCREEN_SCALE_Y(65.0f), sPrintIcon);
}

static void
PrintArmour(wchar *sPrint, wchar *sPrintIcon)
{
	CFont::SetColor(CRGBA(0, 0, 0, 255));
	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(182.0f) + SCREEN_SCALE_X_FIX(2.0f), SCREEN_SCALE_Y(65.0f) + SCREEN_SCALE_Y_FIX(2.0f), sPrint);

	if (IsIconShownAfterLoss(CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastArmourLoss, 4))
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(182.0f) + SCREEN_SCALE_X_FIX(2.0f) - SCREEN_SCALE_X(54.0f) + SCREEN_SCALE_X(2.0f), SCREEN_SCALE_Y(65.0f) + SCREEN_SCALE_Y_FIX(2.0f), sPrintIcon);

	CFont::SetColor(ARMOUR_COLOR);

	CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(182.0f), SCREEN_SCALE_Y(65.0f), sPrint);

	if (IsIconShownAfterLoss(CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastArmourLoss, 1)) {					
		CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(182.0f) - SCREEN_SCALE_X(54.0f) + SCREEN_SCALE_X(2.0f), SCREEN_SCALE_Y(65.0f), sPrintIcon);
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
FillIntroRectangle(intro_script_rectangle &IntroRect)
{
	CRect rect (
		IntroRect.m_sRect.left,
		IntroRect.m_sRect.bottom,
		IntroRect.m_sRect.right,
		IntroRect.m_sRect.top );

	CSprite2d::DrawRect(rect, IntroRect.m_sColor);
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
SetFontOfWastedBusted()
{
	CFont::SetBackgroundOff();

	if (CGame::frenchGame || CGame::germanGame)
		CFont::SetScale(SCREEN_SCALE_X_PC(1.4f), SCREEN_SCALE_Y_PC(1.4f));
	else
		CFont::SetScale(SCREEN_SCALE_X_PC(2.0f), SCREEN_SCALE_Y_PC(2.0f));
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

#ifdef GTA_PC
static void
ShowCrossHairWithMouse(bool &DrawCrossHairPC, int32 WeaponType, int32 Mode)
{
	if (IsFirstPersonRunabout(Mode))
		DrawCrossHairPC = true;

	/*
		Draw Crosshairs
	*/
	if (CanAimWithMouse(Mode)) {
		if (FindPlayerPed() && !FindPlayerPed()->EnteringCar()) {
			if (HasCrossHair(WeaponType))
				DrawCrossHairPC = true;
		}
	}
}
#endif

static void
SetFontOfMissionResult()
{
	CFont::SetJustifyOff();
	CFont::SetBackgroundOff();
	CFont::SetBackGroundOnlyTextOff();

	if (CGame::frenchGame || CGame::germanGame)
		CFont::SetScale(SCREEN_SCALE_X_PC(1.8f), SCREEN_SCALE_Y_PC(1.8f));
	else
		CFont::SetScale(SCREEN_SCALE_X_PC(1.8f), SCREEN_SCALE_Y_PC(1.8f));

	SetStyleOfMissionResult();
}

static void
DrawWastedBusted()
{
	if (CHud::m_BigMessage[2][0]) {
		if (BigMessageInUse[2] != 0.0f) {
			FadeInWastedBusted();

			SetFontOfWastedBusted();

			PrintWastedBusted();
		}
		else {
			BigMessageAlpha[2] = 0.0f;
			BigMessageInUse[2] = 1.0f;
		}
	}
	else {
		BigMessageInUse[2] = 0.0f;
	}
}

#ifdef GTA_PC
static void
DrawThirdPersonSight(CRect &rect, float f3rdX, float f3rdY, float size)
{
	rect.left = f3rdX - SCREEN_SCALE_X(32.0f * size);
	rect.top = f3rdY - SCREEN_SCALE_Y(32.0f  * size);
	rect.right = f3rdX + SCREEN_SCALE_X(32.0f * size);
	rect.bottom = f3rdY + SCREEN_SCALE_Y(32.0f  * size);

	CHud::Sprites[HUD_SITEM16].Draw(CRect(rect), CRGBA(255, 255, 255, 255),
		0.0f, 0.0f,  1.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f);
}
#endif

static void
DrawRectanglesOfScript(void)
{
	for (int i = 0; i < ARRAY_SIZE(CTheScripts::IntroRectangles); i++) {
		intro_script_rectangle &IntroRect = CTheScripts::IntroRectangles[i];

		// Yeah, top and bottom changed place. R* vision
		if (IntroRect.m_bIsUsed && IntroRect.m_bBeforeFade) {
			if (IntroRect.m_nTextureId >= 0) {
				CRect rect (
					IntroRect.m_sRect.left,
					IntroRect.m_sRect.bottom,
					IntroRect.m_sRect.right,
					IntroRect.m_sRect.top );

				CTheScripts::ScriptSprites[IntroRect.m_nTextureId].Draw(rect, IntroRect.m_sColor);
			}
			else {
				FillIntroRectangle(IntroRect);
			}
		}
	}
}

static bool
AimsHeldWeapon(int32 Mode)
{
	return Mode == CCam::MODE_SNIPER || Mode == CCam::MODE_ROCKETLAUNCHER || Mode == CCam::MODE_M16_1STPERSON;
}

#ifdef GTA_PC
static void
DrawSightForWeapon(CRect &rect, float x, float y, int32 WeaponType)
{
	if (FindPlayerPed() && WeaponType == WEAPONTYPE_M16) {
		DrawThirdPersonSight(rect, x, y, 0.6f);
	}
	else {
		DrawThirdPersonSight(rect, x, y, 0.4f);
	}
}
#endif

static void
EndVehicleNameInTime(void)
{
	if (CHud::m_VehicleNameTimer > 10000) {
		CHud::m_VehicleFadeTimer = 1000;
		CHud::m_VehicleState = 3;
	}
}

static void
DrawCounter(wchar *sTimer)
{
	if (CUserDisplay::OnscnTimer.m_sEntries[0].m_bCounterProcessed) {
		StepFlash(CounterOnLastFrame, CounterFlashTimer);

		if (FRAMECOUNTER & 4 || !CounterFlashTimer) {
			if (CUserDisplay::OnscnTimer.m_sEntries[0].m_nType == COUNTER_DISPLAY_NUMBER) {
				PrintCounterNumber(sTimer);
			} else {
				int counter = atoi(CUserDisplay::OnscnTimer.m_sEntries[0].m_bCounterBuffer);
#ifdef FIX_BUGS
				counter = Min(counter, 100);
#endif
				DrawCounterBar(counter);
			}

			PrintCounterText();
		}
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
DrawVehicleName(void)
{
	if (CHud::m_pVehicleName) {
		float fVehicleAlpha = 0.0f;

		StartNewVehicleName();

		if (CHud::m_VehicleState) {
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

#ifndef HUD_ENHANCEMENTS
			if (!CHud::m_Message[0])
#else
			if (!CHud::m_Message[0] && !CHud::m_BigMessage[2][0]) // Hide vehicle name if wasted/busted text is displaying
#endif
			{
				PrintVehicleName(fVehicleAlpha);
			}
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

static void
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

static void
PrintMissionResult(void)
{
	CFont::SetColor(CRGBA(0, 0, 0, BigMessageAlpha[0]));

#if defined(PS2_HUD) && !defined(FIX_BUGS) // yeah, that's right. ps2 uses y=ScaleX(a)
	CFont::PrintString(SCREEN_WIDTH / 2 + SCREEN_SCALE_X_FIX(2.0f), (SCREEN_WIDTH / 2) - SCREEN_SCALE_X(120.0f) + SCREEN_SCALE_Y_FIX(2.0f), CHud::m_BigMessage[0]);
#else
	CFont::PrintString(SCREEN_WIDTH / 2 + SCREEN_SCALE_X_FIX(2.0f), (SCREEN_HEIGHT / 2) - SCREEN_SCALE_Y(BIGMESSAGE_Y_OFFSET) + SCREEN_SCALE_Y_FIX(2.0f), CHud::m_BigMessage[0]);
#endif
	CFont::SetColor(CRGBA(BIGMESSAGE_COLOR.r, BIGMESSAGE_COLOR.g, BIGMESSAGE_COLOR.b, BigMessageAlpha[0]));
#if defined(PS2_HUD) && !defined(FIX_BUGS) // same
	CFont::PrintString(SCREEN_WIDTH / 2, (SCREEN_WIDTH  / 2) - SCREEN_SCALE_X(120.0f), CHud::m_BigMessage[0]);
#else
	CFont::PrintString(SCREEN_WIDTH / 2, (SCREEN_HEIGHT / 2) - SCREEN_SCALE_Y(18.0f), CHud::m_BigMessage[0]);
#endif
}

static void
DrawMissionResult(void)
{
	if (CHud::m_BigMessage[0][0]) {
		if (BigMessageInUse[0] != 0.0f) {
			SetFontOfMissionResult();

			// Appearently sliding text in here was abandoned very early, since this text is centered now.
#ifdef FIX_BUGS
			if (BigMessageX[0] >= SCALE_AND_CENTER_X(DEFAULT_SCREEN_WIDTH-20))
#else
			if (BigMessageX[0] >= SCREEN_WIDTH-20)
#endif
			{
				BigMessageInUse[0] += CTimer::GetTimeStep();

				FadeOutBigMessage();
			}
			else {
				SlideBigMessageIn();
			}
			PrintMissionResult();
		}
		else {
			StartMissionResult();
		}
	}
	else {
		BigMessageInUse[0] = 0.0f;
	}
}

static void
DrawArmour(char *sTemp, wchar *sPrint, wchar *sPrintIcon)
{
	if (IsItemShown(ITEM_ARMOUR)) {
		CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
		if (FindPlayerPed()->m_fArmour > 1.0f) {
			AsciiToUnicode("[", sPrintIcon);
#ifdef FIX_BUGS
			sprintf(sTemp, "%03d", int32(FindPlayerPed()->m_fArmour + 0.5f));
#else
			sprintf(sTemp, "%03d", (int32)FindPlayerPed()->m_fArmour);
#endif
			AsciiToUnicode(sTemp, sPrint);

			PrintArmour(sPrint, sPrintIcon);
		}
	}
}

static void
PrintHealthOfPlayer(char *sTemp, wchar *sPrint, wchar *sPrintIcon)
{
	if (IsHealthShown()) {

		AsciiToUnicode("{", sPrintIcon);
#ifdef FIX_BUGS
		sprintf(sTemp, "%03d", int32(FindPlayerPed()->m_fHealth + 0.5f));
#else
		sprintf(sTemp, "%03d", (int32)FindPlayerPed()->m_fHealth);
#endif
		AsciiToUnicode(sTemp, sPrint);
		PrintHealth(sPrint, sPrintIcon);
	}
}

static void
DrawRadar(void)
{
	if (IsRadarVisible()) {
		CRadar::DrawMap();
		CRect rect(0.0f, 0.0f, SCREEN_SCALE_X(RADAR_WIDTH), SCREEN_SCALE_Y(RADAR_HEIGHT));
		rect.Translate(SCREEN_SCALE_X_FIX(RADAR_LEFT), SCREEN_SCALE_FROM_BOTTOM(RADAR_BOTTOM + RADAR_HEIGHT));

#ifdef PS2_HUD
#ifdef FIX_BUGS
		rect.Grow(SCREEN_SCALE_X(2.0f), SCREEN_SCALE_X(4.0f), SCREEN_SCALE_Y(2.0f), SCREEN_SCALE_Y(4.0f));
#else
		rect.Grow(2.0f, 4.0f);
#endif
#else
#ifdef FIX_BUGS
		rect.Grow(SCREEN_SCALE_X(4.0f), SCREEN_SCALE_X(4.0f), SCREEN_SCALE_Y(4.0f), SCREEN_SCALE_Y(4.0f));
#else
		rect.Grow(4.0f);
#endif
#endif
		CHud::Sprites[HUD_RADARDISC].Draw(rect, RADARDISC_COLOR);
		CRadar::DrawBlips();
	}
}

static void
PrintSubtitles(void)
{
#ifdef XBOX_SUBTITLES
	float radarBulge = SCREEN_SCALE_X(45.0f) + SCREEN_SCALE_X(16.0f);
	float rectWidth = SCREEN_WIDTH - SCREEN_SCALE_X(45.0f) - SCREEN_SCALE_X(16.0f) - radarBulge;
	CFont::SetCentreSize(rectWidth);
	CFont::SetColor(CRGBA(180, 180, 180, 255));

	CFont::PrintOutlinedString(rectWidth / 2.0f + radarBulge, SCREEN_SCALE_Y(4.0f) + SCREEN_SCALE_FROM_BOTTOM(48.0f) - SCREEN_SCALE_Y(1), CHud::m_Message,
		2.0f, true, CRGBA(0, 0, 0, 255));
#else
	float radarBulge = SCREEN_SCALE_X(40.0f) + SCREEN_SCALE_X(8.0f);
	float rectWidth = SCREEN_SCALE_FROM_RIGHT(50.0f) - SCREEN_SCALE_X(8.0f) - radarBulge;
			
	CFont::SetCentreSize(rectWidth);

	const int16 shadow = 1;
	CFont::SetDropShadowPosition(shadow);
	CFont::SetDropColor(CRGBA(0, 0, 0, 255));
	CFont::SetColor(CRGBA(235, 235, 235, 255));

	// I'm not sure shadow substaction was intentional here, might be a leftover if CFont::PrintString was used for a shadow draw call
	CFont::PrintString(rectWidth / 2.0f + radarBulge - SCREEN_SCALE_X_FIX(shadow), SCREEN_SCALE_Y_PC(4.0f) + SCREEN_SCALE_FROM_BOTTOM(SUBS_Y) - SCREEN_SCALE_Y_FIX(shadow), CHud::m_Message);
	CFont::SetDropShadowPosition(0);
#endif // #ifdef XBOX_SUBTITLES
}

static bool
AreSubtitlesShown(void)
{
	return CHud::m_Message[0] && !CHud::m_BigMessage[2][0] && (FrontEndMenuManager.m_PrefsShowSubtitles == 1 || !TheCamera.m_WideScreenOn);
}

static void
DrawSubtitles(void)
{
	if (AreSubtitlesShown()) {
		SetStyleOfSubtitles();

		PrintSubtitles();
	}
}

static void
DrawScriptText(int i)
{
	if (IsTextBeforeFade(i)) {
		CFont::SetScale(SCREEN_SCALE_X_PC(CTheScripts::IntroTextLines[i].m_fScaleX), SCREEN_SCALE_Y_PC(CTheScripts::IntroTextLines[i].m_fScaleY) 
#if !defined(PS2_HUD) || defined(FIX_BUGS)
			* 0.5f
#endif
		);

		CFont::SetColor(CTheScripts::IntroTextLines[i].m_sColor);

		SetStyleOfIntroText(CTheScripts::IntroTextLines[i]);
				
#if defined(PS2_HUD) && !defined(FIX_BUGS)
		CFont::PrintString(CTheScripts::IntroTextLines[i].m_fAtX, CTheScripts::IntroTextLines[i].m_fAtY, CTheScripts::IntroTextLines[i].m_Text);
#else
		CFont::PrintString(SCALE_AND_CENTER_X(DEFAULT_SCREEN_WIDTH - CTheScripts::IntroTextLines[i].m_fAtX), SCREEN_SCALE_Y(DEFAULT_SCREEN_HEIGHT - CTheScripts::IntroTextLines[i].m_fAtY), CTheScripts::IntroTextLines[i].m_Text);
#endif
	}
}

static void
DrawScriptTexts(void)
{
	for (int i = 0; i < ARRAY_SIZE(CTheScripts::IntroTextLines); i++) {
		DrawScriptText(i);
	}
}

static bool
AimsMachineGun(int32 Mode)
{
	return Mode == CCam::MODE_M16_1STPERSON
#ifdef GTA_PC
		|| Mode == CCam::MODE_M16_1STPERSON_RUNABOUT
		|| Mode == CCam::MODE_HELICANNON_1STPERSON
#endif
		;
}

static void
DrawSightOfCamera(CRect &rect, int32 Mode, float fMultBright)
{
	if (AimsMachineGun(Mode))
	{
		DrawM16Sight(rect);
	}
#ifdef GTA_PC
	else if (Mode == CCam::MODE_1STPERSON_RUNABOUT) {
		rect.left = (SCREEN_WIDTH / 2) - SCREEN_SCALE_X(32.0f * 0.7f);
		rect.top = (SCREEN_HEIGHT / 2) - SCREEN_SCALE_Y(32.0f * 0.7f);
		rect.right = (SCREEN_WIDTH / 2) + SCREEN_SCALE_X(32.0f * 0.7f);
		rect.bottom = (SCREEN_HEIGHT / 2) + SCREEN_SCALE_Y(32.0f * 0.7f);

		CHud::Sprites[HUD_SITEM16].Draw(CRect(rect), CRGBA(255, 255, 255, 255),
			0.0f, 0.0f,  1.0f, 0.0f,  0.0f, 1.0f,  1.0f, 1.0f);
	}
#endif
	else if (Mode == CCam::MODE_ROCKETLAUNCHER
#ifdef GTA_PC
		|| Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT
#endif
		)
	{
		BlendRocketSight();
		CSprite::RenderOneXLUSprite(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, 1.0f, SCREEN_SCALE_X_PC(40.0f), SCREEN_SCALE_Y_PC(40.0f), (100.0f * fMultBright), (200.0f * fMultBright), (100.0f * fMultBright), 255, 1.0f, 255);
	}
	else {
		DrawSniperSight(rect);
	}
}

static bool
AimsInFirstPerson(int32 Mode)
{
	return AimsHeldWeapon(Mode)
#ifdef GTA_PC
		|| Mode == CCam::MODE_HELICANNON_1STPERSON
#endif
		;
}

static bool
IsPagerShown(void)
{
	return CHud::m_PagerMessage[0] || PagerOn == 2;
}

#ifdef GTA_PC
static void
DrawSightOfMouse(CRect &rect, int32 WeaponType)
{
	float f3rdX = SCREEN_WIDTH * TheCamera.m_f3rdPersonCHairMultX;
	float f3rdY = SCREEN_HEIGHT * TheCamera.m_f3rdPersonCHairMultY;
#ifdef ASPECT_RATIO_SCALE
	f3rdY -= SCREEN_SCALE_Y(2.0f);
#endif
	DrawSightForWeapon(rect, f3rdX, f3rdY, WeaponType);
}
#endif

static void
DrawTimerAndCounter(wchar *sTimer)
{
	if (CUserDisplay::OnscnTimer.m_bProcessed) {
		if (CUserDisplay::OnscnTimer.m_sEntries[0].m_bTimerProcessed) {
			DrawTimer(sTimer);
		}
		DrawCounter(sTimer);
	}
}

static void
DrawHealth(char *sTemp, wchar *sPrint, wchar *sPrintIcon)
{
	if (IsItemShown(ITEM_HEALTH)
		|| IsLowHealthBlinking()) {
		PrintHealthOfPlayer(sTemp, sPrint, sPrintIcon);
	}
}

static void
DrawMessages(void)
{
	DrawScriptTexts();
	DrawRectanglesOfScript();

	/*
		DrawSubtitles
	*/
	DrawSubtitles();

	/*
		DrawBigMessage
	*/
	// MissionCompleteFailedText
	DrawMissionResult();

	// WastedBustedText
	DrawWastedBusted();
}

void CHud::Draw()
{
	// disable hud via second controller
	if (CPad::GetPad(1)->GetStartJustDown())
		m_Wants_To_Draw_Hud = !m_Wants_To_Draw_Hud;

#ifdef GTA_PC
	if (CReplay::IsPlayingBack())
		return;
#endif

	if (m_Wants_To_Draw_Hud && !TheCamera.m_WideScreenOn) {
		bool DrawCrossHair = false;
#ifdef GTA_PC
		bool DrawCrossHairPC = false;
#endif

		int32 WeaponType = FindPlayerPed()->m_weapons[FindPlayerPed()->m_currentWeapon].m_eWeaponType;
		int32 Mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;

		if (AimsInFirstPerson(Mode))
		{
			DrawCrossHair = true;
		}
		
#ifdef GTA_PC
		ShowCrossHairWithMouse(DrawCrossHairPC, WeaponType, Mode);
#endif

		if ( DrawCrossHair 
#ifdef GTA_PC
			|| DrawCrossHairPC  
#endif
			)
		{
			RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);

			SpriteBrightness = Min(SpriteBrightness+1, 30);

			RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);

			float fStep = Sin((CTimer::GetTimeInMilliseconds() & 1023)/1024.0f * 6.28f);
			float fMultBright = SpriteBrightness / 30.0f * (0.25f * fStep + 0.75f);
			CRect rect;
#ifdef GTA_PC
			if (DrawCrossHairPC && TheCamera.Cams[TheCamera.ActiveCam].Using3rdPersonMouseCam()) {
				DrawSightOfMouse(rect, WeaponType);
			}
			else
#endif
			{
				DrawSightOfCamera(rect, Mode, fMultBright);
			}
			RestoreAfterCrossHair();
		}
		else {
			SpriteBrightness = 0;
		}

		/*
			DrawMoneyCounter
		*/
		wchar sPrint[16];
		wchar sPrintIcon[16];
		char sTemp[16];

		DrawMoney(sTemp, sPrint);

		/*
			DrawAmmo
		*/
		PrintAmmoToString(WeaponType, sTemp);

		AsciiToUnicode(sTemp, sPrint);

		/*
			DrawWeaponIcon
		*/
		DrawWeaponIcon(WeaponType);
		
		DrawAmmo(WeaponType, sPrint);

		/*
			DrawHealth
		*/
		SetStyleOfHealth();

		DrawHealth(sTemp, sPrint, sPrintIcon);


		/*
			DrawArmour
		*/
		DrawArmour(sTemp, sPrint, sPrintIcon);

		/*
			DrawWantedLevel
		*/
		DrawWantedLevel(sPrintIcon);

		/*
			DrawZoneName
		*/
		DrawZoneName();

		/*
			DrawVehicleName
		*/
		DrawVehicleName();

		/*
			DrawClock
		*/
		DrawClock(sTemp, sPrint);

		/*
			DrawOnScreenTimer
		*/
		wchar sTimer[16];

		ResetTimerFlash();

		DrawTimerAndCounter(sTimer);


		/////////////////////////////////
		/*
			DrawPager
		*/
		StepPagerState();
		if (IsPagerShown()) {
			DrawPager();
		}

		/*
			DrawRadar
		*/
		DrawRadar();
	}

	/*
		Draw3dMarkers
	*/
	if (CanDraw3dMarkers()) {
		CRadar::Draw3dMarkers();
	}

	/*
		DrawScriptText
	*/
	if (!CTimer::GetIsUserPaused()) {
		DrawMessages();
	}
}
