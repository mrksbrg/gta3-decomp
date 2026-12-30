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
	static_cast<C&>(ThePaths).FindNodeClosestToCoors(a.pos, a.type, a.limit, { false, false }))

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

}

#endif
