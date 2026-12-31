#pragma once

// Calls of functions of the game that may take many arguments one by one, or most of them in one or two structs: the
// driver calls them in the form that the game has, so it stays as it is when a step packs them. Such a step has to
// take just the form that stands here. The old form goes first: 0 is an int.

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "Glass.h"

namespace harness {

#define BOTH_FORMS(name, asBefore, ...) \
	template<class C, class Args> static auto name(const Args &a, int) -> decltype(asBefore) { return asBefore; } \
	template<class C, class Args> static auto name(const Args &a, long) -> decltype(__VA_ARGS__) { return __VA_ARGS__; }

struct SphereTest
{
	CVector centre;
	float radius;
	CEntity *ignored;
	bool buildings, vehicles, peds, objects, dummies, ignoreSome;
};
BOTH_FORMS(TouchesSphere, C::TestSphereAgainstWorld(a.centre, a.radius, a.ignored, a.buildings, a.vehicles, a.peds, a.objects, a.dummies, a.ignoreSome),
	C::TestSphereAgainstWorld(a.centre, a.radius, a.ignored, { a.buildings, a.vehicles, a.peds, a.objects, a.dummies, a.ignoreSome }))

struct SightTest
{
	CVector from, to;
	bool buildings, vehicles, peds, objects, dummies, ignoreSeeThrough, ignoreSome;
};
BOTH_FORMS(SeesAlong, C::GetIsLineOfSightClear(a.from, a.to, a.buildings, a.vehicles, a.peds, a.objects, a.dummies, a.ignoreSeeThrough, a.ignoreSome),
	C::GetIsLineOfSightClear(a.from, a.to, { a.buildings, a.vehicles, a.peds, a.objects, a.dummies, a.ignoreSeeThrough, a.ignoreSome }))

struct NewPanes
{
	uint32 type;
	CVector pos, up, right, speed, point;
	float moveSpeed;
	bool cracked, explosion;
};
BOTH_FORMS(BreakIntoPanes, C::GeneratePanesForWindow(a.type, a.pos, a.up, a.right, a.speed, a.point, a.moveSpeed, a.cracked, a.explosion),
	C::GeneratePanesForWindow(a.type, { a.pos, a.up, a.right }, { a.speed, a.point, a.moveSpeed, a.cracked, a.explosion }))

struct NewExplosion
{
	CEntity *exploding, *culprit;
	eExplosionType type;
	CVector pos;
};
BOTH_FORMS(Explode, C::AddExplosion(a.exploding, a.culprit, a.type, a.pos, 0), C::AddExplosion({ a.exploding, a.culprit }, a.type, a.pos, 0))

struct NodeSearch
{
	CVector pos;
	uint8 type;
	float limit;
};
BOTH_FORMS(FindNode, static_cast<C&>(ThePaths).FindNodeClosestToCoors(a.pos, a.type, a.limit, false, false),
	static_cast<C&>(ThePaths).FindNodeClosestToCoors(a.pos, { a.type, a.limit }, false, false))

inline int32
FindNodeNear(const CVector &pos, uint8 type, float limit)
{
	return FindNode<CPathFind>(NodeSearch{ pos, type, limit }, 0);
}

struct NumberedMessage
{
	wchar *key;
	uint32 time;
	uint16 flag;
	int32 n[3]; // the other three are -1
};
#define MESSAGE_FORMS(name, function) BOTH_FORMS(name, C::function(a.key, a.time, a.flag, a.n[0], a.n[1], a.n[2], -1, -1, -1), \
	C::function(a.key, a.time, a.flag, { a.n[0], a.n[1], a.n[2], -1, -1, -1 }))
MESSAGE_FORMS(Say, AddMessageWithNumber)
MESSAGE_FORMS(SaySoon, AddMessageSoonWithNumber)
MESSAGE_FORMS(SayAtOnce, AddMessageJumpQWithNumber)
MESSAGE_FORMS(SayBig, AddBigMessageWithNumber)
MESSAGE_FORMS(SayBigLater, AddBigMessageWithNumberQ)

struct NumberedPage
{
	wchar *text;
	int32 n[2]; // the other four are -1
	uint16 speed, priority, a11;
};
BOTH_FORMS(PageNumbers, static_cast<C&>(CUserDisplay::Pager).AddMessageWithNumber(a.text, a.n[0], a.n[1], -1, -1, -1, -1, a.speed, a.priority, a.a11),
	static_cast<C&>(CUserDisplay::Pager).AddMessageWithNumber(a.text, { a.n[0], a.n[1], -1, -1, -1, -1 }, { a.speed, a.priority, a.a11 }))

struct ToyCar
{
	CVector pos;
	float angle;
	uint16 model;
};
BOTH_FORMS(GiveToyCar, C::GivePlayerRemoteControlledCar(a.pos.x, a.pos.y, a.pos.z, a.angle, a.model),
	C::GivePlayerRemoteControlledCar({ a.pos.x, a.pos.y, a.pos.z }, a.angle, a.model))

struct FarShake
{
	CPad *pad;
	int16 time;
	uint8 strength;
	CVector from;
};
BOTH_FORMS(ShakeFrom, static_cast<C*>(a.pad)->StartShake_Distance(a.time, a.strength, a.from.x, a.from.y, a.from.z),
	static_cast<C*>(a.pad)->StartShake_Distance(a.time, a.strength, { a.from.x, a.from.y, a.from.z }))

struct NewCarGenerator
{
	CVector pos;
	float angle;
	int32 model;
	int16 colour1, colour2;
	uint8 force, alarm, lock;
	uint16 minDelay, maxDelay;
};
BOTH_FORMS(AddCarGenerator, C::CreateCarGenerator(a.pos.x, a.pos.y, a.pos.z, a.angle, a.model, a.colour1, a.colour2, a.force, a.alarm, a.lock, a.minDelay, a.maxDelay),
	C::CreateCarGenerator({ a.pos.x, a.pos.y, a.pos.z, a.angle }, { a.model, a.colour1, a.colour2, a.force, a.alarm, a.lock, a.minDelay, a.maxDelay }))

struct CraneAtWork
{
	float left, right, bottom, top;
	CVector dropOff;
	float heading;
	bool crusher, military;
	float x, y;
};
BOTH_FORMS(StartCrane, C::ActivateCrane(a.left, a.right, a.bottom, a.top, a.dropOff.x, a.dropOff.y, a.dropOff.z, a.heading, a.crusher, a.military, a.x, a.y),
	C::ActivateCrane({ a.left, a.right, a.bottom, a.top }, { a.dropOff.x, a.dropOff.y, a.dropOff.z, a.heading }, { a.crusher, a.military }, { a.x, a.y }))

struct PhoneCall
{
	int phone;
	wchar *text[2]; // the other four are nil
};
#define PHONE_FORMS(name, function) BOTH_FORMS(name, static_cast<C&>(gPhoneInfo).function(a.phone, a.text[0], a.text[1], nil, nil, nil, nil), \
	static_cast<C&>(gPhoneInfo).function(a.phone, { a.text[0], a.text[1], nil, nil, nil, nil }))
PHONE_FORMS(RingOnce, SetPhoneMessage_JustOnce)
PHONE_FORMS(RingAgain, SetPhoneMessage_Repeatedly)

struct NewFrenzy
{
	eWeaponType weapon;
	int32 time;
	uint16 kills;
	int32 model[4];
	wchar *text;
	bool standardSound, headShot;
};
BOTH_FORMS(StartFrenzy, C::StartFrenzy(a.weapon, a.time, a.kills, a.model[0], a.text, a.model[1], a.model[2], a.model[3], a.standardSound, a.headShot),
	C::StartFrenzy({ a.weapon, a.time, a.kills }, { a.model[0], a.model[1], a.model[2], a.model[3] }, a.text, { a.standardSound, a.headShot }))

struct FoundList
{
	int16 *num;
	int16 max;
	CEntity **list;
};
struct FindKinds
{
	bool buildings, vehicles, peds, objects, dummies;
};
struct RangeSearch
{
	CVector centre;
	float radius;
	bool ignoreZ;
	FoundList found;
	FindKinds kinds;
};
#define FIVE_KINDS a.kinds.buildings, a.kinds.vehicles, a.kinds.peds, a.kinds.objects, a.kinds.dummies
#define FOUND a.found.num, a.found.max, a.found.list
#define RANGE_FORMS(name, function) BOTH_FORMS(name, C::function(a.centre, a.radius, a.ignoreZ, FOUND, FIVE_KINDS), \
	C::function(a.centre, { a.radius, a.ignoreZ, FOUND }, { FIVE_KINDS }))
RANGE_FORMS(FindInRange, FindObjectsInRange)
RANGE_FORMS(FindColliding, FindObjectsKindaColliding)

struct CubeSearch
{
	CVector from, to;
	FoundList found;
	FindKinds kinds;
};
BOTH_FORMS(ThingsInCube, C::FindObjectsIntersectingCube(a.from, a.to, FOUND, FIVE_KINDS), C::FindObjectsIntersectingCube(a.from, a.to, { FOUND }, { FIVE_KINDS }))
BOTH_FORMS(MissionInCube, C::FindMissionEntitiesIntersectingCube(a.from, a.to, FOUND, a.kinds.vehicles, a.kinds.peds, a.kinds.objects),
	C::FindMissionEntitiesIntersectingCube(a.from, a.to, { FOUND }, { a.kinds.vehicles, a.kinds.peds, a.kinds.objects }))
#undef FOUND
#undef FIVE_KINDS

struct GroundTest
{
	CVector from;
	float z;
	CColPoint &point;
	CEntity *&entity;
};
BOTH_FORMS(MeetsBuilding, C::ProcessVerticalLine(a.from, a.z, a.point, a.entity, true, false, false, false, false, false, nil),
	C::ProcessVerticalLine(a.from, a.z, a.point, a.entity, { true, false, false, false, false, false }, nil))

struct Wound
{
	CPed *ped;
	CEntity *by;
	eWeaponType method;
	float damage;
	ePedPieceTypes piece;
	uint8 direction;
};
BOTH_FORMS(HurtPed, static_cast<C*>(a.ped)->InflictDamage(a.by, a.method, a.damage, a.piece, a.direction),
	static_cast<C*>(a.ped)->InflictDamage(a.by, a.method, a.damage, { a.piece, a.direction }))

struct Errand
{
	CPed *ped;
	eEventType event;
	CVector2D pos;
	float distance;
	uint16 time;
	float angle;
};
BOTH_FORMS(SendToLook, static_cast<C*>(a.ped)->SetInvestigateEvent(a.event, a.pos, a.distance, a.time, a.angle),
	static_cast<C*>(a.ped)->SetInvestigateEvent(a.event, a.pos, { a.distance, a.time }, a.angle))

struct WindowHit
{
	CEntity *window;
	float amount;
	CVector speed, point;
};
BOTH_FORMS(HitWindow, C::WindowRespondsToCollision(a.window, a.amount, a.speed, a.point, false),
	C::WindowRespondsToCollision(a.window, { a.amount, a.speed, a.point, false }))

}

#endif
