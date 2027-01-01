#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// "rampages": one rampage after another starts, for every weapon, with one model or any to hit, with and without a limit
// in time, with the messages of the game itself or those of a script. Kills are reported to it that count and some that do
// not, so it is passed or fails. The pad shakes as it does near a blast or a train. The player stands still: a shot with
// the mouse camera and no target reads an unset variable of the game (suspected-bugs.md), so plays would differ.

bool gRampages;

enum { RAMPAGE_FRAMES = 170, KILL_EVERY = 7, NUM_VICTIMS = 3 };

struct Rampage
{
	int32 weapon;
	int32 otherWeapon; // counts as well
	int32 time; // milliseconds, below 0: no limit
	int32 kills;
	int32 model;
	const char *text;
	bool standard;
	bool headshot;
};
static const Rampage aRampages[] = {
	{ WEAPONTYPE_COLT45, WEAPONTYPE_EXPLOSION, 60000, 8, -1, "PAGE_00", true, false },
	{ WEAPONTYPE_UZI, WEAPONTYPE_UZI_DRIVEBY, 3000, 90, MI_MALE01, "PAGEB1", true, false },
	{ WEAPONTYPE_UZI_DRIVEBY, WEAPONTYPE_EXPLOSION, 14000, 90, MI_COP, "PAGEB1", true, true },
	{ WEAPONTYPE_ROCKETLAUNCHER, WEAPONTYPE_EXPLOSION, -1, 5, -2, "PAGE_00", false, false },
	{ WEAPONTYPE_RAMMEDBYCAR, WEAPONTYPE_RUNOVERBYCAR, 4000, 90, MI_P_MAN1, "PAGE_00", false, false },
	{ WEAPONTYPE_RUNOVERBYCAR, WEAPONTYPE_RAMMEDBYCAR, 60000, 6, MI_COP, "PAGEB1", true, false },
	{ WEAPONTYPE_MOLOTOV, WEAPONTYPE_FLAMETHROWER, 60000, 3, MI_MALE01, "PAGEB1", false, true },
	{ WEAPONTYPE_GRENADE, WEAPONTYPE_EXPLOSION, 60000, 4, MI_KURUMA, "PAGE_00", true, false },
	{ WEAPONTYPE_BASEBALLBAT, WEAPONTYPE_EXPLOSION, 1000, 90, -1, "PAGEB1", false, false },
};

static const int32 aVictimModels[NUM_VICTIMS] = { MI_MALE01, MI_COP, MI_P_MAN1 };

static CPed *gVictims[NUM_VICTIMS];
static CVehicle *gBlownCar;

static void
MakeVictim(CPlayerPed *player, int32 i)
{
	CPed *ped = SpawnPed(aVictimModels[i] == MI_COP ? PEDTYPE_COP : PEDTYPE_CIVMALE, aVictimModels[i], PlaceAround(player, 6.0f, 2.0f*i));
	gVictims[i] = ped;
	if(ped == nil)
		return;
	ped->CharCreatedBy = MISSION_CHAR; // so it stays
	ped->bChrisCriminal = i == 2;
	ped->RegisterReference((CEntity**)&gVictims[i]);
}

static void
MakeVictims(CPlayerPed *player)
{
	for(int32 i = 0; i < NUM_VICTIMS; i++)
		MakeVictim(player, i);
	gBlownCar = SpawnParkedCar(MI_KURUMA, PlaceAround(player, 9.0f, 1.0f));
	if(gBlownCar)
		gBlownCar->RegisterReference((CEntity**)&gBlownCar);
}

static void
StartRampage(const Rampage &rampage)
{
	int32 second = rampage.model < 0 ? rampage.model : MI_GANG01;
	StartFrenzy<CDarkel>(NewFrenzy{ (eWeaponType)rampage.weapon, rampage.time, (uint16)rampage.kills, { rampage.model, second, MI_GANG02, MI_P_MAN1 },
		TheText.Get(rampage.text), rampage.standard, rampage.headshot }, 0);
}

static int32
WeaponOfKill(int32 turn)
{
	const Rampage &rampage = aRampages[ViewFrame() / RAMPAGE_FRAMES % ARRAY_SIZE(aRampages)];
	return turn & 1 ? rampage.otherWeapon : turn * 3 % (WEAPONTYPE_UNIDENTIFIED + 1);
}

// A kill with each weapon in turn, or with one that counts, and in between a car that is blown up.
static void
ReportKill(int32 turn)
{
	CPed *victim = gVictims[turn % NUM_VICTIMS];
	if(turn % 5 == 4 && gBlownCar)
		CDarkel::RegisterCarBlownUpByPlayer(gBlownCar);
	else if(victim)
		CDarkel::RegisterKillByPlayer(victim, (eWeaponType)WeaponOfKill(turn), turn % 4 == 1);
	if(turn % 6 == 5 && victim)
		CDarkel::RegisterKillNotByPlayer(victim, WEAPONTYPE_FALL);
}

static void
ShakePad(int32 turn)
{
	CPad *pad = CPad::GetPad(0);
	const CVector &eye = TheCamera.GetPosition();
	float away = turn * 13 % 100;
	int8 wanted = CMenuManager::m_PrefsUseVibration;
	CMenuManager::m_PrefsUseVibration = turn % 8 != 7;
	switch(turn % 3){
	case 0: pad->StartShake(60 + turn % 5 * 20, turn % 4 * 50); break;
	case 1: ShakeFrom<CPad>(FarShake{ pad, 80, (uint8)(turn % 4 * 60), CVector(eye.x + away, eye.y, eye.z) }, 0); break;
	case 2:
		pad->StartShake(turn % 2 ? 50 : 120, 90);
		pad->StartShake_Train(eye.x, eye.y - away);
		break;
	}
	CMenuManager::m_PrefsUseVibration = wanted;
}

static void
HashRampage(CPlayerPed *player)
{
	gYardHash.I32(CDarkel::ReadStatus());
	gYardHash.I32(CDarkel::FrenzyOnGoing());
	for(int32 model : aVictimModels)
		gYardHash.I32(CDarkel::QueryModelsKilledByPlayer(model));
	gYardHash.I32(CDarkel::QueryModelsKilledByPlayer(MI_KURUMA));
	gYardHash.I32(CDarkel::CalcFade(ViewFrame() * 33 % 9000, 1000, 7000));
	gYardHash.I32(CStats::NumberKillFrenziesPassed);
	gYardHash.I32(CStats::HeadsPopped);
	gYardHash.I32(CStats::PeopleKilledByOthers);
	gYardHash.I32(CStats::PedsKilledOfThisType[PEDTYPE_CRIMINAL]);
	gYardHash.I32(player->m_nSelectedWepSlot);
	for(int32 i = 0; i < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; i++)
		gYardHash.I32(player->GetWeapon(i).m_nAmmoTotal);
	gYardHash.I32(CPad::GetPad(0)->ShakeDur);
	gYardHash.I32(CPad::GetPad(0)->ShakeFreq);
}

static void
GoOnWithRampage(int32 turn, int32 frame)
{
	if(frame % KILL_EVERY == KILL_EVERY - 1)
		ReportKill(ViewFrame() / KILL_EVERY);
	if(frame % KILL_EVERY == 3)
		ShakePad(ViewFrame() / KILL_EVERY);
	if(turn % 9 == 2 && frame == 90)
		CDarkel::ResetOnPlayerDeath();
	if(turn % 5 == 4 && frame == RAMPAGE_FRAMES - 1)
		CDarkel::ResetModelsKilledByPlayer();
}

void
UpdateRampages(void)
{
	CPlayerPed *player = LivingPlayer();
	if(player == nil)
		return;
	int32 turn = ViewFrame() / RAMPAGE_FRAMES, frame = ViewFrame() % RAMPAGE_FRAMES;
	if(ViewFrame() == 0)
		MakeVictims(player);
	player->m_fHealth = 100.0f;
	if(frame == 0)
		StartRampage(aRampages[turn % ARRAY_SIZE(aRampages)]);
	GoOnWithRampage(turn, frame);
	HashRampage(player);
}

} // namespace harness

#endif
