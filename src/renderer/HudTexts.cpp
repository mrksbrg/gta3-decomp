#include "common.h"
#include "Camera.h"
#include "Hud.h"
#include "Frontend.h"
#include "Script.h"
#include "HudDrawShared.h"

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

extern CRGBA BIGMESSAGE_COLOR;
extern CRGBA WASTEDBUSTED_COLOR;
extern float BigMessageInUse[6];
extern float BigMessageX[6];
extern float BigMessageAlpha[6];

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
FadeInWastedBusted()
{
	BigMessageAlpha[2] += (CTimer::GetTimeStepInMilliseconds() * 0.4f);

	if (BigMessageAlpha[2] > 255.0f)
		BigMessageAlpha[2] = 255.0f;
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
StartMissionResult()
{
	BigMessageAlpha[0] = 0.0f;
	BigMessageX[0] = SCALE_AND_CENTER_X_FIX(-60.0f);
	BigMessageInUse[0] = 1.0f;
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
SetFontOfWastedBusted()
{
	CFont::SetBackgroundOff();

	if (CGame::frenchGame || CGame::germanGame)
		CFont::SetScale(SCREEN_SCALE_X_PC(1.4f), SCREEN_SCALE_Y_PC(1.4f));
	else
		CFont::SetScale(SCREEN_SCALE_X_PC(2.0f), SCREEN_SCALE_Y_PC(2.0f));
}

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

void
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

void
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

void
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

void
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

void
DrawScriptTexts(void)
{
	for (int i = 0; i < ARRAY_SIZE(CTheScripts::IntroTextLines); i++) {
		DrawScriptText(i);
	}
}
