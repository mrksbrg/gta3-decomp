#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

namespace harness {

// "remote": the player steers a remote-controlled car, as the script command
// GIVE_REMOTE_CONTROLLED_CAR_TO_PLAYER does. The fire button blows it up, so another one is
// given gRemoteGap frames after the last is gone. "remote=back" also takes it back,
// undamaged, every gRemoteBack frames.
bool gRemote;
int32 gRemoteBack;
static int32 gRemoteGap = 100;
int32 gRemoteSince; // the frame in which the present state began
static bool gRemoteOn;

static CVector
ClosestRoad(const CVector &pos)
{
	int32 node = FindNodeNear(pos, 0, 100.0f);
	return node >= 0 ? ThePaths.m_pathNodes[node].GetPosition() : pos;
}

bool
GiveRemoteCar(void)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	bool plays = info.m_WBState == WBSTATE_PLAYING && !info.IsPlayerInRemoteMode();
	if(FindPlayerPed() == nil || !plays)
		return false;
	if(!LoadModel(MI_RCBANDIT))
		return false;
	CVector pos = ClosestRoad(FindPlayerPed()->GetPosition());
	CRemote::GivePlayerRemoteControlledCar(pos.x, pos.y, pos.z, 0.0f, MI_RCBANDIT);
	return true;
}

static void
TakeRemoteCar(void)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	CVehicle *car = info.m_pRemoteVehicle;
	bool drives = car && !car->bRemoveFromWorld;
	if(drives && !info.m_bInRemoteMode)
		CRemote::TakeRemoteControlledCarFromPlayer();
}

void
UpdateRemote(void)
{
	bool on = CWorld::Players[CWorld::PlayerInFocus].IsPlayerInRemoteMode();
	if(on != gRemoteOn){
		gRemoteOn = on;
		gRemoteSince = gFrame;
		return;
	}
	int32 age = gFrame - gRemoteSince;
	if(on){
		if(age == gRemoteBack) // never with 0: the first frame has returned above
			TakeRemoteCar();
	}else if(age >= gRemoteGap)
		GiveRemoteCar();
}

static void
RequestGangWeapons(int32 no)
{
	CGangInfo *gang = CGangs::GetGangInfo(no);
	int32 weapons[] = { gang->m_Weapon1, gang->m_Weapon2 };
	for(int32 i = 0; i < ARRAY_SIZE(weapons); i++){
		int32 weaponModel = CWeaponInfo::GetWeaponInfo((eWeaponType)weapons[i])->m_nModelId;
		if(weaponModel >= 0)
			CStreaming::RequestModel(weaponModel, STREAMFLAGS_DONT_REMOVE);
	}
}

static bool
LoadPedModel(ePedType type, int32 model)
{
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	if(type >= PEDTYPE_GANG1 && type <= PEDTYPE_GANG9)
		RequestGangWeapons(type - PEDTYPE_GANG1);
	CStreaming::LoadAllRequestedModels(false);
	return CStreaming::HasModelLoaded(model);
}

static bool
FindClearPlace(CVector &pos)
{
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	pos.z = ground + 1.0f;
	return found && CPedPlacement::IsPositionClearForPed(&pos);
}

// One ped of the given kind at this place, with its model and weapons loaded.
CPed*
SpawnPed(ePedType type, int32 model, CVector pos)
{
	if(!LoadPedModel(type, model) || !HasRoomForPeds())
		return nil;
	if(!FindClearPlace(pos))
		return nil;
	return CPopulation::AddPed(type, type == PEDTYPE_COP ? COP_STREET : model, pos);
}

// A place at this distance and angle (radians) from where the ped looks.
CVector
PlaceAround(CPed *ped, float dist, float angle)
{
	const CVector &fwd = ped->GetForward();
	return ped->GetPosition() + CVector(dist*(fwd.x*Cos(angle) - fwd.y*Sin(angle)), dist*(fwd.x*Sin(angle) + fwd.y*Cos(angle)), 0.0f);
}

// "peds": every 200 frames, and with "input=aim" also when aiming begins, three peds of
// different kinds in front of the player on foot.
bool gPeds;

void
AddPedsInFront(void)
{
	static const struct { ePedType type; int32 model; } kinds[] = {
		{ PEDTYPE_CIVMALE, MI_MALE01 }, { PEDTYPE_GANG1, MI_GANG01 }, { PEDTYPE_COP, MI_COP },
		{ PEDTYPE_CRIMINAL, MI_CRIMINAL01 }, { PEDTYPE_EMERGENCY, MI_MEDIC }
	};
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil)
		return;
	for(int32 i = 0; i < 3; i++){
		int32 k = (gFrame / 100 + i) % ARRAY_SIZE(kinds);
		CPed *ped = SpawnPed(kinds[k].type, kinds[k].model, PlaceAround(player, 5.0f + i, (i - 1)*0.5f));
		if(ped && kinds[k].type == PEDTYPE_CIVMALE)
			ped->bRichFromMugging = true;
	}
}

// "followers": the player leads three gang peds. "gang": a gang ped leads three others and
// gets another objective every 250 frames. Missing ones are replaced.
bool gFollowers, gGang;
static CPed *gGroup[4]; // 0 is the gang's leader

static CPed*
FindGroupLeader(CPlayerPed *player)
{
	if(!gGang)
		return player;
	if(gGroup[0] == nil && !player->bInVehicle)
		KeepPed(gGroup[0], SpawnPed(PEDTYPE_GANG1, MI_GANG01, PlaceAround(player, 8.0f, 0.0f)));
	return gGroup[0];
}

static void
ReplaceMember(int32 i, CPed *leader)
{
	if(gGroup[i] && gGroup[i]->m_leader == leader)
		return;
	if(leader->bInVehicle || leader->DyingOrDead())
		return;
	CPed *ped = SpawnPed(PEDTYPE_GANG1, MI_GANG01, PlaceAround(leader, 3.0f, PI + (i - 2)*0.7f));
	if(ped == nil)
		return;
	gGroup[i] = ped;
	ped->RegisterReference((CEntity**)&gGroup[i]);
	ped->SetObjective(OBJECTIVE_SET_LEADER, leader);
}

static void
ReplaceMembers(CPed *leader)
{
	for(int32 i = 1; i < 4; i++)
		ReplaceMember(i, leader);
}

static bool
IsWholeCar(CVehicle *veh)
{
	return veh && veh->IsCar() && veh->GetStatus() != STATUS_WRECKED;
}

static CVehicle*
FindClosestCar(const CVector &pos, float best)
{
	CVehicle *car = nil;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(!IsWholeCar(veh))
			continue;
		float dist = (veh->GetPosition() - pos).Magnitude();
		if(dist < best){
			best = dist;
			car = veh;
		}
	}
	return car;
}

// the objectives with a vehicle
static void
UseCar(CPed *leader, bool enter)
{
	CVehicle *car = FindClosestCar(leader->GetPosition(), 30.0f);
	if(enter){
		if(car)
			leader->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car);
	}else if(leader->bInVehicle)
		leader->SetObjective(OBJECTIVE_LEAVE_CAR, leader->m_pMyVehicle);
}

static void
GiveObjectiveOnFoot(CPed *leader, int32 what)
{
	static const eObjective onFoot[] = { OBJECTIVE_WAIT_ON_FOOT, OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE, OBJECTIVE_HAIL_TAXI };
	leader->SetObjective(onFoot[what == 0 ? 0 : what - 5]);
}

static void
GiveNextObjective(CPed *leader, CPlayerPed *player)
{
	int32 what = gFrame / 250 % 8;
	switch(what){
	case 1: leader->SetObjective(OBJECTIVE_GUARD_SPOT, leader->GetPosition()); break;
	case 2: leader->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, player); break;
	case 3:
	case 4: UseCar(leader, what == 3); break;
	case 5: leader->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, player); break;
	default: GiveObjectiveOnFoot(leader, what); break;
	}
}

static void
LeadOn(CPed *leader, CPlayerPed *player)
{
	bool can = leader->IsPedInControl() || leader->bInVehicle;
	if(can && gFrame % 250 == 0)
		GiveNextObjective(leader, player);
}

void
UpdateGroup(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || gFrame % 50 != 0)
		return;
	CPed *leader = FindGroupLeader(player);
	if(leader == nil)
		return;
	ReplaceMembers(leader);
	if(gGang)
		LeadOn(leader, player);
}

// "hold": the weapon chosen with "weapon=" before it stays in the hand. The buttons for looking and
// aiming also change the weapon of a player on foot.
bool gHold;
int32 gHoldSlot;

void
HoldWeapon(void)
{
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil || player->m_nSelectedWepSlot == gHoldSlot)
		return;
	if(player->GetWeapon(gHoldSlot).m_nAmmoTotal > 0)
		player->m_nSelectedWepSlot = gHoldSlot;
}

// "pad=1" to "pad=3": the buttons work as in this one of the four controller setups. Keyboard and
// mouse have only the first, "pad=0", which all other scenarios play.
int32 gPadMode;

// "wall=left", "wall=right": every 50 frames, unless aiming, the player on foot is put where the first person
// camera has 3 m of free view ahead and something close by 35 degrees to this side only.
float gWallSide;

static bool
IsViewClear(const CVector &from, float angle)
{
	return SeesAlong<CWorld>(SightTest{ from + CVector(3.0f * Cos(angle), 3.0f * Sin(angle), -1.0f), from,
		true, true, false, true, false, true, true }, 0);
}

static bool
CanStandAt(CPlayerPed *player, CVector &at)
{
	bool found;
	at.z = CWorld::FindGroundZFor3DCoord(at.x, at.y, at.z + 2.0f, &found) + player->GetDistanceFromCentreOfMassToBaseOfModel();
	if(!found || Abs(at.z - player->GetPosition().z) > 3.0f)
		return false;
	return !TouchesSphere<CWorld>(SphereTest{ at, 0.6f, player, true, true, false, true, false, false }, 0);
}

// false if no direction has the wall on the wanted side only
static bool
FindViewBesideWall(const CVector &head, float &ahead)
{
	float side = DEGTORAD(35.0f) * gWallSide;
	for(int32 k = 0; k < 24; k++){
		ahead = DEGTORAD(15.0f * k);
		if(IsViewClear(head, ahead + side) || !IsViewClear(head, ahead - side))
			continue;
		if(IsViewClear(head, ahead))
			return true;
	}
	return false;
}

static bool
StandWithView(CPlayerPed *player, const CVector &at)
{
	float ahead;
	if(!FindViewBesideWall(at + CVector(0.0f, 0.0f, 0.7f), ahead))
		return false;
	player->Teleport(at);
	player->m_fRotationCur = player->m_fRotationDest = CGeneral::LimitRadianAngle(ahead - HALFPI);
	player->SetHeading(player->m_fRotationCur);
	return true;
}

// `n`: one of 400 fields around the player
static bool
StandInField(CPlayerPed *player, int32 n)
{
	CVector at = player->GetPosition() + CVector((n % 20 - 10) * 2.5f, (n / 20 - 10) * 2.5f, 0.0f);
	return CanStandAt(player, at) && StandWithView(player, at);
}

void
StandBesideWall(void)
{
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil || gGen.action == ACT_AIM)
		return;
	if(player->m_fHealth <= 0.0f)
		return;
	for(int32 n = 0; n < 400; n++)
		if(StandInField(player, n))
			return;
}

} // namespace harness

#endif
