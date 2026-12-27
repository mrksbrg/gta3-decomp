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
PrintRockstarProducers(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED060"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED061"), lineoffset, scrolloffset);
	if(CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_ITALIAN)
	        CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED062"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED063"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED064"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED065"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED066"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED067"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED068"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED069"), lineoffset, scrolloffset);
	if(CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_ITALIAN)
	        CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED070"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED071"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED072"), lineoffset, scrolloffset);
}

void
PrintProductionTeam(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED073"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED074"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED075"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED076"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED077"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED078"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED079"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED080"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED081"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED082"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED083"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED084"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED242"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED259"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED260"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED261"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED262"), lineoffset, scrolloffset);
}

void
PrintMarketingAndCoordination(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED085"), lineoffset, scrolloffset);
	if(CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_ITALIAN)
	        CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED086"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.4f, 0.82f, TheText.Get("CRED087"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED088"), lineoffset, scrolloffset);
}

void
PrintAnalystsAndTestTeam(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED089"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED090"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED091"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED094"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED095"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED096"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED097"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED098"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED099"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED263"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED264"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED265"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED267"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED270"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED266"), lineoffset, scrolloffset);
}

void
PrintEditorialCredits(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText(1.4f, 0.82f, TheText.Get("CRED100"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED101"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED102"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED103"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED104"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED105"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED106"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED268"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRED269"), lineoffset, scrolloffset);
}

void
PrintCutSceneCredits(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED107"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.5f, lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED108"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.0f, lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED109"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED110"), lineoffset, scrolloffset);
}

void
PrintCast(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED111"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED112"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED113"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED114"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED115"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED116"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED117"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED118"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED119"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED120"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED121"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED122"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED123"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED124"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED125"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED126"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED127"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED128"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED129"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED130"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED131"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED132"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED133"), lineoffset, scrolloffset);
	PrintCreditSpaceInItalian(lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED134"), lineoffset, scrolloffset);
}

void
PrintMotionCaptureCredits(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED135"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED136"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD136A"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED137"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD137A"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED138"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD138A"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD138B"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.0f, 1.0f, TheText.Get("CRED139"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(2.0f, lineoffset);
	CCredits::PrintCreditText(1.7f, 1.0f, TheText.Get("CRED140"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD140A"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD140B"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD140C"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD140D"), lineoffset, scrolloffset);
	CCredits::PrintCreditText(1.7f, 1.7f, TheText.Get("CRD140E"), lineoffset, scrolloffset);
}

