#include "common.h"
#include "main.h"

#include "Entity.h"
#include "Fluff.h"
#include "Camera.h"
#include "Sprite.h"
#include "Coronas.h"
#include "General.h"
#include "Clock.h"
#include "Weather.h"
#include "Stats.h"
#include "Frontend.h"
#include "FluffShared.h"

uint8 ScrollCharSet[59][5] = {
	{ 0x00, 0x00, 0x00, 0x00, 0x00 }, // ' '
	{ 0x00, 0x00, 0x1D, 0x00, 0x00 }, // '!'
	{ 0x00, 0x00, 0x00, 0x00, 0x00 }, // '"'
	{ 0x0A, 0x1F, 0x0A, 0x1F, 0x0A }, // '#'
	{ 0x00, 0x09, 0x1F, 0x12, 0x00 }, // '$'
	{ 0x18, 0x18, 0x00, 0x03, 0x03 }, // '%'
	{ 0x00, 0x00, 0x00, 0x00, 0x00 }, // '&'
	{ 0x00, 0x00, 0x00, 0x00, 0x00 }, // '''
	{ 0x01, 0x02, 0x04, 0x08, 0x10 }, // '('
	{ 0x00, 0x00, 0x18, 0x00, 0x00 }, // ')'
	{ 0x15, 0x04, 0x1F, 0x04, 0x15 }, // '*'
	{ 0x00, 0x04, 0x0E, 0x04, 0x00 }, // '+'
	{ 0x00, 0x00, 0x03, 0x00, 0x00 }, // ','
	{ 0x00, 0x04, 0x04, 0x04, 0x00 }, // '-'
	{ 0x00, 0x00, 0x01, 0x00, 0x00 }, // '.'
	{ 0x00, 0x00, 0x00, 0x00, 0x00 }, // '/'
	{ 0x0E, 0x11, 0x11, 0x11, 0x0E }, // '0'
	{ 0x01, 0x09, 0x1F, 0x01, 0x01 }, // '1'
	{ 0x03, 0x15, 0x15, 0x15, 0x09 }, // '2'
	{ 0x11, 0x11, 0x15, 0x15, 0x0A }, // '3'
	{ 0x02, 0x06, 0x0A, 0x1F, 0x02 }, // '4'
	{ 0x1D, 0x15, 0x15, 0x15, 0x12 }, // '5'
	{ 0x0E, 0x15, 0x15, 0x15, 0x12 }, // '6'
	{ 0x18, 0x10, 0x13, 0x14, 0x18 }, // '7'
	{ 0x0A, 0x15, 0x15, 0x15, 0x0A }, // '8'
	{ 0x08, 0x15, 0x15, 0x15, 0x0E }, // '9'
	{ 0x00, 0x00, 0x0A, 0x00, 0x00 }, // ':'
	{ 0x18, 0x18, 0x00, 0x03, 0x03 }, // ';'
	{ 0x04, 0x08, 0x1F, 0x08, 0x04 }, // '<'
	{ 0x00, 0x0A, 0x0A, 0x0A, 0x00 }, // '='
	{ 0x04, 0x02, 0x1F, 0x02, 0x04 }, // '>'
	{ 0x10, 0x10, 0x15, 0x14, 0x1D }, // '?'
	{ 0x00, 0x1C, 0x14, 0x1C, 0x00 }, // '@'
	{ 0x0F, 0x12, 0x12, 0x12, 0x0F }, // 'A'
	{ 0x1F, 0x15, 0x15, 0x15, 0x0A }, // 'B'
	{ 0x0E, 0x11, 0x11, 0x11, 0x0A }, // 'C'
	{ 0x1F, 0x11, 0x11, 0x11, 0x0E }, // 'D'
	{ 0x1F, 0x15, 0x15, 0x11, 0x11 }, // 'E'
	{ 0x1F, 0x14, 0x14, 0x10, 0x10 }, // 'F'
	{ 0x0E, 0x11, 0x15, 0x15, 0x06 }, // 'G'
	{ 0x1F, 0x04, 0x04, 0x04, 0x1F }, // 'H'
	{ 0x11, 0x11, 0x1F, 0x11, 0x11 }, // 'I'
	{ 0x02, 0x01, 0x01, 0x01, 0x1E }, // 'J'
	{ 0x1F, 0x04, 0x0C, 0x12, 0x01 }, // 'K'
	{ 0x1F, 0x01, 0x01, 0x01, 0x01 }, // 'L'
	{ 0x1F, 0x08, 0x06, 0x08, 0x1F }, // 'M'
	{ 0x1F, 0x08, 0x04, 0x02, 0x1F }, // 'N'
	{ 0x0E, 0x11, 0x11, 0x11, 0x0E }, // 'O'
	{ 0x1F, 0x12, 0x12, 0x12, 0x0C }, // 'P'
	{ 0x0C, 0x12, 0x12, 0x13, 0x0D }, // 'Q'
	{ 0x1F, 0x14, 0x14, 0x16, 0x09 }, // 'R'
	{ 0x09, 0x15, 0x15, 0x15, 0x02 }, // 'S'
	{ 0x10, 0x10, 0x1F, 0x10, 0x10 }, // 'T'
	{ 0x1E, 0x01, 0x01, 0x01, 0x1E }, // 'U'
	{ 0x1C, 0x02, 0x01, 0x02, 0x1C }, // 'V'
	{ 0x1E, 0x01, 0x06, 0x01, 0x1E }, // 'W'
	{ 0x11, 0x0A, 0x04, 0x0A, 0x11 }, // 'X'
	{ 0x18, 0x04, 0x03, 0x04, 0x18 }, // 'Y'
	{ 0x11, 0x13, 0x15, 0x19, 0x11 }  // 'Z'
};

// ---------- Find message functions ----------
const char* FindTunnelMessage()
{
	if (CStats::CommercialPassed)
		return "LIBERTY TUNNEL HAS BEEN OPENED TO ALL TRAFFIC . . .   ";

	if (CStats::IndustrialPassed)
		return "FIRST PHASE LIBERTY TUNNEL HAS BEEN COMPLETED . . .   ";

	return "FIRST PHASE LIBERTY TUNNEL ABOUT TO BE COMPLETED . . .   ";
}

const char* FindBridgeMessage()
{
	if (CStats::CommercialPassed)
		return "STAUNTON LIFT BRIDGE IS OPERATIONAL AGAIN    ";

	if (CStats::IndustrialPassed)
		return "LONG DELAYS BEHIND US AS CALLAHAN BRIDGE IS FIXED . . .   STAUNTON LIFT BRIDGE STUCK OPEN   ";

	return "CHAOS AS CALLAHAN BRIDGE IS UNDER REPAIR. . .   ";
}

char String_Time[] = "THE TIME IS 12:34    ";
const char* FindTimeMessage()
{
	String_Time[12] = '0' + CClock::GetHours() / 10;
	String_Time[13] = '0' + CClock::GetHours() % 10;
	String_Time[15] = '0' + CClock::GetMinutes() / 10;
	String_Time[16] = '0' + CClock::GetMinutes() % 10;
	return String_Time;
}

// ---------- CScrollBar ----------
void CScrollBar::Init(CVector position, uint8 type, float sizeX, float sizeY, float sizeZ, uint8 red, uint8 green, uint8 blue, float scale)
{
	for (int i = 0; i < ARRAY_SIZE(m_MessageBar); ++i)
		m_MessageBar[i] = 0;

	m_pMessage = ". ";
	m_MessageCurrentChar = 0;
	m_MessageLength = 2;

	m_Counter  = 0;
	m_bVisible = false;
	m_Position = position;
	m_Type     = type;
	m_Size.x   = sizeX;
	m_Size.y   = sizeY;
	m_Size.z   = sizeZ;
	m_uRed     = red;
	m_uGreen   = green;
	m_uBlue    = blue;
	m_fScale   = scale;
}

static void
PickWeatherMessage(const char *&message)
{
	if (CWeather::Foggyness > 0.5f)
		message = "POOR VISIBILITY !   ";
	else if (CWeather::WetRoads > 0.5f)
		message = "ROADS ARE SLIPPERY !   ";
	else
		message = "ENJOY YOUR TRIP   ";
}

static void
PickTrafficMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		switch (CGeneral::GetRandomNumber() % 8)
		{
		case 0:
			message = "DRIVE CAREFULLY . . .   ";
			break;
		case 1:
			message = "RECENT WAVE OF CARJACKINGS. KEEP YOUR DOORS LOCKED !!!  ";
			break;
		case 2:
			message = "CHECK YOUR SPEED . . .  ";
			break;
		case 3:
			message = "KEEP YOUR EYES ON THE ROAD AND NOT ON THIS SIGN  ";
			break;
		case 4:
			PickWeatherMessage(message);
			break;
		case 5:
			message = FindTunnelMessage();
			break;
		case 6:
			message = FindBridgeMessage();
			break;
		case 7:
			message = FindTimeMessage();
			break;
		}
	}
}

static void
PickEntertainmentMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		switch (CGeneral::GetRandomNumber() % 12)
		{
		case 0:
			message = " )69TH STREET) STILL HOLDS TOP POSITION THIS MONTH AT THE BOX-OFFICE WITH )MY FAIR LADYBOY) JUST CREEPING UP BEHIND.   ";
			break;
		case 1:
			message = " TALKING OF )FANNIE). THERE IS STILL TIME TO CATCH THIS LOVELY FAMILY MUSICAL, ABOUT THE ORPHAN WHO IS SO EASILY TAKEN IN BY ANY MAN WITH LOADS OF MONEY.  ";
			break;
		case 2:
			message = " DO NOT MISS  )GTA3, THE MUSICAL) . . . ";
			break;
		case 3:
			message =
				" STILL RUNNING ARE )RATS) AND )GUYS AND DOGS), BETWEEN THEN THEY SHOULD HAVE THE LEGS TO LAST TILL THE AND OF THE YEAR. . . "
				" ALSO FOR FOUR LEGGED FANS, THE STAGE VERSION OF THE GRITTY REALISTIC )SATERDAY NIGHT BEAVER) OPENED LAST WEEKEND,"
				" AND I FOR ONE CERTAINLY ENJOYED THAT.  ";
			break;
		case 4:
			message =
				" NOW SHOWING STATE-WIDE, ARNOLD STEELONE, HOLLYWOODS BEST LIVING SPECIAL EFFECT, APPEARS AGAIN AS A HALF_MAN,"
				" HALF ANDROID IN THE HALF-BAKED ROMP, )TOP DOWN CITY). AN HOMAGE TO HIS EARLIER TWO MULTI_MILLION MAKING MOVIES,"
				" IN WHICH HE PLAYED TWO-DEE, AN OUT OF CONTROL MONSTER, INTENT ON CORRUPTING CIVILISATION!   ";
			break;
		case 5:
			message =
				" ALSO APPEARING THIS WEEK )HALF-COCKED) SEES CHUCK SCHWARTZ UP TO HIS USUAL NONSENSE AS HE TAKES ON HALF OF LIBERTY CITY"
				" IN AN ATTEMPT TO SAVE HIS CROSS-DRESSING LADY-BOY SIDEKICK, )MISS PING-PONG), FROM A GANG OF RUTHLESS COSMETIC SURGEONS.    ";
			break;
		case 6:
			message =
				" STILL SHOWING: )SOLDIERS OF MISFORTUNE), ATTROCIOUS ACTING WHICH SEES BOYZ 2 GIRLZ) TRANSITION FROM THE CHARTS TO THE BIG SCREEN,"
				" AT LEAST THEY ALL DIE AT THE END. . . ";
			break;
		case 7:
			message =
				" )BADFELLAS) IS STILL GOING STRONG WITH CROWDS ALMOST BEING PUSHED INTO CINEMAS TO SEE THIS ONE."
				" ANOTHER ONE WORTH LOOKING INTO IS )THE TUNNEL).    ";
			break;
		case 8:
			message = FindTunnelMessage();
			break;
		case 9:
			message = FindBridgeMessage();
			break;
		case 10:
			message = FindTimeMessage();
			break;
		case 11:
			message = "WWW.ROCKSTARGAMES.COM    ";
			break;
		}
	}
}

static void
PickRandomAirportDoorsMessage(const char *&message)
{
	switch (CGeneral::GetRandomNumber() % 4)
	{
	case 0:
		message = "WELCOME TO LIBERTY CITY . . .   ";
		break;
	case 1:
		message = "PLEASE HAVE YOUR PASSPORT READY . . .   ";
		break;
	case 2:
		message = "PLACE KEYS, FIREARMS, CHANGE AND OTHER METAL OBJECTS ON THE TRAY PLEASE . . .  ";
		break;
	case 3:
		message = FindTimeMessage();
		break;
	}
}

static void
PickAirportDoorsMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		PickRandomAirportDoorsMessage(message);
	}
}

static void
PickAirportFrontMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		switch (CGeneral::GetRandomNumber() % 4)
		{
		case 0:
			message = "WELCOME TO FRANCIS INTERNATIONAL AIRPORT . . .  ";
			break;
		case 1:
			message = "PLEASE DO NOT LEAVE LUGGAGE UNATTENDED . . .  ";
			break;
		case 2:
			message = "FOLLOW 1 FOR LONG AND SHORT TERM PARKING  ";
			break;
		case 3:
			message = FindTimeMessage();
			break;
		}
	}
}

static void
PickStoreMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		switch (CGeneral::GetRandomNumber() % 10)
		{
		case 0:
			message = "WWW.ROCKSTARGAMES.COM    ";
			break;
		case 1:
			message = "GTA3   OUT NOW . . . ";
			break;
		case 2:
			message = "OUR STUFF IS  CHEAP CHEAP CHEAP      ";
			break;
		case 3:
			message = "BUY 12 CDS GET ONE FREE . . . ";
			break;
		case 4:
			message = "APPEARING IN SHOP SOON, )THE BLOODY CHOPPERS), WITH THEIR NEW ALBUM, )IS THAT MY DAUGHTER?) ";
			break;
		case 5:
			message = "THIS MONTH IS OUR CRAZY CLEAROUT MONTH, EVERYTHING MUST GO, CDS, DVDS, STAFF, EVEN OUR CARPETS!    ";
			break;
		case 6:
			message =
				"OUT THIS WEEK: THE THEME TUNE TO )BOYS TO GIRLS) FIRST MOVIE )SOLDIERS OF MISFORTUNE), "
				"THE SINGLE )LET ME IN YOU)RE BODY-BAG) IS TAKEN FROM THE SOUNDTRACK ALBUM, )BOOT CAMP BOYS). "
				"ALSO INCLUDES THE SMASH SINGLE, )PRAY IT GOES OK).    ";
			break;
		case 7:
			message =
				"ALBUMS OUT THIS WEEK: MARYDANCING, )MUTHA O) CHRIST), FEATURING THE SINGLE )WASH HIM OFF), "
				"ALSO CRAIG GRAYS) DEBUT, )FADE AWAY), INCLUDES THE SINGLE OF THE SAME NAME. . . ";
			break;
		case 8:
			message =
				"ON THE FILM FRONT, A NELY COMPILED COMPILATION OF ARNOLD STEELONES GREATEST MOVIES ON DVD. "
				"THE PACK INCLUDES THE EARLY )BY-CEP), THE CULT CLASSIC )FUTURE ANNHILATOR), AND THE HILARIOUS CROSS-DRESSING COMEDY )SISTERS). "
				"ONE FOR ALL THE FAMILY. . . ";
			break;
		case 9:
			message = FindTimeMessage();
			break;
		}
	}
}

static void
PickLastUsedCarsMessage(const char *&message)
{
	if (CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_FRENCH || CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_GERMAN)
		message = "QUICK, TAKE A LOOK AT OUR CURRENT STOCK )CAUSE THESE AUTOS ARE MOVIN) FAST . . .  ";
	else
		message = "HTTP:((ROCKSTARGAMES.COM(GRANDTHEFTAUTO3(CAPITALAUTOS    ";
}

static void
PickUsedCarsMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		switch (CGeneral::GetRandomNumber() % 11)
		{
		case 0:
			message = "QUICK, TAKE A LOOK AT OUR CURRENT STOCK )CAUSE THESE AUTOS ARE MOVIN) FAST . . .  ";
			break;
		case 1:
			message = "THAT)S RIGHT, HERE AT )CAPITAL AUTO SALES) OUR VEHICLES ARE SO GOOD THAT THEY PRACTICALLY DRIVE THEMSELVES OFF OUR LOT . . .   ";
			break;
		case 2:
			message = "EASY CREDIT ON ALL CARS . . .   ";
			break;
		case 3:
			message = "FEEL LIKE A STUD IN ONE OF OUR STALLIONS OR TEST-DRIVE OUR BANSHEE, IT)S A REAL STEAL!!!   ";
			break;
		case 4:
			message = "TRY OUR HARDY PERENNIAL, IT)LL LAST YOU THE WHOLE YEAR. OUR BOBCATS AIN)T NO PUSSIES EITHER!!!   ";
			break;
		case 5:
			message = "IF IT)S A GUARANTEE YOU'RE AFTER, GO SOMEWHERE ELSE, )CAPITAL) CARS ARE THAT GOOD THEY DON)T NEED GUARANTEES!!!   ";
			break;
		case 6:
			message = "TOP DOLLAR OFFERED FOR YOUR OLD WHEELS, NOT YOUR CAR, JUST IT)S WHEELS. . .   ";
			break;
		case 7:
			message = "THAT)S RIGHT WE)RE CAR SILLY. TEST DRIVE ANY CAR, YOU WON)T WANT TO BRING IT BACK!!!   ";
			break;
		case 8:
			message = "FREE FLUFFY DICE WITH ALL PURCHASES. . .";
			break;
		case 9:
			PickLastUsedCarsMessage(message);
			break;
		case 10:
			message = FindTimeMessage();
			break;
		}
	}
}

static void
SetScrollBarIntensity(float distanceFromCamera, float &intensity)
{
	if (distanceFromCamera < 75.0f)
		intensity = 1.0f;
	else
		intensity = 1.0f - 4.0f * (distanceFromCamera - 75.0f) / 100.0f;
}

static void
ScrollMessageBar(uint8 *messageBar, int size)
{
	for (int i = 0; i < size-1; i++)
		messageBar[i] = messageBar[i + 1];
}

static void
PickLastBusinessMessage(const char *&message)
{
	if (CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_FRENCH || CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_GERMAN)
		message = FindTimeMessage();
	else
		message = "WWW.GRANDTHEFTAUTO3.COM    ";
}

static void
AddRandomGlitch(uint8 *messageBar, int size)
{
	// Introduce some random displaying glitches; signs aren't supposed to be perfect :P
	switch (CGeneral::GetRandomNumber() & 0xFF)
	{
	case 0x0D: messageBar[size-1] = 0;                 break;
	case 0xE3: messageBar[size-1] = 0xE3;              break;
	case 0x64: messageBar[size-1] = ~messageBar[size-1]; break;
	}
}

static void
PickBusinessMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		switch (CGeneral::GetRandomNumber() % 7)
		{
		case 0:
			message = "SHARES  UYE<10% DWD<20% NDWE>22% . . .   ";
			break;
		case 1:
			message = "CRIME WAVE HITS LIBERTY CITY . . .   ";
			break;
		case 2:
			message = "SHARES  OBR>29% MADD<76% LEZ<11% ADAMSKI>53% AAG>110%. . .   ";
			break;
		case 3:
			message = FindTunnelMessage();
			break;
		case 4:
			message = FindBridgeMessage();
			break;
		case 5:
			message = FindTimeMessage();
			break;
		case 6:
			PickLastBusinessMessage(message);
			break;
		}
	}
}

void CScrollBar::LoadNextMessage()
{
	const char* previousMessage = m_pMessage;
	switch (m_Type)
	{
	case SCROLL_BUSINESS:
		PickBusinessMessage(previousMessage, m_pMessage);
		break;
	case SCROLL_TRAFFIC:
		PickTrafficMessage(previousMessage, m_pMessage);
		break;
	case SCROLL_ENTERTAINMENT:
		PickEntertainmentMessage(previousMessage, m_pMessage);
		break;
	case SCROLL_AIRPORT_DOORS:
		PickAirportDoorsMessage(previousMessage, m_pMessage);
		break;
	case SCROLL_AIRPORT_FRONT:
		PickAirportFrontMessage(previousMessage, m_pMessage);
		break;
	case SCROLL_STORE:
		PickStoreMessage(previousMessage, m_pMessage);
		break;
	case SCROLL_USED_CARS:
		PickUsedCarsMessage(previousMessage, m_pMessage);
		break;
	}

	m_MessageLength = (uint32)strlen(m_pMessage);
	m_MessageCurrentChar = 0;
}

void CScrollBar::Update()
{
	float distanceFromCamera = (TheCamera.GetPosition() - m_Position).Magnitude();
	if (distanceFromCamera > 100.0f)
	{
		m_bVisible = false;
		return;
	}

	m_bVisible = true;

	SetScrollBarIntensity(distanceFromCamera, m_fIntensity);

	m_Counter = (m_Counter + 1) % 8;
		
	// if message is fully printed, load up the next one
	if (m_Counter == 0 && ++m_MessageCurrentChar >= m_MessageLength)
	{
		LoadNextMessage();
	}

	// Scroll
	ScrollMessageBar(m_MessageBar, ARRAY_SIZE(m_MessageBar));
	m_MessageBar[ARRAY_SIZE(m_MessageBar)-1] = m_Counter < 5 ? ScrollCharSet[m_pMessage[m_MessageCurrentChar] - ' '][m_Counter] : 0;

	AddRandomGlitch(m_MessageBar, ARRAY_SIZE(m_MessageBar));

}

static void
SetScrollBarRenderStates()
{
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND,          (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,         (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,     (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER,     RwTextureGetRaster(gpCoronaTexture[0]));
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       (void*)TRUE);
}

void CScrollBar::RenderColumn(int i, uint8 r, uint8 g, uint8 b)
{
	CVector coronaCoord, screenCoord;
	float screenW, screenH;
	for (int j = 0; j < 5; ++j)
	{
		coronaCoord.x = m_Position.x + m_Size.x * i;
		coronaCoord.y = m_Position.y + m_Size.y * i;
		coronaCoord.z = m_Position.z + m_Size.z * j;

		// Render main coronas
		if (m_MessageBar[i] & (1 << j))
		{
			if (CSprite::CalcScreenCoors(coronaCoord, &screenCoord, &screenW, &screenH, true))
			{
				CSprite::RenderBufferedOneXLUSprite(
					screenCoord.x, screenCoord.y, screenCoord.z,
					screenW * m_fScale, screenH * m_fScale,
					r, g, b,
					255, 1.0f / screenCoord.z, 255);
			}
		}
		// Render smaller and faded coronas for a trailing effect
		else if (m_MessageBar[i - 1] & (1 << j))
		{
			if (CSprite::CalcScreenCoors(coronaCoord, &screenCoord, &screenW, &screenH, true))
			{
				CSprite::RenderBufferedOneXLUSprite(
					screenCoord.x, screenCoord.y, screenCoord.z,
					screenW * m_fScale * 0.8f,
					screenH * m_fScale * 0.8f,
					r / 2,
					g / 2,
					b / 2,
					255, 1.0f / screenCoord.z, 255);
			}
		}
	}
}

void CScrollBar::Render()
{
	if (!TheCamera.IsSphereVisible(m_Position, 2.0f * 20.0f * (ABS(m_Size.x) + ABS(m_Size.y))))
		return;

	CSprite::InitSpriteBuffer();

	// Calculate intensity of colours
	uint8 r = m_fIntensity * m_uRed;
	uint8 g = m_fIntensity * m_uGreen;
	uint8 b = m_fIntensity * m_uBlue;

	// Set render states
	SetScrollBarRenderStates();

	for (int i = 1; i < ARRAY_SIZE(m_MessageBar); ++i)
	{
		RenderColumn(i, r, g, b);
	}

	CSprite::FlushSpriteBuffer();
}
