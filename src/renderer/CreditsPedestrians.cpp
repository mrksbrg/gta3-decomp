#include "common.h"

#include "Timer.h"
#include "Font.h"
#include "Frontend.h"
#include "RwHelper.h"
#include "Camera.h"
#include "Text.h"
#include "Credits.h"
#include "CreditsRockstar.h"

void
PrintPedestrianDialogue(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED141"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED142"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.0f, lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED143"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.0f, lineoffset);
	CCredits::PrintCreditText({ 1.0f, 1.0f }, TheText.Get("CRED144"), lineoffset, scrolloffset);
	CCredits::PrintCreditSpace(1.0f, lineoffset);
}

static void
PrintRestOfPedestrianCast(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED181"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED182"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED183"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED184"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED185"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED186"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED187"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED188"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED189"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED190"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED191"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED192"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED193"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED194"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED195"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED196"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED197"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED198"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED199"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED200"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED201"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED202"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED203"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED204"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED205"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED206"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED207"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED208"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED209"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED210"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED211"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED212"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED213"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED214"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED215"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED216"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED241"), lineoffset, scrolloffset);
}

void
PrintPedestrianCast(uint32 &lineoffset, float scrolloffset)
{
	CCredits::PrintCreditText({ 1.4f, 0.82f }, TheText.Get("CRED145"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED146"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED147"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED148"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED149"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED150"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED151"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED152"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED153"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED154"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED155"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED156"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED157"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED158"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED159"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED160"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED161"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED162"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED163"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED164"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED165"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED166"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED167"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED168"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED169"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED170"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED171"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED172"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED173"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED174"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED175"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED176"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED177"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED178"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED179"), lineoffset, scrolloffset);
	CCredits::PrintCreditText({ 1.4f, 1.4f }, TheText.Get("CRED180"), lineoffset, scrolloffset);
	PrintRestOfPedestrianCast(lineoffset, scrolloffset);
}
