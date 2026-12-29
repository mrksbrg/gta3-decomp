#include "common.h"

#include "Timer.h"
#include "Font.h"
#include "Frontend.h"
#include "RwHelper.h"
#include "Camera.h"
#include "Text.h"
#include "Credits.h"
#include "CreditsRockstar.h"

static void
PrintCreditSpaceInItalian(uint32 &lineoffset)
{
	if(CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_ITALIAN)
		CCredits::PrintCreditSpace(1.0f, lineoffset);
}

void
PrintCutSceneCredits(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED107"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED108"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.0f, lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED109"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED110"), lineoffset, scrolloffset);
}

void
PrintCast(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.7f, 1.0f }, TheText.Get("CRED111"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED112"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED113"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED114"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED115"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED116"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED117"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED118"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED119"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED120"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED121"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED122"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED123"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED124"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED125"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED126"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED127"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED128"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED129"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED130"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED131"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED132"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED133"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED134"), lineoffset, scrolloffset);
}
