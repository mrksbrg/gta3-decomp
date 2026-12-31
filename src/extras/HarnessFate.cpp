#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// "fate": every 350 frames the player is arrested, killed or fails a critical mission, on foot and
// in a car, at each wanted level that costs another amount, with the restart points and the ways out
// that scripts set. The game does the rest: cameras, fades, money, weapons and the restart.
bool gFate;
static int32 gFateNo;
static bool gFateDue;

enum { FATE_ARREST, FATE_DEATH, FATE_FAIL };

static const struct Fate {
	int8 what;
	bool inCar;
	int8 wanted;
	bool free;     // out of jail or hospital free, as the script commands of those names
	bool override; // OVERRIDE_NEXT_RESTART, and no fade in after it
} aFates[] = {
	{ FATE_ARREST, false, 4, false, false },
	{ FATE_DEATH, true, 0, false, true },
	{ FATE_ARREST, true, 5, false, false },
	{ FATE_FAIL, true, 0, false, false },
	{ FATE_DEATH, false, 2, true, false },
	{ FATE_ARREST, false, 1, true, true },
	{ FATE_FAIL, false, 3, false, false },
	{ FATE_ARREST, true, 6, false, false }
};

// "fate=passenger": the same in a car that somebody else drives.
static const Fate aPassengerFates[] = {
	{ FATE_DEATH, true, 0, false, false },
	{ FATE_ARREST, true, 2, false, false },
	{ FATE_FAIL, true, 0, false, false },
	{ FATE_DEATH, true, 3, true, true },
	{ FATE_ARREST, true, 5, true, false }
};

static void
HashSeatsOf(Hasher &hs, CVehicle *veh)
{
	hs.I32(EntityRef(veh->pDriver));
	hs.I32(veh->m_nNumPassengers);
	for(int32 j = 0; j < veh->m_nNumMaxPassengers; j++)
		hs.I32(EntityRef(veh->pPassengers[j]));
}

void
HashSeats(Hasher &hs)
{
	for(int32 i = 0; i < CPools::GetVehiclePool()->GetSize(); i++){
		CVehicle *veh = CPools::GetVehiclePool()->GetSlot(i);
		if(veh == nil)
			continue;
		hs.I32(i);
		HashSeatsOf(hs, veh);
	}
}

static void
MakePlayerPassenger(CPlayerPed *player)
{
	CVehicle *veh = player->m_pMyVehicle;
	CPed *driver = CPopulation::AddPedInCar(veh);
	if(driver == nil)
		return;
	veh->pDriver = driver;
	driver->m_pMyVehicle = veh;
	driver->m_pMyVehicle->RegisterReference((CEntity**)&driver->m_pMyVehicle);
	driver->bInVehicle = true;
	driver->SetPedState(PED_DRIVING);
	veh->AddPassenger(player);
	veh->AutoPilot.m_nCarMission = MISSION_NONE;
	veh->AutoPilot.m_nCruiseSpeed = 0;
	veh->SetStatus(STATUS_PHYSICS);
}

static void
AddRestartPoints(void)
{
	CVector pos = FindPlayerCoors();
	static const float offsets[] = { 60.0f, 150.0f, 1500.0f }; // the last one on another island
	for(int32 i = 0; i < ARRAY_SIZE(offsets); i++){
		int32 node = FindNodeNear(pos - CVector(offsets[i], 0.0f, 0.0f), PATH_PED, 999999.9f);
		if(node < 0)
			continue;
		CRestart::AddPoliceRestartPoint(ThePaths.m_pathNodes[node].GetPosition(), 90.0f*i);
		CRestart::AddHospitalRestartPoint(ThePaths.m_pathNodes[node].GetPosition(), 45.0f*i);
	}
}

static bool
ArrestPlayerNow(CPlayerPed *player)
{
	for(int32 i = 0; i < 24; i++){
		float dist = (player->bInVehicle ? 4.0f : 2.0f) + i/6;
		CCopPed *cop = (CCopPed*)SpawnPed(PEDTYPE_COP, MI_COP, PlaceAround(player, dist, DEGTORAD(60.0f*i)));
		if(cop == nil)
			continue;
		cop->SetArrestPlayer(player);
		return player->m_nPedState == PED_ARRESTED;
	}
	return false;
}

static const Fate&
NextFate(void)
{
	return gFatePassenger ? aPassengerFates[gFateNo % ARRAY_SIZE(aPassengerFates)] : aFates[gFateNo % ARRAY_SIZE(aFates)];
}

static bool
CanMeetFate(CPlayerPed *player)
{
	if(player == nil || CWorld::Players[CWorld::PlayerInFocus].m_WBState != WBSTATE_PLAYING)
		return false;
	return player->IsPedInControl() || player->InVehicle();
}

// false if the rest has to wait for the next frame
static bool
TakeSeat(CPlayerPed *player, const Fate &fate)
{
	if(fate.inCar && !player->bInVehicle){
		ScenarioCar("taxi");
		return false;
	}
	if(gFatePassenger && player->m_pMyVehicle->pDriver == player){
		MakePlayerPassenger(player);
		return false;
	}
	return true;
}

static void
KillPlayerNow(CPlayerPed *player)
{
	if(gFatePassenger){ // an explosion would take a passenger out of the world
		player->m_fHealth = 0.0f;
		player->SetDead();
	}else if(player->bInVehicle)
		player->m_pMyVehicle->BlowUpCar(nil);
	else
		HurtPed<CPed>(Wound{ player, nil, WEAPONTYPE_FALL, 1000.0f, PEDPIECE_TORSO, 0 }, 0);
}

// false if there is no room for the policeman: again in the next frame
static bool
MeetFate(CPlayerPed *player, const Fate &fate)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	player->m_pWanted->SetWantedLevel(fate.wanted);
	info.m_nMoney = 5000;
	info.m_bGetOutOfJailFree = info.m_bGetOutOfHospitalFree = fate.free;
	if(fate.what == FATE_ARREST)
		return ArrestPlayerNow(player);
	if(fate.what == FATE_DEATH)
		KillPlayerNow(player);
	else
		info.PlayerFailedCriticalMission();
	return true;
}

static void
EndFate(CPlayerPed *player, const Fate &fate)
{
	if(fate.override){
		CRestart::OverrideNextRestart(player->GetPosition(), 180.0f);
		CRestart::bFadeInAfterNextDeath = CRestart::bFadeInAfterNextArrest = false;
	}
	if(gTrace)
		fprintf(gTrace, "# fate %d at frame %d\n", gFateNo, gFrame);
	gFateNo++;
	gFateDue = false;
}

void
UpdateFate(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(gFrame % 350 == 50)
		gFateDue = true;
	if(!gFateDue || !CanMeetFate(player))
		return;
	const Fate &fate = NextFate();
	if(!TakeSeat(player, fate))
		return;
	if(gFateNo == 0)
		AddRestartPoints();
	if(MeetFate(player, fate))
		EndFate(player, fate);
}

} // namespace harness

#endif
