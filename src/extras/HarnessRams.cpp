#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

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

enum { NUM_RAMMERS = 4, NUM_RAMMED = 8 };

static CPhysical*
FindRammer(int32 turn, CPlayerPed *player)
{
	switch(turn % NUM_RAMMERS){
	case 0: return FindRamCar(0, player);
	case 1: return AddPedAt(PlaceAround(player, 5.0f, turn*0.7f));
	case 2: return FindRammed(4, player, PlaceAround(player, 6.0f, turn*0.7f));
	default: return player;
	}
}

static bool
IsLetLoose(CPhysical *b, int32 way)
{
	return b->GetIsStatic() && way % 7 == 6 && !IsGlass(b->GetModelIndex());
}

static void
PrepareRammed(CPhysical *b, int32 way)
{
	if(b->IsObject() && way % 3 == 1)
		((CObject*)b)->m_fUprootLimit = 0.0f; // comes off at a touch
	if(IsLetLoose(b, way)){
		b->SetIsStatic(false);
		if(b->m_movingListNode == nil)
			b->AddToMovingList();
	}else if(b->IsVehicle() && way % 2)
		b->SetStatus(way % 4 == 1 ? STATUS_WRECKED : STATUS_PLAYER);
}

static void
SetSurfaceOfPed(CPhysical *body, CPhysical *surface)
{
	if(body->IsPed())
		((CPed*)body)->m_pCurrentPhysSurface = surface;
}

static void
SetRamSpeeds(CPhysical *a, CPhysical *b, const CVector &ahead, int32 turn)
{
	static const float speeds[] = { 0.004f, 0.05f, 0.3f, 0.9f };
	int32 way = turn / (NUM_RAMMERS*NUM_RAMMED);
	a->SetMoveSpeed(ahead*speeds[(way + turn) % ARRAY_SIZE(speeds)]);
	if(!b->GetIsStatic())
		b->SetMoveSpeed(ahead*(way % 2 ? 0.02f : -0.1f));
	if(way % 5 == 4){
		SetSurfaceOfPed(a, b);
		SetSurfaceOfPed(b, a);
	}
}

static void
SetTarmacPoint(CColPoint &point, const CVector &pos, const CVector &normal)
{
	point.point = pos;
	point.normal = normal;
	point.surfaceA = point.surfaceB = SURFACE_TARMAC;
	point.pieceA = point.pieceB = 0;
	point.depth = 0.0f;
}

static bool
ApplyRam(CPhysical *a, CPhysical *b, const CVector &ahead, int32 way)
{
	CColPoint point;
	SetTarmacPoint(point, a->GetPosition() + ahead*1.0f + CVector(0.1f, 0.0f, 0.2f), ahead*-1.0f);
	if(way % 3 == 2){
		point.normal = CVector(-0.6f*ahead.x, -0.6f*ahead.y, way % 2 ? 0.8f : -0.8f);
		a->m_vecMoveSpeed.z = way % 2 ? -0.1f : 0.1f;
	}
	float impulseA = -1.0f, impulseB = -1.0f;
	bool pushed = a->ApplyCollision(b, point, impulseA, impulseB);
	gRamHash.I32(pushed);
	gRamHash.F(impulseA);
	gRamHash.F(impulseB);
	HashRammed(a);
	HashRammed(b);
	return pushed;
}

static void
HashSprays(void)
{
	for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
		if(spray->m_Type == POBJECT_FIRE_HYDRANT && spray->m_nRemoveTimer > CTimer::GetTimeInMilliseconds() + 200){
			gRamHash.F(spray->GetPosition().z);
			spray->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + 200; // or they all go on to spray
		}
}

static void
RestRammed(CPhysical *b, uint8 status)
{
	if(!b->IsObject())
		b->SetStatus(status);
	else if(!b->GetIsStatic() && b->m_movingListNode){
		b->RemoveFromMovingList(); // it is taken away with the next hit
		b->SetIsStatic(true);
	}
}

static bool
RamInto(int32 turn, CPlayerPed *player)
{
	CPhysical *a = FindRammer(turn, player);
	if(a == nil)
		return false;
	CVector ahead(-Sin(turn*0.4f), Cos(turn*0.4f), 0.0f);
	CPhysical *b = FindRammed(turn / NUM_RAMMERS % NUM_RAMMED, player, a->GetPosition() + ahead*2.0f);
	if(b == nil || a == b)
		return false;
	int32 way = turn / (NUM_RAMMERS*NUM_RAMMED);
	uint8 statusB = b->GetStatus();
	PrepareRammed(b, way);
	RamState stateA(a, way), stateB(b, way / 2 + 1);
	CVector aSpeed = a->m_vecMoveSpeed;
	SetRamSpeeds(a, b, ahead, turn);
	CWorld::bNoMoreCollisionTorque = way % 4 == 2;
	bool pushed = ApplyRam(a, b, ahead, way);
	HashSprays();

	CWorld::bNoMoreCollisionTorque = false;
	SetSurfaceOfPed(a, nil);
	SetSurfaceOfPed(b, nil);
	stateA.Restore();
	stateB.Restore();
	RestRammed(b, statusB);
	a->SetMoveSpeed(aSpeed);
	return pushed;
}

struct GunShot
{
	CEntity *shooter, *victim;
	CVector *source, *target;
	CColPoint *point;
	CVector2D ahead;
};

// The function may take all that belongs to the shot in one struct: then this file stays as it is.
template<class Gun> static auto
HitBy(Gun &gun, const GunShot &s, int) -> decltype(gun.DoBulletImpact(s.shooter, s.victim, s.source, s.target, s.point, s.ahead))
{
	return gun.DoBulletImpact(s.shooter, s.victim, s.source, s.target, s.point, s.ahead);
}

template<class Gun> static auto
HitBy(Gun &gun, const GunShot &s, long) -> decltype(gun.DoBulletImpact(s.victim, { s.shooter, s.source, s.target, s.point, s.ahead }))
{
	return gun.DoBulletImpact(s.victim, { s.shooter, s.source, s.target, s.point, s.ahead });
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
	SetTarmacPoint(point, there + CVector(0.0f, 0.0f, 0.3f), CVector(0.0f, 0.0f, 1.0f));
	point.pieceB = turn % 7;
	CVector2D ahead(there.x - source.x, there.y - source.y);
	ahead.Normalise();
	bool lies = turn % 8 == 7;
	if(lies)
		ped->SetFall(5000, ANIM_STD_HIGHIMPACT_FRONT, true);
	HitBy(gun, { player, ped, &source, &there, &point, ahead }, 0);
	gRamHash.F(ped->m_fHealth);
	gRamHash.I32(ped->m_nPedState);
	gRamHash.I32(ped->bIsStanding);
	gRamHash.F(ped->m_vecMoveSpeed.x);
	gRamHash.F(ped->m_vecMoveSpeed.z);
	return true;
}

static CVector
PlaceOnTheRoad(CVehicle *car, int32 turn)
{
	if(turn & 1)
		return car->GetPosition() + car->GetForward()*3.0f;
	CVector away = car->GetForward()*(turn & 2 ? 2.2f : -2.2f) + car->GetRight()*(turn & 4 ? 1.4f : -1.4f);
	return car->GetPosition() + away;
}

static void
RunPedOver(CPed *ped, CVehicle *car, CPlayerPed *player, int32 turn)
{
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
}

static bool
RunOneOver(int32 turn, CPlayerPed *player)
{
	CVehicle *car = FindRamCar(0, player);
	if(car == nil)
		return false;
	CPed *ped = AddPedAt(PlaceOnTheRoad(car, turn));
	if(ped == nil)
		return false;
	WatchPed(ped);
	((CAutomobile*)car)->Fix();
	car->m_fHealth = 1000.0f;
	if(turn % 3 == 0)
		ped->m_nPedType = PEDTYPE_GANG1;
	RunPedOver(ped, car, player, turn);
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

static bool
RamInSomeWay(int32 kind, int32 no, CPlayerPed *player)
{
	switch(kind){
	case 4: return ShootWithHeavyGun(no, player);
	case 5: return RunOneOver(no, player);
	default: return RamInto(no*4 + kind, player);
	}
}

void
UpdateRams(void)
{
	enum { RAM_FRAMES = 4, NUM_KINDS = 6 };
	int32 frame = ViewFrame();
	CPlayerPed *player = PlayerOnFoot();
	if(!IsTurnOfView(frame, RAM_FRAMES) || player == nil)
		return;
	int32 turn = frame / RAM_FRAMES, no = turn / NUM_KINDS;
	bool ok = RamInSomeWay(turn % NUM_KINDS, no, player);
	if(gTrace)
		fprintf(gTrace, "# ram %d %d at frame %d: %s\n", turn % NUM_KINDS, no, gFrame, ok ? "ok" : "no");
}

static int32
CountSprays(void)
{
	int32 sprays = 0;
	for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
		sprays += spray->m_Type == POBJECT_FIRE_HYDRANT;
	return sprays;
}

static void
EndSpraysSoon(void)
{
	for(CParticleObject *spray = CParticleObject::pCloseListHead; spray; spray = spray->m_pNext)
		if(spray->m_Type == POBJECT_FIRE_HYDRANT)
			spray->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + 200;
}

static void
HitHydrant(CPhysical *car, CObject *object, int32 no)
{
	CColPoint point;
	SetTarmacPoint(point, car->GetPosition(), CVector(1.0f, 0.0f, 0.0f));
	car->SetMoveSpeed(-0.2f, 0.0f, 0.0f);
	car->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	float impulseA = -1.0f, impulseB = -1.0f;
	gWordsHash.I32(car->ApplyCollision(object, point, impulseA, impulseB));
	gWordsHash.F(impulseA);
	gWordsHash.I32(object->GetIsStatic());
	gWordsHash.I32(object->bHasBeenDamaged);
	int32 sprays = CountSprays();
	gWordsHash.I32(sprays);
	if(gTrace)
		fprintf(gTrace, "# hydrant hit %d at frame %d: %d spray\n", no, gFrame, sprays);
	if(object->m_movingListNode)
		object->RemoveFromMovingList();
	object->SetIsStatic(true);
	object->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	object->SetTurnSpeed(0.0f, 0.0f, 0.0f);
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
	for(int32 i = 1; i <= 2; i++)
		HitHydrant(car, object, i);
	EndSpraysSoon();
	car->SetMoveSpeed(speed);
	car->m_vecTurnSpeed = turnSpeed;
	car->m_vecMoveFriction = friction;
	car->m_vecTurnFriction = turnFriction;
	return true;
}

} // namespace harness

#endif
