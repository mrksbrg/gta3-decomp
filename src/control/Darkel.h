#ifndef __GTA_DARKEL_H__
#define __GTA_DARKEL_H__

#include "ModelIndices.h"
#include "WeaponType.h"

class CVehicle;
class CPed;

enum
{
	KILLFRENZY_NONE,
	KILLFRENZY_ONGOING,
	KILLFRENZY_PASSED,
	KILLFRENZY_FAILED,
};

// With which weapon, for how long and how many to kill
struct CFrenzyTask
{
	eWeaponType weaponType;
	int32 time;
	uint16 kill;
};

// Which models count
struct CFrenzyModels
{
	int32 modelId0;
	int32 modelId2;
	int32 modelId3;
	int32 modelId4;
};

// How it is announced and what counts
struct CFrenzyRules
{
	bool standardSound;
	bool needHeadShot;
};

class CDarkel
{
private:
	static int32 TimeLimit;
	static int32 PreviousTime;
	static int32 TimeOfFrenzyStart;
	static int32 WeaponType;
	static int32 AmmoInterruptedWeapon;
	static int32 KillsNeeded;
	static int8 InterruptedWeapon;
	static bool bStandardSoundAndMessages;
	static bool bNeedHeadShot;
	static bool bProperKillFrenzy;
	static uint16 Status;
	static uint16 RegisteredKills[NUM_DEFAULT_MODELS];
	static int32 ModelToKill;
	static int32 ModelToKill2;
	static int32 ModelToKill3;
	static int32 ModelToKill4;
	static wchar *pStartMessage;
	static void ReturnInterruptedWeapon();
	static void FailFrenzy();
	static bool IsModelToKill(int32 model);
	static void DrawStartMessage(uint32 timePassedSinceStart, uint32 start, uint32 end);
	static void DrawTimeLeft();
	static void DrawKillsNeeded();
	static void DrawFrenzy();
	static void DrawFrenzyPassed();
	static void PassFrenzy();
	static void CountFrenzyKill(CPed *victim, bool headshot);
	static void DrawStartMessageInTime(uint32 timePassedSinceStart);
	static void DrawStandardMessage(uint32 timePassedSinceStart);

public:
	static uint8 CalcFade(uint32 time, uint32 min, uint32 max);
	static void DrawMessages(void);
	static bool FrenzyOnGoing();
	static void Init();
	static uint16 QueryModelsKilledByPlayer(int32 modelId);
	static uint16 ReadStatus();
	static void RegisterCarBlownUpByPlayer(CVehicle *vehicle);
	static void RegisterKillByPlayer(CPed *victim, eWeaponType weapontype, bool headshot = false);
	static void RegisterKillNotByPlayer(CPed* victim, eWeaponType weapontype);
	static void ResetModelsKilledByPlayer();
	static void ResetOnPlayerDeath();
	static void StartFrenzy(const CFrenzyTask &task, const CFrenzyModels &models, wchar *text, const CFrenzyRules &rules);
	static void Update();

};

#endif // __GTA_DARKEL_H__
