#include "common.h"

#include "Entity.h"
#include "General.h"
#include "Clock.h"
#include "Frontend.h"
#include "FluffAdverts.h"

const char* FindTimeMessage();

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

void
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

void
PickUsedCarsMessage(const char *previousMessage, const char *&message)
{
	while (previousMessage == message)
	{
		PickRandomUsedCarsMessage(message);
	}
}
