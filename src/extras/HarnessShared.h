#pragma once

// What the files of the replay harness share, see harness.h. Only they include it.

#ifdef REPLAY_HARNESS

#include "harness.h"
#include "GitSHA1.h"
#include "Pad.h"
#include "Pools.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "Object.h"
#include "World.h"
#include "PlayerInfo.h"
#include "Wanted.h"
#include "Script.h"
#include "Clock.h"
#include "Weather.h"
#include "Stats.h"
#include "Fluff.h"
#include "Glass.h"
#include "Camera.h"
#include "Renderer.h"
#include "Timer.h"
#include "Streaming.h"
#include "Frontend.h"
#include "PCSave.h"
#include "PlayerSkin.h"
#include "Particle.h"
#include "Radar.h"
#include "Hud.h"
#include "Messages.h"
#include "User.h"
#include "Darkel.h"
#include "Font.h"
#include "ControllerConfig.h"
#include "CutsceneMgr.h"
#include "GenericGameStorage.h"
#include "skeleton.h"
#include "WeaponInfo.h"
#include "ModelInfo.h"
#include "PathFind.h"
#include "ZoneCull.h"
#include "Zones.h"
#include "Collision.h"
#include "Automobile.h"
#include "Boat.h"
#include "HandlingMgr.h"
#include "CopPed.h"
#include "WaterLevel.h"
#include "Remote.h"
#include "Restart.h"
#include "ModelIndices.h"
#include "PointLights.h"
#include "Population.h"
#include "Shadows.h"
#include "PedPlacement.h"
#include "Gangs.h"
#include "Train.h"
#include "PedRoutes.h"
#include "Plane.h"
#include "Heli.h"
#include "Explosion.h"
#include "main.h"
#include "General.h"
#include "DMAudio.h"
#include "AnimBlendAssociation.h"
#include "RpAnimBlend.h"
#include "Garages.h"
#include "Pickups.h"
#include "Phones.h"
#include "CarGen.h"
#include "ParticleObject.h"
#include "Restart.h"
#include "Text.h"
#include "RoadBlocks.h"
#include "BulletInfo.h"
#include "Fire.h"
#include "EmergencyPed.h"
#include "CarAI.h"
#include "AnimManager.h"

#include "TxdStore.h"
#include "Garages.h"
#include "SceneEdit.h"
#include "ScriptCommands.h"
#include "Credits.h"
#include "FileMgr.h"
#include "AudioManager.h"
#include "AudioScriptObject.h"
#include "Accident.h"
#include "Antennas.h"
#include "Bridge.h"
#include "CarCtrl.h"
#include "Coronas.h"
#include "Cranes.h"
#include "EventList.h"
#include "Projectile.h"
#include "ProjectileInfo.h"
#include "Rubbish.h"
#include "ShotInfo.h"
#include "Skidmarks.h"
#include "SpecialFX.h"
#include "Timecycle.h"
#include "WaterCannon.h"
#include <type_traits>
#include <vector>
#include <algorithm>
#include <string>

#ifdef USE_PS2_RAND
extern unsigned long long myrand_seed;
#else
extern unsigned long int myrand_seed;
#endif
extern bool gbNoMovies;

#ifdef _WIN32
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "dbghelp.lib")
#endif

extern int32 *pControlEdit; // of the menu: the key or the name that is being typed
extern char *pEditString;
extern uint16 *pTempArrayIndices;
extern int TempEntityIndicesUsed;
extern int32 NumTestPoints;
extern CVector aTestPoints[100];
extern CPlaneInterpolationLine aPlaneLineBits[6];
extern float TotalDurationOfFlightPath;
extern CScrollBar aScrollBars[11];
extern CTowerClock aTowerClocks[2];
extern CDigitalClock aDigitalClocks[3];
extern "C" void *__imp_MessageBoxA;
extern CBulletInfo gaBulletInfo[];
extern CShotInfo gaShotInfo[NUMSHOTINFOS];
extern tRainStreak Streaks[NUM_RAIN_STREAKS];

#ifdef LIBRW
extern void (*gHarnessDraw2DHook)(int primType, const void *vertices, int numVertices, int vertexSize, const void *indices, int numIndices);
#endif

namespace harness {}
using namespace harness; // for CHarness; everything else stands in the namespace, so that no name can meet one of the game

namespace harness {

// ---------------------------------------------------------------------------
// Hashing: FNV-1a 64 over values only (never pointers), so traces compare across
// builds and address-space layouts.
// ---------------------------------------------------------------------------

struct Hasher
{
	uint64 h;
	Hasher(void) : h(0xcbf29ce484222325ULL) {}
	void Bytes(const void *p, size_t n) {
		const uint8 *b = (const uint8*)p;
		for(size_t i = 0; i < n; i++){
			h ^= b[i];
			h *= 0x100000001b3ULL;
		}
	}
	void U32(uint32 v) { Bytes(&v, sizeof(v)); }
	void I32(int32 v) { Bytes(&v, sizeof(v)); }
	void U64(uint64 v) { Bytes(&v, sizeof(v)); }
	void F(float v) { Bytes(&v, sizeof(v)); }
	void Vec(const CVector &v) { F(v.x); F(v.y); F(v.z); }
	void Mat(const CMatrix &m) { Vec(m.GetRight()); Vec(m.GetForward()); Vec(m.GetUp()); Vec(m.GetPosition()); }
};

// ---------------------------------------------------------------------------
// Input generator: open loop (never reads game state), seeded, xorshift64*.
// ---------------------------------------------------------------------------

enum eAction
{
	ACT_IDLE,
	ACT_MOVE,
	ACT_SPRINT,
	ACT_CAMERA,
	ACT_ENTER_EXIT,
	ACT_FIRE,
	ACT_JUMP_BRAKE,
	ACT_TARGET,
	ACT_REVERSE,
	ACT_WEAPON,
	ACT_CAMERA_MODE,	// Select: cycle camera views (on foot and in vehicles)
	ACT_LOOK,		// shoulder 2 buttons (look left/right/behind in a car), L3 (behind on foot)
	// Only with the "input=" scenario words. They stay at the end of the list with weight 0,
	// so that every other scenario draws the same sequence as before.
	ACT_LOOK_BEHIND,	// R3 held: look behind on foot
	ACT_AIM,		// aim held while the mouse moves, with the zoom buttons and single shots
	ACT_STICK,		// right stick far out while standing
	ACT_DRIVEBY,		// in a car: look left or right and fire, a second each, while driving
	NUM_ACTIONS
};

struct GenState
{
	uint64 s;
	int32 action;
	int32 remaining;
	int32 age;
	int16 stickX, stickY;
	float mouseX, mouseY;
};
extern GenState gGen;

// "views": looks behind from eight directions, with the camera behind and in front of the player, and
// then gives the camera to a script and back, as POINT_CAMERA_AT_... and RESTORE_CAMERA do.
enum { VIEW_LOOKS = 16, VIEW_LOOK_FRAMES = 30, VIEW_SCRIPTS = 8, VIEW_SCRIPT_FRAMES = 60,
	VIEW_CYCLE = VIEW_LOOKS*VIEW_LOOK_FRAMES + VIEW_SCRIPTS*VIEW_SCRIPT_FRAMES };

// "ambulance": when the first story mission lets go of the player, it is ended and the player put into
// an ambulance, where the button starts the ambulance mission of the story script. The ambulance is
// then put beside every patient and at the hospital in turn.
enum { AMBULANCE_WAIT = 150, AMBULANCE_DRIVE = 40 };

// "rolldoor": 40 frames of every 120 the driver's door stands open while nobody touches the controls,
// so the driver pulls it shut. "adrenaline": the player with bare hands and adrenaline hits a ped.
// With "brawl" the player only watches.
enum { ROLL_CYCLE = 120, ROLL_WAIT = 40, STRIKE_CYCLE = 100 };

// see UpdatePill
enum { PILL_WALK, PILL_RUN, PILL_SPRINT, PILL_BAT, PILL_PARTS, PILL_CYCLE = 200 };

// "smash": every 40 frames a car hits an object that breaks in one of the ways that the game knows,
// also those that no object in the game's data has.
struct Smash
{ const char *name; int32 effect; bool again; };
extern const Smash aSmashes[12];

// "opcodes": use it with "freeroam". The driver writes commands for scripts into the unused end of the script space and
// runs them one by one, as a script of the game would: nearly all commands that the missions of the other runs never
// reach. Every round uses other surroundings: the player and a ped on foot or in cars, places near or far, with a height
// or with the ground to look for, corners the other way round. The answers, the variables and how far the script has
// moved go into the hash. The letters of the arguments:
//   P p q v w o  the player, two peds, two cars and an object of this round    L0 G0  a local or global variable, >  a result
//   @1 @2 @3 @f  places, @xy @fxy without height, @A @b @a @a3 @far  areas     m  whether to show a marker
//   'M 'KEY      a model or a text's name     S  a script that ends at once    .  the end of a list
//   +c +p +h /3  only while the player or the ped is in a car, or Catalina's helicopter flies; only every third round
//   !3           only in the first three rounds
enum { OP_CALLS = 8, OP_LOCALS = NUM_LOCAL_VARS, OP_GLOBALS = 4, OP_STUB = SIZE_SCRIPT_SPACE - 1024, OP_CODE = OP_STUB + 16 };

extern char gTracePath[260];
extern bool gIdle;
extern bool gWantState;
extern int32 gFieldsFrom;
extern int32 gFieldsTo;
extern char gStartDir[260];
extern char gScenario[256];
extern int32 gScenarioFrame;
extern int8 gIslands;
extern FILE *gTrace;
extern int32 gFrame;

// the player, if on foot; with a number only in every such frame
inline CPlayerPed*
PlayerOnFoot(int32 every = 1)
{
	CPlayerPed *player = FindPlayerPed();
	return player && !player->bInVehicle && gFrame % every == 0 ? player : nil;
}

int32 ViewFrame(void); // how many frames ago the scenario began

// the player, if alive and past the first frames
inline CPlayerPed*
LivingPlayer(void)
{
	CPlayerPed *player = FindPlayerPed();
	return player && ViewFrame() >= 0 && !player->DyingOrDead() ? player : nil;
}

// one of the game's models that stays in memory; false if it cannot be loaded
inline bool
LoadModel(int32 model)
{
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	return CStreaming::HasModelLoaded(model);
}

inline bool
HasRoomForPeds(void)
{
	return CPools::GetPedPool()->GetNoOfUsedSpaces() <= CPools::GetPedPool()->GetSize() - 10;
}

// a car that the driver made; its reference makes the pointer nil
inline void
RemoveCar(CVehicle *car)
{
	if(car){
		CWorld::Remove(car);
		delete car;
	}
}

inline void
SetMoving(CPhysical *body)
{
	if(body->GetIsStatic()){
		body->SetIsStatic(false);
		body->AddToMovingList();
	}
}

inline void
WriteTurn(const char *what, int32 turn, bool ok)
{
	if(gTrace)
		fprintf(gTrace, "# %s %d at frame %d: %s\n", what, turn, gFrame, ok ? "ok" : "no room");
}

// the tools refuse a trace with this line
inline void
SceneFailed(const char *why)
{
	if(gTrace)
		fprintf(gTrace, "# scene: FAILED, %s\n", why);
}

inline void
WriteNoRoom(const char *what, int32 turn)
{
	if(gTrace)
		fprintf(gTrace, "# %s %d at frame %d: no room\n", what, turn, gFrame);
}

inline bool
IsTurnOfView(int32 frame, int32 every)
{
	return frame >= 0 && frame % every == 0;
}

int32 EntityRef(CEntity *e);
uint64 HashPeds(int32 &count);
uint64 HashVehicles(int32 &count);
uint64 HashObjects(int32 &count);
uint64 HashPlayer(void);
uint64 HashScript(void);
extern FILE *gDetail;
void WriteScriptDetail(void);
extern Hasher gAudioHash;
extern Hasher gDrawHash;
extern int32 gDrawCalls;
extern int32 gStackDrawFrame;
extern int32 gStackDrawCall;
#ifdef LIBRW
struct Draw2D // what the hook is told
{
	int primType;
	const void *vertices;
	int numVertices, vertexSize;
	const void *indices;
	int numIndices;
};
void HarnessDraw2D(const Draw2D &draw);
#endif
extern int32 gAudioRequests;
uint64 HashCamera(void);
extern Hasher gZoneHash;
extern bool gZones;
extern Hasher gCubeHash;
extern bool gCubes;
extern Hasher gSeatHash;
extern bool gSeats;
extern bool gScene;
extern bool gCredits;
extern bool gPhones;
void HashPhones(Hasher &hs);
extern bool gFiremen;
void HashFiremen(Hasher &hs);
extern bool gFatePassenger;
void HashSeats(Hasher &hs);
extern Hasher gObbeHash;
extern bool gObbe;
extern CPed *gWatchedPed;
extern bool gDents;
extern Hasher gDentHash;
extern bool gWounds;
extern Hasher gWoundHash;
extern bool gDeliver;
extern Hasher gDeliverHash;
extern bool gNudge;
extern Hasher gNudgeHash;
extern bool gLamps;
extern Hasher gLampHash;
extern bool gRamming;
extern Hasher gRamHash;
extern bool gBeside;
extern Hasher gBesideHash;
extern bool gPill;
extern Hasher gPillHash;
extern bool gBoxes;
extern Hasher gBoxHash;
extern bool gAlight;
extern Hasher gAlightHash;
extern bool gDrift;
extern Hasher gDriftHash;
extern Hasher gWordsHash;
extern Hasher gOpHash;
extern bool gOpcodes;
extern bool gCommands;
extern bool gButtons;
extern Hasher gButtonHash;
extern Hasher gVoiceHash;
extern bool gVoices;
extern bool gPlaces;
extern const char *gOpNow;
extern int32 gOpNowCommand;
extern bool gWords;
extern bool gRunOver;
extern bool gBullets;
extern bool gShots;
extern bool gBrawl;
void WatchPed(CPed *ped);
void HashWatchedPed(void);
extern Hasher gCamsHash;
extern bool gCams;
void HashScene(Hasher &hs);
uint64 HashWorld(void);
extern int32 aActionWeights[NUM_ACTIONS];
extern bool gMenuMode;
extern bool gTour;
extern CKeyboardState gKeys;
extern CKeyboardState gKeysBefore;
extern bool gUseKeys;
extern bool gMenuRare;
extern bool gMenuKeys;
extern bool gKeyWalk;
extern bool gProbe;
extern uint64 gAnswers;
extern bool gEchoes;
void MixEchoes(void);
extern bool gQuestions;
void AskQuestions(void);
extern bool gWidgets;
void UpdateWidgets(void);
extern bool gTexts;
void UpdateTexts(void);
void HoldDrawing(bool hold);
void ForgetPictures(void);
extern bool gMessages;
void SendMessages(void);
extern bool gDebugMenu;
void StartDebugMenu(void);
void GenDebugMenuFrame(CMouseControllerState &mouse);
void HashNumbers(void);
int32 GenRange(int32 lo, int32 hi);
void ProbeKeys(void);
extern bool gCheats;
void TypeCheats(void);
extern bool gViews;
extern bool gAmbulance;
extern bool gAskForCall;
extern bool gOnCall;
extern int32 gCallAge;
extern bool gRollDoor;
extern bool gStrikes;
void GenFrame(CControllerState &pad, CMouseControllerState &mouse);
bool ScenarioTeleport(CVector target);
bool ScenarioCar(const char *name);
bool FindDeepWater(const CVector &origin, CVector &spot);
bool ScenarioWeapon(const char *name);
extern bool gRemote;
extern int32 gRemoteBack;
extern int32 gRemoteSince;
bool GiveRemoteCar(void);
void UpdateRemote(void);
CPed* SpawnPed(ePedType type, int32 model, CVector pos);
CVector PlaceAround(CPed *ped, float dist, float angle);
extern bool gPeds;
void AddPedsInFront(void);
extern bool gFollowers;
extern bool gGang;
void UpdateGroup(void);
extern bool gTrain;
void UpdateTrain(void);
extern const eObjective aCrimeActs[2];
extern const eObjective aWalkActs[10];
extern const eObjective aCarActs[7];
extern const eObjective *gActs;
extern int32 gNumActs;
extern int32 gActNo;
CVehicle* SpawnParkedCar(int32 model, CVector pos);
extern bool gHud;
wchar* HudText(int32 i);
void NextHud(void);
extern bool gIcons;
void NextIcons(void);
void NextAct(void);
extern bool gHold;
extern int32 gHoldSlot;
void HoldWeapon(void);
extern int32 gPadMode;
extern float gWallSide;
void StandBesideWall(void);
extern bool gChase;
void UpdateChase(void);
extern bool gFate;
void UpdateFate(void);
void TurnPlayer(float heading);
void UpdateViews(void);
extern bool gRoofs;
void UpdateRoofs(void);
extern bool gInGarages;
void UpdateGarages(void);
void UpdateZones(void);
void UpdateCubes(void);
extern bool gPlanes;
void UpdatePlaneTime(void);
extern bool gHelis;
void UpdateHelis(void);
extern bool gMemory;
void UpdateMemory(void);
extern bool gFloor;
extern CPed *gFloorPeds[4];
CPed* PlaceFloorPed(int32 i, ePedType type, int32 model, float angle);
void UpdateFloor(void);
void UpdateSeats(void);
void UpdateCredits(void);
void UpdateScene(void);
void UpdatePhones(void);
void UpdateFiremen(void);
void UpdateObbe(void);
void UpdateCams(void);
CPed* AddPedAt(const CVector &pos);
extern bool gOpenDoors;
void UpdateOpenDoors(void);
void UpdateRollDoor(void);
void UpdateStrikes(void);
void UpdateBrawl(void);
void UpdateRunOver(void);
extern bool gSmash;
extern CObject *gSmashed;
bool PlaceObjectToSmash(const Smash &smash, CVector pos);
void UpdateSmash(void);
void UpdateBullets(void);
extern bool gRoadBlocks;
extern int32 gRoadBlockNo;
void UpdateShots(void);
extern bool gRub;
extern bool gMeet;
extern bool gSigns;
extern bool gEffects;
extern bool gGlass;
extern bool gOnlook;
extern bool gFollow;
extern bool gScrape;
extern bool gErrand;
extern bool gAttack;
void UpdateRub(void);
void UpdateMeet(void);
void UpdateScrape(void);
void UpdateSigns(void);
void UpdateEffects(void);
void UpdateGlass(void);
void UpdateOnlook(void);
extern CPed *gLeader;
extern CPed *gFollower;
extern CPed *gFollowPeds[12];
void KeepPed(CPed *&place, CPed *ped);
void RemoveFollowPeds(void);
CVehicle* FindRoomForCar(CPlayerPed *player);
void UpdateFollow(void);
extern CVehicle *gErrandCar;
void RemoveErrandCar(void);
CVehicle* FindRoomForCar(CPed *ped, int32 model);
CVehicle* FindRoomForFourDoors(CPed *ped);
CPed* AddStandingPed(CVector pos);
void SeatPed(CPed *ped, CVehicle *car, eObjective seat);
void AddPassengers(CVehicle *car, const CVector &pos, int32 num);
void UpdateErrand(void);
void UpdateAttack(void);
void UpdateDents(void);
void UpdateWounds(void);
void UpdateRoadBlocks(void);
void UpdateAmbulance(void);
void ReadEmptyIni(void);
void GoToNextIsland(void);
extern bool gRoute;
void WalkRoute(void);
extern bool gBlasts;
void NextBlast(void);
extern bool gEscort;
void UpdateEscort(void);
extern bool gSaves;
extern uint64 gSavesHash;
bool StartSaves(void);
void RemoveSaves(void);
void StepOut(void);
void UpdateDeliveries(void);
void UpdateNudges(void);
void UpdateLamps(void);
void UpdateRams(void);
void UpdateBeside(void);
void UpdateDrift(void);
bool HitHydrantTwice(CPlayerPed *player);
void UpdateWords(void);
void UpdateAlight(void);
extern CRunningScript gOpScript;
extern int32 gOpHandles[5];
extern CVector gOpBase;
extern int32 gOpRound;
extern int32 gOpSkipped;
extern int32 gOpWrong;
CPed *OpPed(int32 i);
extern uint32 gOpEnd;
void OpBytes(const void *data, int32 size);
void OpInt(int32 value, int32 way);
void OpFloat(float value);
bool OpBit(int32 bit);
bool IsOpWanted(const char *tok);
void RunOpcode(int32 command, const char *args, int32 way);
int32 MakeOpThing(int32 command, const char *args);
void StartOpRound(CPlayerPed *player, int32 round);
void UpdateOpcodes(void);
void UpdateVoices(void);
void UpdatePlaces(void);
void UpdatePill(void);
void UpdateBoxes(void);
extern bool gCranes;
extern bool gFinds;
extern Hasher gYardHash;
void UpdateCraneJobs(void);
void UpdateFinds(void);
extern bool gPursuit;
extern bool gGarageKinds;
void UpdateGarageKinds(void);
extern bool gSky;
void UpdateSky(void);
extern bool gCompany;
void UpdateCompany(void);
extern bool gRampages;
void UpdateRampages(void);
extern bool gMishaps;
void UpdateMishaps(void);
void SteerMishap(CControllerState &pad);
extern bool gSights;
extern bool gOutlines;
bool IsPlaceOutlined(void);
extern bool gStrays;
void UpdateStrays(void);
extern bool gSongs;
void UpdateSongs(void);
void UpdateSights(void);
void GenSightsFrame(CControllerState &pad, CMouseControllerState &mouse);
void UpdatePursuit(void);
extern bool gFigures;
extern bool gMedics;
void UpdateFigures(void);
void UpdateMedics(void);
void FillWorld(int32 round);
void NextSave(void);
void ApplyScenario(void);
#ifdef _WIN32
LONG WINAPI HarnessCrashFilter(EXCEPTION_POINTERS *info);
#endif
void HookMessageBox(void);
extern FILE *gDraws;
void OpenDraws(void);
void WriteDraws(void);
extern FILE *gState;
extern FILE *gFields;
void HashCommandEffects(void);
void UpdateCommands(void);
void UpdateButtons(void);
void OpenState(void);
void WriteState(void);
} // namespace harness

#endif
