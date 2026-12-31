#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "HarnessForms.h"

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
	SetMoving(gRam);
	gRam->SetMoveSpeed(speed);
	return true;
}

static float
HeadingOf(const CVector &dir)
{
	return Atan2(-dir.x, dir.y);
}

static bool
IsTrainThatMoves(CVehicle *veh)
{
	return veh->IsTrain() && veh->GetStatus() == STATUS_TRAIN_MOVING && ((CTrain*)veh)->m_bIsFirstWagon;
}

static CVehicle*
FindMovingTrain(void)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVehicle *nearest = nil;
	float best = 100000.0f;
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *veh = pool->GetSlot(i);
		if(veh == nil || !IsTrainThatMoves(veh))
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

static CPed*
AddPedInFront(CPlayerPed *player)
{
	CPed *ped = nil;
	for(int32 i = 0; i < 12 && ped == nil; i++)
		ped = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 7.0f + i%3*2.0f, (i&1 ? -0.3f : 0.3f)*(i/2)));
	return ped;
}

static bool
ThrowCarAt(CPed *ped, CPlayerPed *player, int32 kind)
{
	CVector fwd = player->GetForward();
	CVector right = player->GetRight();
	CVector size = CModelInfo::GetColModel(MI_TAXI)->boundingBox.max;
	float heading = HeadingOf(fwd);
	CVector pos = ped->GetPosition() - CVector(0.0f, 0.0f, 0.3f);
	switch(kind){
	case 0: return ThrowCar(pos - fwd*(size.y + 0.9f) + CVector(0.0f, 0.0f, 0.3f), fwd*0.6f, heading, 0.25f);
	case 1: return ThrowCar(pos - right*(size.x + 0.7f), fwd*0.1f + right*0.7f, heading, 0.0f);
	case 2: return ThrowCar(pos + right*(size.x + 0.7f), fwd*0.1f - right*0.7f, heading, 0.0f);
	default: return ThrowCar(pos - fwd*(size.y + 0.9f), fwd*0.6f, heading, 0.0f);
	}
}

static bool
HitPedWithCar(CPlayerPed *player, int32 kind)
{
	if(gRam) // out of the way of the next ped
		gRam->Teleport(PlaceAround(player, 25.0f, PI) + CVector(0.0f, 0.0f, 5.0f));
	CPed *ped = AddPedInFront(player);
	if(ped == nil)
		return false;
	WatchPed(ped);
	if(kind == 1 || kind == 2){
		// faces the side of the car, or turns its back to it: only then does the game look at the arm
		CVector right = player->GetRight();
		ped->m_fRotationCur = ped->m_fRotationDest = HeadingOf(gRunOverNo & 1 ? right : -1.0f*right);
		ped->SetHeading(ped->m_fRotationCur);
	}
	return ThrowCarAt(ped, player, kind);
}

void
UpdateRunOver(void)
{
	CPlayerPed *player = PlayerOnFoot(60);
	if(player == nil || !player->IsPedInControl())
		return;
	// more from the sides: which arm is hit shows in one of four deaths only
	static const int32 kinds[] = { 0, 1, 2, 4, 1, 2, 3, 1, 2, 4 };
	int32 kind = kinds[gRunOverNo++ % ARRAY_SIZE(kinds)];
	bool ok = kind == 4 ? HitPedWithTrain() : HitPedWithCar(player, kind);
	WriteTurn("runover", kind, ok);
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

static bool
ThrowCarAtSmashed(CPlayerPed *player)
{
	CVector right = player->GetRight();
	float gap = CModelInfo::GetColModel(MI_TAXI)->boundingBox.max.y + 1.5f;
	CVector pos = gSmashed->GetPosition() - right*gap;
	pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, nil) + 0.8f;
	return ThrowCar(pos, right*0.7f, HeadingOf(right), 0.0f);
}

void
UpdateSmash(void)
{
	CPlayerPed *player = PlayerOnFoot(40);
	if(player == nil || !player->IsPedInControl())
		return;
	const Smash &smash = aSmashes[gSmashNo++ % ARRAY_SIZE(aSmashes)];
	bool ok = smash.again ? gSmashed != nil : PlaceObjectToSmash(smash, PlaceAround(player, 9.0f, 0.0f));
	if(ok)
		ok = ThrowCarAtSmashed(player);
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

static CEntity*
SpawnShotPed(CPlayerPed *player)
{
	gShotPed = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 6.0f, 0.0f));
	if(gShotPed)
		gShotPed->RegisterReference((CEntity**)&gShotPed);
	WatchPed(gShotPed);
	return gShotPed;
}

static CEntity*
FindBulletTarget(CPlayerPed *player)
{
	switch(gFrame / 40 % 4){
	case 0: return SpawnShotPed(player);
	case 1: return SpawnParkedCar(MI_IDAHO, PlaceAround(player, 9.0f, 0.4f));
	case 3: return gShotPed; // dead by now
	default:
		if(PlaceObjectToSmash(aSmashes[gFrame / 160 % 2 ? 2 : ARRAY_SIZE(aSmashes) - 1], PlaceAround(player, 5.0f, -0.4f)))
			return gSmashed;
		return nil;
	}
}

void
UpdateBullets(void)
{
	CPlayerPed *player = PlayerOnFoot(40);
	if(player == nil)
		return;
	CEntity *target = FindBulletTarget(player);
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

static void
SpawnGunman(CPlayerPed *player)
{
	// of another type than the dead ped: bullets do nothing between two peds of the same type
	gGunman = SpawnPed(PEDTYPE_CRIMINAL, MI_MALE01, PlaceAround(player, 4.0f, HALFPI));
	if(gGunman){
		gGunman->CharCreatedBy = MISSION_CHAR;
		gGunman->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		gGunman->RegisterReference((CEntity**)&gGunman);
	}
}

static void
SpawnDeadPed(CPlayerPed *player, int32 cycle)
{
	gDeadPed = nil;
	for(int32 i = 0; i < 8 && gDeadPed == nil; i++)
		gDeadPed = SpawnPed(PEDTYPE_CIVMALE, MI_MALE01, PlaceAround(player, 5.0f + i/4*2.0f, i*HALFPI + 0.5f));
	WatchPed(gDeadPed);
	if(gDeadPed){
		gDeadPed->RegisterReference((CEntity**)&gDeadPed);
		// a pistol lets it fall on its face, a shotgun from the front on its back
		HurtPed<CPed>(Wound{ gDeadPed, gGunman, cycle & 1 ? WEAPONTYPE_SHOTGUN : WEAPONTYPE_COLT45, 1000.0f, PEDPIECE_TORSO, 0 }, 0);
	}
}

static void
WriteShot(const char *what, bool fired)
{
	if(gTrace)
		fprintf(gTrace, "# shot at %s at frame %d: %d\n", what, gFrame, fired);
}

static void
ShootDeadPed(void)
{
	const char *what = gDeadPed->Dead() ? "the dead ped" : "the dying ped";
	WriteShot(what, ShootWith(WEAPONTYPE_COLT45, gDeadPed, CVector(1.0f, 0.5f, 2.0f)));
}

static void
ShootObject(CPlayerPed *player)
{
	if(PlaceObjectToSmash(aSmashes[2], PlaceAround(player, 6.0f, 0.0f)) && gSmashed)
		WriteShot("an object", ShootWith(WEAPONTYPE_SHOTGUN, gSmashed, CVector(2.0f, 1.0f, 0.0f)));
}

static bool
IsTimeForShot(int32 step)
{
	enum { SHOTS_FROM = 120 };
	return step >= SHOTS_FROM && step % 20 == 0;
}

enum { SHOTS_CYCLE = 200, SHOTS_OBJECT = 40 };

static void
LetGunmanShoot(CPlayerPed *player, int32 step)
{
	if(step == 0)
		SpawnDeadPed(player, gFrame / SHOTS_CYCLE);
	else if(step == SHOTS_OBJECT)
		ShootObject(player);
	else if(IsTimeForShot(step) && gDeadPed)
		ShootDeadPed();
}

void
UpdateShots(void)
{
	CPlayerPed *player = PlayerOnFoot();
	if(player == nil)
		return;
	int32 step = gFrame % SHOTS_CYCLE;
	if(step == 0 && gGunman == nil)
		SpawnGunman(player);
	if(gGunman)
		LetGunmanShoot(player, step);
}

// "rub": loose objects are thrown past a ped, so that they scrape along it, and a ped is pushed along
// loose objects. "meet": two mission peds walk towards each other, or one towards one that stands.
bool gRub, gMeet, gSigns, gEffects, gGlass, gOnlook, gFollow, gScrape, gErrand, gAttack;

static bool
RubAlong(CPlayerPed *player, CPed *ped, int32 turn)
{
	static const Smash bin = { "wastebin", 0, false };
	CVector fwd = player->GetForward();
	CVector right = player->GetRight();
	float side = turn & 1 ? 0.35f : -0.35f;
	if(!PlaceObjectToSmash(bin, ped->GetPosition() - fwd*1.5f + right*side) || gSmashed == nil)
		return false;
	SetMoving(gSmashed);
	if(turn & 2)
		ped->SetMoveSpeed(-0.3f*fwd);
	else
		gSmashed->SetMoveSpeed(0.4f*fwd + CVector(0.0f, 0.0f, 0.05f));
	return true;
}

void
UpdateRub(void)
{
	CPlayerPed *player = PlayerOnFoot(40);
	if(player == nil)
		return;
	int32 turn = gFrame / 40;
	CPed *ped = AddPedAt(PlaceAround(player, 5.0f, (turn & 3)*HALFPI));
	WriteTurn("rub", turn & 3, ped && RubAlong(player, ped, turn));
}

static void
LetPedsMeet(CPed *a, CPed *b, const CVector &along, bool bothWalk)
{
	a->CharCreatedBy = b->CharCreatedBy = MISSION_CHAR;
	a->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, a->GetPosition() + along*8.0f);
	if(bothWalk)
		b->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, b->GetPosition() - along*8.0f);
	else
		b->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
}

void
UpdateMeet(void)
{
	CPlayerPed *player = PlayerOnFoot(120);
	if(player == nil)
		return;
	int32 turn = gFrame / 120;
	CVector mid = PlaceAround(player, 6.0f, (turn & 3)*HALFPI);
	CVector along = player->GetRight()*1.5f;
	CPed *a = AddPedAt(mid - along);
	CPed *b = AddPedAt(mid + along);
	bool ok = a && b;
	if(ok)
		LetPedsMeet(a, b, along, turn & 1);
	WriteTurn("meet", turn & 1, ok);
}

// "scrape": every 30 frames, in the first 1080 frames, the friction between two peds, a ped and an object,
// or an object and a ped, when the first moves past the second: with a loose and with a tight limit, and
// when the second is the faster one.
struct ScrapePair
{
	CPhysical *a, *b;
};

static ScrapePair
FindScrapePair(CPlayerPed *player, CPhysical *ped, const CVector &pos, int32 pair)
{
	static const Smash bin = { "wastebin", 0, false };
	CVector beside = pos + player->GetRight()*1.2f;
	if(pair == 0)
		return { ped, AddPedAt(beside) };
	if(ped == nil || !PlaceObjectToSmash(bin, beside))
		return { nil, nil };
	SetMoving(gSmashed);
	if(pair == 1)
		return { ped, gSmashed };
	return { gSmashed, ped };
}

static bool
Scrape(const ScrapePair &pair, const CVector &fwd, int32 turn)
{
	static const float speeds[][2] = { { 0.2f, 0.0f }, { 0.2f, -0.1f }, { 0.05f, 0.2f } };
	static const float limits[] = { 1000.0f, 0.5f };
	const float *speed = speeds[turn / 3 % ARRAY_SIZE(speeds)];
	CPhysical *a = pair.a, *b = pair.b;
	a->SetMoveSpeed(fwd*speed[0]);
	b->SetMoveSpeed(fwd*speed[1]);
	CColPoint point;
	point.point = (a->GetPosition() + b->GetPosition())*0.5f;
	point.normal = a->GetPosition() - b->GetPosition();
	point.normal.Normalise();
	return a->ApplyFriction(b, limits[turn / 9 % ARRAY_SIZE(limits)], point);
}

void
UpdateScrape(void)
{
	CPlayerPed *player = PlayerOnFoot(30);
	if(player == nil || gFrame >= 1080)
		return;
	int32 turn = gFrame / 30;
	CVector pos = PlaceAround(player, 5.0f, (turn & 3)*HALFPI);
	CPed *ped = AddPedAt(pos);
	ScrapePair pair = FindScrapePair(player, ped, pos, turn % 3);
	bool ok = pair.a && pair.b;
	bool rubbed = false;
	if(ok){
		WatchPed(ped);
		rubbed = Scrape(pair, player->GetForward(), turn);
	}
	if(gTrace)
		fprintf(gTrace, "# scrape %d at frame %d: %s %d\n", turn % 18, gFrame, ok ? "ok" : "no room", rubbed);
}

// "signs": the signs with running text and the clocks of the city stand in front of the camera, near and
// far. A sign picks its first message after 16 frames, at random.
struct SignView
{
	CVector cam, fwd, right;
};

static SignView
FindSignView(void)
{
	SignView view;
	view.fwd = TheCamera.GetForward();
	view.right = CrossProduct(view.fwd, CVector(0.0f, 0.0f, 1.0f));
	view.right.Normalise();
	view.cam = TheCamera.GetPosition();
	return view;
}

static void
ChangeCityForSigns(int32 turn)
{
	static const int16 weathers[] = { WEATHER_SUNNY, WEATHER_FOGGY, WEATHER_RAINY };
	CWeather::ForceWeatherNow(weathers[turn / 5 % ARRAY_SIZE(weathers)]);
	CClock::SetGameClock((uint8)(turn * 5 % 24), (uint8)(turn * 7 % 60));
	CStats::IndustrialPassed = turn / 3 % 3 >= 1;
	CStats::CommercialPassed = turn / 3 % 3 == 2;
	CMenuManager::m_PrefsLanguage = turn / 4 & 1 ? CMenuManager::LANGUAGE_FRENCH : CMenuManager::LANGUAGE_AMERICAN;
}

struct NewClock
{
	CVector pos;
	float sizeX, sizeY;
	uint8 red, green, blue;
	float drawDistance, scale;
};

struct NewBar
{
	CVector pos;
	uint8 type;
	float sizeX, sizeY, sizeZ;
	uint8 red, green, blue;
	float scale;
};

// The signs may take size, colour and the rest in one struct: then this file stays as it is.
template<class Widget, class Args> static auto
SetUpClock(Widget &w, const Args &a, int) -> decltype(w.Init(a.pos, a.sizeX, a.sizeY, a.red, a.green, a.blue, a.drawDistance, a.scale))
{
	w.Init(a.pos, a.sizeX, a.sizeY, a.red, a.green, a.blue, a.drawDistance, a.scale);
}

template<class Widget, class Args> static auto
SetUpClock(Widget &w, const Args &a, long) -> decltype(w.Init(a.pos, { a.sizeX, a.sizeY, a.red, a.green, a.blue, a.drawDistance, a.scale }))
{
	w.Init(a.pos, { a.sizeX, a.sizeY, a.red, a.green, a.blue, a.drawDistance, a.scale });
}

template<class Widget, class Args> static auto
SetUpBar(Widget &w, const Args &a, int) -> decltype(w.Init(a.pos, a.type, a.sizeX, a.sizeY, a.sizeZ, a.red, a.green, a.blue, a.scale))
{
	w.Init(a.pos, a.type, a.sizeX, a.sizeY, a.sizeZ, a.red, a.green, a.blue, a.scale);
}

template<class Widget, class Args> static auto
SetUpBar(Widget &w, const Args &a, long) -> decltype(w.Init(a.pos, a.type, { a.sizeX, a.sizeY, a.sizeZ, a.red, a.green, a.blue, a.scale }))
{
	w.Init(a.pos, a.type, { a.sizeX, a.sizeY, a.sizeZ, a.red, a.green, a.blue, a.scale });
}

static void
PlaceScrollBars(const SignView &view, int32 turn)
{
	enum { NUM_SIGNS = 11, NUM_KINDS = 7 };
	// the last four keep their text, so that some messages run to their end
	int32 num = turn % 12 == 0 ? NUM_SIGNS : NUM_KINDS;
	for(int32 i = 0; i < num; i++){
		float dist = (turn + i) % 5 == 4 ? 85.0f : 12.0f + i;
		CVector pos = view.cam + view.fwd*dist - view.right*(dist*0.4f) + CVector(0.0f, 0.0f, (i - 5)*0.8f);
		SetUpBar(aScrollBars[i], NewBar{ pos, (uint8)(i % NUM_KINDS), view.right.x*dist*0.02f, view.right.y*dist*0.02f, dist*0.01f,
			(uint8)(255 - 20*i), (uint8)(20*i), 128, 0.3f }, 0);
	}
}

static void
PlaceClocks(const SignView &view, int32 turn)
{
	enum { NUM_TOWER = 2, NUM_DIGITAL = 3 };
	int32 i;
	for(i = 0; i < NUM_TOWER; i++)
		SetUpClock(aTowerClocks[i], NewClock{ view.cam + view.fwd*((turn + i) % 3 == 2 ? 70.0f : 10.0f) + view.right*(i*2.0f - 1.0f),
			view.right.x, view.right.y, 200, (uint8)(100*i), 0, 80.0f, 2.0f }, 0);
	for(i = 0; i < NUM_DIGITAL; i++)
		SetUpClock(aDigitalClocks[i], NewClock{ view.cam + view.fwd*((turn + i) % 3 == 2 ? 85.0f : 12.0f) + view.right*(i*4.0f - 6.0f),
			view.right.x, view.right.y, (uint8)(80*i), 255, 0, 100.0f, 0.8f }, 0);
}

void
UpdateSigns(void)
{
	enum { SIGN_FRAMES = 60 };
	if(gFrame % SIGN_FRAMES != 0)
		return;
	int32 turn = gFrame / SIGN_FRAMES;
	ChangeCityForSigns(turn);
	SignView view = FindSignView();
	PlaceScrollBars(view, turn);
	PlaceClocks(view, turn);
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

// true if a car came
static bool
NextCarToDent(CPlayerPed *player, int32 round)
{
	static const int32 models[] = { MI_KURUMA, MI_BFINJECT, MI_SECURICA, MI_TAXI };
	RemoveErrandCar();
	CAutomobile *next = (CAutomobile*)FindRoomForCar(player, models[round % ARRAY_SIZE(models)]);
	WriteTurn("dents", round, next != nil);
	if(next == nil)
		return false;
	next->bMoreResistantToDamage = round / ARRAY_SIZE(models) % 2 == 1;
	if(next->GetModelIndex() == MI_BFINJECT)
		next->m_fHealth = 620.0f;
	return true;
}

void
UpdateDents(void)
{
	enum { DENT_FRAMES = 3, NUM_BLOWS = 3*(CAR_PIECE_WINDSCREEN - CAR_PIECE_BONNET + 1) };
	static int32 round, blow;
	HashDents();
	CPlayerPed *player = PlayerOnFoot(DENT_FRAMES);
	if(player == nil)
		return;
	if(gErrandCar == nil || blow == NUM_BLOWS){
		blow = 0;
		if(NextCarToDent(player, round))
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

// what the first car bumps into: an object, or the second car
static CPhysical*
PlaceBumped(int32 turn, CVehicle *a, CPhysical *car)
{
	static const Smash bin = { "wastebin", 0, false };
	CVector pos = a->GetPosition();
	CVector fwd = a->GetForward();
	if((turn & 4) == 0){
		car->Teleport(pos + fwd*(turn & 8 ? 4.6f : 4.0f) + a->GetRight()*0.4f);
		return car;
	}
	if(!PlaceObjectToSmash(bin, pos + fwd*2.4f) || gSmashed == nil)
		return nil;
	if(turn & 8)
		SetMoving(gSmashed);
	return gSmashed;
}

static void
StartBump(int32 turn, CVehicle *a, CPhysical *b)
{
	a->m_fHealth = 1000.0f;
	a->SetStatus(STATUS_SIMPLE);
	a->SetMoveSpeed(a->GetForward()*(turn & 16 ? 0.02f : 0.3f) + a->GetRight()*(turn / 4 % 3 == 0 ? 0.25f : 0.0f));
	a->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	if(b != gSmashed){
		b->SetStatus(turn & 32 ? STATUS_SIMPLE : STATUS_ABANDONED);
		b->SetMoveSpeed(a->GetRight()*(turn / 4 % 3 == 1 ? 0.25f : 0.0f));
		b->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	}
}

static void
SetBumpFriction(CPhysical *body, int32 i, bool contacted)
{
	body->m_vecMoveFriction = CVector(0.01f + i, 0.02f, 0.03f);
	body->m_vecTurnFriction = CVector(0.04f + i, 0.05f, 0.06f);
	body->m_fDamageImpulse = 0.0f;
	body->bHasContacted = contacted;
}

static void
RestAfterBump(CPhysical *body)
{
	body->m_vecMoveFriction = body->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	body->bHasContacted = false;
	body->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	body->SetTurnSpeed(0.0f, 0.0f, 0.0f);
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
	b = PlaceBumped(turn, a, b);
	if(b == nil)
		return false;
	StartBump(turn, a, b);
	SetBumpFriction(a, 0, turn & 1);
	SetBumpFriction(b, 1, turn >> 1 & 1);
	bool bumped = a->CheckCollision_SimpleCar();
	gNudgeHash.I32(bumped);
	HashNudged(a);
	HashNudged(b);
	RestAfterBump(a);
	RestAfterBump(b);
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
	BreakIntoPanes<CGlass>(NewPanes{ (uint32)(turn & 1), pos, CVector(0.0f, 0.0f, size[0]), player->GetRight()*size[1], fwd*0.1f, pos, 0.1f,
		(turn & 2) != 0, (turn & 4) != 0 }, 0);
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
	if(!IsTurnOfView(frame, NUDGE_FRAMES) || player == nil)
		return;
	int32 turn = frame / NUDGE_FRAMES;
	bool ok = kinds[turn % NUM_KINDS](turn / NUM_KINDS, player);
	if(gTrace)
		fprintf(gTrace, "# %s %d at frame %d: %s\n", names[turn % NUM_KINDS], turn / NUM_KINDS, gFrame, ok ? "ok" : "no");
}

} // namespace harness

#endif
