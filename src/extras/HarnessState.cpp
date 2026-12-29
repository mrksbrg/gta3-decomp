#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessState.h"

namespace harness {

// <trace>.state.csv (-harness-state): what no column of the trace holds. One hash for each kind of thing
// and frame, so that a difference names its kind. Only entries in use, and never a pointer: a pointer
// counts as the pool and the slot it points to. What is left out, and why, stands in
// tools/replay_harness/README.md. -harness-state=FROM:TO also writes, for these frames, every field by
// its name to <trace>.fields.txt.
FILE *gState, *gFields;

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

int32
AccidentIndex(const CAccident *accident)
{
	const CAccident *first = gAccidentManager.*Open(AccidentsOf());
	return accident == nil ? -1 : accident >= first && accident < first + NUM_ACCIDENTS ? (int32)(accident - first) : -2;
}

// The address is only compared, never read: it may be of something that is gone. With only32 it is its last 32 bits.
struct SlotFinder
{
	uintptr p;
	bool only32;
	bool found;
	uint64 best;
	SlotFinder(uintptr address, bool last32) : p(address), only32(last32), found(false), best(0) {}

	// The last 32 bits of an address can lie in two of these by chance, about once in a hundred plays. Then the one
	// whose thing begins closest before the number is meant, because the game adds only small numbers to an address.
	bool IsDone(void) const { return found && !only32; }
	void Take(int32 number, uintptr slot, uintptr inside) {
		if(found && inside >= (best & 0xffff))
			return;
		best = (uint64)number << 48 | (uint64)slot << 16 | inside;
		found = true;
	}
	void Try(int32 number, const void *base, size_t size, size_t count) {
		if(IsDone() || base == nil)
			return;
		uintptr offset = only32 ? (uint32)((uint32)p - (uint32)(uintptr)base) : p - (uintptr)base;
		if(offset < size * count)
			Take(number, offset / size, offset % size);
	}
	template<class Pool, class Entries> void TryPool(int32 number, Pool *pool, Entries Pool::*entries) {
		Try(number, pool->*entries, pool->GetMaxEntrySize(), pool->GetSize());
	}
};

uint64
SlotOf(uintptr p, bool only32)
{
	if(p == 0)
		return 0;
	SlotFinder slot(p, only32);
	slot.TryPool(1, CPools::GetPedPool(), Open(PedPoolBase()));
	slot.TryPool(2, CPools::GetVehiclePool(), Open(VehiclePoolBase()));
	slot.TryPool(3, CPools::GetObjectPool(), Open(ObjectPoolBase()));
	slot.TryPool(4, CPools::GetBuildingPool(), Open(BuildingPoolBase()));
	slot.TryPool(5, CPools::GetTreadablePool(), Open(TreadablePoolBase()));
	slot.TryPool(6, CPools::GetDummyPool(), Open(DummyPoolBase()));
	slot.Try(7, gFireManager.m_aFires, sizeof(CFire), NUM_FIRES);
	slot.Try(8, ThePaths.m_pathNodes, sizeof(CPathNode), NUM_PATHNODES);
	if(slot.found)
		return slot.best;
	return only32 && p < 0x10000 ? p : ~0ULL; // a number that is no address, or something else
}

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
StateOfStoredShadows(StateHasher &hs)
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
}

static void
StateOfStaticShadows(StateHasher &hs)
{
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
}

static void
StateOfPermanentShadows(StateHasher &hs)
{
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
StateOfShadows(StateHasher &hs)
{
	StateOfStoredShadows(hs);
	StateOfStaticShadows(hs);
	StateOfPermanentShadows(hs);
}

static void
StateOfSkidmarkPoints(StateHasher &hs, const CSkidmark &s)
{
	for(int32 j = 0; j <= s.m_last && j < SKIDMARK_LENGTH; j++){
		hs.Add("m_pos", s.m_pos[j]);
		if(j > 0)
			hs.Add("m_side", s.m_side[j]);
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
		StateOfSkidmarkPoints(hs, s);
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

static int32
CoronaTexture(const CRegisteredCorona &c)
{
	int32 texture = -1;
	for(int32 t = 0; t < 9; t++)
		if(c.texture == gpCoronaTexture[t])
			texture = t;
	return texture;
}

static void
StateOfCoronaTrail(StateHasher &hs, const CRegisteredCorona &c)
{
	for(int32 j = 0; j < 6; j++)
		if(c.hasValue[j]){
			hs.Add("prevX", c.prevX[j]); hs.Add("prevY", c.prevY[j]);
			hs.Add("prevRed", c.prevRed[j]); hs.Add("prevGreen", c.prevGreen[j]); hs.Add("prevBlue", c.prevBlue[j]);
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
		hs.Add("texture", CoronaTexture(c));
		PUT(c, lastLOScheck); PUT(c, red); PUT(c, green); PUT(c, blue); PUT(c, alpha); PUT(c, fadeAlpha); PUT(c, coors); PUT(c, size);
		PUT(c, someAngle); PUT(c, registeredThisFrame); PUT(c, drawDist); PUT(c, flareType); PUT(c, reflection);
		PUT(c, renderReflection); PUT(c, heightAboveRoad);
		hs.Add("flags", (uint32)(c.LOScheck | c.offScreen << 1 | c.firstUpdate << 2 | c.drawStreak << 3 | c.sightClear << 4));
		StateOfCoronaTrail(hs, c);
	}
}

static void
StateOfPointLights(StateHasher &hs)
{
	for(int32 i = 0; i < NUMPOINTLIGHTS; i++){
		const CRegisteredPointLight &l = CPointLights::aLights[i];
		hs.Slot(i);
		PUT(l, coors); PUT(l, dir); PUT(l, radius); PUT(l, red); PUT(l, green); PUT(l, blue); PUT(l, type); PUT(l, fogType);
		PUT(l, castExtraShadows);
	}
}

static void
StateOfBrightLights(StateHasher &hs)
{
	for(int32 i = 0; i < NUMBRIGHTLIGHTS; i++){
		const CBrightLight &l = (*Open(BrightLightsOf()))[i];
		hs.Slot(100 + i);
		PUT(l, m_pos); PUT(l, m_up); PUT(l, m_side); PUT(l, m_front); PUT(l, m_camDist); PUT(l, m_type); PUT(l, m_red); PUT(l, m_green);
		PUT(l, m_blue);
	}
}

static void
StateOfShinyTexts(StateHasher &hs)
{
	for(int32 i = 0; i < NUMSHINYTEXTS; i++){
		const CShinyText &t = (*Open(ShinyTextsOf()))[i];
		hs.Slot(200 + i);
		PUT(t, m_verts); PUT(t, m_texCoords); PUT(t, m_camDist); PUT(t, m_type); PUT(t, m_red); PUT(t, m_green); PUT(t, m_blue);
	}
}

static void
StateOfStreakEnds(StateHasher &hs, const CRegisteredMotionBlurStreak &s)
{
	for(int32 j = 0; j < 3; j++)
		if(s.m_isValid[j]){
			hs.Add("m_pos1", s.m_pos1[j]);
			hs.Add("m_pos2", s.m_pos2[j]);
		}
}

static void
StateOfStreaks(StateHasher &hs)
{
	for(int32 i = 0; i < NUMMBLURSTREAKS; i++){
		const CRegisteredMotionBlurStreak &s = (*Open(StreaksOf()))[i];
		if(s.m_id == 0)
			continue;
		hs.Slot(300 + i);
		hs.Id("m_id", (uint32)s.m_id);
		PUT(s, m_red); PUT(s, m_green); PUT(s, m_blue); PUT(s, m_isValid);
		StateOfStreakEnds(hs, s);
	}
}

static void
StateOfAntennas(StateHasher &hs)
{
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
StateOfLights(StateHasher &hs)
{
	StateOfPointLights(hs);
	StateOfBrightLights(hs);
	StateOfShinyTexts(hs);
	StateOfStreaks(hs);
	StateOfAntennas(hs);
}

static void
StateOf3dMarkers(StateHasher &hs)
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
}

static void
StateOfWaterSegments(StateHasher &hs, const CWaterCannon &w)
{
	for(int32 j = 0; j < CWaterCannon::NUM_SEGMENTPOINTS; j++)
		if(w.m_abUsed[j]){
			hs.Add("m_avecPos", w.m_avecPos[j]);
			hs.Add("m_avecVelocity", w.m_avecVelocity[j]);
		}
}

static void
StateOfWaterCannons(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_WATERCANNONS; i++){
		const CWaterCannon &w = CWaterCannons::aCannons[i];
		if(w.m_nId == 0)
			continue;
		hs.Slot(100 + i);
		hs.Id("cannon.m_nId", w.m_nId);
		PUT(w, m_nCur); PUT(w, m_nTimeCreated); PUT(w, m_abUsed);
		StateOfWaterSegments(hs, w);
	}
}

static void
StateOfMoneyMessages(StateHasher &hs)
{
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
StateOfMarkers(StateHasher &hs)
{
	StateOf3dMarkers(hs);
	StateOfWaterCannons(hs);
	StateOfMoneyMessages(hs);
}

static void
StateOfPickupsInUse(StateHasher &hs)
{
	for(int32 i = 0; i < NUMPICKUPS; i++){
		const CPickup &p = CPickups::aPickUps[i];
		if(p.m_eType == PICKUP_NONE)
			continue;
		hs.Slot(i);
		PUT(p, m_eType); PUT(p, m_bRemoved); PUT(p, m_nQuantity); PUT(p, m_nTimer); PUT(p, m_eModelIndex); PUT(p, m_nIndex); PUT(p, m_vecPos);
		hs.Ref("m_pObject", p.m_pObject);
	}
}

static void
StateOfPacManPickups(StateHasher &hs)
{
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
StateOfPickups(StateHasher &hs)
{
	PUTS(CPickups, bPickUpcamActivated); PUTS(CPickups, StaticCamCoors); PUTS(CPickups, StaticCamStartTime);
	hs.Ref("pPlayerVehicle", CPickups::pPlayerVehicle);
	hs.Add("aPickUpsCollected", *Open(CollectedOf()));
	hs.Add("CollectedPickUpIndex", *Open(CollectedIndex()));
	StateOfPickupsInUse(hs);
	hs.Add("PillsEatenInRace", *Open(PillsEaten()));
	hs.Add("bPMActive", *Open(PacManActive()));
	StateOfPacManPickups(hs);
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
StateOfBullets(StateHasher &hs)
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
}

static void
StateOfShotInfos(StateHasher &hs)
{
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
StateOfShots(StateHasher &hs)
{
	StateOfBullets(hs);
	StateOfShotInfos(hs);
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
StateOfZoneInfos(StateHasher &hs)
{
	for(int32 i = 0; i < *Open(ZoneInfoCount()); i++){
		const CZoneInfo &z = (*Open(ZoneInfosOf()))[i];
		hs.Slot(i);
		PUT(z, carDensity); PUT(z, carThreshold); PUT(z, copThreshold); PUT(z, gangThreshold); PUT(z, pedDensity); PUT(z, copDensity);
		PUT(z, gangDensity); PUT(z, pedGroup);
	}
}

static void
StateOfGangs(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_GANGS; i++){
		const CGangInfo &g = (*Open(GangsOf()))[i];
		hs.Slot(i);
		PUT(g, m_nVehicleMI); PUT(g, m_nPedModelOverride); PUT(g, m_Weapon1); PUT(g, m_Weapon2);
	}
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
	StateOfZoneInfos(hs);
	StateOfGangs(hs);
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
StateOfBriefMessages(StateHasher &hs)
{
	for(int32 i = 0; i < NUMBRIEFMESSAGES; i++){
		hs.Slot(i);
		StateOfMessage(hs, CMessages::BriefMessages[i]);
	}
}

static void
StateOfBigMessages(StateHasher &hs)
{
	for(int32 i = 0; i < NUMBIGMESSAGES; i++)
		for(int32 j = 0; j < 4; j++){
			hs.Slot(100 + i*10 + j);
			StateOfMessage(hs, CMessages::BIGMessages[i].m_Stack[j]);
		}
}

static void
StateOfPreviousBriefs(StateHasher &hs)
{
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
StateOfMessages(StateHasher &hs)
{
	StateOfBriefMessages(hs);
	StateOfBigMessages(hs);
	StateOfPreviousBriefs(hs);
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
StateOfEventList(StateHasher &hs)
{
	for(int32 i = 0; i < NUMEVENTS; i++){
		const CEvent &e = gaEvent[i];
		if(e.type == EVENT_NULL)
			continue;
		hs.Slot(i);
		PUT(e, type); PUT(e, entityType); PUT(e, entityRef); PUT(e, posn); PUT(e, timeout); PUT(e, state);
		hs.Ref("criminal", e.criminal);
	}
}

static void
StateOfAccidents(StateHasher &hs)
{
	for(int32 i = 0; i < NUM_ACCIDENTS; i++){
		const CAccident &a = (gAccidentManager.*Open(AccidentsOf()))[i];
		if(a.m_pVictim == nil)
			continue;
		hs.Slot(100 + i);
		hs.Ref("m_pVictim", a.m_pVictim); PUT(a, m_nMedicsAttending); PUT(a, m_nMedicsPerformingCPR);
	}
}

static void
StateOfEvents(StateHasher &hs)
{
	hs.Add("ms_nFirstFreeSlotIndex", *Open(FirstFreeEvent()));
	StateOfEventList(hs);
	StateOfAccidents(hs);
}

static void
StateOfModelsLoaded(StateHasher &hs)
{
	for(int32 i = 0; i < NUMSTREAMINFO; i++){
		const CStreamingInfo &s = CStreaming::ms_aInfoForModel[i];
		if(s.m_loadState == STREAMSTATE_NOTLOADED && s.m_flags == 0)
			continue;
		hs.Slot(i);
		PUT(s, m_loadState); PUT(s, m_flags);
	}
}

static void
StateOfStreamingLists(StateHasher &hs)
{
	const CStreamingInfo *lists[2][2] = { { &CStreaming::ms_startLoadedList, &CStreaming::ms_endLoadedList },
		{ &CStreaming::ms_startRequestedList, &CStreaming::ms_endRequestedList } };
	for(int32 k = 0; k < 2; k++){
		hs.Slot(NUMSTREAMINFO + k);
		for(const CStreamingInfo *s = lists[k][0]->m_next; s && s != lists[k][1]; s = s->m_next)
			hs.Add("list", (int32)(s - CStreaming::ms_aInfoForModel));
	}
}

// Which models and textures are loaded or asked for, in the order of the lists. Not the time of a load: the driver waits for it.
static void
StateOfStreaming(StateHasher &hs)
{
	StateOfModelsLoaded(hs);
	StateOfStreamingLists(hs);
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

static void
HashPedsInWorld(void)
{
	for(int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++){ // is it in the world?
		CPed *ped = CPools::GetPedPool()->GetSlot(i);
		gOpHash.I32(ped && ped->m_entryInfoList.first);
	}
}

static void
HashIntroText(void)
{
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
}

static void
HashClosedPaths(void)
{
	for(int32 i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++)
		if(ThePaths.m_pathNodes[i].bDisabled)
			gOpHash.I32(i);
}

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
	HashPedsInWorld();
	gOpHash.F(player->m_fHealth);
	gOpHash.I32(CPad::GetPad(0)->bApplyBrakes);
	gOpHash.I32(CGarages::BombsAreFree);
	gOpHash.I32(CRestart::bOverrideRestart);
	gOpHash.F(CRestart::OverridePosition.x);
	gOpHash.F(CRestart::OverridePosition.z);
	gOpHash.F(CRestart::OverrideHeading);
	gOpHash.I32(CClock::ms_Stored_nGameClockHours*60 + CClock::ms_Stored_nGameClockMinutes);
	HashIntroText();
	gOpHash.I32(player->bIsVisible);
	gOpHash.F(player->m_fArmour);
	gOpHash.I32(CGarages::RespraysAreFree);
	HashClosedPaths();
}

static void
WriteStateNames(void)
{
	fputs("frame", gState);
	for(int32 i = 0; i < NUM_STATE_KINDS; i++)
		fprintf(gState, ",%s", gStateNames[i]);
	fputc('\n', gState);
}

void
OpenState(void)
{
	if(!gWantState)
		return;
	char path[280];
	snprintf(path, sizeof(path), "%s.state.csv", gTracePath);
	gState = fopen(path, "w");
	if(gState)
		WriteStateNames();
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
