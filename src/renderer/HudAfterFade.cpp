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

extern CRGBA ODDJOB_COLOR;
extern CRGBA ODDJOB2_COLOR;
extern CRGBA MISSIONTITLE_COLOR;
extern float BigMessageInUse[6];
extern float BigMessageX[6];
extern float BigMessageAlpha[6];
extern float PagerXOffset;
extern int16 OddJob2On;
extern uint16 OddJob2Timer;
extern float OddJob2XOffset;
extern float OddJob2OffTimer;

static void
DrawOddJobMessage(void)
{
	if (CHud::m_BigMessage[3][0]) {
		CFont::SetJustifyOff();
		CFont::SetBackgroundOff();
		CFont::SetScale(SCREEN_SCALE_X_PC(1.2f), SCREEN_SCALE_Y_PC(1.5f));
		CFont::SetCentreOn();
		CFont::SetPropOn();
		CFont::SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH - 40));
		CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
		CFont::SetColor(CRGBA(0, 0, 0, 255));
		CFont::PrintString((SCREEN_WIDTH / 2) + SCREEN_SCALE_X_FIX(2.0f), (SCREEN_HEIGHT / 2) - SCREEN_SCALE_Y(BIGMESSAGE_Y) + SCREEN_SCALE_Y_FIX(2.0f), CHud::m_BigMessage[3]);
		CFont::SetColor(ODDJOB_COLOR);
		CFont::PrintString((SCREEN_WIDTH / 2), (SCREEN_HEIGHT / 2) - SCREEN_SCALE_Y(BIGMESSAGE_Y), CHud::m_BigMessage[3]);
	}
}

static bool
HasOddJobMessageAlone()
{
	return !CHud::m_BigMessage[1][0] && CHud::m_BigMessage[4][0];
}

static void
DrawOddJobMessage2(void)
{
	if (HasOddJobMessageAlone()) {
		CFont::SetJustifyOff();
		CFont::SetBackgroundOff();
		CFont::SetScale(SCREEN_SCALE_X_PC(1.2f), SCREEN_SCALE_Y_PC(1.5f));
		CFont::SetCentreOn();
		CFont::SetPropOn();
		CFont::SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH - 20));
		CFont::SetColor(CRGBA(0, 0, 0, 255));
		CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
		CFont::PrintString((SCREEN_WIDTH / 2) - SCREEN_SCALE_X_FIX(2.0f), (SCREEN_HEIGHT / 2) - SCREEN_SCALE_Y(BIGMESSAGE_Y) - SCREEN_SCALE_Y_FIX(2.0f), CHud::m_BigMessage[4]);
		CFont::SetColor(ODDJOB_COLOR);
		CFont::PrintString((SCREEN_WIDTH / 2), (SCREEN_HEIGHT / 2) - SCREEN_SCALE_Y(BIGMESSAGE_Y), CHud::m_BigMessage[4]);
	}
}

static void
PlayHelpMessageSound()
{
	if (TheCamera.m_ScreenReductionPercentage == 0.0f)
		DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
}

static void
StartHelpMessageFade(void)
{
	switch (CHud::m_HelpMessageState) {
	case 0:
		CHud::m_HelpMessageFadeTimer = 0;
		CHud::m_HelpMessageState = 2;
		CHud::m_HelpMessageTimer = 0;
		CMessages::WideStringCopy(CHud::m_HelpMessageToPrint, CHud::m_HelpMessage, HELP_MSG_LENGTH);
		CHud::m_HelpMessageDisplayTime = CMessages::GetWideStringLength(CHud::m_HelpMessage) / 20.0f + 3.0f;

		PlayHelpMessageSound();
		break;
	case 1:
	case 2:
	case 3:
	case 4:
		CHud::m_HelpMessageTimer = 5;
		CHud::m_HelpMessageState = 4;
		break;
	default:
		break;
	}
}

static void
SlideOddJobResultIn(void)
{
	float fStep;

	if (OddJob2XOffset <= 2.0f) {
		OddJob2Timer = 0;
		OddJob2On = 2;
	}
	else {
		fStep = Min(40.0f, OddJob2XOffset / 6.0f);
		OddJob2XOffset = OddJob2XOffset - fStep;
	}
}

static void
SlideOddJobResultOut(void)
{
	float fStep;

	fStep = Max(30.0f, OddJob2XOffset / 5.0f);

	OddJob2XOffset = OddJob2XOffset - fStep;

	if (OddJob2XOffset < -380.0f) {
		OddJob2OffTimer = 5000.0f;
		OddJob2On = 0;
	}
}

static void
StepOddJobResult(void)
{

	switch (OddJob2On) {
		case 0:
			OddJob2On = 1;
			OddJob2XOffset = 380.0f;
			break;
		case 1:
			SlideOddJobResultIn();
			break;
		case 2:
			OddJob2Timer += CTimer::GetTimeStepInMilliseconds();
			if (OddJob2Timer > 1500) {
				OddJob2On = 3;
			}
			break;
		case 3:
			SlideOddJobResultOut();
			break;
		default:
			break;
	}
}

static bool
IsShownAfterFade(const intro_script_rectangle &rectangle)
{
	return rectangle.m_bIsUsed && !rectangle.m_bBeforeFade;
}

static void
DrawScriptRectangle(const intro_script_rectangle &rectangle)
{
	if (IsShownAfterFade(rectangle)) {

		// Yeah, top and bottom changed place. R* vision
		if (rectangle.m_nTextureId >= 0) {
			CTheScripts::ScriptSprites[rectangle.m_nTextureId].Draw(CRect(rectangle.m_sRect.left, rectangle.m_sRect.bottom,
				rectangle.m_sRect.right, rectangle.m_sRect.top), rectangle.m_sColor);
		} else {
			CSprite2d::DrawRect(CRect(rectangle.m_sRect.left, rectangle.m_sRect.bottom,
				rectangle.m_sRect.right, rectangle.m_sRect.top), rectangle.m_sColor);
		}
	}
}

static void
ClearFadedTitle()
{
	if (BigMessageAlpha[1] <= 0) {
		CHud::m_BigMessage[1][0] = 0;
		BigMessageAlpha[1] = 0.0f;
	}
}

static void
FadeOutMissionTitle(void)
{
	BigMessageInUse[1] += CTimer::GetTimeStep();

	if (BigMessageInUse[1] >= 120.0f) {
		BigMessageInUse[1] = 120.0f;
		BigMessageAlpha[1] -= (CTimer::GetTimeStepInMilliseconds() * 0.3f);
	}
	ClearFadedTitle();
}

static void
FadeInMissionTitle(void)
{
	BigMessageX[1] += SCREEN_SCALE_X_FIX(CTimer::GetTimeStepInMilliseconds() * 0.3f);
	BigMessageAlpha[1] += (CTimer::GetTimeStepInMilliseconds() * 0.3f);

	if (BigMessageAlpha[1] > 255.0f)
		BigMessageAlpha[1] = 255.0f;
}

static void
SetScriptTextAlignment(const intro_text_line &line)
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
}

static void
SetScriptTextBackground(intro_text_line &line)
{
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
}

static bool
HasBeenReadLongEnough()
{
	return CHud::m_HelpMessageTimer > CHud::m_HelpMessageDisplayTime * 1000.0f ||
	       CHud::m_HelpMessageQuick && CHud::m_HelpMessageTimer > 1500.0f;
}

static void
FadeHelpMessageIn(void)
{
	CHud::m_HelpMessageFadeTimer += 2 * CTimer::GetTimeStepInMilliseconds();
	if (CHud::m_HelpMessageFadeTimer > 0) {
		CHud::m_HelpMessageState = 1;
		CHud::m_HelpMessageFadeTimer = 0;
	}
}

static void
FadeHelpMessageOut(void)
{
	CHud::m_HelpMessageFadeTimer -= 2 * CTimer::GetTimeStepInMilliseconds();
	if (CHud::m_HelpMessageFadeTimer < 0) {
		CHud::m_HelpMessageState = 0;
		CHud::m_HelpMessageFadeTimer = 0;
	}
}

static void
FadeToNextHelpMessage(void)
{
	CHud::m_HelpMessageFadeTimer -= 2 * CTimer::GetTimeStepInMilliseconds();
	if (CHud::m_HelpMessageFadeTimer < 0) {
		CHud::m_HelpMessageState = 2;
		CHud::m_HelpMessageFadeTimer = 0;
		CMessages::WideStringCopy(CHud::m_HelpMessageToPrint, CHud::m_LastHelpMessage, HELP_MSG_LENGTH);
	}
}

static void
StepHelpMessageFade(float &fAlpha)
{
	switch (CHud::m_HelpMessageState) {
	case 1:
		fAlpha = 225.0f;
		CHud::m_HelpMessageFadeTimer = 600;
		if (HasBeenReadLongEnough()) {
			CHud::m_HelpMessageFadeTimer = 600;
			CHud::m_HelpMessageState = 3;
		}
		break;
	case 2:
		FadeHelpMessageIn();
		fAlpha = CHud::m_HelpMessageFadeTimer / 1000.0f * 225.0f;
		break;
	case 3:
		FadeHelpMessageOut();
		fAlpha = CHud::m_HelpMessageFadeTimer / 1000.0f * 225.0f;
		break;
	case 4:
		FadeToNextHelpMessage();
		fAlpha = CHud::m_HelpMessageFadeTimer / 1000.0f * 225.0f;
		break;
	default:
		break;
	}
}

static void
StartNewHelpMessage()
{
	if (!CMessages::WideStringCompare(CHud::m_HelpMessage, CHud::m_LastHelpMessage, HELP_MSG_LENGTH)) {
		StartHelpMessageFade();
		CMessages::WideStringCopy(CHud::m_LastHelpMessage, CHud::m_HelpMessage, HELP_MSG_LENGTH);
	}
}

static void
FadeMissionTitle()
{
	if (BigMessageX[1] >= SCREEN_WIDTH - SCREEN_SCALE_X_FIX(20.0f))
	{
		FadeOutMissionTitle();
	} else {
		FadeInMissionTitle();
	}
}

static bool
IsHidden()
{
	return CTimer::GetIsUserPaused() || CReplay::IsPlayingBack();
}

static bool
HasOddJobResult()
{
	return CHud::m_BigMessage[5][0] && OddJob2OffTimer <= 0.0f;
}

static void
CountDownOddJobPause()
{
	if (OddJob2OffTimer > 0)
		OddJob2OffTimer -= CTimer::GetTimeStepInMilliseconds();
}

static void
StartMissionTitle(void)
{
	BigMessageAlpha[1] = 0.0f;
#ifdef FIX_BUGS
	BigMessageX[1] = SCREEN_SCALE_FROM_RIGHT(DEFAULT_SCREEN_WIDTH + 60.0f);
#else
	BigMessageX[1] = -60.0f;
#endif
	BigMessageInUse[1] = 1.0f;
}

static void
SetMissionTitleFont(void)
{
	CFont::SetJustifyOff();
	CFont::SetBackgroundOff();

	if (CGame::frenchGame || FrontEndMenuManager.m_PrefsLanguage == CMenuManager::LANGUAGE_SPANISH)
		CFont::SetScale(SCREEN_SCALE_X_PC(0.884f), SCREEN_SCALE_Y_PC(1.36f));
	else
		CFont::SetScale(SCREEN_SCALE_X_PC(1.04f), SCREEN_SCALE_Y_PC(1.6f));

	CFont::SetPropOn();
}

static void
SetOddJobResultFont(void)
{
	CFont::SetJustifyOff();
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(1.0f), SCREEN_SCALE_Y(1.2f));
	CFont::SetCentreOn();
	CFont::SetPropOn();
}

static void
SetScriptTextBox(intro_text_line &line)
{
	SetScriptTextAlignment(line);

	CFont::SetWrapx(SCALE_AND_CENTER_X_PC(line.m_fWrapX));
	CFont::SetCentreSize(SCREEN_SCALE_X_PC(line.m_fCenterSize));
			
	SetScriptTextBackground(line);

}

static void
DrawOddJobResult(void)
{
	if (HasOddJobResult()) {
		StepOddJobResult();

		if (!CHud::m_BigMessage[1][0]) {
			SetOddJobResultFont();
			// Not bug, we just want these kind of texts to be wrapped at the center.
#ifdef ASPECT_RATIO_SCALE
			CFont::SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH - 20.0f));
#else
			CFont::SetCentreSize(SCREEN_SCALE_FROM_RIGHT(20.0f));
#endif
			CFont::SetColor(CRGBA(0, 0, 0, 255));
			CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));

#ifdef BETA_SLIDING_TEXT
			CFont::PrintString(SCREEN_WIDTH / 2 + SCREEN_SCALE_X_PC(2.0f) - SCREEN_SCALE_X(OddJob2XOffset), SCREEN_HEIGHT / 2 - SCREEN_SCALE_Y(20.0f) + SCREEN_SCALE_Y_PC(2.0f), CHud::m_BigMessage[5]);
			CFont::SetColor(ODDJOB2_COLOR);
			CFont::PrintString(SCREEN_WIDTH / 2 - SCREEN_SCALE_X(OddJob2XOffset), SCREEN_HEIGHT / 2 - SCREEN_SCALE_Y(20.0f), CHud::m_BigMessage[5]);
#else
			CFont::PrintString(SCREEN_WIDTH / 2 + SCREEN_SCALE_X_PC(2.0f), SCREEN_HEIGHT / 2 - SCREEN_SCALE_Y(20.0f) + SCREEN_SCALE_Y_PC(2.0f), CHud::m_BigMessage[5]);
			CFont::SetColor(ODDJOB2_COLOR);
			CFont::PrintString(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - SCREEN_SCALE_Y(20.0f), CHud::m_BigMessage[5]);
#endif
		}
	}
}

static void
DrawMissionTitle(void)
{
	if (CHud::m_BigMessage[1][0]) {
		if (BigMessageInUse[1] != 0.0f) {
			SetMissionTitleFont();
#ifdef FIX_BUGS
			CFont::SetRightJustifyWrap(SCREEN_SCALE_FROM_RIGHT(DEFAULT_SCREEN_WIDTH + 500.0f));
#else
			CFont::SetRightJustifyWrap(-500.0f);
#endif
			CFont::SetRightJustifyOn();
			CFont::SetFontStyle(FONT_HEADING);
			
			FadeMissionTitle();

			CFont::SetColor(CRGBA(40, 40, 40, BigMessageAlpha[1]));
#ifdef BETA_SLIDING_TEXT
			CFont::PrintString(SCREEN_SCALE_X(2.0f) + BigMessageX[1], SCREEN_SCALE_FROM_BOTTOM(120.0f) + SCREEN_SCALE_Y_PC(2.0f), CHud::m_BigMessage[1]);
			CFont::SetColor(CRGBA(MISSIONTITLE_COLOR.r, MISSIONTITLE_COLOR.g, MISSIONTITLE_COLOR.b, BigMessageAlpha[1]));
			CFont::PrintString(BigMessageX[1], SCREEN_SCALE_FROM_BOTTOM(120.0f), CHud::m_BigMessage[1]);
#else
			CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(20.0f) + SCREEN_SCALE_X_FIX(2.0f), SCREEN_SCALE_FROM_BOTTOM(120.0f) + SCREEN_SCALE_Y_PC(2.0f), CHud::m_BigMessage[1]);
			CFont::SetColor(CRGBA(MISSIONTITLE_COLOR.r, MISSIONTITLE_COLOR.g, MISSIONTITLE_COLOR.b, BigMessageAlpha[1]));
			CFont::PrintString(SCREEN_SCALE_FROM_RIGHT(20.0f), SCREEN_SCALE_FROM_BOTTOM(120.0f), CHud::m_BigMessage[1]);
#endif
		}
		else {
			StartMissionTitle();
		}
	}
	else {
		BigMessageInUse[1] = 0.0f;
	}
}

static void
DrawHelpMessage(void)
{
	if (CHud::m_HelpMessage[0]) {
		StartNewHelpMessage();

		float fAlpha = 225.0f;

		if (CHud::m_HelpMessageState != 0) {
			StepHelpMessageFade(fAlpha);

			CHud::m_HelpMessageTimer += CTimer::GetTimeStepInMilliseconds();

			CFont::SetAlphaFade(fAlpha);
			CFont::SetCentreOff();
			CFont::SetPropOn();

			if (CGame::germanGame)
				CFont::SetScale(SCREEN_SCALE_X(0.52f * 0.85f), SCREEN_SCALE_Y(1.1f * 0.85f));
#ifdef MORE_LANGUAGES
			else if (CFont::IsJapanese())
				CFont::SetScale(SCREEN_SCALE_X(0.52f) * 1.35f, SCREEN_SCALE_Y(1.1f) * 1.25f);
#endif
			else
				CFont::SetScale(SCREEN_SCALE_X(0.52f), SCREEN_SCALE_Y(1.1f));

			CFont::SetColor(CRGBA(175, 175, 175, 255));
			CFont::SetJustifyOff();			
#ifdef MORE_LANGUAGES
			if (CFont::IsJapanese())
				CFont::SetWrapx(SCREEN_SCALE_X(229.0f) + SCREEN_SCALE_X(26.0f) - SCREEN_SCALE_X_FIX(4.0f));
			else
#endif
				CFont::SetWrapx(SCREEN_SCALE_X(200.0f) + SCREEN_SCALE_X(26.0f) - SCREEN_SCALE_X_FIX(4.0f));
			CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
			CFont::SetBackgroundOn();
			CFont::SetBackGroundOnlyTextOff();
			CFont::SetBackgroundColor(CRGBA(0, 0, 0, fAlpha * 0.9f));
			CFont::SetColor(CRGBA(175, 175, 175, 255));
			CFont::PrintString(SCREEN_SCALE_X(26.0f), SCREEN_SCALE_Y(28.0f) + SCREEN_SCALE_Y_FIX((150.0f - PagerXOffset) * 0.6f), CHud::m_HelpMessageToPrint);
			CFont::SetAlphaFade(255.0f);
		}
	}
}

void CHud::DrawAfterFade()
{
	if (IsHidden())
		return;

	DrawHelpMessage();

	for (int i = 0; i < ARRAY_SIZE(CTheScripts::IntroTextLines); i++) {
		intro_text_line &line = CTheScripts::IntroTextLines[i];
		if (line.m_Text[0] != '\0' && !line.m_bTextBeforeFade) {

			CFont::SetScale(SCREEN_SCALE_X_PC(line.m_fScaleX), SCREEN_SCALE_Y_PC(line.m_fScaleY)
#if !defined(PS2_HUD) || defined(FIX_BUGS)
				/ 2
#endif
				);
			CFont::SetColor(line.m_sColor);
			SetScriptTextBox(line);
			CFont::SetFontStyle(line.m_nFont);
#if defined(PS2_HUD) && !defined(FIX_BUGS)
			CFont::PrintString(line.m_fAtX, line.m_fAtY, line.m_Text);
#else
			CFont::PrintString(SCALE_AND_CENTER_X(DEFAULT_SCREEN_WIDTH - line.m_fAtX), SCREEN_SCALE_Y(DEFAULT_SCREEN_HEIGHT - line.m_fAtY), line.m_Text);
#endif
		}
	}
	for (int i = 0; i < ARRAY_SIZE(CTheScripts::IntroRectangles); i++) {
		intro_script_rectangle &rectangle = CTheScripts::IntroRectangles[i];
		DrawScriptRectangle(rectangle);
	}

	/*
		DrawBigMessage2
	*/
	// Oddjob
	DrawOddJobMessage();

	DrawOddJobMessage2();

	// Oddjob result
	CountDownOddJobPause();

	DrawOddJobResult();

	/*
		DrawMissionTitle
	*/
	DrawMissionTitle();
}
