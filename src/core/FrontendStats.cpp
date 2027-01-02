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

// The rows of the page are counted one after the other, and only the wanted one is written.
struct StatRows
{
	int wanted;
	int count;
};

static bool
IsWantedRow(StatRows &rows)
{
	return rows.count++ == rows.wanted;
}

static void
AddHeading(StatRows &rows, const char *name)
{
	if (IsWantedRow(rows))
		CMenuManager::BuildStatLine(name, nil, false, nil);
}

static void
AddNumber(StatRows &rows, const char *name, int32 value)
{
	int32 shown = value;
	if (IsWantedRow(rows))
		CMenuManager::BuildStatLine(name, &shown, false, nil);
}

static void
AddNumberAboveZero(StatRows &rows, const char *name, int32 value)
{
	if (value > 0)
		AddNumber(rows, name, value);
}

static void
AddNumberOfTotal(StatRows &rows, const char *name, int32 value, int32 total)
{
	int32 shown = value;
	int32 shownTotal = total;
	if (IsWantedRow(rows))
		CMenuManager::BuildStatLine(name, &shown, false, &shownTotal);
}

static void
AddFraction(StatRows &rows, const char *name, float value)
{
	float shown = value;
	if (IsWantedRow(rows))
		CMenuManager::BuildStatLine(name, &shown, true, nil);
}

// A text on the right hand side
static void
AddAnswer(StatRows &rows, const char *name)
{
	if (IsWantedRow(rows)) {
		gUString[0] = '\0';
		UnicodeStrcpy(gUString2, TheText.Get(name));
	}
}

static void
AddHiddenPackages(StatRows &rows)
{
	CPlayerInfo &player = CWorld::Players[CWorld::PlayerInFocus];

	// Hidden packages shouldn't be shown with percent
#ifdef FIX_BUGS
	AddNumberOfTotal(rows, "PERPIC", player.m_nCollectedPackages, player.m_nTotalPackages);
#else
	float packagesPercent = 0.0f;
	if (player.m_nTotalPackages != 0)
		packagesPercent = player.m_nCollectedPackages * 100.0f / player.m_nTotalPackages;

	AddNumberOfTotal(rows, "PERPIC", packagesPercent, 100);
#endif
}

static void
AddProgress(StatRows &rows)
{
	AddHeading(rows, "PL_STAT");
	AddNumber(rows, "PER_COM", FindPercentCompleted());
	AddNumber(rows, "NMISON", CStats::MissionsGiven);
	AddNumberOfTotal(rows, "FEST_MP", CStats::MissionsPassed, CStats::TotalNumberMissions);
	if (CGame::nastyGame)
		AddNumberOfTotal(rows, "FEST_RP", CStats::NumberKillFrenziesPassed, CStats::TotalNumberKillFrenzies);
	AddHiddenPackages(rows);
	AddNumberOfTotal(rows, "NOUNIF", CStats::NumberOfUniqueJumpsFound, CStats::TotalNumberOfUniqueJumps);
	AddNumber(rows, "DAYSPS", CStats::DaysPassed);
}

static void
AddViolence(StatRows &rows)
{
	if (CGame::nastyGame) {
		AddNumber(rows, "PE_WAST", CStats::PeopleKilledByPlayer);
		AddNumber(rows, "PE_WSOT", CStats::PeopleKilledByOthers);
	}
	AddNumber(rows, "CAR_EXP", CStats::CarsExploded);
	AddNumber(rows, "TM_BUST", CStats::TimesArrested);
	AddNumber(rows, "TM_DED", CStats::TimesDied);
	AddNumber(rows, "GNG_WST", CStats::PedsKilledOfThisType[PEDTYPE_GANG9] + CStats::PedsKilledOfThisType[PEDTYPE_GANG8]
			+ CStats::PedsKilledOfThisType[PEDTYPE_GANG7] + CStats::PedsKilledOfThisType[PEDTYPE_GANG6]
			+ CStats::PedsKilledOfThisType[PEDTYPE_GANG5] + CStats::PedsKilledOfThisType[PEDTYPE_GANG4]
			+ CStats::PedsKilledOfThisType[PEDTYPE_GANG3] + CStats::PedsKilledOfThisType[PEDTYPE_GANG2]
			+ CStats::PedsKilledOfThisType[PEDTYPE_GANG1]);
	AddNumber(rows, "DED_CRI", CStats::PedsKilledOfThisType[PEDTYPE_CRIMINAL]);
	AddNumber(rows, "HEL_DST", CStats::HelisDestroyed);
	AddNumber(rows, "KGS_EXP", CStats::KgsOfExplosivesUsed);
	AddNumber(rows, "ACCURA", (CStats::InstantHitsFiredByPlayer == 0 ? 0 :
			CStats::InstantHitsHitByPlayer * 100.0f / CStats::InstantHitsFiredByPlayer));
}

static void
AddRecords(StatRows &rows)
{
	AddNumberAboveZero(rows, "ELBURRO", CStats::ElBurroTime);
	AddNumberAboveZero(rows, "FEST_R1", CStats::Record4x4One);
	AddNumberAboveZero(rows, "FEST_R2", CStats::Record4x4Two);
	AddNumberAboveZero(rows, "FEST_R3", CStats::Record4x4Three);
	AddNumberAboveZero(rows, "FEST_RM", CStats::Record4x4Mayhem);
	AddNumberAboveZero(rows, "FEST_LF", CStats::LongestFlightInDodo);
	AddNumberAboveZero(rows, "FEST_BD", CStats::TimeTakenDefuseMission);
	AddNumber(rows, "CAR_CRU", CStats::CarsCrushed);
}

static void
AddHighestScores(StatRows &rows)
{
	if (CStats::HighestScores[0] > 0) {
		AddHeading(rows, "FEST_BB");
		AddNumber(rows, "FEST_H0", CStats::HighestScores[0]);
	}
	if (CStats::HighestScores[4] + CStats::HighestScores[3] + CStats::HighestScores[2] + CStats::HighestScores[1] > 0)
		AddHeading(rows, "FEST_GC");
	AddNumberAboveZero(rows, "FEST_H1", CStats::HighestScores[1]);
	AddNumberAboveZero(rows, "FEST_H2", CStats::HighestScores[2]);
	AddNumberAboveZero(rows, "FEST_H3", CStats::HighestScores[3]);
	AddNumberAboveZero(rows, "FEST_H4", CStats::HighestScores[4]);
}

#ifndef USE_MEASUREMENTS_IN_METERS
static void
AddDistancesInMiles(StatRows &rows)
{
	AddFraction(rows, "FEST_DF", CStats::DistanceTravelledOnFoot * MILES_IN_METER);
	AddFraction(rows, "FEST_DC", CStats::DistanceTravelledInVehicle * MILES_IN_METER);
	AddNumber(rows, "MMRAIN", CStats::mmRain);
	AddFraction(rows, "MXCARD", CStats::MaximumJumpDistance * FEET_IN_METER);
	AddFraction(rows, "MXCARJ", CStats::MaximumJumpHeight * FEET_IN_METER);
}
#endif

static void
AddDistancesInMeters(StatRows &rows)
{
	AddFraction(rows, "FESTDFM", CStats::DistanceTravelledOnFoot);
	AddFraction(rows, "FESTDCM", CStats::DistanceTravelledInVehicle);
	AddNumber(rows, "MMRAIN", CStats::mmRain);
	AddFraction(rows, "MXCARDM", CStats::MaximumJumpDistance);
	AddFraction(rows, "MXCARJM", CStats::MaximumJumpHeight);
}

static void
AddDistances(StatRows &rows, int32 language)
{
#ifdef MORE_LANGUAGES
	const int32 lastLanguage = CMenuManager::LANGUAGE_JAPANESE;
#else
	const int32 lastLanguage = CMenuManager::LANGUAGE_SPANISH;
#endif

	if (language < CMenuManager::LANGUAGE_AMERICAN || language > lastLanguage)
		return;
#ifndef USE_MEASUREMENTS_IN_METERS
	if (language == CMenuManager::LANGUAGE_AMERICAN) {
		AddDistancesInMiles(rows);
		return;
	}
#endif
	AddDistancesInMeters(rows);
}

static void
AddStunts(StatRows &rows)
{
	static const char *const names[] = { "NOSTUC", "INSTUN", "PRINST", "DBINST", "DBPINS", "TRINST", "PRTRST", "QUINST", "PQUINS" };
	int32 best = CStats::BestStuntJump;

	AddNumber(rows, "MXFLIP", CStats::MaximumJumpFlips);
	AddNumber(rows, "MXJUMP", CStats::MaximumJumpSpins);
	AddHeading(rows, "BSTSTU");
	AddAnswer(rows, names[best > 0 && best < ARRAY_SIZE(names) ? best : 0]);
}

static void
AddSideJobs(StatRows &rows)
{
	AddNumber(rows, "PASDRO", CStats::PassengersDroppedOffWithTaxi);
	AddNumber(rows, "MONTAX", CStats::MoneyMadeWithTaxi);
	AddNumber(rows, "FEST_LS", CStats::LivesSavedWithAmbulance);
	AddNumber(rows, "FEST_HA", CStats::HighestLevelAmbulanceMission);
	AddNumber(rows, "FEST_CC", CStats::CriminalsCaught);
	AddNumber(rows, "FEST_FE", CStats::FiresExtinguished);
	AddNumber(rows, "DAYPLC", CTimer::GetTimeInMilliseconds() + 100);
}

// rowIdx 99999 returns total numbers of rows. otherwise it returns 0.
int
CMenuManager::ConstructStatLine(int rowIdx)
{
	StatRows rows = { rowIdx, 0 };

	AddProgress(rows);
	AddViolence(rows);
	AddRecords(rows);
	AddHighestScores(rows);
	AddDistances(rows, m_PrefsLanguage);
	AddStunts(rows);
	AddSideJobs(rows);

	return rowIdx >= 0 && rowIdx < rows.count ? 0 : rows.count;
}

#endif
