#include "common.h"
#include "main.h"

#include "Entity.h"
#include "Fluff.h"
#include "General.h"
#include "Clock.h"
#include "Weather.h"
#include "Stats.h"
#include "Frontend.h"
#include "FluffShared.h"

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
PickRandomTrafficMessage(const char *&message)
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

static void
PickTrafficMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		PickRandomTrafficMessage(message);
	}
}

static void
PickRandomEntertainmentMessage(const char *&message)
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

static void
PickEntertainmentMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		PickRandomEntertainmentMessage(message);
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
PickRandomStoreMessage(const char *&message)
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

static void
PickStoreMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		PickRandomStoreMessage(message);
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
PickRandomUsedCarsMessage(const char *&message)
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

static void
PickUsedCarsMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		PickRandomUsedCarsMessage(message);
	}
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
PickRandomBusinessMessage(const char *&message)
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

static void
PickBusinessMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		PickRandomBusinessMessage(message);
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
