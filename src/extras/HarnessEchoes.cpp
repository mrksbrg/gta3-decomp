#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "eax-util.h"

bool CheckEAX3LP(LPEAXLISTENERPROPERTIES lpEAX3LP);

namespace harness {

// "echoes": in every frame some pairs of rooms for the sound card are checked and mixed, as if a card with EAX were in
// the machine. The values are the least, the most, something between, or a little beyond. Not a part of the game itself:
// only the answers go into the player's hash.
bool gEchoes;
enum { ECHO_PAIRS = 40 };

struct tEchoField
{
	int32 offset;
	bool isFloat;
	float least, most;
};
static const tEchoField aEchoFields[] = {
	{ offsetof(EAXLISTENERPROPERTIES, ulEnvironment), false, (float)EAXLISTENER_MINENVIRONMENT, (float)EAXLISTENER_MAXENVIRONMENT },
	{ offsetof(EAXLISTENERPROPERTIES, flEnvironmentSize), true, (float)EAXLISTENER_MINENVIRONMENTSIZE, (float)EAXLISTENER_MAXENVIRONMENTSIZE },
	{ offsetof(EAXLISTENERPROPERTIES, flEnvironmentDiffusion), true, (float)EAXLISTENER_MINENVIRONMENTDIFFUSION, (float)EAXLISTENER_MAXENVIRONMENTDIFFUSION },
	{ offsetof(EAXLISTENERPROPERTIES, lRoom), false, (float)EAXLISTENER_MINROOM, (float)EAXLISTENER_MAXROOM },
	{ offsetof(EAXLISTENERPROPERTIES, lRoomHF), false, (float)EAXLISTENER_MINROOMHF, (float)EAXLISTENER_MAXROOMHF },
	{ offsetof(EAXLISTENERPROPERTIES, lRoomLF), false, (float)EAXLISTENER_MINROOMLF, (float)EAXLISTENER_MAXROOMLF },
	{ offsetof(EAXLISTENERPROPERTIES, flDecayTime), true, (float)EAXLISTENER_MINDECAYTIME, (float)EAXLISTENER_MAXDECAYTIME },
	{ offsetof(EAXLISTENERPROPERTIES, flDecayHFRatio), true, (float)EAXLISTENER_MINDECAYHFRATIO, (float)EAXLISTENER_MAXDECAYHFRATIO },
	{ offsetof(EAXLISTENERPROPERTIES, flDecayLFRatio), true, (float)EAXLISTENER_MINDECAYLFRATIO, (float)EAXLISTENER_MAXDECAYLFRATIO },
	{ offsetof(EAXLISTENERPROPERTIES, lReflections), false, (float)EAXLISTENER_MINREFLECTIONS, (float)EAXLISTENER_MAXREFLECTIONS },
	{ offsetof(EAXLISTENERPROPERTIES, flReflectionsDelay), true, (float)EAXLISTENER_MINREFLECTIONSDELAY, (float)EAXLISTENER_MAXREFLECTIONSDELAY },
	{ offsetof(EAXLISTENERPROPERTIES, lReverb), false, (float)EAXLISTENER_MINREVERB, (float)EAXLISTENER_MAXREVERB },
	{ offsetof(EAXLISTENERPROPERTIES, flReverbDelay), true, (float)EAXLISTENER_MINREVERBDELAY, (float)EAXLISTENER_MAXREVERBDELAY },
	{ offsetof(EAXLISTENERPROPERTIES, flEchoTime), true, (float)EAXLISTENER_MINECHOTIME, (float)EAXLISTENER_MAXECHOTIME },
	{ offsetof(EAXLISTENERPROPERTIES, flEchoDepth), true, (float)EAXLISTENER_MINECHODEPTH, (float)EAXLISTENER_MAXECHODEPTH },
	{ offsetof(EAXLISTENERPROPERTIES, flModulationTime), true, (float)EAXLISTENER_MINMODULATIONTIME, (float)EAXLISTENER_MAXMODULATIONTIME },
	{ offsetof(EAXLISTENERPROPERTIES, flModulationDepth), true, (float)EAXLISTENER_MINMODULATIONDEPTH, (float)EAXLISTENER_MAXMODULATIONDEPTH },
	{ offsetof(EAXLISTENERPROPERTIES, flAirAbsorptionHF), true, (float)EAXLISTENER_MINAIRABSORPTIONHF, (float)EAXLISTENER_MAXAIRABSORPTIONHF },
	{ offsetof(EAXLISTENERPROPERTIES, flHFReference), true, (float)EAXLISTENER_MINHFREFERENCE, (float)EAXLISTENER_MAXHFREFERENCE },
	{ offsetof(EAXLISTENERPROPERTIES, flLFReference), true, (float)EAXLISTENER_MINLFREFERENCE, (float)EAXLISTENER_MAXLFREFERENCE },
	{ offsetof(EAXLISTENERPROPERTIES, flRoomRolloffFactor), true, (float)EAXLISTENER_MINROOMROLLOFFFACTOR, (float)EAXLISTENER_MAXROOMROLLOFFFACTOR },
};

static void
SetEchoField(EAXLISTENERPROPERTIES &room, const tEchoField &field, bool beyond)
{
	float range = field.most - field.least, value;
	switch(GenRange(0, 3)){
	case 0: value = field.least; break;
	case 1: value = field.most; break;
	default: value = field.least + range * GenRange(1, 99) / 100.0f; break;
	}
	if(beyond)
		value = GenRange(0, 1) ? field.most + Max(1.0f, range / 50.0f) : field.least - Max(1.0f, range / 50.0f);
	uint8 *at = (uint8*)&room + field.offset;
	if(field.isFloat)
		*(float*)at = value;
	else
		*(long*)at = (long)value;
}

static void
SetEchoRoom(EAXLISTENERPROPERTIES &room, int32 beyond)
{
	memset(&room, 0, sizeof(room));
	for(int32 i = 0; i < ARRAY_SIZE(aEchoFields); i++)
		SetEchoField(room, aEchoFields[i], i == beyond);
	EAXVECTOR *pans[] = { &room.vReflectionsPan, &room.vReverbPan };
	for(int32 i = 0; i < ARRAY_SIZE(pans); i++){
		pans[i]->x = GenRange(-8, 8) / 8.0f;
		pans[i]->y = GenRange(-8, 8) / 8.0f;
		pans[i]->z = GenRange(-8, 8) / 8.0f;
	}
	room.ulFlags = GenRange(0, 63);
}

// some values of the two rooms are the same
static void
ShareEchoFields(const EAXLISTENERPROPERTIES &from, EAXLISTENERPROPERTIES &to)
{
	for(int32 i = 0; i < ARRAY_SIZE(aEchoFields); i++)
		if(GenRange(0, 3) == 0)
			memcpy((uint8*)&to + aEchoFields[i].offset, (const uint8*)&from + aEchoFields[i].offset, 4);
	if(GenRange(0, 3) == 0)
		to.vReflectionsPan.x = from.vReflectionsPan.x;
	if(GenRange(0, 3) == 0)
		to.vReverbPan = from.vReverbPan;
}

void
MixEchoes(void)
{
	Hasher hs;
	for(int32 n = 0; n < ECHO_PAIRS; n++){
		EAXLISTENERPROPERTIES a, b, mixed;
		memset(&mixed, 0, sizeof(mixed));
		SetEchoRoom(a, GenRange(0, 3 * ARRAY_SIZE(aEchoFields)));
		SetEchoRoom(b, GenRange(0, 3 * ARRAY_SIZE(aEchoFields)));
		ShareEchoFields(a, b);
		hs.U32(CheckEAX3LP(&a));
		hs.U32(EAX3ListenerInterpolate(&a, &b, GenRange(-1, 9) / 8.0f, &mixed, GenRange(0, 2) == 0));
		for(int32 i = 0; i < (int32)(sizeof(mixed) / sizeof(uint32)); i++)
			hs.U32(((const uint32*)&mixed)[i]);
	}
	gAnswers = hs.h;
}

} // namespace harness

#endif
