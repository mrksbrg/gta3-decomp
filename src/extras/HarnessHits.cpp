#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "runover" and "smash": a car of their own that is thrown at peds and at objects.
static CVehicle *gRam;

static bool
ThrowCar(CVector pos, CVector speed, float heading, float pitch)
{
	if(gRam == nil){
		CStreaming::RequestModel(MI_TAXI, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		if(!CStreaming::HasModelLoaded(MI_TAXI))
			return false;
		gRam = new CAutomobile(MI_TAXI, MISSION_VEHICLE);
		gRam->SetPosition(pos);
		gRam->RegisterReference((CEntity**)&gRam);
		CWorld::Add(gRam);
	}
	gRam->Teleport(pos);
	gRam->SetOrientation(pitch, 0.0f, heading);
	gRam->SetStatus(STATUS_ABANDONED);
	gRam->m_fHealth = 1000.0f;
	if(gRam->GetIsStatic()){
		gRam->SetIsStatic(false);
		gRam->AddToMovingList();
	}
	gRam->SetMoveSpeed(speed);
	return true;
}

static float
HeadingOf(const CVector &dir)
{
	return Atan2(-dir.x, dir.y);
}

static CVehicle*
FindMovingTrain(void)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVehicle *nearest = nil;
	float best = 100000.0f;
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh == nil || !veh->IsTrain() || veh->GetStatus() != STATUS_TRAIN_MOVING || !((CTrain*)veh)->m_bIsFirstWagon)
			continue;
		float dist = (veh->GetPosition() - FindPlayerCoors()).Magnitude();
		if(dist < best){
			best = dist;
			nearest = veh;
		}
	}
	return nearest;
}

// "runover": every 60 frames a ped is hit: by a car whose front points up, from the right, from the
// left and straight, and by a train.
static int32 gRunOverNo;

static bool
HitPedWithTrain(void)
{
	CVehicle *train = FindMovingTrain();
	if(train == nil)
		return false;
	const CColBox &box = train->GetColModel()->boundingBox;
	CVector pos = train->GetPosition() + train->GetForward()*(box.max.y + 0.5f) + train->GetMoveSpeed()*CTimer::GetTimeStep();
	pos.z += box.min.z + 1.0f;
	CPed *ped = AddPedAt(pos);
	WatchPed(ped);
	return ped != nil;
}

static bool
HitPedWithCar(CPlayerPed *player, int32 kind)
{
	if(gRam) // out of the way of the next ped
		gRam->Teleport(PlaceAround(player, 25.0f, PI) + CVector(0.0f, 0.0f, 5.0f));
	CPed *ped = nil;
	for(int32 i = 0; i < 12 && ped == nil; i++)
		ped = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 7.0f + i%3*2.0f, (i&1 ? -0.3f : 0.3f)*(i/2)));
	if(ped == nil)
		return false;
	CVector fwd = player->GetForward();
	CVector right = player->GetRight();
	CVector size = CModelInfo::GetColModel(MI_TAXI)->boundingBox.max;
	float heading = HeadingOf(fwd);
	WatchPed(ped);
	CVector pos = ped->GetPosition() - CVector(0.0f, 0.0f, 0.3f);
	if(kind == 1 || kind == 2){
		// faces the side of the car, or turns its back to it: only then does the game look at the arm
		ped->m_fRotationCur = ped->m_fRotationDest = HeadingOf(gRunOverNo & 1 ? right : -1.0f*right);
		ped->SetHeading(ped->m_fRotationCur);
	}
	switch(kind){
	case 0: return ThrowCar(pos - fwd*(size.y + 0.9f) + CVector(0.0f, 0.0f, 0.3f), fwd*0.6f, heading, 0.25f);
	case 1: return ThrowCar(pos - right*(size.x + 0.7f), fwd*0.1f + right*0.7f, heading, 0.0f);
	case 2: return ThrowCar(pos + right*(size.x + 0.7f), fwd*0.1f - right*0.7f, heading, 0.0f);
	default: return ThrowCar(pos - fwd*(size.y + 0.9f), fwd*0.6f, heading, 0.0f);
	}
}

void
UpdateRunOver(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || !player->IsPedInControl() || gFrame % 60 != 0)
		return;
	// more from the sides: which arm is hit shows in one of four deaths only
	static const int32 kinds[] = { 0, 1, 2, 4, 1, 2, 3, 1, 2, 4 };
	int32 kind = kinds[gRunOverNo++ % ARRAY_SIZE(kinds)];
	bool ok = kind == 4 ? HitPedWithTrain() : HitPedWithCar(player, kind);
	if(gTrace)
		fprintf(gTrace, "# runover %d at frame %d: %s\n", kind, gFrame, ok ? "ok" : "no room");
}

extern const Smash aSmashes[] = {
	{ "trafficcone", 0, false }, { "cardboardbox", 0, false }, { "woodenbox", 0, false }, { "smashbar", 0, false }, { "trafficcone", DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY, false },
	{ "trafficcone", DAMAGE_EFFECT_SPLIT_MODEL, false }, { "woodenbox", DAMAGE_EFFECT_SMASH_COMPLETELY, false },
	{ "woodenbox", DAMAGE_EFFECT_CHANGE_THEN_SMASH, false }, { "woodenbox", DAMAGE_EFFECT_CHANGE_THEN_SMASH, true },
	{ "bodycast", 0, false }, { "bodycast", 0, true }, { "wastebin", 0, false }
};
bool gSmash;
static int32 gSmashNo;
CObject *gSmashed;

bool
PlaceObjectToSmash(const Smash &smash, CVector pos)
{
	int id;
	if(CModelInfo::GetModelInfo(smash.name, &id) == nil)
		return false;
	CStreaming::RequestModel(id, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	bool found;
	pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &found);
	if(!found || !CStreaming::HasModelLoaded(id))
		return false;
	CObject *object = new CObject(id, true);
	object->ObjectCreatedBy = TEMP_OBJECT;
	object->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 3000;
	CObject::nNoTempObjects++;
	if(smash.effect)
		object->m_nCollisionDamageEffect = smash.effect;
	object->SetPosition(pos + CVector(0.0f, 0.0f, object->GetDistanceFromCentreOfMassToBaseOfModel()));
	object->SetOrientation(0.0f, 0.0f, 0.0f);
	CWorld::Add(object);
	gSmashed = object;
	object->RegisterReference((CEntity**)&gSmashed);
	return true;
}

void
UpdateSmash(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || !player->IsPedInControl() || gFrame % 40 != 0)
		return;
	const Smash &smash = aSmashes[gSmashNo++ % ARRAY_SIZE(aSmashes)];
	bool ok = smash.again ? gSmashed != nil : PlaceObjectToSmash(smash, PlaceAround(player, 9.0f, 0.0f));
	if(ok){
		CVector right = player->GetRight();
		float gap = CModelInfo::GetColModel(MI_TAXI)->boundingBox.max.y + 1.5f;
		CVector pos = gSmashed->GetPosition() - right*gap;
		pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, nil) + 0.8f;
		ok = ThrowCar(pos, right*0.7f, HeadingOf(right), 0.0f);
	}
	if(gTrace)
		fprintf(gTrace, "# smash %s %d at frame %d: %s\n", smash.name, smash.effect, gFrame, ok ? "ok" : "no room");
}

// "bullets": every 40 frames a sniper's bullet flies at a ped, at a car, at an object and at
// the same ped, now dead. The same call as when the player shoots the sniper rifle.
static CPed *gShotPed;

static void
ShootAt(CPlayerPed *player, CEntity *target)
{
	CVector from = player->GetPosition() + player->GetForward()*1.0f;
	CVector to = target->GetPosition();
	if(target->IsPed() && ((CPed*)target)->DyingOrDead()){ // lies on the ground: from above, at its body
		((CPed*)target)->m_pedIK.GetComponentPosition(to, PED_MID);
		from = to + CVector(1.0f, 0.5f, 2.0f);
	}
	CVector dir = to - from;
	dir.Normalise();
	CBulletInfo::AddBullet(player, WEAPONTYPE_SNIPERRIFLE, from, dir*8.0f);
}

void
UpdateBullets(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 40 != 0)
		return;
	CEntity *target = nil;
	switch(gFrame / 40 % 4){
	case 0:
		target = gShotPed = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 6.0f, 0.0f));
		if(gShotPed)
			gShotPed->RegisterReference((CEntity**)&gShotPed);
		WatchPed(gShotPed);
		break;
	case 1: target = SpawnParkedCar(MI_IDAHO, PlaceAround(player, 9.0f, 0.4f)); break;
	case 3: target = gShotPed; break; // dead by now
	case 2:
		if(PlaceObjectToSmash(aSmashes[gFrame / 160 % 2 ? 2 : ARRAY_SIZE(aSmashes) - 1], PlaceAround(player, 5.0f, -0.4f)))
			target = gSmashed;
		break;
	}
	if(target)
		ShootAt(player, target);
}

// "roadblocks": the player's car is put beside every road block in turn, where the police then always
// put up a road block, with the cars of wanted level 3 to 6. "roadblocks" needs a car.
bool gRoadBlocks;
int32 gRoadBlockNo;

// "shots": a ped with a pistol shoots at a ped that lies dead, and with a shotgun at an object, over and
// over again.
static CPed *gGunman, *gDeadPed;

static bool
ShootWith(eWeaponType type, CEntity *target, const CVector &offset)
{
	CWeapon weapon;
	weapon.Initialise(type, 10);
	CVector source = target->GetPosition() + offset;
	gGunman->m_wepAccuracy = 100;
	gGunman->m_pPointGunAt = target;
	uint32 flags = gGunman->m_pedIK.m_flags;
	gGunman->m_pedIK.m_flags |= CPedIK::GUN_POINTED_SUCCESSFULLY;
	bool fired = weapon.Fire(gGunman, &source);
	gGunman->m_pedIK.m_flags = flags;
	gGunman->m_pPointGunAt = nil;
	return fired;
}

void
UpdateShots(void)
{
	enum { CYCLE = 200, SHOTS_FROM = 120, OBJECT = 40 };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle)
		return;
	int32 step = gFrame % CYCLE;
	if(gGunman == nil && step == 0){
		// of another type than the dead ped: bullets do nothing between two peds of the same type
		gGunman = SpawnPed(PEDTYPE_CRIMINAL, MI_MALE01, PlaceAround(player, 4.0f, HALFPI));
		if(gGunman){
			gGunman->CharCreatedBy = MISSION_CHAR;
			gGunman->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
			gGunman->RegisterReference((CEntity**)&gGunman);
		}
	}
	if(gGunman == nil)
		return;
	const char *what = nil;
	bool fired = false;
	if(step == 0){
		gDeadPed = nil;
		for(int32 i = 0; i < 8 && gDeadPed == nil; i++)
			gDeadPed = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 5.0f + i/4*2.0f, i*HALFPI + 0.5f));
		WatchPed(gDeadPed);
		if(gDeadPed){
			gDeadPed->RegisterReference((CEntity**)&gDeadPed);
			// a pistol lets it fall on its face, a shotgun from the front on its back
			gDeadPed->InflictDamage(gGunman, gFrame / CYCLE & 1 ? WEAPONTYPE_SHOTGUN : WEAPONTYPE_COLT45, 1000.0f, PEDPIECE_TORSO, 0);
		}
	}else if(step >= SHOTS_FROM && step % 20 == 0 && gDeadPed){
		what = gDeadPed->Dead() ? "the dead ped" : "the dying ped";
		fired = ShootWith(WEAPONTYPE_COLT45, gDeadPed, CVector(1.0f, 0.5f, 2.0f));
	}else if(step == OBJECT){
		if(PlaceObjectToSmash(aSmashes[2], PlaceAround(player, 6.0f, 0.0f)) && gSmashed){
			what = "an object";
			fired = ShootWith(WEAPONTYPE_SHOTGUN, gSmashed, CVector(2.0f, 1.0f, 0.0f));
		}
	}
	if(gTrace && what)
		fprintf(gTrace, "# shot at %s at frame %d: %d\n", what, gFrame, fired);
}

// "rub": loose objects are thrown past a ped, so that they scrape along it, and a ped is pushed along
// loose objects. "meet": two mission peds walk towards each other, or one towards one that stands.
bool gRub, gMeet, gSigns, gEffects, gGlass, gOnlook, gFollow, gScrape, gErrand, gAttack;

void
UpdateRub(void)
{
	static const Smash bin = { "wastebin", 0, false };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 40 != 0)
		return;
	int32 turn = gFrame / 40;
	CPed *ped = AddPedAt(PlaceAround(player, 5.0f, (turn & 3)*HALFPI));
	bool ok = false;
	if(ped){
		CVector fwd = player->GetForward();
		CVector right = player->GetRight();
		float side = turn & 1 ? 0.35f : -0.35f;
		ok = PlaceObjectToSmash(bin, ped->GetPosition() - fwd*1.5f + right*side) && gSmashed;
		if(ok){
			if(((CObject*)gSmashed)->GetIsStatic()){
				((CObject*)gSmashed)->SetIsStatic(false);
				((CObject*)gSmashed)->AddToMovingList();
			}
			if(turn & 2)
				ped->SetMoveSpeed(-0.3f*fwd);
			else
				((CObject*)gSmashed)->SetMoveSpeed(0.4f*fwd + CVector(0.0f, 0.0f, 0.05f));
		}
	}
	if(gTrace)
		fprintf(gTrace, "# rub %d at frame %d: %s\n", turn & 3, gFrame, ok ? "ok" : "no room");
}

void
UpdateMeet(void)
{
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 120 != 0)
		return;
	int32 turn = gFrame / 120;
	CVector mid = PlaceAround(player, 6.0f, (turn & 3)*HALFPI);
	CVector along = player->GetRight()*1.5f;
	CPed *a = AddPedAt(mid - along);
	CPed *b = AddPedAt(mid + along);
	if(a && b){
		a->CharCreatedBy = b->CharCreatedBy = MISSION_CHAR;
		a->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, a->GetPosition() + along*8.0f);
		if(turn & 1)
			b->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, b->GetPosition() - along*8.0f);
		else
			b->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
	}
	if(gTrace)
		fprintf(gTrace, "# meet %d at frame %d: %s\n", turn & 1, gFrame, a && b ? "ok" : "no room");
}

// "scrape": every 30 frames, in the first 1080 frames, the friction between two peds, a ped and an object,
// or an object and a ped, when the first moves past the second: with a loose and with a tight limit, and
// when the second is the faster one.
void
UpdateScrape(void)
{
	static const Smash bin = { "wastebin", 0, false };
	static const float speeds[][2] = { { 0.2f, 0.0f }, { 0.2f, -0.1f }, { 0.05f, 0.2f } };
	static const float limits[] = { 1000.0f, 0.5f };
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % 30 != 0 || gFrame >= 1080)
		return;
	int32 turn = gFrame / 30;
	int32 pair = turn % 3;
	const float *speed = speeds[turn / 3 % ARRAY_SIZE(speeds)];
	float limit = limits[turn / 9 % ARRAY_SIZE(limits)];
	CVector right = player->GetRight();
	CVector fwd = player->GetForward();
	CVector pos = PlaceAround(player, 5.0f, (turn & 3)*HALFPI);
	CPhysical *a = nil, *b = nil;
	CPhysical *ped = AddPedAt(pos);
	if(pair == 0){
		a = ped;
		b = AddPedAt(pos + right*1.2f);
	}else if(ped && PlaceObjectToSmash(bin, pos + right*1.2f) && gSmashed){
		if(gSmashed->GetIsStatic()){
			gSmashed->SetIsStatic(false);
			gSmashed->AddToMovingList();
		}
		a = pair == 1 ? ped : gSmashed;
		b = pair == 1 ? gSmashed : ped;
	}
	bool rubbed = false;
	if(a && b){
		WatchPed((CPed*)ped);
		a->SetMoveSpeed(fwd*speed[0]);
		b->SetMoveSpeed(fwd*speed[1]);
		CColPoint point;
		point.point = (a->GetPosition() + b->GetPosition())*0.5f;
		point.normal = a->GetPosition() - b->GetPosition();
		point.normal.Normalise();
		rubbed = a->ApplyFriction(b, limit, point);
	}
	if(gTrace)
		fprintf(gTrace, "# scrape %d at frame %d: %s %d\n", turn % 18, gFrame, a && b ? "ok" : "no room", rubbed);
}

// "signs": the signs with running text and the clocks of the city stand in front of the camera, near and
// far. A sign picks its first message after 16 frames, at random.
void
UpdateSigns(void)
{
	enum { SIGN_FRAMES = 60, NUM_SIGNS = 11, NUM_KINDS = 7, NUM_TOWER = 2, NUM_DIGITAL = 3 };
	if(gFrame % SIGN_FRAMES != 0)
		return;
	static const int16 weathers[] = { WEATHER_SUNNY, WEATHER_FOGGY, WEATHER_RAINY };
	int32 turn = gFrame / SIGN_FRAMES;
	CWeather::ForceWeatherNow(weathers[turn / 5 % ARRAY_SIZE(weathers)]);
	CClock::SetGameClock((uint8)(turn * 5 % 24), (uint8)(turn * 7 % 60));
	CStats::IndustrialPassed = turn / 3 % 3 >= 1;
	CStats::CommercialPassed = turn / 3 % 3 == 2;
	CMenuManager::m_PrefsLanguage = turn / 4 & 1 ? CMenuManager::LANGUAGE_FRENCH : CMenuManager::LANGUAGE_AMERICAN;
	CVector fwd = TheCamera.GetForward();
	CVector right = CrossProduct(fwd, CVector(0.0f, 0.0f, 1.0f));
	right.Normalise();
	CVector cam = TheCamera.GetPosition();
	int32 i;
	for(i = 0; i < NUM_SIGNS; i++){
		// the last four keep their text, so that some messages run to their end
		if(i >= NUM_KINDS && turn % 12 != 0)
			continue;
		float dist = (turn + i) % 5 == 4 ? 85.0f : 12.0f + i;
		CVector pos = cam + fwd*dist - right*(dist*0.4f) + CVector(0.0f, 0.0f, (i - 5)*0.8f);
		aScrollBars[i].Init(pos, (uint8)(i % NUM_KINDS), right.x*dist*0.02f, right.y*dist*0.02f, dist*0.01f,
			(uint8)(255 - 20*i), (uint8)(20*i), 128, 0.3f);
	}
	for(i = 0; i < NUM_TOWER; i++)
		aTowerClocks[i].Init(cam + fwd*((turn + i) % 3 == 2 ? 70.0f : 10.0f) + right*(i*2.0f - 1.0f),
			right.x, right.y, 200, (uint8)(100*i), 0, 80.0f, 2.0f);
	for(i = 0; i < NUM_DIGITAL; i++)
		aDigitalClocks[i].Init(cam + fwd*((turn + i) % 3 == 2 ? 85.0f : 12.0f) + right*(i*4.0f - 6.0f),
			right.x, right.y, (uint8)(80*i), 255, 0, 100.0f, 0.8f);
}

// "dents": a parked car gets a blow on each of its pieces, first a light and then a hard one, then the next car comes:
// normal and sturdy ones, a buggy whose engine shows its health, a security van, and cars that only the player damages.
static void
DentCar(CAutomobile *car, int32 blow, int32 round)
{
	enum { NUM_PIECES = CAR_PIECE_WINDSCREEN - CAR_PIECE_BONNET + 1 };
	static const float impulses[] = { 26.0f, 60.0f, 140.0f };
	static const int32 nodes[] = { CAR_BONNET, CAR_BOOT, CAR_BUMP_FRONT, CAR_BUMP_REAR, CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR,
		CAR_DOOR_RR, CAR_WING_LF, CAR_WING_RF, CAR_WING_LR, CAR_WING_RR, CAR_WHEEL_LF, CAR_WHEEL_RF, CAR_WHEEL_LB, CAR_WHEEL_RB,
		CAR_WINDSCREEN };
	if(car->m_aCarNodes[nodes[blow % NUM_PIECES]] == nil)
		return; // no collision reports a piece that the car does not have
	CEntity *player = FindPlayerPed();
	car->bOnlyDamagedByPlayer = round % 3 == 2;
	car->m_pDamageEntity = blow % 5 == 4 ? nil : player;
	if(car->m_pDamageEntity)
		car->m_pDamageEntity->RegisterReference(&car->m_pDamageEntity);
	car->VehicleDamage(impulses[blow / NUM_PIECES], CAR_PIECE_BONNET + blow % NUM_PIECES);
}

// Nothing else in the trace says which pieces are dented, open or gone.
static void
HashDents(void)
{
	if(gErrandCar == nil)
		return;
	CDamageManager &damage = ((CAutomobile*)gErrandCar)->Damage;
	gDentHash.I32(damage.GetEngineStatus());
	for(int32 i = 0; i < 4; i++){
		gDentHash.I32(damage.GetWheelStatus(i));
		gDentHash.I32(damage.GetLightStatus((eLights)i));
	}
	for(int32 i = 0; i < 6; i++)
		gDentHash.I32(damage.GetDoorStatus(i));
	for(int32 i = 0; i < 7; i++)
		gDentHash.I32(damage.GetPanelStatus(i));
}

void
UpdateDents(void)
{
	enum { DENT_FRAMES = 3, NUM_BLOWS = 3*(CAR_PIECE_WINDSCREEN - CAR_PIECE_BONNET + 1) };
	static const int32 models[] = { MI_KURUMA, MI_BFINJECT, MI_SECURICA, MI_TAXI };
	static int32 round, blow;
	HashDents();
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || player->bInVehicle || gFrame % DENT_FRAMES != 0)
		return;
	if(gErrandCar == nil || blow == NUM_BLOWS){
		RemoveErrandCar();
		blow = 0;
		CAutomobile *next = (CAutomobile*)FindRoomForCar(player, models[round % ARRAY_SIZE(models)]);
		if(gTrace)
			fprintf(gTrace, "# dents %d at frame %d: %s\n", round, gFrame, next ? "ok" : "no room");
		if(next == nil)
			return;
		next->bMoreResistantToDamage = round / ARRAY_SIZE(models) % 2 == 1;
		if(next->GetModelIndex() == MI_BFINJECT)
			next->m_fHealth = 620.0f;
		round++;
		return;
	}
	DentCar((CAutomobile*)gErrandCar, blow++, round - 1);
}

// "nudge": every 8 frames one of these: a car that only follows its lane bumps into another car or an object, and
// both, one or none of them has touched something before; a window breaks that is small, narrow or low; a ped gets an
// order to go to a place, once more for the same place, and then for another one.
static CVehicle *gNudgeCars[2];
static CVector gNudgeHomes[2]; // where they stand between two bumps, apart from each other

static void
HashNudged(CPhysical *a)
{
	if(a == nil)
		return;
	const CVector *vectors[] = { &a->m_vecMoveSpeed, &a->m_vecTurnSpeed, &a->m_vecMoveFriction, &a->m_vecTurnFriction, &a->m_vecDamageNormal };
	for(uint32 i = 0; i < ARRAY_SIZE(vectors); i++){
		gNudgeHash.F(vectors[i]->x);
		gNudgeHash.F(vectors[i]->y);
		gNudgeHash.F(vectors[i]->z);
	}
	gNudgeHash.F(a->m_fDamageImpulse);
	gNudgeHash.I32(a->m_nDamagePieceType);
	gNudgeHash.I32(a->m_pDamageEntity != nil);
	gNudgeHash.I32(a->bHasContacted);
	gNudgeHash.I32(a->GetStatus());
}

static CVehicle*
FindNudgeCar(int32 i, CPlayerPed *player)
{
	static const int32 models[] = { MI_KURUMA, MI_SENTINEL };
	if(gNudgeCars[i])
		return gNudgeCars[i];
	for(int32 j = 0; j < 24 && gNudgeCars[i] == nil; j++)
		gNudgeCars[i] = SpawnParkedCar(models[i], PlaceAround(player, 8.0f + j/8*4.0f, j*TWOPI/8.0f + i));
	if(gNudgeCars[i]){
		gNudgeCars[i]->RegisterReference((CEntity**)&gNudgeCars[i]);
		gNudgeCars[i]->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
		gNudgeHomes[i] = gNudgeCars[i]->GetPosition();
	}
	return gNudgeCars[i];
}

static bool
BumpInto(int32 turn, CPlayerPed *player)
{
	CVehicle *a = FindNudgeCar(0, player);
	CPhysical *b = FindNudgeCar(1, player);
	if(a == nil || b == nil)
		return false;
	a->Teleport(gNudgeHomes[0]);
	a->SetOrientation(0.0f, 0.0f, 0.0f);
	CVector pos = a->GetPosition();
	CVector fwd = a->GetForward();
	if(turn & 4){
		static const Smash bin = { "wastebin", 0, false };
		if(!PlaceObjectToSmash(bin, pos + fwd*2.4f) || gSmashed == nil)
			return false;
		b = gSmashed;
		if(b->GetIsStatic() && turn & 8){
			b->SetIsStatic(false);
			b->AddToMovingList();
		}
	}else
		b->Teleport(pos + fwd*(turn & 8 ? 4.6f : 4.0f) + a->GetRight()*0.4f);
	a->m_fHealth = 1000.0f;
	a->SetStatus(STATUS_SIMPLE);
	a->SetMoveSpeed(fwd*(turn & 16 ? 0.02f : 0.3f) + a->GetRight()*(turn / 4 % 3 == 0 ? 0.25f : 0.0f));
	a->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	if(b != gSmashed){
		b->SetStatus(turn & 32 ? STATUS_SIMPLE : STATUS_ABANDONED);
		b->SetMoveSpeed(a->GetRight()*(turn / 4 % 3 == 1 ? 0.25f : 0.0f));
		b->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	}
	for(int32 i = 0; i < 2; i++){
		CPhysical *body = i ? b : a;
		body->m_vecMoveFriction = CVector(0.01f + i, 0.02f, 0.03f);
		body->m_vecTurnFriction = CVector(0.04f + i, 0.05f, 0.06f);
		body->m_fDamageImpulse = 0.0f;
		body->bHasContacted = turn >> i & 1;
	}
	bool bumped = a->CheckCollision_SimpleCar();
	gNudgeHash.I32(bumped);
	HashNudged(a);
	HashNudged(b);
	for(int32 i = 0; i < 2; i++){
		CPhysical *body = i ? b : a;
		body->m_vecMoveFriction = body->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
		body->bHasContacted = false;
		body->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		body->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	}
	a->SetStatus(STATUS_ABANDONED);
	if(b != gSmashed){
		b->SetStatus(STATUS_ABANDONED);
		b->SetOrientation(0.0f, 0.0f, 0.0f);
		b->Teleport(gNudgeHomes[1]);
	}
	return bumped;
}

static bool
BreakSmallPane(int32 turn, CPlayerPed *player)
{
	static const float sizes[][2] = { { 0.2f, 0.2f }, { 0.2f, 1.5f }, { 2.6f, 0.1f }, { 0.25f, 0.26f }, { 5.0f, 0.2f }, { 0.2f, 5.0f }, { 1.5f, 5.0f } };
	const float *size = sizes[turn % ARRAY_SIZE(sizes)];
	CVector pos = PlaceAround(player, 4.0f, 0.3f);
	CVector fwd = player->GetForward();
	CGlass::GeneratePanesForWindow(turn & 1, pos, CVector(0.0f, 0.0f, size[0]), player->GetRight()*size[1], fwd*0.1f, pos, 0.1f, turn & 2, turn & 4);
	return true;
}

static bool
RepeatOrder(int32 turn, CPlayerPed *player)
{
	static const eObjective orders[] = { OBJECTIVE_GOTO_AREA_ANY_MEANS, OBJECTIVE_GOTO_AREA_ON_FOOT, OBJECTIVE_RUN_TO_AREA, OBJECTIVE_GUARD_SPOT,
		OBJECTIVE_WAIT_ON_FOOT };
	CPed *ped = AddPedAt(PlaceAround(player, 5.0f, turn*HALFPI));
	if(ped == nil)
		return false;
	WatchPed(ped);
	eObjective order = orders[turn / 2 % ARRAY_SIZE(orders)];
	CVector there = ped->GetPosition() + CVector(20.0f, 0.0f, 0.0f);
	for(int32 i = 0; i < 3; i++){
		// the same order for the same place counts only once, one for another place counts
		CVector place = i == 2 ? there + CVector(0.0f, 9.0f, 0.0f) : there;
		ped->bObjectiveCompleted = true;
		ped->bUsePedNodeSeek = false;
		if(turn & 1)
			ped->SetObjective(order, place, order == OBJECTIVE_GUARD_SPOT ? 2.0f : ped->m_distanceToCountSeekDone);
		else
			ped->SetObjective(order, place);
		gNudgeHash.I32(ped->m_objective);
		gNudgeHash.I32(ped->m_prevObjective);
		gNudgeHash.I32(ped->bObjectiveCompleted);
		gNudgeHash.I32(ped->bUsePedNodeSeek);
		gNudgeHash.F(ped->m_nextRoutePointPos.x);
		gNudgeHash.F(ped->m_nextRoutePointPos.y);
		gNudgeHash.F(ped->m_vecSeekPos.y);
		gNudgeHash.F(ped->m_distanceToCountSeekDone);
	}
	return true;
}

void
UpdateNudges(void)
{
	enum { NUDGE_FRAMES = 8, NUM_KINDS = 3 };
	static bool (*const kinds[NUM_KINDS])(int32, CPlayerPed*) = { BumpInto, BreakSmallPane, RepeatOrder };
	static const char *const names[NUM_KINDS] = { "bump", "small pane", "order" };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || frame % NUDGE_FRAMES != 0)
		return;
	int32 turn = frame / NUDGE_FRAMES;
	bool ok = kinds[turn % NUM_KINDS](turn / NUM_KINDS, player);
	if(gTrace)
		fprintf(gTrace, "# %s %d at frame %d: %s\n", names[turn % NUM_KINDS], turn / NUM_KINDS, gFrame, ok ? "ok" : "no");
}

// "ram": every 4 frames one thing hits another one: a car, a pedestrian or a box runs into a pane, a hydrant, a cone,
// a box that breaks, another car or another pedestrian, softly or hard, standing still or moving, stuck, heavy,
// too heavy to move, or after it has hit a wall. In between a heavy gun or a shotgun hits a pedestrian, and a car
// that comes from any side runs one over, a gang member too, with the player at the wheel.
static CVehicle *gRamCars[2];

static CVehicle*
FindRamCar(int32 i, CPlayerPed *player)
{
	static const int32 models[] = { MI_KURUMA, MI_TAXI };
	for(int32 j = 0; j < 24 && gRamCars[i] == nil; j++){
		gRamCars[i] = SpawnParkedCar(models[i], PlaceAround(player, 10.0f + j/8*4.0f, j*TWOPI/8.0f + i));
		if(gRamCars[i] == nil)
			continue;
		gRamCars[i]->RegisterReference((CEntity**)&gRamCars[i]);
		gRamCars[i]->VehicleCreatedBy = MISSION_VEHICLE; // stays, however far the player is
	}
	return gRamCars[i];
}

static void
HashRammed(CPhysical *a)
{
	const CVector *vectors[] = { &a->m_vecMoveSpeed, &a->m_vecTurnSpeed, &a->m_vecMoveFriction, &a->m_vecTurnFriction };
	for(uint32 i = 0; i < ARRAY_SIZE(vectors); i++){
		gRamHash.F(vectors[i]->x);
		gRamHash.F(vectors[i]->y);
		gRamHash.F(vectors[i]->z);
	}
	gRamHash.I32(a->GetIsStatic());
	gRamHash.I32(a->bIsInSafePosition);
	gRamHash.I32(a->bUsesCollision);
	gRamHash.I32(a->bIsVisible);
	gRamHash.I32(a->m_movingListNode != nil);
	if(a->IsObject())
		gRamHash.I32(((CObject*)a)->bHasBeenDamaged);
}

// How hard a thing is to move, by the digits of `way`; put back afterwards.
struct RamState
{
	CPhysical *body;
	uint32 heavy, infinite, stuck, wall;

	RamState(CPhysical *b, int32 way) : body(b)
	{
		heavy = b->bIsHeavy;
		infinite = b->bInfiniteMass;
		stuck = b->bIsStuck;
		wall = b->bHasHitWall;
		b->bIsHeavy = way % 4 == 1;
		b->bInfiniteMass = way % 5 == 2;
		b->bIsStuck = way % 6 == 3;
		b->bHasHitWall = way % 3 == 1;
	}
	void
	Restore(void)
	{
		body->bIsHeavy = heavy;
		body->bInfiniteMass = infinite;
		body->bIsStuck = stuck;
		body->bHasHitWall = wall;
		body->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		body->SetTurnSpeed(0.0f, 0.0f, 0.0f);
		body->m_vecMoveFriction = body->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	}
};

static CPhysical*
FindRammed(int32 what, CPlayerPed *player, CVector pos)
{
	static const Smash things[] = { { "glassfx1", 0, false }, { "fire_hydrant", 0, false }, { "trafficcone", 0, false },
		{ "woodenbox", DAMAGE_EFFECT_SMASH_COMPLETELY, false }, { "wastebin", 0, false }, { "glassfx3", 0, false } };
	if(what < (int32)ARRAY_SIZE(things))
		return PlaceObjectToSmash(things[what], pos) ? gSmashed : nil;
	if(what == ARRAY_SIZE(things))
		return FindRamCar(1, player);
	return AddPedAt(pos);
}

static bool
RamInto(int32 turn, CPlayerPed *player)
{
	enum { NUM_RAMMERS = 4, NUM_RAMMED = 8 };
	static const float speeds[] = { 0.004f, 0.05f, 0.3f, 0.9f };
	CPhysical *a = nil;
	switch(turn % NUM_RAMMERS){
	case 0: a = FindRamCar(0, player); break;
	case 1: a = AddPedAt(PlaceAround(player, 5.0f, turn*0.7f)); break;
	case 2: a = FindRammed(4, player, PlaceAround(player, 6.0f, turn*0.7f)); break;
	default: a = player; break;
	}
	if(a == nil)
		return false;
	CVector ahead(-Sin(turn*0.4f), Cos(turn*0.4f), 0.0f);
	CPhysical *b = FindRammed(turn / NUM_RAMMERS % NUM_RAMMED, player, a->GetPosition() + ahead*2.0f);
	if(b == nil || a == b)
		return false;
	int32 way = turn / (NUM_RAMMERS*NUM_RAMMED);
	CObject *hit = b->IsObject() ? (CObject*)b : nil;
	uint8 statusB = b->GetStatus();
	if(hit && way % 3 == 1)
		hit->m_fUprootLimit = 0.0f; // comes off at a touch
	if(b->GetIsStatic() && way % 7 == 6 && !IsGlass(b->GetModelIndex())){
		b->SetIsStatic(false);
		if(b->m_movingListNode == nil)
			b->AddToMovingList();
	}else if(hit == nil && way % 2 && b->IsVehicle())
		b->SetStatus(way % 4 == 1 ? STATUS_WRECKED : STATUS_PLAYER);
	RamState stateA(a, way), stateB(b, way / 2 + 1);
	CVector aSpeed = a->m_vecMoveSpeed;
	a->SetMoveSpeed(ahead*speeds[(way + turn) % ARRAY_SIZE(speeds)]);
	if(!b->GetIsStatic())
		b->SetMoveSpeed(ahead*(way % 2 ? 0.02f : -0.1f));
	if(a->IsPed() && way % 5 == 4)
		((CPed*)a)->m_pCurrentPhysSurface = b;
	if(b->IsPed() && way % 5 == 4)
		((CPed*)b)->m_pCurrentPhysSurface = a;
	CWorld::bNoMoreCollisionTorque = way % 4 == 2;

	CColPoint point;
	point.point = a->GetPosition() + ahead*1.0f + CVector(0.1f, 0.0f, 0.2f);
	point.normal = ahead*-1.0f;
	if(way % 3 == 2){
		point.normal = CVector(-0.6f*ahead.x, -0.6f*ahead.y, way % 2 ? 0.8f : -0.8f);
		a->m_vecMoveSpeed.z = way % 2 ? -0.1f : 0.1f;
	}
	point.surfaceA = point.surfaceB = SURFACE_TARMAC;
	point.pieceA = point.pieceB = 0;
	point.depth = 0.0f;
	float impulseA = -1.0f, impulseB = -1.0f;
	bool pushed = a->ApplyCollision(b, point, impulseA, impulseB);
	gRamHash.I32(pushed);
	gRamHash.F(impulseA);
	gRamHash.F(impulseB);
	HashRammed(a);
	HashRammed(b);
	for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
		if(spray->m_Type == POBJECT_FIRE_HYDRANT && spray->m_nRemoveTimer > CTimer::GetTimeInMilliseconds() + 200){
			gRamHash.F(spray->GetPosition().z);
			spray->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + 200; // or they all go on to spray
		}

	CWorld::bNoMoreCollisionTorque = false;
	if(a->IsPed())
		((CPed*)a)->m_pCurrentPhysSurface = nil;
	if(b->IsPed())
		((CPed*)b)->m_pCurrentPhysSurface = nil;
	stateA.Restore();
	stateB.Restore();
	if(hit && !hit->GetIsStatic() && hit->m_movingListNode){
		hit->RemoveFromMovingList(); // it is taken away with the next hit
		hit->SetIsStatic(true);
	}
	if(hit == nil)
		b->SetStatus(statusB);
	a->SetMoveSpeed(aSpeed);
	return pushed;
}

// The function may take all that belongs to the shot in one struct: then this file stays as it is.
template<class Gun> static auto
HitBy(Gun &gun, CEntity *shooter, CEntity *victim, CVector *source, CVector *target, CColPoint *point, CVector2D ahead, int)
	-> decltype(gun.DoBulletImpact(shooter, victim, source, target, point, ahead))
{
	return gun.DoBulletImpact(shooter, victim, source, target, point, ahead);
}

template<class Gun> static auto
HitBy(Gun &gun, CEntity *shooter, CEntity *victim, CVector *source, CVector *target, CColPoint *point, CVector2D ahead, long)
	-> decltype(gun.DoBulletImpact(victim, { shooter, source, target, point, ahead }))
{
	return gun.DoBulletImpact(victim, { shooter, source, target, point, ahead });
}

static bool
ShootWithHeavyGun(int32 turn, CPlayerPed *player)
{
	CPed *ped = AddPedAt(PlaceAround(player, 6.0f, turn*0.9f));
	if(ped == nil)
		return false;
	WatchPed(ped);
	CWeapon gun;
	gun.Initialise(turn % 3 == 2 ? WEAPONTYPE_SHOTGUN : turn % 3 == 1 ? WEAPONTYPE_COLT45 : WEAPONTYPE_HELICANNON, 100);
	CVector there = ped->GetPosition();
	CVector source = there + CVector(5.0f*Sin(turn*1.1f), 5.0f*Cos(turn*1.1f), 0.5f);
	CColPoint point;
	point.point = there + CVector(0.0f, 0.0f, 0.3f);
	point.normal = CVector(0.0f, 0.0f, 1.0f);
	point.surfaceA = point.surfaceB = SURFACE_TARMAC;
	point.pieceA = 0;
	point.pieceB = turn % 7;
	point.depth = 0.0f;
	CVector2D ahead(there.x - source.x, there.y - source.y);
	ahead.Normalise();
	bool lies = turn % 8 == 7;
	if(lies)
		ped->SetFall(5000, ANIM_STD_HIGHIMPACT_FRONT, true);
	HitBy(gun, player, ped, &source, &there, &point, ahead, 0);
	gRamHash.F(ped->m_fHealth);
	gRamHash.I32(ped->m_nPedState);
	gRamHash.I32(ped->bIsStanding);
	gRamHash.F(ped->m_vecMoveSpeed.x);
	gRamHash.F(ped->m_vecMoveSpeed.z);
	return true;
}

static bool
RunOneOver(int32 turn, CPlayerPed *player)
{
	CVehicle *car = FindRamCar(0, player);
	if(car == nil)
		return false;
	CVector away = turn & 1 ? car->GetForward()*3.0f : car->GetForward()*(turn & 2 ? 2.2f : -2.2f) + car->GetRight()*(turn & 4 ? 1.4f : -1.4f);
	CPed *ped = AddPedAt(car->GetPosition() + away);
	if(ped == nil)
		return false;
	WatchPed(ped);
	((CAutomobile*)car)->Fix();
	car->m_fHealth = 1000.0f;
	if(turn % 3 == 0)
		ped->m_nPedType = PEDTYPE_GANG1;
	CPed *driver = car->pDriver;
	if(turn % 4 < 3)
		car->pDriver = player;
	bool inCar = player->bInVehicle;
	CVehicle *myCar = player->m_pMyVehicle;
	if(turn % 6 < 3 && !inCar){
		player->bInVehicle = true;
		player->m_pMyVehicle = car;
	}
	car->SetMoveSpeed(car->GetForward()*(turn % 10 == 9 ? -0.5f : 0.2f + turn % 5*0.4f));
	ped->KillPedWithCar(car, turn % 9 == 8 ? 8.0f : 15.0f);
	player->bInVehicle = inCar;
	player->m_pMyVehicle = myCar;
	car->pDriver = driver;
	gRamHash.F(ped->m_fHealth);
	gRamHash.F(ped->m_vecMoveSpeed.x);
	gRamHash.F(ped->m_vecMoveSpeed.z);
	gRamHash.F(car->m_vecMoveSpeed.x);
	gRamHash.I32(((CAutomobile*)car)->Damage.GetDoorStatus(DOOR_BONNET));
	gRamHash.I32(CPad::GetPad(0)->ShakeDur);
	gRamHash.I32(CPad::GetPad(0)->ShakeFreq);
	car->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	return true;
}

void
UpdateRams(void)
{
	enum { RAM_FRAMES = 4, NUM_KINDS = 6 };
	int32 frame = ViewFrame();
	CPlayerPed *player = FindPlayerPed();
	if(frame < 0 || player == nil || player->bInVehicle || frame % RAM_FRAMES != 0)
		return;
	int32 turn = frame / RAM_FRAMES, no = turn / NUM_KINDS;
	bool ok;
	switch(turn % NUM_KINDS){
	case 4: ok = ShootWithHeavyGun(no, player); break;
	case 5: ok = RunOneOver(no, player); break;
	default: ok = RamInto(no*4 + turn % NUM_KINDS, player); break;
	}
	if(gTrace)
		fprintf(gTrace, "# ram %d %d at frame %d: %s\n", turn % NUM_KINDS, no, gFrame, ok ? "ok" : "no");
}

// A hydrant is torn loose twice: it sprays at the first hit, and not again at the second.
bool
HitHydrantTwice(CPlayerPed *player)
{
	static const Smash hydrant = { "fire_hydrant", 0, false };
	CPhysical *car = player->bInVehicle ? player->m_pMyVehicle : FindRamCar(0, player);
	if(car == nil || !PlaceObjectToSmash(hydrant, PlaceAround(player, 9.0f, 0.0f)))
		return false;
	CObject *object = gSmashed;
	object->m_fUprootLimit = 0.0f;
	CVector speed = car->m_vecMoveSpeed, turnSpeed = car->m_vecTurnSpeed;
	CVector friction = car->m_vecMoveFriction, turnFriction = car->m_vecTurnFriction;
	for(int32 i = 0; i < 2; i++){
		CColPoint point;
		point.point = car->GetPosition();
		point.normal = CVector(1.0f, 0.0f, 0.0f);
		point.surfaceA = point.surfaceB = SURFACE_TARMAC;
		point.pieceA = point.pieceB = 0;
		point.depth = 0.0f;
		car->SetMoveSpeed(-0.2f, 0.0f, 0.0f);
		car->SetTurnSpeed(0.0f, 0.0f, 0.0f);
		float impulseA = -1.0f, impulseB = -1.0f;
		gWordsHash.I32(car->ApplyCollision(object, point, impulseA, impulseB));
		gWordsHash.F(impulseA);
		gWordsHash.I32(object->GetIsStatic());
		gWordsHash.I32(object->bHasBeenDamaged);
		int32 sprays = 0;
		for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
			sprays += spray->m_Type == POBJECT_FIRE_HYDRANT;
		gWordsHash.I32(sprays);
		if(gTrace)
			fprintf(gTrace, "# hydrant hit %d at frame %d: %d spray\n", i + 1, gFrame, sprays);
		if(object->m_movingListNode)
			object->RemoveFromMovingList();
		object->SetIsStatic(true);
		object->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		object->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	}
	for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
		if(spray->m_Type == POBJECT_FIRE_HYDRANT)
			spray->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + 200;
	car->SetMoveSpeed(speed);
	car->m_vecTurnSpeed = turnSpeed;
	car->m_vecMoveFriction = friction;
	car->m_vecTurnFriction = turnFriction;
	return true;
}

} // namespace harness

#endif
