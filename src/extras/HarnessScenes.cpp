#define WITHWINDOWS
#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// CCredits keeps the time at which it started to itself. An explicit instantiation may name it anyway.
template<uint32 *START> struct CreditsClock
{
	friend uint32 *GetCreditsStart(void) { return START; }
};
template struct CreditsClock<&CCredits::CreditsStartTime>;
uint32 *GetCreditsStart(void);

// "credits": those at the end of the game run, faster than there, so that each line passes over the screen in a few
// hundred frames. Every other time with the spaces of the Italian version, whose texts are not needed for that, and
// with the bars of a cutscene. When they are done they start again. The setting is only changed in memory.
void
UpdateCredits(void)
{
	enum { FASTER = 260 }; // milliseconds a frame, on top of its own
	static int32 rounds;
	static int32 language;
	if(CCredits::AreCreditsDone()){
		if(rounds > 0 && gTrace)
			fprintf(gTrace, "# credits: %d done in frame %d\n", rounds, gFrame);
		if(rounds == 0)
			language = CMenuManager::m_PrefsLanguage;
		bool italian = rounds % 2 != 0;
		CMenuManager::m_PrefsLanguage = italian ? CMenuManager::LANGUAGE_ITALIAN : language;
		if(italian)
			TheCamera.SetWideScreenOn();
		else
			TheCamera.SetWideScreenOff();
		CCredits::Start();
		rounds++;
	}else
		*GetCreditsStart() -= FASTER;
}

// "scene": a movie is made, saved, loaded and played in the scene editor of the debug menu, as somebody with the second
// pad would do it. Each step goes to a command in the list, starts it and then does what its letters say:
//   T C L R  Triangle, Circle, L1, R1          .  nothing for a moment
//   0 to 7   the camera looks at that place    d  until the command is over
//   i o      until the actor is in, or out of, a car
// Circle is only pressed where the editor has something selected: elsewhere it writes in front of its arrays.
// The editor keeps the movie in DATA in the folder of the game; here that is a folder of this run.
struct SceneStep
{
	int16 command;
	const char *todo;
};

static const SceneStep gSceneSteps[] = {
	{ CSceneEdit::MOVIE_NEW_ACTOR, "0..C" },
	{ CSceneEdit::MOVIE_NEW_ACTOR, "0..R..L..T" },
	{ CSceneEdit::MOVIE_NEW_ACTOR, "1..T" },
	{ CSceneEdit::MOVIE_NEW_ACTOR, "2..R..R..T" },
	{ CSceneEdit::MOVIE_NEW_VEHICLE, "3..C" },
	{ CSceneEdit::MOVIE_NEW_VEHICLE, "3..R..L..T" },
	{ CSceneEdit::MOVIE_NEW_VEHICLE, "4..T" },
	{ CSceneEdit::MOVIE_GIVE_WEAPON, ".R.T..L..C" },
	{ CSceneEdit::MOVIE_GIVE_WEAPON, ".T..L..L..R..T" },
	{ CSceneEdit::MOVIE_GET_IN_CAR, ".R.T..R..L..Ti" },
	{ CSceneEdit::MOVIE_GOTO, ".R.T.5..Td" },
	{ CSceneEdit::MOVIE_GET_OUT_CAR, ".R.To" },
	{ CSceneEdit::MOVIE_GOTO_WAIT, ".T.6..Td" },
	{ CSceneEdit::MOVIE_WAIT, ".R.R.T" },
	{ CSceneEdit::MOVIE_POSITION_CAMERA, "7..T" },
	{ CSceneEdit::MOVIE_POSITION_CAMERA, ".C" },
	{ CSceneEdit::MOVIE_SET_CAMERA_TARGET, ".T..T" },
	{ CSceneEdit::MOVIE_FLEE, ".R.R.T..L..T" },
	{ CSceneEdit::MOVIE_KILL, ".T..R..T....." },
	{ CSceneEdit::MOVIE_SELECT_ACTOR, ".R.L.C..T" },
	{ CSceneEdit::MOVIE_SELECT_VEHICLE, ".R.L.C..T" },
	{ CSceneEdit::MOVIE_SELECT_CAMERA_MODE, "." },
	{ CSceneEdit::MOVIE_SAVE_MOVIE, "." },
	{ CSceneEdit::MOVIE_MOVE_ACTOR, ".R.T" },
	{ CSceneEdit::MOVIE_MOVE_VEHICLE, ".R.T" },
	{ CSceneEdit::MOVIE_DELETE_ACTOR, ".C" },
	{ CSceneEdit::MOVIE_DELETE_ACTOR, ".R.T" },
	{ CSceneEdit::MOVIE_DELETE_VEHICLE, ".T" },
	{ CSceneEdit::MOVIE_LOAD_MOVIE, "." },
	{ CSceneEdit::MOVIE_PLAY_MOVIE, "." },
	// what was made just now is played over itself, without a file
	{ CSceneEdit::MOVIE_NEW_ACTOR, "1..T" },
	{ CSceneEdit::MOVIE_NEW_VEHICLE, "3..T" },
	{ CSceneEdit::MOVIE_GET_IN_CAR, "..T." },
	{ CSceneEdit::MOVIE_END, "." },
};

static struct
{
	int32 step;
	int32 letter; // -1: on the way to the command
	int32 wait; // frames until the next button
	int32 since; // frames that this letter, or this command of a movie, has taken
	int32 played; // the command of the movie that is played, or -1
	int32 rounds, files;
	CVector origin;
} gScn;

void
HashScene(Hasher &hs)
{
	hs.I32(CSceneEdit::m_nCurrentCommand);
	hs.I32(CSceneEdit::m_nCurrentMovieCommand);
	hs.I32(CSceneEdit::m_nNumMovieCommands);
	hs.I32(CSceneEdit::m_nActor);
	hs.I32(CSceneEdit::m_nActor2);
	hs.I32(CSceneEdit::m_nVehicle);
	hs.I32(CSceneEdit::m_nNumActors);
	hs.I32(CSceneEdit::m_nNumVehicles);
	hs.I32(CSceneEdit::m_nPedmodelId);
	hs.I32(CSceneEdit::m_nVehiclemodelId);
	hs.I32(CSceneEdit::m_nWeaponType);
	hs.I32(CSceneEdit::m_bCommandActive);
	hs.I32(CSceneEdit::m_bRecording);
	hs.I32(CSceneEdit::m_bActorSelected);
	hs.I32(CSceneEdit::m_bActor2Selected);
	hs.I32(CSceneEdit::m_bVehicleSelected);
	hs.I32(CSceneEdit::m_bDrawGotoArrow);
	hs.I32(CSceneEdit::m_bCameraFollowActor);
	hs.Vec(CSceneEdit::m_vecCurrentPosition);
	hs.Vec(CSceneEdit::m_vecGotoPosition);
	hs.Vec(CSceneEdit::m_vecCamHeading);
	for(int32 i = 0; i < CSceneEdit::NUM_ACTORS_IN_MOVIE; i++)
		hs.I32(EntityRef(CSceneEdit::pActors[i]));
	for(int32 i = 0; i < CSceneEdit::NUM_VEHICLES_IN_MOVIE; i++)
		hs.I32(EntityRef(CSceneEdit::pVehicles[i]));
	for(int32 i = 0; i < CSceneEdit::NUM_COMMANDS_IN_MOVIE; i++){
		const CMovieCommand &c = CSceneEdit::Movie[i];
		hs.I32(c.m_nCommandId);
		hs.Vec(c.m_vecPosition);
		hs.Vec(c.m_vecCamera);
		hs.I32(c.m_nActorId);
		hs.I32(c.m_nActor2Id);
		hs.I32(c.m_nVehicleId);
		hs.I32(c.m_nModelIndex);
	}
}

// The editor saves or loads its movie: in this one call the folder of the game is that of this run.
static void
SceneFileCommand(void)
{
	char root[128], folder[260];
	char *gameRoot = CFileMgr::GetRootDirName();
	strcpy(root, gameRoot);
	snprintf(folder, sizeof(folder), "%s\\DATA", CHarness::GetUserFilesFolder());
	CreateDirectoryA(folder, nil);
	uint32 len = (uint32)GetShortPathNameA(CHarness::GetUserFilesFolder(), folder, sizeof(folder));
	if(len == 0 || len + 10 > sizeof(root)){
		CSceneEdit::m_bCommandActive = false; // never in the folder of the game
		if(gTrace)
			fprintf(gTrace, "# scene: FAILED, the path of the user folder is too long\n");
		return;
	}
	// a movie that sets the target of the camera reads the entry after its last one, too
	if(CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_SAVE_MOVIE)
		CSceneEdit::Movie[CSceneEdit::m_nNumMovieCommands].m_nActorId = 0;
	sprintf(gameRoot, "%s\\", folder);
	CSceneEdit::Update();
	strcpy(gameRoot, root);
	CFileMgr::SetDir("");
	gScn.files++;
}

static void
ScenePlace(int32 k)
{
	static const CVector2D places[] = { { 3.0f, 3.0f }, { -9.0f, 3.0f }, { 0.0f, 6.0f }, { -6.0f, 3.0f }, { 7.0f, 0.0f },
		{ 0.0f, 25.0f }, { 5.0f, 10.0f }, { 0.0f, -8.0f } };
	CVector pos = gScn.origin + CVector(places[k].x, places[k].y, 0.0f);
	bool found;
	float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f, &found);
	pos.z = (found ? ground : pos.z) + 1.0f;
	TheCamera.Cams[TheCamera.ActiveCam].Source = pos - CSceneEdit::m_vecCamHeading;
}

static void
NextSceneStep(void)
{
	if(gTrace && gScn.rounds == 0)
		fprintf(gTrace, "# scene: step %d, %d, over in frame %d, movie %d, actors %d, vehicles %d\n", gScn.step,
			gSceneSteps[gScn.step].command, gFrame, CSceneEdit::m_nNumMovieCommands, CSceneEdit::m_nNumActors, CSceneEdit::m_nNumVehicles);
	gScn.letter = -1;
	gScn.since = 0;
	if(++gScn.step == ARRAY_SIZE(gSceneSteps)){
		gScn.step = 0;
		gScn.rounds++;
		if(gTrace)
			fprintf(gTrace, "# scene: round %d in frame %d, files %d\n", gScn.rounds, gFrame, gScn.files);
	}
}

// The movie runs by itself. A command that takes too long is left out; Triangle after the last one goes back.
static void
WatchSceneMovie(CControllerState &pad)
{
	if(gScn.played != CSceneEdit::m_nCurrentMovieCommand){
		gScn.played = CSceneEdit::m_nCurrentMovieCommand;
		gScn.since = 0;
	}
	if(CSceneEdit::m_nCurrentMovieCommand >= CSceneEdit::m_nNumMovieCommands){
		if(gScn.since == 20)
			pad.Triangle = 255;
	}else if(gScn.since == (CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_GET_IN_CAR ? 500 : 200)){
		if(gTrace)
			fprintf(gTrace, "# scene: command %d of the movie, %d, left out in frame %d\n",
				CSceneEdit::m_nCurrentMovieCommand, CSceneEdit::m_nCurrentCommand, gFrame);
		CSceneEdit::m_nCurrentMovieCommand++;
	}
	gScn.since++;
}

static bool
IsSceneLetterDone(char letter)
{
	CPed *actor = CSceneEdit::pActors[CSceneEdit::m_nNumActors > 1 ? 1 : 0];
	bool done = gScn.since > (letter == 'd' ? 120 : 400) || actor == nil;
	if(letter == 'i')
		done = done || actor->bInVehicle;
	else if(letter == 'o')
		done = done || !actor->bInVehicle;
	else if(!CSceneEdit::m_bCommandActive)
		done = true;
	else if(done)
		CSceneEdit::m_bCommandActive = false;
	return done;
}

static void
PressSceneButton(CControllerState &pad)
{
	const SceneStep &step = gSceneSteps[gScn.step];
	if(gScn.letter < 0){
		if(CSceneEdit::m_nCurrentCommand != step.command){
			int32 ahead = (step.command - CSceneEdit::m_nCurrentCommand + CSceneEdit::MOVIE_END) % CSceneEdit::MOVIE_END;
			(ahead <= CSceneEdit::MOVIE_END / 2 ? pad.DPadDown : pad.DPadUp) = 255;
			gScn.wait = 2;
			return;
		}
		pad.Triangle = 255;
		gScn.letter = 0;
		return;
	}
	char letter = step.todo[gScn.letter];
	if(letter == '\0'){
		if(CSceneEdit::m_bCommandActive){
			if(gTrace)
				fprintf(gTrace, "# scene: step %d is not over in frame %d\n", gScn.step, gFrame);
			CSceneEdit::m_bCommandActive = false;
		}
		NextSceneStep();
		return;
	}
	if(letter == 'd' || letter == 'i' || letter == 'o'){
		gScn.since += 4;
		if(!IsSceneLetterDone(letter))
			return;
		gScn.since = 0;
	}else if(letter >= '0' && letter <= '7')
		ScenePlace(letter - '0');
	else if(letter == 'T')
		pad.Triangle = 255;
	else if(letter == 'C')
		pad.Circle = 255;
	else if(letter == 'L')
		pad.LeftShoulder1 = 255;
	else if(letter == 'R')
		pad.RightShoulder1 = 255;
	gScn.letter++;
}

// Before the game logic of a frame, after the pads were read.
void
UpdateScene(void)
{
	enum { EVERY = 4 };
	if(!CSceneEdit::m_bEditOn){
		gScn.letter = -1;
		gScn.played = -1;
		gScn.wait = 10;
		gScn.origin = FindPlayerCoors();
		CSceneEdit::ReInitialise();
	}
	CControllerState pad;
	pad.Clear();
	if(!CSceneEdit::m_bRecording)
		WatchSceneMovie(pad);
	else{
		gScn.played = -1;
		if(CSceneEdit::m_bCommandActive && (CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_SAVE_MOVIE ||
		   CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_LOAD_MOVIE || CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_PLAY_MOVIE))
			SceneFileCommand();
		// without this "Goto" ends as soon as somebody is selected
		if((CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_GOTO || CSceneEdit::m_nCurrentCommand == CSceneEdit::MOVIE_GOTO_WAIT) &&
		   CSceneEdit::m_bActorSelected && CSceneEdit::m_bDrawGotoArrow)
			CSceneEdit::m_bCommandActive = true;
		if(--gScn.wait <= 0){
			gScn.wait = EVERY;
			PressSceneButton(pad);
		}
	}
	CPad::GetPad(1)->OldState.Clear();
	CPad::GetPad(1)->NewState = pad;
}

} // namespace harness

#endif
