#define FORCE_PC_SCALING
#define WITHWINDOWS
#define WITHDINPUT
#include "common.h"
#include "harness.h"
#ifndef PS2_MENU
#include "crossplatform.h"
#include "platform.h"
#include "Frontend.h"
#include "Font.h"
#include "Pad.h"
#include "Text.h"
#include "main.h"
#include "RwHelper.h"
#include "Timer.h"
#include "Game.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "General.h"
#include "GenericGameStorage.h"
#include "Script.h"
#include "Camera.h"
#include "ControllerConfig.h"
#include "Vehicle.h"
#include "MBlur.h"
#include "PlayerSkin.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Renderer.h"
#include "CdStream.h"
#include "Radar.h"
#include "Stats.h"
#include "Messages.h"
#include "FileLoader.h"
#include "frontendoption.h"

static void
PrintTwoStatValues(bool itsFloat, void *stat, void *stat2)
{
	if (itsFloat) 
		sprintf(gString2, "  %.2f %s %.2f", *(float*)stat, UnicodeToAscii(TheText.Get("FEST_OO")), *(float*)stat2);
	else 
		sprintf(gString2, "  %d %s %d", *(int*)stat, UnicodeToAscii(TheText.Get("FEST_OO")), *(int*)stat2);
}

static void
PrintStatValues(bool itsFloat, void *stat, void *stat2)
{
	if (stat2) {
		PrintTwoStatValues(itsFloat, stat, stat2);
	} else if (stat) {
		if (itsFloat)
			sprintf(gString2, "  %.2f", *(float*)stat);
		else
			sprintf(gString2, "  %d", *(int*)stat);
	} else
		gString2[0] = '\0';
}

void
CMenuManager::BuildStatLine(Const char *text, void *stat, bool itsFloat, void *stat2)
{
	if (!text)
		return;

#ifdef MORE_LANGUAGES
	if (CFont::IsJapanese() && stat2)
		if (itsFloat)
			sprintf(gString2, "  %.2f/%.2f", *(float*)stat, *(float*)stat2);
		else
			sprintf(gString2, "  %d/%d", *(int*)stat, *(int*)stat2);
	else
#endif
	PrintStatValues(itsFloat, stat, stat2);

	UnicodeStrcpy(gUString, TheText.Get(text));
	AsciiToUnicode(gString2, gUString2);
}

static int
FindPercentCompleted(void)
{
	int percentCompleted = (CStats::TotalProgressInGame == 0 ? 0 :
		CStats::ProgressMade * 100.0f / (CGame::nastyGame ? CStats::TotalProgressInGame : CStats::TotalProgressInGame - 1));
	percentCompleted = Min(percentCompleted, 100);	return percentCompleted;
}

// rowIdx 99999 returns total numbers of rows. otherwise it returns 0.
int
CMenuManager::ConstructStatLine(int rowIdx)
{
#define int_STAT_IS_FLOAT false
#define float_STAT_IS_FLOAT true
#define STAT_LINE_1(varType, left, right1) \
	do { \
		if(counter == rowIdx){ \
			varType a = right1; \
			BuildStatLine(left, &a, varType##_STAT_IS_FLOAT, nil); \
			return 0; \
		} counter++; \
	} while(0)

#define STAT_LINE_2(varType, left, right1, right2) \
	do { \
		if(counter == rowIdx){ \
			varType a = right1; \
			varType b = right2; \
			BuildStatLine(left, &a, varType##_STAT_IS_FLOAT, &b); \
			return 0; \
		} counter++; \
	} while(0)

#define TEXT_ON_LEFT_GXT(name) \
	do { \
		if(counter == rowIdx){ \
			BuildStatLine(name, nil, false, nil); \
			return 0; \
		} counter++; \
	} while(0)

#define TEXT_ON_RIGHT(text) \
	do { \
		if(counter == rowIdx){ \
			gUString[0] = '\0'; \
			UnicodeStrcpy(gUString2, text); \
			return 0; \
		} counter++; \
	} while(0)

	// Like TEXT_ON_LEFT_GXT, but counter wasn't initialized yet I think
	if (rowIdx == 0) {
		BuildStatLine("PL_STAT", nil, false, nil);
		return 0;
	}

	int percentCompleted = FindPercentCompleted();


	switch (rowIdx) {
		// 0 is the heading text above
		case 1: {
			BuildStatLine("PER_COM", &percentCompleted, false, nil);
			return 0;
		}
		case 2: {
			BuildStatLine("NMISON", &CStats::MissionsGiven, false, nil);
			return 0;
		}
		case 3: {
			BuildStatLine("FEST_MP", &CStats::MissionsPassed, false, &CStats::TotalNumberMissions);
			return 0;
		}
	}
	int counter = 4;

	if (CGame::nastyGame)
		STAT_LINE_2(int, "FEST_RP", CStats::NumberKillFrenziesPassed, CStats::TotalNumberKillFrenzies);
	
	CPlayerInfo &player = CWorld::Players[CWorld::PlayerInFocus];

	// Hidden packages shouldn't be shown with percent
#ifdef FIX_BUGS
	STAT_LINE_2(int, "PERPIC", player.m_nCollectedPackages, player.m_nTotalPackages);
#else
	float packagesPercent = 0.0f;
	if (player.m_nTotalPackages != 0)
		packagesPercent = player.m_nCollectedPackages * 100.0f / player.m_nTotalPackages;

	STAT_LINE_2(int, "PERPIC", packagesPercent, 100);
#endif
	STAT_LINE_2(int, "NOUNIF", CStats::NumberOfUniqueJumpsFound, CStats::TotalNumberOfUniqueJumps);
	STAT_LINE_1(int, "DAYSPS", CStats::DaysPassed);
	if (CGame::nastyGame) {
		STAT_LINE_1(int, "PE_WAST", CStats::PeopleKilledByPlayer);
		STAT_LINE_1(int, "PE_WSOT", CStats::PeopleKilledByOthers);
	}
	STAT_LINE_1(int, "CAR_EXP", CStats::CarsExploded);
	STAT_LINE_1(int, "TM_BUST", CStats::TimesArrested);
	STAT_LINE_1(int, "TM_DED", CStats::TimesDied);
	STAT_LINE_1(int, "GNG_WST", CStats::PedsKilledOfThisType[PEDTYPE_GANG9] + CStats::PedsKilledOfThisType[PEDTYPE_GANG8]
			+ CStats::PedsKilledOfThisType[PEDTYPE_GANG7] + CStats::PedsKilledOfThisType[PEDTYPE_GANG6]
			+ CStats::PedsKilledOfThisType[PEDTYPE_GANG5] + CStats::PedsKilledOfThisType[PEDTYPE_GANG4]
			+ CStats::PedsKilledOfThisType[PEDTYPE_GANG3] + CStats::PedsKilledOfThisType[PEDTYPE_GANG2]
			+ CStats::PedsKilledOfThisType[PEDTYPE_GANG1]);
	STAT_LINE_1(int, "DED_CRI", CStats::PedsKilledOfThisType[PEDTYPE_CRIMINAL]);
	STAT_LINE_1(int, "HEL_DST", CStats::HelisDestroyed);
	STAT_LINE_1(int, "KGS_EXP", CStats::KgsOfExplosivesUsed);
	STAT_LINE_1(int, "ACCURA", (CStats::InstantHitsFiredByPlayer == 0 ? 0 :
			CStats::InstantHitsHitByPlayer * 100.0f / CStats::InstantHitsFiredByPlayer));
	
	if (CStats::ElBurroTime > 0) {
		STAT_LINE_1(int, "ELBURRO", CStats::ElBurroTime);
	}
	if (CStats::Record4x4One > 0) {
		STAT_LINE_1(int, "FEST_R1", CStats::Record4x4One);
	}
	if (CStats::Record4x4Two > 0) {
		STAT_LINE_1(int, "FEST_R2", CStats::Record4x4Two);
	}
	if (CStats::Record4x4Three > 0) {
		STAT_LINE_1(int, "FEST_R3", CStats::Record4x4Three);
	}
	if (CStats::Record4x4Mayhem > 0) {
		STAT_LINE_1(int, "FEST_RM", CStats::Record4x4Mayhem);
	}
	if (CStats::LongestFlightInDodo > 0) {
		STAT_LINE_1(int, "FEST_LF", CStats::LongestFlightInDodo);
	}
	if (CStats::TimeTakenDefuseMission > 0) {
		STAT_LINE_1(int, "FEST_BD", CStats::TimeTakenDefuseMission);
	}
	STAT_LINE_1(int, "CAR_CRU", CStats::CarsCrushed);

	if (CStats::HighestScores[0] > 0) {
		TEXT_ON_LEFT_GXT("FEST_BB");
		STAT_LINE_1(int, "FEST_H0", CStats::HighestScores[0]);
	}
	if (CStats::HighestScores[4] + CStats::HighestScores[3] + CStats::HighestScores[2] + CStats::HighestScores[1] > 0) {
		TEXT_ON_LEFT_GXT("FEST_GC");
	}
	if (CStats::HighestScores[1] > 0) {
		STAT_LINE_1(int, "FEST_H1", CStats::HighestScores[1]);
	}
	if (CStats::HighestScores[2] > 0) {
		STAT_LINE_1(int, "FEST_H2", CStats::HighestScores[2]);
	}
	if (CStats::HighestScores[3] > 0) {
		STAT_LINE_1(int, "FEST_H3", CStats::HighestScores[3]);
	}
	if (CStats::HighestScores[4] > 0) {
		STAT_LINE_1(int, "FEST_H4", CStats::HighestScores[4]);
	}

	switch (m_PrefsLanguage) {
		case LANGUAGE_AMERICAN:
#ifndef USE_MEASUREMENTS_IN_METERS
			STAT_LINE_1(float, "FEST_DF", CStats::DistanceTravelledOnFoot * MILES_IN_METER);
			STAT_LINE_1(float, "FEST_DC", CStats::DistanceTravelledInVehicle * MILES_IN_METER);
			STAT_LINE_1(int, "MMRAIN", CStats::mmRain);
			STAT_LINE_1(float, "MXCARD", CStats::MaximumJumpDistance * FEET_IN_METER);
			STAT_LINE_1(float, "MXCARJ", CStats::MaximumJumpHeight * FEET_IN_METER);
			break;
#endif
		case LANGUAGE_FRENCH:
		case LANGUAGE_GERMAN:
		case LANGUAGE_ITALIAN:
		case LANGUAGE_SPANISH:
#ifdef MORE_LANGUAGES
		case LANGUAGE_POLISH:
		case LANGUAGE_RUSSIAN:
		case LANGUAGE_JAPANESE:
#endif
			STAT_LINE_1(float, "FESTDFM", CStats::DistanceTravelledOnFoot);
			STAT_LINE_1(float, "FESTDCM", CStats::DistanceTravelledInVehicle);
			STAT_LINE_1(int, "MMRAIN", CStats::mmRain);
			STAT_LINE_1(float, "MXCARDM", CStats::MaximumJumpDistance);
			STAT_LINE_1(float, "MXCARJM", CStats::MaximumJumpHeight);
			break;
		default:
			break;
	}

	STAT_LINE_1(int, "MXFLIP", CStats::MaximumJumpFlips);
	STAT_LINE_1(int, "MXJUMP", CStats::MaximumJumpSpins);
	TEXT_ON_LEFT_GXT("BSTSTU");

	switch (CStats::BestStuntJump) {
		case 1:
			TEXT_ON_RIGHT(TheText.Get("INSTUN"));
			break;
		case 2:
			TEXT_ON_RIGHT(TheText.Get("PRINST"));
			break;
		case 3:
			TEXT_ON_RIGHT(TheText.Get("DBINST"));
			break;
		case 4:
			TEXT_ON_RIGHT(TheText.Get("DBPINS"));
			break;
		case 5:
			TEXT_ON_RIGHT(TheText.Get("TRINST"));
			break;
		case 6:
			TEXT_ON_RIGHT(TheText.Get("PRTRST"));
			break;
		case 7:
			TEXT_ON_RIGHT(TheText.Get("QUINST"));
			break;
		case 8:
			TEXT_ON_RIGHT(TheText.Get("PQUINS"));
			break;
		default:
			TEXT_ON_RIGHT(TheText.Get("NOSTUC"));
			break;
	}

	STAT_LINE_1(int, "PASDRO", CStats::PassengersDroppedOffWithTaxi);
	STAT_LINE_1(int, "MONTAX", CStats::MoneyMadeWithTaxi);
	STAT_LINE_1(int, "FEST_LS", CStats::LivesSavedWithAmbulance);
	STAT_LINE_1(int, "FEST_HA", CStats::HighestLevelAmbulanceMission);
	STAT_LINE_1(int, "FEST_CC", CStats::CriminalsCaught);
	STAT_LINE_1(int, "FEST_FE", CStats::FiresExtinguished);
	STAT_LINE_1(int, "DAYPLC", CTimer::GetTimeInMilliseconds() + 100);
	return counter;

#undef STAT_LINE_1
#undef STAT_LINE_2
#undef TEXT_ON_LEFT_GXT
#undef TEXT_ON_RIGHT
#undef int_STAT_IS_FLOAT
#undef float_STAT_IS_FLOAT
}

#endif
