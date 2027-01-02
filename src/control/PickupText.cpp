#include "common.h"
#include "main.h"
#include "Pickups.h"
#include "Script.h"
#include "World.h"

static float
FindScaleOfPickupText(float dist)
{
	const float MAX_SCALE = 1.0f;

	float fScale = dist / 100.0f;
	if (fScale > MAX_SCALE) fScale = MAX_SCALE;
	return fScale;
}

static void
SetFontOfPickupMessage(const tPickupMessage &message)
{
	CFont::SetPropOn();
	CFont::SetBackgroundOff();

	float fScaleY = FindScaleOfPickupText(message.m_dist.y);
	float fScaleX = FindScaleOfPickupText(message.m_dist.x);

#ifdef FIX_BUGS
	CFont::SetScale(SCREEN_SCALE_X(fScaleX), SCREEN_SCALE_Y(fScaleY));
#else
	CFont::SetScale(fScaleX, fScaleY);
#endif
	CFont::SetCentreOn();
	CFont::SetCentreSize(SCREEN_WIDTH);
	CFont::SetJustifyOff();

	CFont::SetColor(CRGBA(message.m_color.red, message.m_color.green, message.m_color.blue, message.m_color.alpha));
	CFont::SetBackGroundOnlyTextOff();
	CFont::SetFontStyle(FONT_BANK);
}

static wchar *
GetTextOfWeaponPrice(const tPickupMessage &message)
{
	wchar *strToPrint;
	if (message.m_bOutOfStock)
		strToPrint = TheText.Get("STOCK");
	else {
		sprintf(gString, "$%d", CostOfWeapon[message.m_weaponType]);
		AsciiToUnicode(gString, gUString);
		strToPrint = gUString;
	}
	return strToPrint;
}

// The name of the car that a message asks for, by its m_quantity
static const char *const aCarKeys[] = {
	nil,
	"SECURI",
	"MOONBM",
	"COACH",
	"FLATBED",
	"LINERUN",
	"TRASHM",
	"PATRIOT",
	"WHOOPEE",
	"BLISTA",
	"MULE",
	"YANKEE",
	"BOBCAT",
	"DODO",
	"BUS",
	"RUMPO",
	"PONY",
	"SENTINL",
	"CHEETAH",
	"BANSHEE",
	"IDAHO",
	"INFERNS",
	"TAXI",
	"KURUMA",
	"STRETCH",
	"PEREN",
	"STINGER",
	"MANANA",
	"LANDSTK",
	"STALION",
	"BFINJC",
	"CABBIE",
	"ESPERAN",
	"FIRETRK",
	"AMBULAN",
	"ENFORCR",
	"FBICAR",
	"RHINO",
	"BARRCKS",
	"POLICAR",
};

static void
FindTextOfMessage(const tPickupMessage &message, wchar *&strToPrint)
{
	if (message.m_quantity == 0) {
		if (message.m_weaponType == WEAPONTYPE_TOTALWEAPONS) { // unreachable code?
			// what is this??
			sprintf(gString, "%d/%d", CWorld::Players[CWorld::PlayerInFocus].m_nCollectedPackages, 2903);
		} else {
			strToPrint = GetTextOfWeaponPrice(message);
		}
	} else if (message.m_quantity < ARRAY_SIZE(aCarKeys)) {
		strToPrint = TheText.Get(aCarKeys[message.m_quantity]);
	}
}

void
CPickups::RenderPickUpText()
{
	wchar *strToPrint;
	for (int32 i = 0; i < NumMessages; i++) {
		FindTextOfMessage(aMessages[i], strToPrint);
		SetFontOfPickupMessage(aMessages[i]);
		CFont::PrintString(aMessages[i].m_pos.x, aMessages[i].m_pos.y, strToPrint);
	}
	NumMessages = 0;
}
