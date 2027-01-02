// The old and the new CMenuManager::ConstructStatLine side by side: statistics by chance, every row number and every language; what is written and what comes back compared
// settings: FIX_BUGS, USE_MEASUREMENTS_IN_METERS, MORE_LANGUAGES
// not compared under: PS2_MENU, with it the file holds none of these functions
// missed: AddStunts: ` >= ` for ` > ` in `AddAnswer(rows, names[best > 0 && best < ARRAY_SIZE(names) ? best : 0]);`, names[0] is taken either way
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#define MILES_IN_METER (0.000621371192f)
#define FEET_IN_METER (3.28084f)
enum{PEDTYPE_GANG1=7,PEDTYPE_GANG2,PEDTYPE_GANG3,PEDTYPE_GANG4,PEDTYPE_GANG5,PEDTYPE_GANG6,PEDTYPE_GANG7,PEDTYPE_GANG8,PEDTYPE_GANG9,PEDTYPE_CRIMINAL=19,NUM_PEDTYPES=23};
struct CStats{static int32 DaysPassed,NumberKillFrenziesPassed,PeopleKilledByOthers,CarsExploded,PeopleKilledByPlayer,ProgressMade,TotalProgressInGame,MaximumJumpFlips,MaximumJumpSpins,BestStuntJump,NumberOfUniqueJumpsFound,TotalNumberOfUniqueJumps,PassengersDroppedOffWithTaxi,MoneyMadeWithTaxi,MissionsGiven,MissionsPassed,ElBurroTime,Record4x4One,Record4x4Two,Record4x4Three,Record4x4Mayhem,LivesSavedWithAmbulance,CriminalsCaught,HighestLevelAmbulanceMission,LongestFlightInDodo,TimeTakenDefuseMission,TotalNumberKillFrenzies,TotalNumberMissions,TimesArrested,KgsOfExplosivesUsed,InstantHitsFiredByPlayer,InstantHitsHitByPlayer,CarsCrushed,mmRain,HelisDestroyed,FiresExtinguished,TimesDied,PedsKilledOfThisType[NUM_PEDTYPES],HighestScores[5];static float DistanceTravelledInVehicle,DistanceTravelledOnFoot,MaximumJumpDistance,MaximumJumpHeight;};
int32 CStats::DaysPassed,CStats::NumberKillFrenziesPassed,CStats::PeopleKilledByOthers,CStats::CarsExploded,CStats::PeopleKilledByPlayer,CStats::ProgressMade,CStats::TotalProgressInGame,CStats::MaximumJumpFlips,CStats::MaximumJumpSpins,CStats::BestStuntJump,CStats::NumberOfUniqueJumpsFound,CStats::TotalNumberOfUniqueJumps,CStats::PassengersDroppedOffWithTaxi,CStats::MoneyMadeWithTaxi,CStats::MissionsGiven,CStats::MissionsPassed,CStats::ElBurroTime,CStats::Record4x4One,CStats::Record4x4Two,CStats::Record4x4Three,CStats::Record4x4Mayhem,CStats::LivesSavedWithAmbulance,CStats::CriminalsCaught,CStats::HighestLevelAmbulanceMission,CStats::LongestFlightInDodo,CStats::TimeTakenDefuseMission,CStats::TotalNumberKillFrenzies,CStats::TotalNumberMissions,CStats::TimesArrested,CStats::KgsOfExplosivesUsed,CStats::InstantHitsFiredByPlayer,CStats::InstantHitsHitByPlayer,CStats::CarsCrushed,CStats::mmRain,CStats::HelisDestroyed,CStats::FiresExtinguished,CStats::TimesDied,CStats::PedsKilledOfThisType[NUM_PEDTYPES],CStats::HighestScores[5];float CStats::DistanceTravelledInVehicle,CStats::DistanceTravelledOnFoot,CStats::MaximumJumpDistance,CStats::MaximumJumpHeight;
struct CGame{static bool nastyGame;};bool CGame::nastyGame;struct CPlayerInfo{int32 m_nCollectedPackages,m_nTotalPackages;};struct CWorld{static CPlayerInfo Players[2];static uint8 PlayerInFocus;};CPlayerInfo CWorld::Players[2];uint8 CWorld::PlayerInFocus;
struct CTimer{static uint32 GetTimeInMilliseconds(){return 7654321;}};
wchar gUString[256],gUString2[256];void UnicodeStrcpy(wchar*d,const wchar*s){while((*d++=*s++)!=0);}
struct{wchar t[16];wchar*Get(const char*k){L(70);S(k);int i=0;for(;k[i];i++)t[i]=k[i];t[i]=0;return t;}}TheText;
void Shown(const char*t,void*a,bool f,void*b){L(80);S(t);L(f);L(a!=nil);if(a)L(*(uint32*)a);L(b!=nil);if(b)L(*(uint32*)b);}
namespace Old {
struct CMenuManager{enum LANGUAGE{LANGUAGE_AMERICAN,LANGUAGE_FRENCH,LANGUAGE_GERMAN,LANGUAGE_ITALIAN,LANGUAGE_SPANISH,
#ifdef MORE_LANGUAGES
LANGUAGE_POLISH,LANGUAGE_RUSSIAN,LANGUAGE_JAPANESE,
#endif
};int32 m_PrefsLanguage;static void BuildStatLine(const char*t,void*a,bool f,void*b){Shown(t,a,f,b);}int ConstructStatLine(int);};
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

}
// END OF OLD
namespace New {
struct CMenuManager{enum LANGUAGE{LANGUAGE_AMERICAN,LANGUAGE_FRENCH,LANGUAGE_GERMAN,LANGUAGE_ITALIAN,LANGUAGE_SPANISH,
#ifdef MORE_LANGUAGES
LANGUAGE_POLISH,LANGUAGE_RUSSIAN,LANGUAGE_JAPANESE,
#endif
};int32 m_PrefsLanguage;static void BuildStatLine(const char*t,void*a,bool f,void*b){Shown(t,a,f,b);}int ConstructStatLine(int);};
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

}
// END OF NEW

int32 V(){return R(4)==0?0:R(6)==0?-(int32)R(50):(int32)R(R(3)?30:2000000);}
template<class M>void run(int row,int32 language){gUString[0]=gUString2[0]=77;gUString2[1]=0;M m;m.m_PrefsLanguage=language;L(m.ConstructStatLine(row));for(int i=0;i<2;i++)L(gUString[i]);for(int i=0;i<8;i++)L(gUString2[i]);}
int main(){const int n=4000;std::vector<uint32>a,b;int32*v[]={&CStats::DaysPassed,&CStats::NumberKillFrenziesPassed,&CStats::PeopleKilledByOthers,&CStats::CarsExploded,&CStats::PeopleKilledByPlayer,&CStats::ProgressMade,&CStats::TotalProgressInGame,&CStats::MaximumJumpFlips,&CStats::MaximumJumpSpins,&CStats::BestStuntJump,&CStats::NumberOfUniqueJumpsFound,&CStats::TotalNumberOfUniqueJumps,&CStats::PassengersDroppedOffWithTaxi,&CStats::MoneyMadeWithTaxi,&CStats::MissionsGiven,&CStats::MissionsPassed,&CStats::ElBurroTime,&CStats::Record4x4One,&CStats::Record4x4Two,&CStats::Record4x4Three,&CStats::Record4x4Mayhem,&CStats::LivesSavedWithAmbulance,&CStats::CriminalsCaught,&CStats::HighestLevelAmbulanceMission,&CStats::LongestFlightInDodo,&CStats::TimeTakenDefuseMission,&CStats::TotalNumberKillFrenzies,&CStats::TotalNumberMissions,&CStats::TimesArrested,&CStats::KgsOfExplosivesUsed,&CStats::InstantHitsFiredByPlayer,&CStats::InstantHitsHitByPlayer,&CStats::CarsCrushed,&CStats::mmRain,&CStats::HelisDestroyed,&CStats::FiresExtinguished,&CStats::TimesDied};float*f[]={&CStats::DistanceTravelledInVehicle,&CStats::DistanceTravelledOnFoot,&CStats::MaximumJumpDistance,&CStats::MaximumJumpHeight};
for(int k=0;k<n;k++){for(int32*p:v)*p=V();for(float*p:f)*p=R(900000)/7.0f;for(int32&x:CStats::PedsKilledOfThisType)x=V();for(int32&x:CStats::HighestScores)x=R(2)?V():0;CStats::BestStuntJump=(int32)R(13)-2;CStats::TotalProgressInGame=R(5)?2+R(300):0;
for(CPlayerInfo&p:CWorld::Players){p.m_nCollectedPackages=R(101);p.m_nTotalPackages=R(4)?R(101):0;}CWorld::PlayerInFocus=R(2);CGame::nastyGame=R(3)!=0;int32 language=(int32)R(11)-1;
for(int row=-2;row<64;row++){int w=row==63?99999:row;const CPlayerInfo kept[]={CWorld::Players[0],CWorld::Players[1]};a.clear();lg=&a;run<Old::CMenuManager>(w,language);b.clear();lg=&b;run<New::CMenuManager>(w,language);for(int i=0;i<2;i++){L(CWorld::Players[i].m_nTotalPackages!=kept[i].m_nTotalPackages);a.push_back(0);CWorld::Players[i]=kept[i];}if(a!=b){printf("differs at %d, row %d, language %d\n",k,w,language);return 1;}}}printf("same: %d pages, every row\n",n);}
