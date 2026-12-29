#include "common.h"

#include "Timer.h"
#include "Font.h"
#include "Frontend.h"
#include "RwHelper.h"
#include "Camera.h"
#include "Text.h"
#include "Credits.h"
#include "CreditsRockstar.h"

bool CCredits::bCreditsGoing;
uint32 CCredits::CreditsStartTime;

void
CCredits::Init(void)
{
	Stop();
}

void
CCredits::Start(void)
{
	bCreditsGoing = true;
	CreditsStartTime = CTimer::GetTimeInMilliseconds();
}

void
CCredits::Stop(void)
{
	bCreditsGoing = false;
}

void
CCredits::PrintCreditSpace(float space, uint32 &line)
{
	line += space * 25.0f;
}

void
CCredits::PrintCreditText(const CCreditScale &scale, wchar *text, uint32 &lineoffset, float scrolloffset)
{
#ifdef FIX_BUGS
	float start = DEFAULT_SCREEN_HEIGHT + 50.0f;
#else
	float start = SCREEN_HEIGHT + 50.0f;
#endif
	float y = lineoffset + start - scrolloffset;
	if(y > -50.0f && y < start){
#ifdef FIX_BUGS
		CFont::SetScale(SCREEN_SCALE_X(scale.scaleX), SCREEN_SCALE_Y(scale.scaleY));
		CFont::PrintString(SCREEN_WIDTH/2.0f, SCREEN_SCALE_Y(y), (uint16*)text);
#else
		CFont::SetScale(scale.scaleX, scale.scaleY);
		CFont::PrintString(SCREEN_WIDTH/2.0f, y, (uint16*)text);
#endif
	}
	lineoffset += scale.scaleY*25.0f;
}

static void
PrintSoundCredits(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED038"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED039"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED040"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED041"), lineoffset, scrolloffset);
	if(CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_ITALIAN)
	        CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED042"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED043"), lineoffset, scrolloffset);
	if(CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_ITALIAN)
	        CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED044"), lineoffset, scrolloffset);
}

static void
PrintDesigners(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED009"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED010"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED011"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED012"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED013"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED014"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED015"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED016"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED017"), lineoffset, scrolloffset);
}

static void
PrintDevelopmentCredits(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED002"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED003"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED004"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED005"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED006"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED007"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED008"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	PrintDesigners(lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED018"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED019"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED020"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED021"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED022"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED245"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED023"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED024"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED025"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED026"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED027"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED028"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED257"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED029"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED030"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED031"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED032"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED033"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED244"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED034"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED035"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED247"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED036"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED037"), lineoffset, scrolloffset);
}

static void
PrintTestingCredits(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED045"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED046"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED047"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED048"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED049"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED050"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRD050A"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED051"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED052"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED053"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED054"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED055"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED056"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED248"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED249"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED250"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED251"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED252"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED253"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED057"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED058"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED059"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED254"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED255"), lineoffset, scrolloffset);
}

static void
PrintRadioCredits(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED217"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED218"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRD218A"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRD218B"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED219"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED220"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED221"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED222"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED223"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED224"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED225"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED226"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED227"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED228"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.7f, 1.7f }, TheText.Get("CRED229"), lineoffset, scrolloffset);
}

static void
PrintSpecialThanks(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED230"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED231"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED232"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED233"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED234"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED235"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED236"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED237"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED238"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED239"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED240"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("LITTLE"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("NICK"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED243"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED244"), lineoffset, scrolloffset);
}

static void
PrintGapBetweenSections(uint32 &lineoffset)
{
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
}

void
CCredits::Render(void)
{
	uint32 lineoffset;
	float scrolloffset;

	if(!bCreditsGoing || FrontEndMenuManager.m_bMenuActive)
		return;

	DefinedState();
	lineoffset = 0;
	scrolloffset = (CTimer::GetTimeInMilliseconds() - CreditsStartTime) / 24.0f;
	CFont::SetJustifyOff();
	CFont::SetBackgroundOff();
#ifdef FIX_BUGS
	CFont::SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH - 20));
#else
	CFont::SetCentreSize(SCREEN_WIDTH - 20);
#endif
	CFont::SetCentreOn();
	CFont::SetPropOn();
	CFont::SetColor(CRGBA(220, 220, 220, 220));
	CFont::SetFontStyle(FONT_HEADING);

	PrintCreditSpace(2.0f, lineoffset);
	PrintDevelopmentCredits(lineoffset, scrolloffset);
	PrintGapBetweenSections(lineoffset);
	PrintSoundCredits(lineoffset, scrolloffset);
	PrintGapBetweenSections(lineoffset);
	PrintTestingCredits(lineoffset, scrolloffset);
	PrintGapBetweenSections(lineoffset);
	PrintGapBetweenSections(lineoffset);
	PrintRockstarProducers(lineoffset, scrolloffset);
	PrintGapBetweenSections(lineoffset);
	PrintProductionTeam(lineoffset, scrolloffset);
	PrintCreditSpace(2.0f, lineoffset);
	PrintMarketingAndCoordination(lineoffset, scrolloffset);
	PrintGapBetweenSections(lineoffset);
	PrintAnalystsAndTestTeam(lineoffset, scrolloffset);
	PrintGapBetweenSections(lineoffset);
	PrintEditorialCredits(lineoffset, scrolloffset);
	PrintCreditSpace(2.0f, lineoffset);
	PrintCutSceneCredits(lineoffset, scrolloffset);
	PrintCreditSpace(2.0f, lineoffset);
	PrintCast(lineoffset, scrolloffset);
	PrintCreditSpace(2.0f, lineoffset);
	PrintMotionCaptureCredits(lineoffset, scrolloffset);
	PrintCreditSpace(2.0f, lineoffset);
	PrintPedestrianDialogue(lineoffset, scrolloffset);
	PrintCreditSpace(2.0f, lineoffset);
	PrintPedestrianCast(lineoffset, scrolloffset);
	PrintCreditSpace(2.0f, lineoffset);
	PrintRadioCredits(lineoffset, scrolloffset);
	PrintCreditSpace(2.0f, lineoffset);
	PrintSpecialThanks(lineoffset, scrolloffset);
	PrintGapBetweenSections(lineoffset);


	CFont::DrawFonts();
	if(TheCamera.m_WideScreenOn)
		TheCamera.DrawBordersForWideScreen();

#ifdef FIX_BUGS
	if(lineoffset + DEFAULT_SCREEN_HEIGHT - scrolloffset < -10.0f)
#else
	if(lineoffset + SCREEN_HEIGHT - scrolloffset < -10.0f)
#endif
	{
		bCreditsGoing = false;
	}
}

bool CCredits::AreCreditsDone(void)
{
	return !bCreditsGoing;
}
