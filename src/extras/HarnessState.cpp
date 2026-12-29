#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// <trace>.state.csv (-harness-state): what no column of the trace holds. One hash for each kind of thing
// and frame, so that a difference names its kind. Only entries in use, and never a pointer: a pointer
// counts as the pool and the slot it points to. What is left out, and why, stands in
// tools/replay_harness/README.md. -harness-state=FROM:TO also writes, for these frames, every field by
// its name to <trace>.fields.txt.
FILE *gState, *gFields;

// Reads what is private in the game's classes without a change to them: access is not checked where a
// template is instantiated explicitly.
template<class Tag, class T, T member> struct Opened { friend T Open(Tag) { return member; } };
#define OPEN(tag, type, member) \
	struct tag { friend type Open(tag); }; \
	template struct Opened<tag, type, member>;

typedef CPlayerPed *PedEntries;		OPEN(PedPoolBase, PedEntries CPedPool::*, &CPedPool::m_entries)
typedef CAutomobile *VehicleEntries;	OPEN(VehiclePoolBase, VehicleEntries CVehiclePool::*, &CVehiclePool::m_entries)
typedef CCutsceneHead *ObjectEntries;	OPEN(ObjectPoolBase, ObjectEntries CObjectPool::*, &CObjectPool::m_entries)
typedef CBuilding *BuildingEntries;	OPEN(BuildingPoolBase, BuildingEntries CBuildingPool::*, &CBuildingPool::m_entries)
typedef CTreadable *TreadableEntries;	OPEN(TreadablePoolBase, TreadableEntries CTreadablePool::*, &CTreadablePool::m_entries)
typedef CDummyPed *DummyEntries;	OPEN(DummyPoolBase, DummyEntries CDummyPool::*, &CDummyPool::m_entries)

typedef CSkidmark (*SkidmarkArray)[NUMSKIDMARKS];	OPEN(SkidmarksOf, SkidmarkArray, &CSkidmarks::aSkidmarks)
typedef COneSheet (*SheetArray)[NUM_RUBBISH_SHEETS];	OPEN(SheetsOf, SheetArray, &CRubbish::aSheets)
OPEN(RubbishInvisible, bool*, &CRubbish::bRubbishInvisible)
OPEN(RubbishVisibility, int*, &CRubbish::RubbishVisibility)
typedef CFallingGlassPane (*PaneArray)[NUM_GLASSPANES];	OPEN(PanesOf, PaneArray, &CGlass::aGlassPanes)
typedef CRegisteredCorona (*CoronaArray)[NUMCORONAS];	OPEN(CoronasOf, CoronaArray, &CCoronas::aCoronas)
typedef CRegisteredMotionBlurStreak (*StreakArray)[NUMMBLURSTREAKS];	OPEN(StreaksOf, StreakArray, &CMotionBlurStreaks::aStreaks)
typedef CBrightLight (*BrightLightArray)[NUMBRIGHTLIGHTS];	OPEN(BrightLightsOf, BrightLightArray, &CBrightLights::aBrightLights)
typedef CShinyText (*ShinyTextArray)[NUMSHINYTEXTS];	OPEN(ShinyTextsOf, ShinyTextArray, &CShinyTexts::aShinyTexts)
typedef CAntenna (*AntennaArray)[NUMANTENNAS];		OPEN(AntennasOf, AntennaArray, &CAntennas::aAntennas)
typedef int32 (*CollectedArray)[NUMCOLLECTEDPICKUPS];	OPEN(CollectedOf, CollectedArray, &CPickups::aPickUpsCollected)
OPEN(CollectedIndex, int16*, &CPickups::CollectedPickUpIndex)
typedef CPacManPickup (*PacManArray)[NUMPACMANPICKUPS];	OPEN(PacMansOf, PacManArray, &CPacManPickups::aPMPickUps)
OPEN(PillsEaten, int*, &CPacManPickups::PillsEatenInRace)
OPEN(PacManActive, bool*, &CPacManPickups::bPMActive)
typedef CAccident (CAccidentManager::*AccidentArray)[NUM_ACCIDENTS];	OPEN(AccidentsOf, AccidentArray, &CAccidentManager::m_aAccidents)
OPEN(FirstFreeEvent, int32*, &CEventList::ms_nFirstFreeSlotIndex)

OPEN(GenModel, int32 CCarGenerator::*, &CCarGenerator::m_nModelIndex)
OPEN(GenPos, CVector CCarGenerator::*, &CCarGenerator::m_vecPos)
OPEN(GenAngle, float CCarGenerator::*, &CCarGenerator::m_fAngle)
OPEN(GenColor1, int16 CCarGenerator::*, &CCarGenerator::m_nColor1)
OPEN(GenColor2, int16 CCarGenerator::*, &CCarGenerator::m_nColor2)
OPEN(GenForce, uint8 CCarGenerator::*, &CCarGenerator::m_bForceSpawn)
OPEN(GenAlarm, uint8 CCarGenerator::*, &CCarGenerator::m_nAlarm)
OPEN(GenDoorlock, uint8 CCarGenerator::*, &CCarGenerator::m_nDoorlock)
OPEN(GenMinDelay, int16 CCarGenerator::*, &CCarGenerator::m_nMinDelay)
OPEN(GenMaxDelay, int16 CCarGenerator::*, &CCarGenerator::m_nMaxDelay)
OPEN(GenTimer, uint32 CCarGenerator::*, &CCarGenerator::m_nTimer)
OPEN(GenHandle, int32 CCarGenerator::*, &CCarGenerator::m_nVehicleHandle)
OPEN(GenUses, uint16 CCarGenerator::*, &CCarGenerator::m_nUsesRemaining)
OPEN(GenBlocking, bool CCarGenerator::*, &CCarGenerator::m_bIsBlocking)

OPEN(BulletWeapon, eWeaponType CBulletInfo::*, &CBulletInfo::m_eWeaponType)
OPEN(BulletSource, CEntity *CBulletInfo::*, &CBulletInfo::m_pSource)
OPEN(BulletTimer, float CBulletInfo::*, &CBulletInfo::m_fTimer)
OPEN(BulletInUse, bool CBulletInfo::*, &CBulletInfo::m_bInUse)
OPEN(BulletPos, CVector CBulletInfo::*, &CBulletInfo::m_vecPosition)
OPEN(BulletSpeed, CVector CBulletInfo::*, &CBulletInfo::m_vecSpeed)
OPEN(BulletDamage, int16 CBulletInfo::*, &CBulletInfo::m_nDamage)

OPEN(BlastType, eExplosionType CExplosion::*, &CExplosion::m_ExplosionType)
OPEN(BlastPos, CVector CExplosion::*, &CExplosion::m_vecPosition)
OPEN(BlastRadius, float CExplosion::*, &CExplosion::m_fRadius)
OPEN(BlastPropagation, float CExplosion::*, &CExplosion::m_fPropagationRate)
OPEN(BlastCreator, CEntity *CExplosion::*, &CExplosion::m_pCreatorEntity)
OPEN(BlastVictim, CEntity *CExplosion::*, &CExplosion::m_pVictimEntity)
OPEN(BlastStop, float CExplosion::*, &CExplosion::m_fStopTime)
OPEN(BlastIteration, uint8 CExplosion::*, &CExplosion::m_nIteration)
OPEN(BlastCounter, uint8 CExplosion::*, &CExplosion::m_nActiveCounter)
OPEN(BlastStart, float CExplosion::*, &CExplosion::m_fStartTime)
OPEN(BlastExpire, uint32 CExplosion::*, &CExplosion::m_nParticlesExpireTime)
OPEN(BlastPower, float CExplosion::*, &CExplosion::m_fPower)
OPEN(BlastIsBoat, bool CExplosion::*, &CExplosion::m_bIsBoat)
OPEN(BlastZshift, float CExplosion::*, &CExplosion::m_fZshift)

OPEN(DarkelTimeLimit, int32*, &CDarkel::TimeLimit)
OPEN(DarkelPreviousTime, int32*, &CDarkel::PreviousTime)
OPEN(DarkelStart, int32*, &CDarkel::TimeOfFrenzyStart)
OPEN(DarkelWeapon, int32*, &CDarkel::WeaponType)
OPEN(DarkelAmmo, int32*, &CDarkel::AmmoInterruptedWeapon)
OPEN(DarkelKillsNeeded, int32*, &CDarkel::KillsNeeded)
OPEN(DarkelInterrupted, int8*, &CDarkel::InterruptedWeapon)
OPEN(DarkelStandard, bool*, &CDarkel::bStandardSoundAndMessages)
OPEN(DarkelHeadShot, bool*, &CDarkel::bNeedHeadShot)
OPEN(DarkelProper, bool*, &CDarkel::bProperKillFrenzy)
OPEN(DarkelStatus, uint16*, &CDarkel::Status)
typedef uint16 (*KillArray)[NUM_DEFAULT_MODELS];	OPEN(DarkelKills, KillArray, &CDarkel::RegisteredKills)
OPEN(DarkelModel, int32*, &CDarkel::ModelToKill)
OPEN(DarkelModel2, int32*, &CDarkel::ModelToKill2)
OPEN(DarkelModel3, int32*, &CDarkel::ModelToKill3)
OPEN(DarkelModel4, int32*, &CDarkel::ModelToKill4)
OPEN(DarkelMessage, wchar**, &CDarkel::pStartMessage)
typedef CGangInfo (*GangArray)[NUM_GANGS];		OPEN(GangsOf, GangArray, &CGangs::Gang)
typedef CZoneInfo (*ZoneInfos)[2*NUMZONES];		OPEN(ZoneInfosOf, ZoneInfos, &CTheZones::ZoneInfoArray)
OPEN(ZoneInfoCount, uint16*, &CTheZones::TotalNumberOfZoneInfos)
typedef CZone (*ZoneArray)[NUMZONES];			OPEN(ZonesOf, ZoneArray, &CTheZones::ZoneArray)
OPEN(ZoneCount, uint16*, &CTheZones::TotalNumberOfZones)
OPEN(PlayersZone, CZone**, &CTheZones::m_pPlayersZone)
OPEN(MoneyTime, uint32 CMoneyMessage::*, &CMoneyMessage::m_nTimeRegistered)
OPEN(MoneyPos, CVector CMoneyMessage::*, &CMoneyMessage::m_vecPosition)
typedef CMoneyMessage (*MoneyArray)[NUMMONEYMESSAGES];	OPEN(MoneyOf, MoneyArray, &CMoneyMessages::aMoneyMessages)

enum eStateKind
{
	STATE_SHADOWS, STATE_SKIDMARKS, STATE_PARTICLES, STATE_RUBBISH, STATE_GLASS, STATE_CORONAS, STATE_LIGHTS, STATE_MARKERS,
	STATE_PICKUPS, STATE_PROJECTILES, STATE_SHOTS, STATE_FIRES, STATE_EXPLOSIONS, STATE_EFFECTS,
	STATE_GARAGES, STATE_CRANES, STATE_CARGENS, STATE_PHONES, STATE_ROADS, STATE_DARKEL, STATE_STATS, STATE_ZONES, STATE_POPULATION,
	STATE_PEDS, STATE_POLICE, STATE_VEHICLES, STATE_OBJECTS, STATE_BUILDINGS, STATE_WEATHER, STATE_COLOURS, STATE_PLAYER,
	STATE_MESSAGES, STATE_CAMERA, STATE_BLIPS, STATE_EVENTS,
	STATE_STREAMING, STATE_SOUNDS, STATE_FADES,
	NUM_STATE_KINDS
};
extern const char *const gStateNames[NUM_STATE_KINDS] = {
	"shadows", "skidmarks", "particles", "rubbish", "glass", "coronas", "lights", "markers",
	"pickups", "projectiles", "shots", "fires", "explosions", "effects",
	"garages", "cranes", "cargens", "phones", "roads", "darkel", "stats", "zones", "population",
	"peds", "police", "vehicles", "objects", "buildings", "weather", "colours", "player",
	"messages", "camera", "blips", "events",
	"streaming", "sounds", "fades"
};

// The hash of one kind. Every value has a name, which only the fields file shows. Eight bytes are mixed at
// once: this reads some hundred kilobytes a frame, and Hasher takes them one by one.
struct StateHasher
{
	uint64 h;
	const char *kind;
	int32 slot;
	bool names;
	StateHasher(const char *k) : h(0xcbf29ce484222325ULL), kind(k), slot(-1) {
		names = gFields && gFrame >= gFieldsFrom && gFrame <= gFieldsTo;
	}
	void Mix(uint64 v) { h = (h ^ v) * 0x9E3779B97F4A7C15ULL; h ^= h >> 32; }
	void Bytes(const char *name, const void *p, size_t n) {
		const uint8 *b = (const uint8*)p;
		uint64 v = 0;
		for(; n >= 8; n -= 8, b += 8){
			memcpy(&v, b, 8);
			Mix(v);
			if(names)
				fprintf(gFields, "%d %s %d %s %016llx\n", gFrame, kind, slot, name, (unsigned long long)v);
		}
		if(n){
			v = 0;
			memcpy(&v, b, n);
			Mix(v);
			if(names)
				fprintf(gFields, "%d %s %d %s %llx\n", gFrame, kind, slot, name, (unsigned long long)v);
		}
	}
	template<class T> void Add(const char *name, T v) {
		static_assert(std::is_arithmetic<T>::value || std::is_enum<T>::value, "not a plain value");
		uint64 bits = 0;
		memcpy(&bits, &v, sizeof(T));
		Mix(bits);
		if(names){
			if(std::is_floating_point<T>::value)
				fprintf(gFields, "%d %s %d %s %.9g\n", gFrame, kind, slot, name, (double)v);
			else
				fprintf(gFields, "%d %s %d %s %lld\n", gFrame, kind, slot, name, (long long)v);
		}
	}
	void Add(const char *name, const CVector &v) { Add(name, v.x); Add(name, v.y); Add(name, v.z); }
	void Add(const char *name, const CVector2D &v) { Add(name, v.x); Add(name, v.y); }
	void Add(const char *name, const CRGBA &c) { Add(name, (uint32)(c.r | c.g << 8 | c.b << 16 | (uint32)c.a << 24)); }
	void Add(const char *name, const CMatrix &m) {
		Add(name, m.GetRight()); Add(name, m.GetForward()); Add(name, m.GetUp()); Add(name, m.GetPosition());
	}
	template<class T, size_t N> void Add(const char *name, T (&v)[N]) { for(size_t i = 0; i < N; i++) Add(name, v[i]); }
	void Slot(int32 i) { slot = i; Mix((uint32)i); }
	void Text(const char *name, const wchar *s) {
		uint32 sum = 0;
		if(s)
			for(int32 i = 0; i < 64 && s[i]; i++)
				sum = sum * 31 + s[i] + 1;
		Add(name, sum);
	}
	void Ref(const char *name, const void *p) { Add(name, SlotOf((uintptr)p, false)); }
	// The game makes numbers for lights, shadows, marks and crimes from the address of a thing, in 32 bits.
	void Id(const char *name, uint32 id) { Add(name, SlotOf(id, true)); }

	static bool InPool(uint64 &ref, uintptr p, bool only32, int32 number, const void *base, size_t size, size_t count) {
		uintptr offset = only32 ? (uint32)((uint32)p - (uint32)(uintptr)base) : p - (uintptr)base;
		if(base == nil || offset >= size * count)
			return false;
		ref = (uint64)number << 48 | (uint64)(offset / size) << 16 | offset % size;
		return true;
	}
	// The address is only compared, never read: it may be of something that is gone.
	static uint64 SlotOf(uintptr p, bool only32) {
		if(p == 0)
			return 0;
		uint64 ref;
#define IN_POOL(number, pool, opened) \
		InPool(ref, p, only32, number, pool->*Open(opened), pool->GetMaxEntrySize(), pool->GetSize())
		// The last 32 bits of an address can lie in two of these by chance, about once in a hundred plays. Then the one
		// whose thing begins closest before the number is meant, because the game adds only small numbers to an address.
		uint64 best = 0;
		bool found = false;
#define TRY(in) if((in) && (!found || (ref & 0xffff) < (best & 0xffff))){ best = ref; found = true; if(!only32) return best; }
		TRY(IN_POOL(1, CPools::GetPedPool(), PedPoolBase()))
		TRY(IN_POOL(2, CPools::GetVehiclePool(), VehiclePoolBase()))
		TRY(IN_POOL(3, CPools::GetObjectPool(), ObjectPoolBase()))
		TRY(IN_POOL(4, CPools::GetBuildingPool(), BuildingPoolBase()))
		TRY(IN_POOL(5, CPools::GetTreadablePool(), TreadablePoolBase()))
		TRY(IN_POOL(6, CPools::GetDummyPool(), DummyPoolBase()))
		TRY(InPool(ref, p, only32, 7, gFireManager.m_aFires, sizeof(CFire), NUM_FIRES))
		TRY(InPool(ref, p, only32, 8, ThePaths.m_pathNodes, sizeof(CPathNode), NUM_PATHNODES))
		if(found)
			return best;
#undef TRY
#undef IN_POOL
		return only32 && p < 0x10000 ? p : ~0ULL; // a number that is no address, or something else
	}
};

#define PUT(from, field) hs.Add(#field, from.field)
#define PUTP(from, field) hs.Add(#field, from->field)
#define PUTREF(from, field) hs.Ref(#field, from->field)
#define PUTS(owner, field) hs.Add(#field, owner::field)

static int32
ShadowTexture(const RwTexture *texture)
{
	const RwTexture *known[] = { gpShadowCarTex, gpShadowPedTex, gpShadowHeliTex, gpShadowExplosionTex, gpShadowHeadLightsTex,
		gpOutline1Tex, gpOutline2Tex, gpOutline3Tex, gpBloodPoolTex, gpReflectionTex, gpGoalMarkerTex, gpWalkDontTex,
		gpCrackedGlassTex, gpPostShadowTex, gpGoalTex };
	for(int32 i = 0; i < ARRAY_SIZE(known); i++)
		if(texture == known[i])
			return texture ? i : -1;
	return -2;
}

// Everything that a shadow, a light or a text has in common with those of the last frame that was drawn is
// still in the array, although the game has set the number of entries back to 0: so all entries count.
static void
StateOfShadows(StateHasher &hs)
{
	for(int32 i = 0; i < MAX_STOREDSHADOWS; i++){
		const CStoredShadow &s = CShadows::asShadowsStored[i];
		if(s.m_ShadowType == SHADOWTYPE_NONE)
			continue;
		hs.Slot(i);
		PUT(s, m_vecPos); PUT(s, m_vecFront); PUT(s, m_vecSide); PUT(s, m_fZDistance); PUT(s, m_fScale); PUT(s, m_nIntensity);
		PUT(s, m_ShadowType); PUT(s, m_nRed); PUT(s, m_nGreen); PUT(s, m_nBlue);
		hs.Add("bDrawOnWater", (uint8)s.m_nFlags.bDrawOnWater);
		hs.Add("m_pTexture", ShadowTexture(s.m_pTexture));
	}
	for(int32 i = 0; i < MAX_STATICSHADOWS; i++){
		const CStaticShadow &s = CShadows::aStaticShadows[i];
		if(s.m_nId == 0)
			continue;
		hs.Slot(100 + i);
		hs.Id("static.m_nId", s.m_nId);
		hs.Add("static.m_nTimeCreated", s.m_nTimeCreated); hs.Add("static.m_vecPosn", s.m_vecPosn);
		hs.Add("static.m_vecFront", s.m_vecFront); hs.Add("static.m_vecSide", s.m_vecSide);
		hs.Add("static.m_fZDistance", s.m_fZDistance); hs.Add("static.m_fScale", s.m_fScale);
		hs.Add("static.m_nType", s.m_nType); hs.Add("static.m_nIntensity", s.m_nIntensity);
		hs.Add("static.m_nRed", s.m_nRed); hs.Add("static.m_nGreen", s.m_nGreen); hs.Add("static.m_nBlue", s.m_nBlue);
		hs.Add("static.m_bJustCreated", s.m_bJustCreated); hs.Add("static.m_bRendered", s.m_bRendered);
		hs.Add("static.m_bTemp", s.m_bTemp);
		hs.Add("static.m_pTexture", ShadowTexture(s.m_pTexture));
	}
	for(int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++){
		const CPermanentShadow &s = CShadows::aPermanentShadows[i];
		if(s.m_nType == SHADOWTYPE_NONE)
			continue;
		hs.Slot(1000 + i);
		hs.Add("permanent.m_vecPos", s.m_vecPos); hs.Add("permanent.m_vecFront", s.m_vecFront);
		hs.Add("permanent.m_vecSide", s.m_vecSide); hs.Add("permanent.m_fZDistance", s.m_fZDistance);
		hs.Add("permanent.m_fScale", s.m_fScale); hs.Add("permanent.m_nIntensity", s.m_nIntensity);
		hs.Add("permanent.m_nType", s.m_nType); hs.Add("permanent.m_nRed", s.m_nRed);
		hs.Add("permanent.m_nGreen", s.m_nGreen); hs.Add("permanent.m_nBlue", s.m_nBlue);
		hs.Add("permanent.m_nTimeCreated", s.m_nTimeCreated); hs.Add("permanent.m_nLifeTime", s.m_nLifeTime);
		hs.Add("permanent.m_pTexture", ShadowTexture(s.m_pTexture));
	}
}

static void
StateOfSkidmarks(StateHasher &hs)
{
	for(int32 i = 0; i < NUMSKIDMARKS; i++){
		const CSkidmark &s = (*Open(SkidmarksOf()))[i];
		if(s.m_state == 0)
			continue;
		hs.Slot(i);
		hs.Id("m_id", (uint32)s.m_id);
		PUT(s, m_state); PUT(s, m_wasUpdated); PUT(s, m_isBloody); PUT(s, m_isMuddy); PUT(s, m_last); PUT(s, m_lastUpdate);
		if(s.m_state == 2){
			PUT(s, m_fadeStart);
			PUT(s, m_fadeEnd);
		}
		for(int32 j = 0; j <= s.m_last && j < SKIDMARK_LENGTH; j++){
			hs.Add("m_pos", s.m_pos[j]);
			if(j > 0)
				hs.Add("m_side", s.m_side[j]);
		}
	}
}

static void
StateOfParticles(StateHasher &hs)
{
	for(int32 i = 0; i < MAX_PARTICLES; i++)
		for(const CParticle *p = mod_ParticleSystemManager.m_aParticles[i].m_pParticles; p; p = p->m_pNext){
			hs.Slot(i);
			PUTP(p, m_vecPosition); PUTP(p, m_vecVelocity); PUTP(p, m_nTimeWhenWillBeDestroyed);
			PUTP(p, m_nTimeWhenColorWillBeChanged); PUTP(p, m_fZGround); PUTP(p, m_vecParticleMovementOffset);
			PUTP(p, m_nCurrentZRotation); PUTP(p, m_nZRotationTimer); PUTP(p, m_fCurrentZRadius); PUTP(p, m_nZRadiusTimer);
			PUTP(p, m_fSize); PUTP(p, m_fExpansionRate); PUTP(p, m_nFadeToBlackTimer); PUTP(p, m_nFadeAlphaTimer);
			PUTP(p, m_nColorIntensity); PUTP(p, m_nAlpha); PUTP(p, m_nCurrentFrame); PUTP(p, m_nAnimationSpeedTimer);
			PUTP(p, m_nRotationStep); PUTP(p, m_nRotation);
			hs.Bytes("m_Color", &p->m_Color, 4);
		}
}

static void
StateOfRubbish(StateHasher &hs)
{
	hs.Add("bRubbishInvisible", *Open(RubbishInvisible()));
	hs.Add("RubbishVisibility", *Open(RubbishVisibility()));
	for(int32 i = 0; i < NUM_RUBBISH_SHEETS; i++){
		const COneSheet &s = (*Open(SheetsOf()))[i];
		if(s.m_state == 0)
			continue;
		hs.Slot(i);
		PUT(s, m_state); PUT(s, m_basePos); PUT(s, m_angle); PUT(s, m_isVisible);
		if(s.m_state == 2){
			PUT(s, m_animatedPos); PUT(s, m_targetZ); PUT(s, m_animationType); PUT(s, m_moveStart); PUT(s, m_moveDuration);
			PUT(s, m_animHeight); PUT(s, m_xDist); PUT(s, m_yDist); PUT(s, m_targetIsVisible);
		}
	}
}

static void
StateOfGlass(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_GLASSPANES; i++){
		const CFallingGlassPane &g = (*Open(PanesOf()))[i];
		if(!g.m_bActive)
			continue;
		hs.Slot(i);
		hs.Add("matrix", (const CMatrix&)g);
		PUT(g, m_vecMoveSpeed); PUT(g, m_vecTurn); PUT(g, m_nTimer); PUT(g, m_fGroundZ); PUT(g, m_fStep); PUT(g, m_nTriIndex);
		PUT(g, m_bShattered);
	}
}

static void
StateOfCoronas(StateHasher &hs)
{
	PUTS(CCoronas, LightsMult); PUTS(CCoronas, SunScreenX); PUTS(CCoronas, SunScreenY); PUTS(CCoronas, bSmallMoon);
	PUTS(CCoronas, SunBlockedByClouds); PUTS(CCoronas, bChangeBrightnessImmediately);
	for(int32 i = 0; i < NUMCORONAS; i++){
		const CRegisteredCorona &c = (*Open(CoronasOf()))[i];
		if(c.id == 0)
			continue;
		hs.Slot(i);
		hs.Id("id", c.id);
		int32 texture = -1;
		for(int32 t = 0; t < 9; t++)
			if(c.texture == gpCoronaTexture[t])
				texture = t;
		hs.Add("texture", texture);
		PUT(c, lastLOScheck); PUT(c, red); PUT(c, green); PUT(c, blue); PUT(c, alpha); PUT(c, fadeAlpha); PUT(c, coors); PUT(c, size);
		PUT(c, someAngle); PUT(c, registeredThisFrame); PUT(c, drawDist); PUT(c, flareType); PUT(c, reflection);
		PUT(c, renderReflection); PUT(c, heightAboveRoad);
		hs.Add("flags", (uint32)(c.LOScheck | c.offScreen << 1 | c.firstUpdate << 2 | c.drawStreak << 3 | c.sightClear << 4));
		for(int32 j = 0; j < 6; j++)
			if(c.hasValue[j]){
				hs.Add("prevX", c.prevX[j]); hs.Add("prevY", c.prevY[j]);
				hs.Add("prevRed", c.prevRed[j]); hs.Add("prevGreen", c.prevGreen[j]); hs.Add("prevBlue", c.prevBlue[j]);
			}
	}
}

static void
StateOfLights(StateHasher &hs)
{
	for(int32 i = 0; i < NUMPOINTLIGHTS; i++){
		const CRegisteredPointLight &l = CPointLights::aLights[i];
		hs.Slot(i);
		PUT(l, coors); PUT(l, dir); PUT(l, radius); PUT(l, red); PUT(l, green); PUT(l, blue); PUT(l, type); PUT(l, fogType);
		PUT(l, castExtraShadows);
	}
	for(int32 i = 0; i < NUMBRIGHTLIGHTS; i++){
		const CBrightLight &l = (*Open(BrightLightsOf()))[i];
		hs.Slot(100 + i);
		PUT(l, m_pos); PUT(l, m_up); PUT(l, m_side); PUT(l, m_front); PUT(l, m_camDist); PUT(l, m_type); PUT(l, m_red); PUT(l, m_green);
		PUT(l, m_blue);
	}
	for(int32 i = 0; i < NUMSHINYTEXTS; i++){
		const CShinyText &t = (*Open(ShinyTextsOf()))[i];
		hs.Slot(200 + i);
		PUT(t, m_verts); PUT(t, m_texCoords); PUT(t, m_camDist); PUT(t, m_type); PUT(t, m_red); PUT(t, m_green); PUT(t, m_blue);
	}
	for(int32 i = 0; i < NUMMBLURSTREAKS; i++){
		const CRegisteredMotionBlurStreak &s = (*Open(StreaksOf()))[i];
		if(s.m_id == 0)
			continue;
		hs.Slot(300 + i);
		hs.Id("m_id", (uint32)s.m_id);
		PUT(s, m_red); PUT(s, m_green); PUT(s, m_blue); PUT(s, m_isValid);
		for(int32 j = 0; j < 3; j++)
			if(s.m_isValid[j]){
				hs.Add("m_pos1", s.m_pos1[j]);
				hs.Add("m_pos2", s.m_pos2[j]);
			}
	}
	for(int32 i = 0; i < NUMANTENNAS; i++){
		const CAntenna &a = (*Open(AntennasOf()))[i];
		if(!a.active)
			continue;
		hs.Slot(400 + i);
		hs.Id("id", a.id);
		PUT(a, updatedLastFrame); PUT(a, segmentLength); PUT(a, pos); PUT(a, speed);
	}
}

static void
StateOfMarkers(StateHasher &hs)
{
	for(int32 i = 0; i < NUM3DMARKERS; i++){
		const C3dMarker &m = C3dMarkers::m_aMarkerArray[i];
		if(!m.m_bIsUsed)
			continue;
		hs.Slot(i);
		hs.Id("m_nIdentifier", m.m_nIdentifier);
		PUT(m, m_Matrix); PUT(m, m_nType); PUT(m, m_nPulsePeriod); PUT(m, m_nRotateRate); PUT(m, m_nStartTime); PUT(m, m_fPulseFraction);
		PUT(m, m_fStdSize); PUT(m, m_fSize); PUT(m, m_fBrightness); PUT(m, m_fCameraRange);
		hs.Bytes("m_Color", &m.m_Color, 4);
	}
	for(int32 i = 0; i < NUM_WATERCANNONS; i++){
		const CWaterCannon &w = CWaterCannons::aCannons[i];
		if(w.m_nId == 0)
			continue;
		hs.Slot(100 + i);
		hs.Id("cannon.m_nId", w.m_nId);
		PUT(w, m_nCur); PUT(w, m_nTimeCreated); PUT(w, m_abUsed);
		for(int32 j = 0; j < CWaterCannon::NUM_SEGMENTPOINTS; j++)
			if(w.m_abUsed[j]){
				hs.Add("m_avecPos", w.m_avecPos[j]);
				hs.Add("m_avecVelocity", w.m_avecVelocity[j]);
			}
	}
	for(int32 i = 0; i < NUMMONEYMESSAGES; i++){
		const CMoneyMessage &m = (*Open(MoneyOf()))[i];
		if(m.*Open(MoneyTime()) == 0)
			continue;
		hs.Slot(200 + i);
		hs.Add("money.m_nTimeRegistered", m.*Open(MoneyTime()));
		hs.Add("money.m_vecPosition", m.*Open(MoneyPos()));
	}
}

static void
StateOfPickups(StateHasher &hs)
{
	PUTS(CPickups, bPickUpcamActivated); PUTS(CPickups, StaticCamCoors); PUTS(CPickups, StaticCamStartTime);
	hs.Ref("pPlayerVehicle", CPickups::pPlayerVehicle);
	hs.Add("aPickUpsCollected", *Open(CollectedOf()));
	hs.Add("CollectedPickUpIndex", *Open(CollectedIndex()));
	for(int32 i = 0; i < NUMPICKUPS; i++){
		const CPickup &p = CPickups::aPickUps[i];
		if(p.m_eType == PICKUP_NONE)
			continue;
		hs.Slot(i);
		PUT(p, m_eType); PUT(p, m_bRemoved); PUT(p, m_nQuantity); PUT(p, m_nTimer); PUT(p, m_eModelIndex); PUT(p, m_nIndex); PUT(p, m_vecPos);
		hs.Ref("m_pObject", p.m_pObject);
	}
	hs.Add("PillsEatenInRace", *Open(PillsEaten()));
	hs.Add("bPMActive", *Open(PacManActive()));
	for(int32 i = 0; i < NUMPACMANPICKUPS; i++){
		const CPacManPickup &p = (*Open(PacMansOf()))[i];
		if(p.m_eType == 0)
			continue;
		hs.Slot(1000 + i);
		hs.Add("pacman.m_eType", p.m_eType); hs.Add("pacman.m_vecPosn", p.m_vecPosn);
		hs.Ref("pacman.m_pObject", p.m_pObject);
	}
}

static void
StateOfProjectiles(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_PROJECTILES; i++){
		const CProjectileInfo &p = gaProjectileInfo[i];
		if(!p.m_bInUse)
			continue;
		hs.Slot(i);
		PUT(p, m_eWeaponType); PUT(p, m_nExplosionTime); PUT(p, m_vecPos);
		hs.Ref("m_pSource", p.m_pSource);
		hs.Ref("ms_apProjectile", CProjectileInfo::ms_apProjectile[i]);
	}
}

static void
StateOfShots(StateHasher &hs)
{
	for(int32 i = 0; i < CBulletInfo::NUM_BULLETS; i++){
		const CBulletInfo &b = gaBulletInfo[i];
		if(!(b.*Open(BulletInUse())))
			continue;
		hs.Slot(i);
		hs.Add("m_eWeaponType", b.*Open(BulletWeapon())); hs.Ref("m_pSource", b.*Open(BulletSource()));
		hs.Add("m_fTimer", b.*Open(BulletTimer())); hs.Add("m_vecPosition", b.*Open(BulletPos()));
		hs.Add("m_vecSpeed", b.*Open(BulletSpeed())); hs.Add("m_nDamage", b.*Open(BulletDamage()));
	}
	for(int32 i = 0; i < NUMSHOTINFOS; i++){
		const CShotInfo &s = gaShotInfo[i];
		if(!s.m_inUse)
			continue;
		hs.Slot(1000 + i);
		PUT(s, m_weapon); PUT(s, m_startPos); PUT(s, m_areaAffected); PUT(s, m_radius); PUT(s, m_timeout);
		hs.Ref("m_sourceEntity", s.m_sourceEntity);
	}
}

static void
StateOfFires(StateHasher &hs)
{
	hs.Add("m_nTotalFires", gFireManager.m_nTotalFires);
	for(int32 i = 0; i < NUM_FIRES; i++){
		const CFire &f = gFireManager.m_aFires[i];
		if(!f.m_bIsOngoing)
			continue;
		hs.Slot(i);
		PUT(f, m_bIsScriptFire); PUT(f, m_bPropagationFlag); PUT(f, m_bAudioSet); PUT(f, m_vecPos); PUT(f, m_nExtinguishTime);
		PUT(f, m_nStartTime); PUT(f, m_nNextTimeToAddFlames); PUT(f, m_nFiremenPuttingOut); PUT(f, m_fStrength);
		hs.Ref("m_pEntity", f.m_pEntity); hs.Ref("m_pSource", f.m_pSource);
	}
}

static void
StateOfExplosions(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_EXPLOSIONS; i++){
		const CExplosion &e = gaExplosion[i];
		if(e.*Open(BlastIteration()) == 0)
			continue;
		hs.Slot(i);
		hs.Add("m_ExplosionType", e.*Open(BlastType())); hs.Add("m_vecPosition", e.*Open(BlastPos()));
		hs.Add("m_fRadius", e.*Open(BlastRadius())); hs.Add("m_fPropagationRate", e.*Open(BlastPropagation()));
		hs.Ref("m_pCreatorEntity", e.*Open(BlastCreator())); hs.Ref("m_pVictimEntity", e.*Open(BlastVictim()));
		hs.Add("m_fStopTime", e.*Open(BlastStop())); hs.Add("m_nIteration", e.*Open(BlastIteration()));
		hs.Add("m_nActiveCounter", e.*Open(BlastCounter())); hs.Add("m_fStartTime", e.*Open(BlastStart()));
		hs.Add("m_nParticlesExpireTime", e.*Open(BlastExpire())); hs.Add("m_fPower", e.*Open(BlastPower()));
		hs.Add("m_bIsBoat", e.*Open(BlastIsBoat())); hs.Add("m_fZshift", e.*Open(BlastZshift()));
	}
}

static void
StateOfEffects(StateHasher &hs)
{
	CParticleObject *lists[] = { CParticleObject::pCloseListHead, CParticleObject::pFarListHead };
	for(int32 l = 0; l < 2; l++)
		for(CParticleObject *o = lists[l]; o; o = o->m_pNext){
			hs.Slot(l * 1000 + (int32)(o - gPObjectArray));
			hs.Add("matrix", o->GetMatrix());
			PUTP(o, m_nRemoveTimer); PUTP(o, m_Type); PUTP(o, m_ParticleType); PUTP(o, m_nNumEffectCycles); PUTP(o, m_nSkipFrames);
			PUTP(o, m_nFrameCounter); PUTP(o, m_nState); PUTP(o, m_vecTarget); PUTP(o, m_fRandVal); PUTP(o, m_fSize); PUTP(o, m_Color);
			PUTP(o, m_bRemove); PUTP(o, m_nCreationChance);
		}
}

static void
StateOfGarages(StateHasher &hs)
{
	PUTS(CGarages, BankVansCollected); PUTS(CGarages, BombsAreFree); PUTS(CGarages, RespraysAreFree); PUTS(CGarages, CarsCollected);
	PUTS(CGarages, CarTypesCollected); PUTS(CGarages, CrushedCarId); PUTS(CGarages, LastTimeHelpMessage);
	PUTS(CGarages, MessageNumberInString); PUTS(CGarages, MessageNumberInString2); PUTS(CGarages, MessageIDString);
	PUTS(CGarages, MessageStartTime); PUTS(CGarages, MessageEndTime); PUTS(CGarages, NumGarages); PUTS(CGarages, PlayerInGarage);
	PUTS(CGarages, PoliceCarsCollected); PUTS(CGarages, bCamShouldBeOutisde);
	static_assert(sizeof(CStoredCar) == 40, "the last two bytes are padding");
	for(int32 i = 0; i < NUM_GARAGE_STORED_CARS; i++){
		hs.Slot(1000 + i);
		hs.Bytes("aCarsInSafeHouse1", &CGarages::aCarsInSafeHouse1[i], 38);
		hs.Bytes("aCarsInSafeHouse2", &CGarages::aCarsInSafeHouse2[i], 38);
		hs.Bytes("aCarsInSafeHouse3", &CGarages::aCarsInSafeHouse3[i], 38);
	}
	for(uint32 i = 0; i < CGarages::NumGarages; i++){
		const CGarage &g = CGarages::aGarages[i];
		hs.Slot(i);
		PUT(g, m_eGarageType); PUT(g, m_eGarageState); PUT(g, m_bClosingWithoutTargetCar); PUT(g, m_bDeactivated); PUT(g, m_bResprayHappened);
		PUT(g, m_nTargetModelIndex); PUT(g, m_bDoor1PoolIndex); PUT(g, m_bDoor2PoolIndex); PUT(g, m_bDoor1IsDummy); PUT(g, m_bDoor2IsDummy);
		PUT(g, m_bRecreateDoorOnNextRefresh); PUT(g, m_bRotatedDoor); PUT(g, m_bCameraFollowsPlayer); PUT(g, m_fX1); PUT(g, m_fX2);
		PUT(g, m_fY1); PUT(g, m_fY2); PUT(g, m_fZ1); PUT(g, m_fZ2); PUT(g, m_fDoorPos); PUT(g, m_fDoorHeight); PUT(g, m_fDoor1X); PUT(g, m_fDoor1Y);
		PUT(g, m_fDoor2X); PUT(g, m_fDoor2Y); PUT(g, m_fDoor1Z); PUT(g, m_fDoor2Z); PUT(g, m_nTimeToStartAction); PUT(g, m_bCollectedCarsState);
		hs.Ref("m_pDoor1", g.m_pDoor1); hs.Ref("m_pDoor2", g.m_pDoor2); hs.Ref("m_pTarget", g.m_pTarget);
	}
}

static void
StateOfCranes(StateHasher &hs)
{
	PUTS(CCranes, CarsCollectedMilitaryCrane); PUTS(CCranes, NumCranes);
	for(int32 i = 0; i < CCranes::NumCranes; i++){
		const CCrane &c = CCranes::aCranes[i];
		hs.Slot(i);
		hs.Ref("m_pCraneEntity", c.m_pCraneEntity); hs.Ref("m_pHook", c.m_pHook); hs.Ref("m_pVehiclePickedUp", c.m_pVehiclePickedUp);
		PUT(c, m_nAudioEntity); PUT(c, m_fPickupX1); PUT(c, m_fPickupX2); PUT(c, m_fPickupY1); PUT(c, m_fPickupY2); PUT(c, m_vecDropoffTarget);
		PUT(c, m_fDropoffHeading); PUT(c, m_fPickupAngle); PUT(c, m_fDropoffAngle); PUT(c, m_fPickupDistance); PUT(c, m_fDropoffDistance);
		PUT(c, m_fPickupHeight); PUT(c, m_fDropoffHeight); PUT(c, m_fHookAngle); PUT(c, m_fHookOffset); PUT(c, m_fHookHeight);
		PUT(c, m_vecHookInitPos); PUT(c, m_vecHookCurPos); PUT(c, m_vecHookVelocity); PUT(c, m_nTimeForNextCheck); PUT(c, m_nCraneStatus);
		PUT(c, m_nCraneState); PUT(c, m_nVehiclesCollected); PUT(c, m_bIsCrusher); PUT(c, m_bIsMilitaryCrane); PUT(c, m_bWasMilitaryCrane);
		PUT(c, m_bIsTop);
	}
}

static void
StateOfCarGens(StateHasher &hs)
{
	PUTS(CTheCarGenerators, ProcessCounter); PUTS(CTheCarGenerators, NumOfCarGenerators); PUTS(CTheCarGenerators, CurrentActiveCount);
	PUTS(CTheCarGenerators, GenerateEvenIfPlayerIsCloseCounter);
	for(uint32 i = 0; i < CTheCarGenerators::NumOfCarGenerators; i++){
		const CCarGenerator &g = CTheCarGenerators::CarGeneratorArray[i];
		hs.Slot(i);
		hs.Add("m_nModelIndex", g.*Open(GenModel())); hs.Add("m_vecPos", g.*Open(GenPos())); hs.Add("m_fAngle", g.*Open(GenAngle()));
		hs.Add("m_nColor1", g.*Open(GenColor1())); hs.Add("m_nColor2", g.*Open(GenColor2())); hs.Add("m_bForceSpawn", g.*Open(GenForce()));
		hs.Add("m_nAlarm", g.*Open(GenAlarm())); hs.Add("m_nDoorlock", g.*Open(GenDoorlock()));
		hs.Add("m_nMinDelay", g.*Open(GenMinDelay())); hs.Add("m_nMaxDelay", g.*Open(GenMaxDelay())); hs.Add("m_nTimer", g.*Open(GenTimer()));
		hs.Add("m_nVehicleHandle", g.*Open(GenHandle())); hs.Add("m_nUsesRemaining", g.*Open(GenUses()));
		hs.Add("m_bIsBlocking", g.*Open(GenBlocking()));
	}
}

static void
StateOfPhones(StateHasher &hs)
{
	PUTS(CPhoneInfo, bDisplayingPhoneMessage); PUTS(CPhoneInfo, PhoneEnableControlsTimer); PUTS(CPhoneInfo, bPickingUpPhone);
	hs.Add("pPhoneDisplayingMessages", CPhoneInfo::pPhoneDisplayingMessages ? (int32)(CPhoneInfo::pPhoneDisplayingMessages - gPhoneInfo.m_aPhones) : -1);
	hs.Ref("pCallBackPed", CPhoneInfo::pCallBackPed);
	hs.Add("m_nMax", gPhoneInfo.m_nMax); hs.Add("m_nScriptPhonesMax", gPhoneInfo.m_nScriptPhonesMax);
	for(int32 i = 0; i < gPhoneInfo.m_nMax; i++){
		const CPhone &p = gPhoneInfo.m_aPhones[i];
		hs.Slot(i);
		PUT(p, m_vecPos); PUT(p, m_repeatedMessagePickupStart); PUT(p, m_nState); PUT(p, m_visibleToCam);
		hs.Ref("m_pEntity", p.m_pEntity);
		for(int32 j = 0; j < 6; j++)
			hs.Text("m_apMessages", p.m_apMessages[j]);
	}
}

static void
StateOfRoads(StateHasher &hs)
{
	PUTS(CRoadBlocks, NumRoadBlocks);
	for(int32 i = 0; i < CRoadBlocks::NumRoadBlocks; i++){
		hs.Add("RoadBlockObjects", CRoadBlocks::RoadBlockObjects[i]);
		hs.Add("InOrOut", CRoadBlocks::InOrOut[i]);
	}
	PUTS(CBridge, State); PUTS(CBridge, OldState); PUTS(CBridge, OldLift); PUTS(CBridge, TimeOfBridgeBecomingOperational);
	uint64 bits = 0;
	for(int32 i = 0; i < ThePaths.m_numPathNodes; i++){
		const CPathNode &n = ThePaths.m_pathNodes[i];
		bits = bits << 2 | (uint64)(n.bDisabled | n.bBetweenLevels << 1);
		if(i % 32 == 31 || i == ThePaths.m_numPathNodes - 1){
			hs.slot = i;
			hs.Add("node.bDisabled,bBetweenLevels", bits);
			bits = 0;
		}
	}
}

static void
StateOfDarkel(StateHasher &hs)
{
	hs.Add("TimeLimit", *Open(DarkelTimeLimit())); hs.Add("PreviousTime", *Open(DarkelPreviousTime()));
	hs.Add("TimeOfFrenzyStart", *Open(DarkelStart())); hs.Add("WeaponType", *Open(DarkelWeapon()));
	hs.Add("AmmoInterruptedWeapon", *Open(DarkelAmmo())); hs.Add("KillsNeeded", *Open(DarkelKillsNeeded()));
	hs.Add("InterruptedWeapon", *Open(DarkelInterrupted())); hs.Add("bStandardSoundAndMessages", *Open(DarkelStandard()));
	hs.Add("bNeedHeadShot", *Open(DarkelHeadShot())); hs.Add("bProperKillFrenzy", *Open(DarkelProper()));
	hs.Add("Status", *Open(DarkelStatus())); hs.Add("RegisteredKills", *Open(DarkelKills()));
	hs.Add("ModelToKill", *Open(DarkelModel())); hs.Add("ModelToKill2", *Open(DarkelModel2()));
	hs.Add("ModelToKill3", *Open(DarkelModel3())); hs.Add("ModelToKill4", *Open(DarkelModel4()));
	hs.Text("pStartMessage", *Open(DarkelMessage()));
}

static void
StateOfStats(StateHasher &hs)
{
#define S(field) PUTS(CStats, field);
	S(DaysPassed) S(HeadsPopped) S(CommercialPassed) S(IndustrialPassed) S(SuburbanPassed) S(NumberKillFrenziesPassed)
	S(PeopleKilledByOthers) S(HelisDestroyed) S(PedsKilledOfThisType) S(TimesDied) S(TimesArrested) S(KillsSinceLastCheckpoint)
	S(DistanceTravelledInVehicle) S(DistanceTravelledOnFoot) S(CarsExploded) S(PeopleKilledByPlayer) S(ProgressMade)
	S(TotalProgressInGame) S(MaximumJumpDistance) S(MaximumJumpHeight) S(MaximumJumpFlips) S(MaximumJumpSpins) S(BestStuntJump)
	S(NumberOfUniqueJumpsFound) S(TotalNumberOfUniqueJumps) S(PassengersDroppedOffWithTaxi) S(MoneyMadeWithTaxi) S(MissionsGiven)
	S(MissionsPassed) S(LastMissionPassedName) S(TotalLegitimateKills) S(ElBurroTime) S(Record4x4One) S(Record4x4Two) S(Record4x4Three)
	S(Record4x4Mayhem) S(LivesSavedWithAmbulance) S(CriminalsCaught) S(HighestLevelAmbulanceMission) S(FiresExtinguished)
	S(LongestFlightInDodo) S(TimeTakenDefuseMission) S(TotalNumberKillFrenzies) S(TotalNumberMissions) S(RoundsFiredByPlayer)
	S(KgsOfExplosivesUsed) S(InstantHitsFiredByPlayer) S(InstantHitsHitByPlayer) S(BestTimeBombDefusal) S(mmRain) S(CarsCrushed)
	S(FastestTimes) S(HighestScores)
#undef S
}

static void
StateOfZones(StateHasher &hs)
{
	const CZone *first = *Open(ZonesOf()), *current = *Open(PlayersZone());
	hs.Add("m_pPlayersZone", current >= first && current < first + NUMZONES ? (int32)(current - first) : -1);
	PUTS(CTheZones, m_CurrLevel);
	for(int32 i = 0; i < *Open(ZoneCount()); i++){
		hs.Slot(i);
		hs.Add("zoneinfoDay", first[i].zoneinfoDay);
		hs.Add("zoneinfoNight", first[i].zoneinfoNight);
	}
	for(int32 i = 0; i < *Open(ZoneInfoCount()); i++){
		const CZoneInfo &z = (*Open(ZoneInfosOf()))[i];
		hs.Slot(i);
		PUT(z, carDensity); PUT(z, carThreshold); PUT(z, copThreshold); PUT(z, gangThreshold); PUT(z, pedDensity); PUT(z, copDensity);
		PUT(z, gangDensity); PUT(z, pedGroup);
	}
	for(int32 i = 0; i < NUM_GANGS; i++){
		const CGangInfo &g = (*Open(GangsOf()))[i];
		hs.Slot(i);
		PUT(g, m_nVehicleMI); PUT(g, m_nPedModelOverride); PUT(g, m_Weapon1); PUT(g, m_Weapon2);
	}
}

static void
StateOfPopulation(StateHasher &hs)
{
#define S(field) PUTS(CPopulation, field);
	S(ms_bGivePedsWeapons) S(m_AllRandomPedsThisType) S(PedDensityMultiplier) S(ms_nTotalMissionPeds) S(MaxNumberOfPedsInUse)
	S(ms_nNumCivMale) S(ms_nNumCivFemale) S(ms_nNumCop) S(bZoneChangeHasHappened) S(ms_nNumEmergency) S(m_CountDownToPedsAtStart)
	S(ms_nNumGang1) S(ms_nNumGang2) S(ms_nTotalPeds) S(ms_nNumGang3) S(ms_nTotalGangPeds) S(ms_nNumGang4) S(ms_nTotalCivPeds)
	S(ms_nNumGang5) S(ms_nNumDummy) S(ms_nNumGang6) S(ms_nNumGang9) S(ms_nNumGang7) S(ms_nNumGang8)
	S(RegenerationPoint_a) S(RegenerationPoint_b) S(RegenerationFront)
#undef S
#define S(field) PUTS(CCarCtrl, field);
	S(NumLawEnforcerCars) S(NumAmbulancesOnDuty) S(NumFiretrucksOnDuty) S(NumRandomCars) S(NumMissionCars) S(NumParkedCars)
	S(NumPermanentCars) S(bCarsGeneratedAroundCamera) S(CarDensityMultiplier) S(CountDownToCarsAtStart) S(MaxNumberOfCarsInUse)
	S(LastTimeLawEnforcerCreated) S(LastTimeFireTruckCreated) S(LastTimeAmbulanceCreated) S(TotalNumOfCarsOfRating) S(NextCarOfRating)
#undef S
	for(int32 i = 0; i < MAX_CARS_TO_KEEP; i++)
		hs.Ref("apCarsToKeep", apCarsToKeep[i]);
}

// What the trace's columns leave out of a thing that moves
static void
StateOfPhysical(StateHasher &hs, CPhysical *e)
{
	hs.Add("entity flags 1", (uint32)(e->bUsesCollision | e->bCollisionProcessed << 1 | e->bIsStatic << 2 | e->bHasContacted << 3 |
		e->bPedPhysics << 4 | e->bIsStuck << 5 | e->bIsInSafePosition << 6 | e->bUseCollisionRecords << 7 | e->bWasPostponed << 8 |
		e->bExplosionProof << 9 | e->bIsVisible << 10 | e->bHasCollided << 11 | e->bRenderScorched << 12 | e->bHasBlip << 13 |
		e->bIsBIGBuilding << 14 | e->bRenderDamaged << 15));
	hs.Add("entity flags 2", (uint32)(e->bBulletProof | e->bFireProof << 1 | e->bCollisionProof << 2 | e->bMeleeProof << 3 |
		e->bOnlyDamagedByPlayer << 4 | e->bStreamingDontDelete << 5 | e->bZoneCulled << 6 | e->bZoneCulled2 << 7 |
		e->bRemoveFromWorld << 8 | e->bHasHitWall << 9 | e->bImBeingRendered << 10 | e->bTouchingWater << 11 | e->bIsSubway << 12 |
		e->bDrawLast << 13 | e->bNoBrightHeadLights << 14 | e->bDoNotRender << 15 | e->bDistanceFade << 16));
	hs.Add("physical flags", (uint32)(e->bIsHeavy | e->bAffectedByGravity << 1 | e->bInfiniteMass << 2 | e->bIsInWater << 3 |
		e->bHitByTrain << 4 | e->bSkipLineCol << 5));
	PUTP(e, m_randomSeed); PUTP(e, m_audioEntityId); PUTP(e, m_nLastTimeCollided); PUTP(e, m_vecMoveFriction);
	PUTP(e, m_vecTurnFriction); PUTP(e, m_vecMoveSpeedAvg); PUTP(e, m_vecTurnSpeedAvg); PUTP(e, m_fMass); PUTP(e, m_fTurnMass);
	PUTP(e, m_fForceMultiplier); PUTP(e, m_fAirResistance); PUTP(e, m_fElasticity); PUTP(e, m_vecCentreOfMass);
	PUTP(e, m_nStaticFrames); PUTP(e, m_nCollisionRecords); PUTP(e, m_bIsVehicleBeingShifted); PUTP(e, m_fDistanceTravelled);
	PUTP(e, m_fDamageImpulse); PUTP(e, m_vecDamageNormal); PUTP(e, m_nDamagePieceType); PUTP(e, m_nSurfaceTouched); PUTP(e, m_nZoneLevel);
	PUTREF(e, m_pDamageEntity);
	if(!e->IsPed())
		PUTP(e, m_fBuoyancy);
	if(e->IsObject())
		PUTP(e, m_level);
	for(int32 i = 0; i < e->m_nCollisionRecords && i < PHYSICAL_MAX_COLLISIONRECORDS; i++)
		hs.Ref("m_aCollisionRecords", e->m_aCollisionRecords[i]);
}

static void
StateOfCollPoly(StateHasher &hs, const char *name, const CStoredCollPoly &poly)
{
	hs.Add("poly.valid", poly.valid);
	if(poly.valid)
		for(int32 i = 0; i < 3; i++)
			hs.Add(name, (const CVector&)poly.verts[i]);
}

static int32
AccidentIndex(const CAccident *accident)
{
	const CAccident *first = gAccidentManager.*Open(AccidentsOf());
	return accident == nil ? -1 : accident >= first && accident < first + NUM_ACCIDENTS ? (int32)(accident - first) : -2;
}

static uint32
PedFlags(CPed *p, int32 part)
{
	uint32 f = 0;
#define B(flag) f = f << 1 | p->flag;
	if(part == 0){
		B(bIsStanding) B(bWasStanding) B(bIsAttacking) B(bIsPointingGunAt) B(bKeepTryingToLook) B(bIsRestoringLook) B(bIsAimingGun)
		B(bIsRestoringGun) B(bCanPointGunAtTarget) B(bIsTalking) B(bIsInTheAir) B(bIsLanding) B(bIsRunning) B(bHitSomethingLastFrame)
		B(bVehEnterDoorIsBlocked) B(bCanPedEnterSeekedCar) B(bRespondsToThreats) B(bRenderPedInCar) B(bChangedSeat)
		B(bUpdateAnimHeading) B(bBodyPartJustCameOff) B(bIsShooting) B(bFindNewNodeAfterStateRestore) B(bHasACamera)
		B(bGonnaInvestigateEvent) B(bPedIsBleeding) B(bStopAndShoot) B(bIsPedDieAnimPlaying) B(bUsePedNodeSeek)
		B(bObjectiveCompleted) B(bScriptObjectiveCompleted)
	}else if(part == 1){
		B(bKindaStayInSamePlace) B(bBeingChasedByPolice) B(bNotAllowedToDuck) B(bCrouchWhenShooting) B(bIsDucking)
		B(bGetUpAnimStarted) B(bDoBloodyFootprints) B(bFleeAfterExitingCar) B(bWanderPathAfterExitingCar) B(bIsLeader)
		B(bDontDragMeOutCar) B(m_ped_flagF8) B(bWillBeQuickJacked) B(bCancelEnteringCar) B(bObstacleShowedUpDuringKillObjective)
		B(bDuckAndCover) B(bStillOnValidPoly) B(bAllowMedicsToReviveMe) B(bResetWalkAnims) B(bStartWanderPathOnFoot) B(bOnBoat)
		B(bBusJacked) B(bGonnaKillTheCarJacker) B(bFadeOut) B(bKnockedUpIntoAir) B(bHitSteepSlope) B(bCullExtraFarAway)
		B(bClearObjective) B(bTryingToReachDryLand) B(bCollidedWithMyVehicle) B(bRichFromMugging)
	}else{
		B(bChrisCriminal) B(bShakeFist) B(bNoCriticalHits) B(bVehExitWillBeInstant) B(bHasAlreadyBeenRecorded) B(bFallenDown)
		B(bDontAcceptIKLookAts) B(m_ped_flagI80)
	}
#undef B
	return f;
}

static void
StateOfPeds(StateHasher &hs)
{
	CPedPool *pool = CPools::GetPedPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CPed *p = pool->GetSlot(i);
		if(p == nil)
			continue;
		hs.Slot(i);
		StateOfPhysical(hs, p);
		StateOfCollPoly(hs, "m_collPoly", p->m_collPoly);
		hs.Add("ped flags 1", PedFlags(p, 0)); hs.Add("ped flags 2", PedFlags(p, 1)); hs.Add("ped flags 3", PedFlags(p, 2));
		PUTP(p, m_fCollisionSpeed); PUTP(p, CharCreatedBy); PUTP(p, m_prevObjective); PUTREF(p, m_pedInObjective);
		PUTREF(p, m_carInObjective); PUTP(p, m_nextRoutePointPos); PUTREF(p, m_leader); PUTP(p, m_pedFormation); PUTP(p, m_fearFlags);
		PUTREF(p, m_threatEntity); PUTP(p, m_eventOrThreat); PUTP(p, m_eventType); PUTREF(p, m_pEventEntity); PUTP(p, m_fAngleToEvent);
		hs.Add("m_pWeaponModel", p->m_pWeaponModel != nil); hs.Add("m_pVehicleAnim", p->m_pVehicleAnim != nil);
		PUTP(p, m_vecAnimMoveDelta); PUTP(p, m_vecOffsetSeek);
		const CPedIK &ik = p->m_pedIK;
		hs.Add("m_pedIK.m_headOrient", ik.m_headOrient.yaw); hs.Add("m_pedIK.m_headOrient", ik.m_headOrient.pitch);
		hs.Add("m_pedIK.m_torsoOrient", ik.m_torsoOrient.yaw); hs.Add("m_pedIK.m_torsoOrient", ik.m_torsoOrient.pitch);
		hs.Add("m_pedIK.m_upperArmOrient", ik.m_upperArmOrient.yaw); hs.Add("m_pedIK.m_upperArmOrient", ik.m_upperArmOrient.pitch);
		hs.Add("m_pedIK.m_lowerArmOrient", ik.m_lowerArmOrient.yaw); hs.Add("m_pedIK.m_lowerArmOrient", ik.m_lowerArmOrient.pitch);
		hs.Add("m_pedIK.m_flags", ik.m_flags);
		PUTP(p, m_actionX); PUTP(p, m_actionY); PUTP(p, m_nPedStateTimer); PUTP(p, m_nLastPedState); PUTP(p, m_nStoredMoveState);
		PUTP(p, m_nPrevMoveState); PUTP(p, m_nWaitState); PUTP(p, m_nWaitTimer); PUTP(p, m_nPathNodes); PUTP(p, m_nCurPathNode); PUTP(p, m_nPathDir);
		for(int32 j = 0; j < p->m_nPathNodes && j < 10; j++)
			hs.Add("m_stPathNodeStates", p->m_stPathNodeStates[j]);
		PUTREF(p, m_pLastPathNode); PUTREF(p, m_pNextPathNode);
		PUTP(p, m_routeLastPoint); PUTP(p, m_routeStartPoint); PUTP(p, m_routePointsPassed); PUTP(p, m_routeType); PUTP(p, m_routePointsBeingPassed);
		PUTP(p, m_moved); PUTP(p, m_headingRate); PUTP(p, m_vehDoor); PUTP(p, m_walkAroundType); PUTREF(p, m_pCurrentPhysSurface);
		PUTP(p, m_vecOffsetFromPhysSurface); PUTREF(p, m_pCurSurface); PUTP(p, m_distanceToCountSeekDone); PUTP(p, bRunningToPhone);
		PUTP(p, m_phoneId);
		PUTP(p, m_phoneTalkTimer); hs.Add("m_lastAccident", AccidentIndex(p->m_lastAccident)); PUTP(p, m_nPedType);
		hs.Add("m_pedStats", p->m_pedStats ? (int32)p->m_pedStats->m_type : -1);
		PUTP(p, m_fleeFromPosX); PUTP(p, m_fleeFromPosY); PUTREF(p, m_fleeFrom); PUTP(p, m_fleeTimer); PUTREF(p, m_collidingEntityWhileFleeing);
		PUTP(p, m_collidingThingTimer); PUTREF(p, m_pCollidingEntity);
		for(int32 w = 0; w < WEAPONTYPE_TOTAL_INVENTORY_WEAPONS; w++){
			const CWeapon &weapon = p->m_weapons[w];
			hs.Add("m_weapons.m_eWeaponType", weapon.m_eWeaponType); hs.Add("m_weapons.m_eWeaponState", weapon.m_eWeaponState);
			hs.Add("m_weapons.m_nAmmoInClip", weapon.m_nAmmoInClip); hs.Add("m_weapons.m_nAmmoTotal", weapon.m_nAmmoTotal);
			hs.Add("m_weapons.m_nTimer", weapon.m_nTimer); hs.Add("m_weapons.m_bAddRotOffset", weapon.m_bAddRotOffset);
		}
		PUTP(p, m_storedWeapon); PUTP(p, m_currentWeapon); PUTP(p, m_maxWeaponTypeAllowed); PUTP(p, m_wepSkills); PUTP(p, m_wepAccuracy);
		PUTREF(p, m_pPointGunAt); PUTP(p, m_vecHitLastPos); PUTP(p, m_curFightMove); PUTP(p, m_fightButtonPressure); PUTP(p, m_fightState);
		PUTP(p, m_takeAStepAfterAttack); PUTREF(p, m_pFire); PUTP(p, m_wepModelID); PUTP(p, m_leaveCarTimer); PUTP(p, m_getUpTimer);
		PUTP(p, m_lookTimer); PUTP(p, m_chatTimer); PUTP(p, m_attackTimer); PUTP(p, m_shootTimer); PUTP(p, m_carJackTimer);
		PUTP(p, m_objectiveTimer); PUTP(p, m_duckTimer); PUTP(p, m_duckAndCoverTimer); PUTP(p, m_bloodyFootprintCountOrDeathTime);
		PUTP(p, m_panicCounter); PUTP(p, m_deadBleeding); PUTP(p, m_bodyPartBleeding); PUTP(p, m_numNearPeds);
		for(int32 j = 0; j < p->m_numNearPeds && j < 10; j++)
			hs.Ref("m_nearPeds", p->m_nearPeds[j]);
		PUTP(p, m_lastWepDam); PUTP(p, m_lastSoundStart); PUTP(p, m_soundStart); PUTP(p, m_lastQueuedSound); PUTP(p, m_queuedSound);
		PUTP(p, m_vecSeekPosEx); PUTP(p, m_distanceToCountSeekDoneEx);

		if(p->IsPlayer()){
			CPlayerPed *q = (CPlayerPed*)p;
			PUTREF(q, m_pArrestingCop); PUTP(q, m_fMoveSpeed); PUTP(q, m_fCurrentStamina); PUTP(q, m_fMaxStamina); PUTP(q, m_fStaminaProgress);
			PUTP(q, m_nSelectedWepSlot); PUTP(q, m_bSpeedTimerFlag); PUTP(q, m_nEvadeAmount); PUTP(q, m_nSpeedTimer); PUTP(q, m_nHitAnimDelayTimer);
			PUTP(q, m_fAttackButtonCounter); PUTP(q, m_bHaveTargetSelected); PUTREF(q, m_pEvadingFrom); PUTP(q, m_nTargettableObjects);
			PUTP(q, m_bAdrenalineActive); PUTP(q, m_bHasLockOnTarget); PUTP(q, m_nAdrenalineTime); PUTP(q, m_bCanBeDamaged); PUTP(q, m_vecSafePos);
			for(int32 j = 0; j < 6; j++)
				hs.Ref("m_pPedAtSafePos", q->m_pPedAtSafePos[j]);
			PUTP(q, m_fWalkAngle); PUTP(q, m_fFPSMoveHeading);
		}else if(p->m_nPedType == PEDTYPE_COP){
			CCopPed *q = (CCopPed*)p;
			PUTP(q, m_nRoadblockNode); PUTP(q, m_fDistanceToTarget); PUTP(q, m_bIsInPursuit); PUTP(q, m_bIsDisabledCop); PUTP(q, m_bBeatingSuspect);
			PUTP(q, m_bStopAndShootDisabledZone); PUTP(q, m_bZoneDisabled); PUTP(q, m_nCopType);
		}else if(p->m_nPedType == PEDTYPE_EMERGENCY || p->m_nPedType == PEDTYPE_FIREMAN){
			CEmergencyPed *q = (CEmergencyPed*)p;
			PUTREF(q, m_pRevivedPed); PUTP(q, m_nEmergencyPedState); hs.Add("m_pAttendedAccident", AccidentIndex(q->m_pAttendedAccident));
			PUTREF(q, m_pAttendedFire); PUTP(q, m_bStartedToCPR);
		}
	}
}

static void
StateOfWanted(StateHasher &hs, const CWanted &w)
{
	PUT(w, m_nLastUpdateTime); PUT(w, m_nLastWantedLevelChange); PUT(w, m_fCrimeSensitivity); PUT(w, m_CurrentCops); PUT(w, m_MaxCops);
	PUT(w, m_MaximumLawEnforcerVehicles); PUT(w, m_CopsBeatingSuspect); PUT(w, m_RoadblockDensity);
	hs.Add("wanted flags", (uint32)(w.m_bIgnoredByCops | w.m_bIgnoredByEveryone << 1 | w.m_bSwatRequired << 2 | w.m_bFbiRequired << 3 |
		w.m_bArmyRequired << 4));
	for(int32 i = 0; i < 16; i++){
		const CCrimeBeingQd &c = w.m_aCrimes[i];
		if(c.m_nType == CRIME_NONE)
			continue;
		hs.Slot(i);
		hs.Add("m_aCrimes.m_nType", c.m_nType); hs.Id("m_aCrimes.m_nId", (uint32)c.m_nId); hs.Add("m_aCrimes.m_nTime", c.m_nTime);
		hs.Add("m_aCrimes.m_vecPosn", c.m_vecPosn); hs.Add("m_aCrimes.m_bReported", c.m_bReported);
		hs.Add("m_aCrimes.m_bPoliceDoesntCare", c.m_bPoliceDoesntCare);
	}
	for(int32 i = 0; i < 10; i++)
		hs.Ref("m_pCops", w.m_pCops[i]);
}

static void
StateOfPolice(StateHasher &hs)
{
	PUTS(CWanted, MaximumWantedLevel); PUTS(CWanted, nMaximumWantedLevel);
	CPlayerPed *player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	if(player && player->m_pWanted)
		StateOfWanted(hs, *player->m_pWanted);
}

static void
StateOfDoor(StateHasher &hs, const CDoor &d)
{
	hs.Add("Doors.m_fMaxAngle", d.m_fMaxAngle); hs.Add("Doors.m_fMinAngle", d.m_fMinAngle); hs.Add("Doors.m_nDirn", d.m_nDirn);
	hs.Add("Doors.m_nAxis", d.m_nAxis); hs.Add("Doors.m_nDoorState", d.m_nDoorState); hs.Add("Doors.m_fPrevAngle", d.m_fPrevAngle);
	hs.Add("Doors.m_fAngVel", d.m_fAngVel); hs.Add("Doors.m_vecSpeed", d.m_vecSpeed);
}

static void
StateOfCar(StateHasher &hs, CAutomobile *c)
{
	const CDamageManager &d = c->Damage;
	hs.Add("Damage.m_fWheelDamageEffect", d.m_fWheelDamageEffect); hs.Add("Damage.m_engineStatus", d.m_engineStatus);
	hs.Add("Damage.m_wheelStatus", d.m_wheelStatus); hs.Add("Damage.m_doorStatus", d.m_doorStatus);
	hs.Add("Damage.m_lightStatus", d.m_lightStatus); hs.Add("Damage.m_panelStatus", d.m_panelStatus);
	for(int32 i = 0; i < 6; i++)
		StateOfDoor(hs, c->Doors[i]);
	PUTP(c, m_aSuspensionSpringRatioPrev); PUTP(c, m_aWheelTimer); PUTP(c, m_aWheelSkidmarkMuddy); PUTP(c, m_aWheelSkidmarkBloody);
	PUTP(c, m_aWheelPosition);
	hs.Add("car kind", (uint32)(c->bIsVan | c->bIsBus << 1 | c->bIsBig << 2 | c->bLowVehicle << 3));
	hs.Add("car flags", (uint32)(c->m_bombType | c->bTaxiLight << 3 | c->bDriverLastFrame << 4 | c->bFixedColour << 5 |
		c->bBigWheels << 6 | c->bWaterTight << 7 | c->bNotDamagedUpsideDown << 8 | c->bMoreResistantToDamage << 9));
	PUTREF(c, m_pBombRigger); PUTP(c, m_hydraulicState); PUTP(c, m_nBusDoorTimerEnd); PUTP(c, m_nBusDoorTimerStart);
	PUTP(c, m_aSuspensionSpringLength); PUTP(c, m_aSuspensionLineLength); PUTP(c, m_fHeightAboveRoad); PUTP(c, m_fTraction);
	PUTP(c, m_fVelocityChangeForAudio); PUTP(c, m_randomValues); PUTP(c, m_fFireBlowUpTimer);
	for(int32 i = 0; i < 4; i++)
		hs.Ref("m_aGroundPhysical", c->m_aGroundPhysical[i]);
	PUTP(c, m_aGroundOffset); PUTREF(c, m_pSetOnFireEntity); PUTP(c, m_weaponDoorTimerLeft); PUTP(c, m_weaponDoorTimerRight);
	PUTP(c, m_fCarGunLR); PUTP(c, m_fCarGunUD); PUTP(c, m_fPropellerRotation); PUTP(c, m_nWheelsOnGround); PUTP(c, m_nDriveWheelsOnGround);
	PUTP(c, m_nDriveWheelsOnGroundPrev); PUTP(c, m_fGasPedalAudio); PUTP(c, m_aWheelState);
}

static void
StateOfBoat(StateHasher &hs, CBoat *b)
{
	PUTP(b, m_fThrustZ); PUTP(b, m_fThrustY); PUTP(b, m_vecMoveRes); PUTP(b, m_vecTurnRes); PUTP(b, m_fMovingRotation);
	hs.Add("boat flags", (uint32)(b->bBoatInWater | b->bPropellerInWater << 1)); PUTP(b, m_bIsAnchored); PUTP(b, m_fOrientation);
	PUTP(b, m_fDamage); PUTREF(b, m_pSetOnFireEntity); PUTP(b, m_fAccelerate); PUTP(b, m_fBrake); PUTP(b, m_fSteeringLeftRight);
	PUTP(b, m_nPadID); PUTP(b, m_fVolumeUnderWater); PUTP(b, m_vecBuoyancePoint); PUTP(b, m_fPrevVolumeUnderWater);
	PUTP(b, m_nDeltaVolumeUnderWater); PUTP(b, m_nNumWakePoints);
	for(int32 i = 0; i < b->m_nNumWakePoints && i < 32; i++){
		hs.Add("m_avec2dWakePoints", b->m_avec2dWakePoints[i]);
		hs.Add("m_afWakePointLifeTime", b->m_afWakePointLifeTime[i]);
	}
}

static void
StateOfVehicles(StateHasher &hs)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CVehicle *v = pool->GetSlot(i);
		if(v == nil)
			continue;
		hs.Slot(i);
		StateOfPhysical(hs, v);
		const CAutoPilot &a = v->AutoPilot;
		PUT(a, m_nTimeEnteredCurve); PUT(a, m_nTimeToSpendOnCurrentCurve); PUT(a, m_nCurrentPathNodeInfo); PUT(a, m_nNextPathNodeInfo);
		PUT(a, m_nPreviousPathNodeInfo); PUT(a, m_nAntiReverseTimer); PUT(a, m_nTimeToStartMission); PUT(a, m_nPreviousDirection);
		PUT(a, m_nCurrentDirection); PUT(a, m_nNextDirection); PUT(a, m_nTempAction); PUT(a, m_nTimeTempAction);
		hs.Add("AutoPilot flags", (uint32)(a.m_bSlowedDownBecauseOfCars | a.m_bSlowedDownBecauseOfPeds << 1 | a.m_bStayInCurrentLevel << 2 |
			a.m_bStayInFastLane << 3 | a.m_bIgnorePathfinding << 4));
		PUT(a, m_vecDestinationCoors); PUT(a, m_nPathFindNodesCount); hs.Ref("m_pTargetCar", a.m_pTargetCar);
		for(int32 j = 0; j < a.m_nPathFindNodesCount && j < NUM_PATH_NODES_IN_AUTOPILOT; j++)
			hs.Ref("m_aPathFindNodesInfo", a.m_aPathFindNodesInfo[j]);
		PUTP(v, m_currentColour1); PUTP(v, m_currentColour2); PUTP(v, m_aExtras); PUTP(v, m_nAlarmState);
		PUTREF(v, pDriver); PUTP(v, m_nNumPassengers); PUTP(v, m_nNumGettingIn); PUTP(v, m_nGettingInFlags); PUTP(v, m_nGettingOutFlags);
		PUTP(v, m_nNumMaxPassengers);
		for(int32 j = 0; j < 8; j++)
			hs.Ref("pPassengers", v->pPassengers[j]);
		PUTREF(v, m_pCurGroundEntity); PUTREF(v, m_pCarFire); PUTP(v, VehicleCreatedBy);
		hs.Add("vehicle flags", (uint32)(v->bIsLawEnforcer | v->bIsAmbulanceOnDuty << 1 | v->bIsFireTruckOnDuty << 2 | v->bIsLocked << 3 |
			v->bEngineOn << 4 | v->bIsHandbrakeOn << 5 | v->bLightsOn << 6 | v->bFreebies << 7 | v->bComedyControls << 12 | v->bWarnedPeds << 13 | v->bCraneMessageDone << 14 |
			v->bExtendedRange << 15 | v->bTakeLessDamage << 16 | v->bIsDamaged << 17 | v->bHasBeenOwnedByPlayer << 18 | v->bFadeOut << 19 |
			v->bIsBeingCarJacked << 20 | v->bCreateRoadBlockPeds << 21 | v->bCanBeDamaged << 22 | v->bUsingSpecialColModel << 23 |
			v->bOccupantsHaveBeenGenerated << 24 | v->bGunSwitchedOff << 25 | v->bVehicleColProcessed << 26 | v->bIsCarParkVehicle << 27 |
			v->bHasAlreadyBeenRecorded << 28));
		PUTP(v, m_numPedsUseItAsCover); PUTP(v, m_nAmmoInClip); PUTP(v, m_nPacManPickupsCarried); PUTP(v, m_nRoadblockType);
		PUTP(v, m_nRoadblockNode); PUTP(v, m_fChangeGearTime); PUTP(v, m_nGunFiringTime); PUTP(v, m_nTimeOfDeath); PUTP(v, m_nTimeBlocked);
		PUTP(v, m_nBombTimer); PUTREF(v, m_pBlowUpEntity); PUTP(v, m_fMapObjectHeightAhead); PUTP(v, m_fMapObjectHeightBehind);
		PUTP(v, m_nDoorLock); PUTP(v, m_nLastWeaponDamage); PUTP(v, m_nRadioStation); PUTP(v, m_bRainAudioCounter); PUTP(v, m_bRainSamplesCounter);
		PUTP(v, m_nCarHornTimer); PUTP(v, m_nCarHornPattern); PUTP(v, m_bSirenOrAlarm); PUTP(v, m_comedyControlState); PUTP(v, m_fSteerInput);
		PUTP(v, m_vehType);
		StateOfCollPoly(hs, "m_aCollPolys", v->m_aCollPolys[0]);
		StateOfCollPoly(hs, "m_aCollPolys", v->m_aCollPolys[1]);
		if(v->IsCar())
			StateOfCar(hs, (CAutomobile*)v);
		else if(v->IsBoat())
			StateOfBoat(hs, (CBoat*)v);
		else if(v->IsHeli()){
			CHeli *q = (CHeli*)v;
			PUTP(q, m_heliStatus); PUTP(q, m_fSearchLightX); PUTP(q, m_fSearchLightY); PUTP(q, m_nExplosionTimer); PUTP(q, m_fRotation);
			PUTP(q, m_fAngularSpeed); PUTP(q, m_fTargetZ); PUTP(q, m_fSearchLightIntensity); PUTP(q, m_nHeliId); PUTP(q, m_heliType);
			PUTP(q, m_pathState); PUTP(q, m_aSearchLightHistoryX); PUTP(q, m_aSearchLightHistoryY); PUTP(q, m_nSearchLightTimer);
			PUTP(q, m_nShootTimer); PUTP(q, m_nLastShotTime); PUTP(q, m_nBulletDamage); PUTP(q, m_fRotorRotation); PUTP(q, m_fHeliDustZ);
			PUTP(q, m_nPoliceShoutTimer); PUTP(q, m_fTargetOffset); PUTP(q, m_bTestRight);
		}else if(v->IsPlane()){
			CPlane *q = (CPlane*)v;
			PUTP(q, m_nPlaneId); PUTP(q, m_isFarAway); PUTP(q, m_nCurPathNode); PUTP(q, m_fSpeed); PUTP(q, m_nFrameWhenHit); PUTP(q, m_bHasBeenHit);
			PUTP(q, m_bIsDrugRunCesna); PUTP(q, m_bIsDropOffCesna);
		}else if(v->IsTrain()){
			CTrain *q = (CTrain*)v;
			PUTP(q, m_fWagonPosition); PUTP(q, m_nWagonId); PUTP(q, m_isFarAway); PUTP(q, m_nCurTrackNode); PUTP(q, m_nWagonGroup); PUTP(q, m_fSpeed);
			PUTP(q, m_bProcessDoor); PUTP(q, m_bTrainStopping); PUTP(q, m_bIsFirstWagon); PUTP(q, m_bIsLastWagon); PUTP(q, m_nTrackId);
			PUTP(q, m_nDoorTimer); PUTP(q, m_nDoorState);
			for(int32 j = 0; j < 2; j++){
				const CTrainDoor &d = q->Doors[j];
				hs.Add("train door", d.m_fClosedPosn); hs.Add("train door", d.m_fOpenPosn); hs.Add("train door", d.m_nDirn);
				hs.Add("train door", d.m_nDoorState); hs.Add("train door", d.m_nAxis); hs.Add("train door", d.m_fPosn);
				hs.Add("train door", d.m_fPrevPosn);
			}
		}
	}
}

static void
StateOfObjects(StateHasher &hs)
{
	PUTS(CObject, nNoTempObjects);
	CObjectPool *pool = CPools::GetObjectPool();
	for(int32 i = 0; i < pool->GetSize(); i++){
		CObject *o = pool->GetSlot(i);
		if(o == nil)
			continue;
		hs.Slot(i);
		StateOfPhysical(hs, o);
		PUTP(o, m_objectMatrix); PUTP(o, m_fUprootLimit); PUTP(o, ObjectCreatedBy);
		hs.Add("object flags", (uint32)((o->bIsPickup & 1) | (o->bPickupObjWithMessage & 1) << 1 | (o->bOutOfStock & 1) << 2 |
			(o->bGlassCracked & 1) << 3 | (o->bGlassBroken & 1) << 4 | (o->bHasBeenDamaged & 1) << 5 | (o->bUseVehicleColours & 1) << 6));
		PUTP(o, m_nBonusValue); PUTP(o, m_fCollisionDamageMultiplier); PUTP(o, m_nCollisionDamageEffect);
		PUTP(o, m_nSpecialCollisionResponseCases); PUTP(o, m_bCameraToAvoidThisObject); PUTP(o, m_nEndOfLifeTime); PUTP(o, m_nRefModelIndex);
		PUTREF(o, m_pCurSurface); PUTREF(o, m_pCollidingEntity); PUTP(o, m_colour1); PUTP(o, m_colour2);
	}
}

template<class Pool> static void
StateOfFixed(StateHasher &hs, Pool *pool, int32 from)
{
	uint64 bits = 0;
	for(int32 i = 0; i < pool->GetSize(); i++){
		CEntity *e = pool->GetSlot(i);
		bits = bits << 16 | (e ? (uint16)(e->GetModelIndex() << 4 | e->bUsesCollision << 3 | e->bIsVisible << 2 | e->bRenderDamaged << 1 | 1) : 0);
		if(i % 4 == 3 || i == pool->GetSize() - 1){
			hs.slot = from + i;
			hs.Add("model,bUsesCollision,bIsVisible,bRenderDamaged", bits);
			bits = 0;
		}
	}
}

static void
StateOfBuildings(StateHasher &hs)
{
	StateOfFixed(hs, CPools::GetBuildingPool(), 0);
	StateOfFixed(hs, CPools::GetTreadablePool(), 10000);
	StateOfFixed(hs, CPools::GetDummyPool(), 20000);
}

static void
StateOfWeather(StateHasher &hs)
{
#define S(field) PUTS(CWeather, field);
	S(WeatherTypeInList) S(ForcedWeatherType) S(LightningFlash) S(LightningBurst) S(LightningStart) S(LightningFlashLastChange)
	S(WhenToPlayLightningSound) S(LightningDuration) S(Foggyness) S(CloudCoverage) S(Rain) S(WetRoads) S(Rainbow) S(bScriptsForceRain)
	S(Stored_StateStored) S(Stored_InterpolationValue) S(Stored_OldWeatherType) S(Stored_NewWeatherType) S(Stored_Rain)
#undef S
	for(int32 i = 0; i < NUM_RAIN_STREAKS; i++){
		const tRainStreak &s = Streaks[i];
		if(s.timer == 0)
			continue;
		hs.Slot(i);
		PUT(s, position); PUT(s, direction); PUT(s, timer);
	}
	PUTS(CClock, ms_Stored_nGameClockHours); PUTS(CClock, ms_Stored_nGameClockMinutes); PUTS(CClock, ms_Stored_nGameClockSeconds);
	PUTS(CClock, ms_nMillisecondsPerGameMinute); PUTS(CClock, ms_nLastClockTick); PUTS(CClock, ms_bClockHasBeenStored);
}

static void
StateOfColours(StateHasher &hs)
{
#define S(get) hs.Add(#get, CTimeCycle::Get##get());
	S(AmbientRed) S(AmbientGreen) S(AmbientBlue) S(DirectionalRed) S(DirectionalGreen) S(DirectionalBlue) S(SkyTopRed) S(SkyTopGreen)
	S(SkyTopBlue) S(SkyBottomRed) S(SkyBottomGreen) S(SkyBottomBlue) S(SunCoreRed) S(SunCoreGreen) S(SunCoreBlue) S(SunCoronaRed)
	S(SunCoronaGreen) S(SunCoronaBlue) S(SunSize) S(SpriteBrightness) S(SpriteSize) S(ShadowStrength) S(LightShadowStrength)
	S(LightOnGroundBrightness) S(FarClip) S(FogStart) S(LowCloudsRed) S(LowCloudsGreen) S(LowCloudsBlue) S(FluffyCloudsTopRed)
	S(FluffyCloudsTopGreen) S(FluffyCloudsTopBlue) S(FluffyCloudsBottomRed) S(FluffyCloudsBottomGreen) S(FluffyCloudsBottomBlue)
	S(FogRed) S(FogGreen) S(FogBlue) S(FogReduction) S(SunDirection) S(ShadowFrontX) S(ShadowFrontY) S(ShadowSideX) S(ShadowSideY)
	S(ShadowDisplacementX) S(ShadowDisplacementY)
#undef S
}

static void
StateOfPlayer(StateHasher &hs)
{
	const CPlayerInfo &p = CWorld::Players[CWorld::PlayerInFocus];
	hs.Ref("m_pPed", p.m_pPed); hs.Ref("m_pRemoteVehicle", p.m_pRemoteVehicle); hs.Ref("m_pVehicleEx", p.m_pVehicleEx);
	hs.Ref("m_pHooker", p.m_pHooker);
	PUT(p, m_nVisibleMoney); PUT(p, m_nCollectedPackages); PUT(p, m_nTotalPackages); PUT(p, m_nLastBumpPlayerCarTimer); PUT(p, m_nUnusedTaxiTimer);
	PUT(p, m_bUnusedTaxiThing); PUT(p, m_nNextSexFrequencyUpdateTime); PUT(p, m_nNextSexMoneyUpdateTime); PUT(p, m_nSexFrequency);
	PUT(p, m_WBState); PUT(p, m_nWBTime); PUT(p, m_bInRemoteMode); PUT(p, m_nTimeLostRemoteCar); PUT(p, m_nTimeLastHealthLoss);
	PUT(p, m_nTimeLastArmourLoss); PUT(p, m_nTimeTankShotGun); PUT(p, m_nUpsideDownCounter); PUT(p, m_nTrafficMultiplier); PUT(p, m_fRoadDensity);
	PUT(p, m_nPreviousTimeRewardedForExplosion); PUT(p, m_nExplosionsSinceLastReward); PUT(p, m_bInfiniteSprint); PUT(p, m_bFastReload);
	PUT(p, m_bGetOutOfJailFree); PUT(p, m_bGetOutOfHospitalFree);
#define S(field) PUTS(CRestart, field);
	S(OverrideHospitalLevel) S(OverridePoliceStationLevel) S(bFadeInAfterNextArrest) S(bFadeInAfterNextDeath) S(bOverrideRestart)
	S(OverridePosition) S(OverrideHeading) S(HospitalRestartPoints) S(HospitalRestartHeadings) S(NumberOfHospitalRestarts)
	S(PoliceRestartPoints) S(PoliceRestartHeadings) S(NumberOfPoliceRestarts)
#undef S
}

static void
StateOfMessage(StateHasher &hs, const tMessage &m)
{
	hs.Text("m_pText", m.m_pText);
	if(m.m_pText == nil)
		return;
	PUT(m, m_nFlag); PUT(m, m_nTime); PUT(m, m_nStartTime); PUT(m, m_nNumber);
	hs.Text("m_pString", m.m_pString);
}

static void
StateOfMessages(StateHasher &hs)
{
	for(int32 i = 0; i < NUMBRIEFMESSAGES; i++){
		hs.Slot(i);
		StateOfMessage(hs, CMessages::BriefMessages[i]);
	}
	for(int32 i = 0; i < NUMBIGMESSAGES; i++)
		for(int32 j = 0; j < 4; j++){
			hs.Slot(100 + i*10 + j);
			StateOfMessage(hs, CMessages::BIGMessages[i].m_Stack[j]);
		}
	for(int32 i = 0; i < NUMPREVIOUSBRIEFS; i++){
		const tPreviousBrief &b = CMessages::PreviousBriefs[i];
		hs.Slot(200 + i);
		hs.Text("brief.m_pText", b.m_pText);
		if(b.m_pText){
			hs.Add("brief.m_nNumber", b.m_nNumber);
			hs.Text("brief.m_pString", b.m_pString);
		}
	}
}

static void
StateOfCamera(StateHasher &hs)
{
	const CCamera &c = TheCamera;
#define S(field) PUT(c, field);
	S(m_bCamDirectlyBehind) S(m_bCamDirectlyInFront) S(m_bCameraJustRestored) S(m_bcutsceneFinished) S(m_bCullZoneChecksOn)
	S(m_bFirstPersonBeingUsed) S(m_bIdleOn) S(m_bInATunnelAndABigVehicle) S(m_bPlayerIsInGarage) S(m_bJustCameOutOfGarage)
	S(m_bJust_Switched) S(m_bLookingAtPlayer) S(m_bLookingAtVector) S(m_bMoveCamToAvoidGeom) S(m_bObbeCinematicPedCamOn)
	S(m_bObbeCinematicCarCamOn) S(m_bRestoreByJumpCut) S(m_bUseNearClipScript) S(m_bStartInterScript) S(m_bStartingSpline)
	S(m_bTargetJustBeenOnTrain) S(m_bTargetJustCameOffTrain) S(m_bUseTransitionBeta) S(m_bUseScriptZoomValuePed)
	S(m_bUseScriptZoomValueCar) S(m_bWaitForInterpolToFinish) S(m_bItsOkToLookJustAtThePlayer) S(m_bWantsToSwitchWidescreenOff)
	S(m_WideScreenOn) S(m_1rstPersonRunCloseToAWall) S(m_uiCamShakeStart) S(m_uiTransitionState) S(m_uiTimeTransitionStart)
	S(m_uiTransitionDuration) S(m_BlurType) S(m_motionBlur) S(WhoIsInControlOfTheCamera) S(CarZoomIndicator) S(CarZoomValue)
	S(CarZoomValueSmooth) S(LODDistMultiplier) S(GenerationDistMultiplier) S(m_fCamShakeForce) S(m_fCarZoomValueScript) S(m_fPedZoomValue)
	S(m_fPedZoomValueScript) S(m_fPedZoomValueSmooth) S(PedZoomIndicator) S(m_ScreenReductionPercentage) S(m_bFading) S(m_fFLOATingFade)
	S(m_iFadingDirection) S(m_iModeToGoTo) S(m_iTypeOfSwitch) S(m_vecFixedModeSource) S(m_vecFixedModeVector) S(m_vecGameCamPos)
#undef S
	hs.Ref("pTargetEntity", c.pTargetEntity);
	hs.Add("m_PlayerMode.Mode", c.m_PlayerMode.Mode); hs.Add("m_PlayerMode.Duration", c.m_PlayerMode.Duration);
	hs.Add("PlayerWeaponMode.Mode", c.PlayerWeaponMode.Mode); hs.Add("PlayerWeaponMode.Duration", c.PlayerWeaponMode.Duration);
	for(int32 i = 0; i < 3; i++){
		const CCam &cam = c.Cams[i];
		hs.Slot(i);
		PUT(cam, Mode); PUT(cam, DirectionWasLooking); PUT(cam, LookingBehind); PUT(cam, LookingLeft); PUT(cam, LookingRight);
		PUT(cam, ResetStatics); PUT(cam, m_bCollisionChecksOn); PUT(cam, m_cvecCamFixedModeVector); PUT(cam, m_cvecCamFixedModeSource);
		hs.Ref("CamTargetEntity", cam.CamTargetEntity);
	}
}

static void
StateOfBlips(StateHasher &hs)
{
	for(int32 i = 0; i < NUMRADARBLIPS; i++){
		const sRadarTrace &b = CRadar::ms_RadarTrace[i];
		if(!b.m_bInUse)
			continue;
		hs.Slot(i);
		PUT(b, m_nColor); PUT(b, m_eBlipType); PUT(b, m_nEntityHandle); PUT(b, m_vec2DPos); PUT(b, m_vecPos); PUT(b, m_BlipIndex); PUT(b, m_bDim);
		PUT(b, m_Radius); PUT(b, m_wScale); PUT(b, m_eBlipDisplay); PUT(b, m_eRadarSprite);
	}
}

static void
StateOfEvents(StateHasher &hs)
{
	hs.Add("ms_nFirstFreeSlotIndex", *Open(FirstFreeEvent()));
	for(int32 i = 0; i < NUMEVENTS; i++){
		const CEvent &e = gaEvent[i];
		if(e.type == EVENT_NULL)
			continue;
		hs.Slot(i);
		PUT(e, type); PUT(e, entityType); PUT(e, entityRef); PUT(e, posn); PUT(e, timeout); PUT(e, state);
		hs.Ref("criminal", e.criminal);
	}
	const CAccident *accidents = gAccidentManager.*Open(AccidentsOf());
	for(int32 i = 0; i < NUM_ACCIDENTS; i++){
		const CAccident &a = accidents[i];
		if(a.m_pVictim == nil)
			continue;
		hs.Slot(100 + i);
		hs.Ref("m_pVictim", a.m_pVictim); PUT(a, m_nMedicsAttending); PUT(a, m_nMedicsPerformingCPR);
	}
}

// Which models and textures are loaded or asked for, in the order of the lists. Not the time of a load: the driver waits for it.
static void
StateOfStreaming(StateHasher &hs)
{
	for(int32 i = 0; i < NUMSTREAMINFO; i++){
		const CStreamingInfo &s = CStreaming::ms_aInfoForModel[i];
		if(s.m_loadState == STREAMSTATE_NOTLOADED && s.m_flags == 0)
			continue;
		hs.Slot(i);
		PUT(s, m_loadState); PUT(s, m_flags);
	}
	const CStreamingInfo *lists[2][2] = { { &CStreaming::ms_startLoadedList, &CStreaming::ms_endLoadedList },
		{ &CStreaming::ms_startRequestedList, &CStreaming::ms_endRequestedList } };
	for(int32 k = 0; k < 2; k++){
		hs.Slot(NUMSTREAMINFO + k);
		for(const CStreamingInfo *s = lists[k][0]->m_next; s && s != lists[k][1]; s = s->m_next)
			hs.Add("list", (int32)(s - CStreaming::ms_aInfoForModel));
	}
#define S(field) PUTS(CStreaming, field);
	S(ms_disableStreaming) S(ms_bLoadingBigModel) S(ms_numModelsRequested) S(ms_oldSectorX) S(ms_oldSectorY) S(ms_numVehiclesLoaded)
	S(ms_vehiclesLoaded) S(ms_lastVehicleDeleted) S(ms_numPriorityRequests) S(ms_hasLoadedLODs) S(ms_currentPedGrp) S(ms_lastCullZone)
	S(ms_loadedGangs) S(ms_loadedGangCars) S(ms_currentPedLoading)
#undef S
}

// What the game asks the sound card for. The sounds that play stand in the array of their channels.
static void
StateOfSounds(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_CHANNELS_GENERIC; i++){
		const tSound &s = AudioManager.m_asActiveSamples[i];
		if(s.m_nEntityIndex < 0)
			continue;
		hs.Slot(i);
		PUT(s, m_nCounter); PUT(s, m_nSampleIndex); PUT(s, m_nBankIndex); PUT(s, m_bIs2D); PUT(s, m_nPriority); PUT(s, m_nFrequency);
		PUT(s, m_nVolume); PUT(s, m_fDistance); PUT(s, m_nLoopCount); PUT(s, m_fSpeedMultiplier); PUT(s, m_MaxDistance); PUT(s, m_bStatic);
		PUT(s, m_bReverb); PUT(s, m_nPan); PUT(s, m_nFinalPriority); PUT(s, m_nVolumeChange);
		if(!s.m_bIs2D)
			PUT(s, m_vecPos);
#ifndef GTA_PS2
		PUT(s, m_nLoopStart); PUT(s, m_nLoopEnd);
#endif
#ifdef EXTERNAL_3D_SOUND
		PUT(s, m_nEmittingVolume);
#endif
	}
}

// What the column of the camera does not have: it was recorded before.
static void
StateOfFades(StateHasher &hs)
{
	const CCamera &c = TheCamera;
#define S(field) PUT(c, field);
	S(m_bMusicFading) S(m_bIgnoreFadingStuffForMusic) S(m_fFLOATingFadeMusic) S(m_fTimeToFadeOut) S(m_fTimeToFadeMusic)
	S(m_iMusicFadingDirection) S(m_uiFadeTimeStartedMusic) S(SoundDistUp) S(SoundDistLeft) S(SoundDistRight)
	S(SoundDistUpAsRead) S(SoundDistLeftAsRead) S(SoundDistRightAsRead)
	S(SoundDistUpAsReadOld) S(SoundDistLeftAsReadOld) S(SoundDistRightAsReadOld)
#undef S
	for(int32 i = 0; i < 3; i++){
		const CCam &cam = c.Cams[i];
		hs.Slot(i);
		PUT(cam, FOV); PUT(cam, FOVSpeed); PUT(cam, m_fCloseInPedHeightOffset); PUT(cam, m_fCloseInCarHeightOffset);
		PUT(cam, m_fPedBetweenCameraHeightOffset);
	}
}

static void (*const gStateOf[NUM_STATE_KINDS])(StateHasher &hs) = {
	StateOfShadows, StateOfSkidmarks, StateOfParticles, StateOfRubbish, StateOfGlass, StateOfCoronas, StateOfLights, StateOfMarkers,
	StateOfPickups, StateOfProjectiles, StateOfShots, StateOfFires, StateOfExplosions, StateOfEffects,
	StateOfGarages, StateOfCranes, StateOfCarGens, StateOfPhones, StateOfRoads, StateOfDarkel, StateOfStats, StateOfZones, StateOfPopulation,
	StateOfPeds, StateOfPolice, StateOfVehicles, StateOfObjects, StateOfBuildings, StateOfWeather, StateOfColours, StateOfPlayer,
	StateOfMessages, StateOfCamera, StateOfBlips, StateOfEvents,
	StateOfStreaming, StateOfSounds, StateOfFades
};

// what these commands may change
void
HashCommandEffects(void)
{
	static const eStateKind kinds[] = { STATE_CORONAS, STATE_LIGHTS, STATE_PICKUPS, STATE_FIRES, STATE_EXPLOSIONS, STATE_GARAGES,
		STATE_CRANES, STATE_PHONES, STATE_DARKEL, STATE_ZONES, STATE_POPULATION, STATE_PEDS, STATE_POLICE, STATE_VEHICLES,
		STATE_OBJECTS, STATE_WEATHER, STATE_PLAYER, STATE_MESSAGES, STATE_CAMERA };
	CPlayerPed *player = FindPlayerPed();
	for(int32 i = 0; i < ARRAY_SIZE(kinds); i++){
		StateHasher hs(gStateNames[kinds[i]]);
		hs.names = false;
		gStateOf[kinds[i]](hs);
		gOpHash.U64(hs.h);
	}
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++){ // is it in the world?
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		gOpHash.I32(ped && ped->m_entryInfoList.first);
	}
	gOpHash.F(player->m_fHealth);
	gOpHash.I32(CPad::GetPad(0)->bApplyBrakes);
	gOpHash.I32(CGarages::BombsAreFree);
	gOpHash.I32(CRestart::bOverrideRestart);
	gOpHash.F(CRestart::OverridePosition.x);
	gOpHash.F(CRestart::OverridePosition.z);
	gOpHash.F(CRestart::OverrideHeading);
	gOpHash.I32(CClock::ms_Stored_nGameClockHours*60 + CClock::ms_Stored_nGameClockMinutes);
	const intro_text_line &line = CTheScripts::IntroTextLines[0];
	gOpHash.F(line.m_fAtX);
	gOpHash.F(line.m_fAtY);
	gOpHash.Bytes(line.m_Text, sizeof(line.m_Text));
	const intro_text_line &next = CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame];
	const float sizes[] = { next.m_fScaleX, next.m_fScaleY, next.m_fWrapX, next.m_fCenterSize };
	const int32 looks[] = { next.m_sColor.r, next.m_sColor.g, next.m_sColor.b, next.m_sColor.a, next.m_sBackgroundColor.r,
		next.m_sBackgroundColor.g, next.m_sBackgroundColor.b, next.m_sBackgroundColor.a, next.m_bJustify, next.m_bCentered,
		next.m_bBackground, next.m_bBackgroundOnly, next.m_bTextProportional, next.m_nFont };
	gOpHash.Bytes(sizes, sizeof(sizes));
	gOpHash.Bytes(looks, sizeof(looks));
	gOpHash.I32(player->bIsVisible);
	gOpHash.F(player->m_fArmour);
	gOpHash.I32(CGarages::RespraysAreFree);
	for(int32 i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++)
		if(ThePaths.m_pathNodes[i].bDisabled)
			gOpHash.I32(i);
}

void
OpenState(void)
{
	if(!gWantState)
		return;
	char path[280];
	snprintf(path, sizeof(path), "%s.state.csv", gTracePath);
	gState = fopen(path, "w");
	if(gState){
		fputs("frame", gState);
		for(int32 i = 0; i < NUM_STATE_KINDS; i++)
			fprintf(gState, ",%s", gStateNames[i]);
		fputc('\n', gState);
	}
	if(gFieldsTo >= gFieldsFrom){
		snprintf(path, sizeof(path), "%s.fields.txt", gTracePath);
		gFields = fopen(path, "w");
	}
}

void
WriteState(void)
{
	if(gState == nil)
		return;
	fprintf(gState, "%d", gFrame);
	for(int32 i = 0; i < NUM_STATE_KINDS; i++){
		StateHasher hs(gStateNames[i]);
		gStateOf[i](hs);
		fprintf(gState, ",%08x", (uint32)(hs.h ^ hs.h >> 32));
	}
	fputc('\n', gState);
	fflush(gState); // readable up to the last frame if the game crashes, as the trace
}

} // namespace harness

#endif
