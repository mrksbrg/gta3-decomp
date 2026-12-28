#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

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

bool
GiveRemoteCar(void)
{
	CPlayerInfo &info = CWorld::Players[CWorld::PlayerInFocus];
	if(FindPlayerPed() == nil || info.m_WBState != WBSTATE_PLAYING || info.IsPlayerInRemoteMode())
		return false;
	CStreaming::RequestModel(MI_RCBANDIT, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(MI_RCBANDIT))
		return false;
	CVector pos = FindPlayerPed()->GetPosition();
	int32 node = ThePaths.FindNodeClosestToCoors(pos, 0, 100.0f, false, false);
	if(node >= 0)
		pos = ThePaths.m_pathNodes[node].GetPosition();
	CRemote::GivePlayerRemoteControlledCar(pos.x, pos.y, pos.z, 0.0f, MI_RCBANDIT);
	return true;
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
	if(!on && gFrame - gRemoteSince >= gRemoteGap)
		GiveRemoteCar();
	else if(on && gRemoteBack > 0 && gFrame - gRemoteSince == gRemoteBack){
		CVehicle *car = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle;
		if(car && !car->bRemoveFromWorld && !CWorld::Players[CWorld::PlayerInFocus].m_bInRemoteMode)
			CRemote::TakeRemoteControlledCarFromPlayer();
	}
}

// One ped of the given kind at this place, with its model and weapons loaded.
CPed*
SpawnPed(ePedType type, int32 model, CVector pos)
{
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	if(type >= PEDTYPE_GANG1 && type <= PEDTYPE_GANG9){
		CGangInfo *gang = CGangs::GetGangInfo(type - PEDTYPE_GANG1);
		int32 weapons[] = { gang->m_Weapon1, gang->m_Weapon2 };
		for(int32 i = 0; i < ARRAY_SIZE(weapons); i++){
			int32 weaponModel = CWeaponInfo::GetWeaponInfo((eWeaponType)weapons[i])->m_nModelId;
			if(weaponModel >= 0)
				CStreaming::RequestModel(weaponModel, STREAMFLAGS_DONT_REMOVE);
		}
	}
	CStreaming::LoadAllRequestedModels(false);
	if(!CStreaming::HasModelLoaded(model) || CPools::GetPedPool()->GetNoOfUsedSpaces() > CPools::GetPedPool()->GetSize() - 10)
		return nil;
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	if(!found)
		return nil;
	pos.z = ground + 1.0f;
	if(!CPedPlacement::IsPositionClearForPed(&pos))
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
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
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

void
UpdateGroup(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || gFrame % 50 != 0)
		return;
	CPed *leader = player;
	if(gGang){
		if(gGroup[0] == nil && !player->bInVehicle){
			gGroup[0] = SpawnPed(PEDTYPE_GANG1, MI_GANG01, PlaceAround(player, 8.0f, 0.0f));
			if(gGroup[0])
				gGroup[0]->RegisterReference((CEntity**)&gGroup[0]);
		}
		leader = gGroup[0];
		if(leader == nil)
			return;
	}
	for(int32 i = 1; i < 4; i++){
		if(gGroup[i] && gGroup[i]->m_leader == leader || leader->bInVehicle || leader->DyingOrDead())
			continue;
		CPed *ped = SpawnPed(PEDTYPE_GANG1, MI_GANG01, PlaceAround(leader, 3.0f, PI + (i - 2)*0.7f));
		if(ped == nil)
			continue;
		gGroup[i] = ped;
		ped->RegisterReference((CEntity**)&gGroup[i]);
		ped->SetObjective(OBJECTIVE_SET_LEADER, leader);
	}
	if(!gGang || gFrame % 250 != 0 || !leader->IsPedInControl() && !leader->bInVehicle)
		return;
	CVehicle *car = nil;
	float best = 30.0f;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh == nil || !veh->IsCar() || veh->GetStatus() == STATUS_WRECKED)
			continue;
		float dist = (veh->GetPosition() - leader->GetPosition()).Magnitude();
		if(dist < best){
			best = dist;
			car = veh;
		}
	}
	switch(gFrame / 250 % 8){
	case 0: leader->SetObjective(OBJECTIVE_WAIT_ON_FOOT); break;
	case 1: leader->SetObjective(OBJECTIVE_GUARD_SPOT, leader->GetPosition()); break;
	case 2: leader->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, player); break;
	case 3: if(car) leader->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, car); break;
	case 4: if(leader->bInVehicle) leader->SetObjective(OBJECTIVE_LEAVE_CAR, leader->m_pMyVehicle); break;
	case 5: leader->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, player); break;
	case 6: leader->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE); break;
	case 7: leader->SetObjective(OBJECTIVE_HAIL_TAXI); break;
	}
}

// "hold": the weapon chosen with "weapon=" before it stays in the hand. The buttons for looking and
// aiming also change the weapon of a player on foot.
bool gHold;
int32 gHoldSlot;

void
HoldWeapon(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player && !player->bInVehicle && player->m_nSelectedWepSlot != gHoldSlot &&
	   player->GetWeapon(gHoldSlot).m_nAmmoTotal > 0)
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
	return CWorld::GetIsLineOfSightClear(from + CVector(3.0f * Cos(angle), 3.0f * Sin(angle), -1.0f), from,
		true, true, false, true, false, true, true);
}

void
StandBesideWall(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || player->m_fHealth <= 0.0f || gGen.action == ACT_AIM)
		return;
	for(int32 n = 0; n < 400; n++){
		CVector at = player->GetPosition() + CVector((n % 20 - 10) * 2.5f, (n / 20 - 10) * 2.5f, 0.0f);
		bool found;
		at.z = CWorld::FindGroundZFor3DCoord(at.x, at.y, at.z + 2.0f, &found) + player->GetDistanceFromCentreOfMassToBaseOfModel();
		if(!found || Abs(at.z - player->GetPosition().z) > 3.0f || CWorld::TestSphereAgainstWorld(at, 0.6f, player, true, true, false, true, false, false))
			continue;
		CVector head = at + CVector(0.0f, 0.0f, 0.7f);
		for(int32 k = 0; k < 24; k++){
			float ahead = DEGTORAD(15.0f * k), side = DEGTORAD(35.0f) * gWallSide;
			if(IsViewClear(head, ahead + side) || !IsViewClear(head, ahead - side) || !IsViewClear(head, ahead))
				continue;
			player->Teleport(at);
			player->m_fRotationCur = player->m_fRotationDest = CGeneral::LimitRadianAngle(ahead - HALFPI);
			player->SetHeading(player->m_fRotationCur);
			return;
		}
	}
}

} // namespace harness

#endif
