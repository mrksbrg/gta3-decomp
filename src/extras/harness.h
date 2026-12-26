#pragma once

// Replay harness: deterministic, input-driven runs for refactoring verification.
//
// Started with "-harness" on the command line. In harness mode the game skips the
// intro movies and the menu, starts a new game (or loads a save), advances the clock
// by a fixed 20 ms per frame, loads streamed models synchronously, drives pad 0 and
// the mouse from a seeded generator instead of real input, and writes one line of
// per-component state hashes per frame. Two builds given the same arguments must
// write identical traces; the first differing frame and column localise a
// behaviour change. See tools/replay_harness/README.md.
//
// Command line (each option is one argument):
//   -harness               enable harness mode
//   -harness-seed=N        input generator seed, and the game RNG seed (default 1)
//   -harness-frames=N      quit after N game frames (default 3000)
//   -harness-trace=PATH    trace output file (default harness_trace.csv)
//   -harness-load=N        load save slot N (1-8) instead of starting a new game
//   -harness-idle          send no input at all (useful for isolating input effects)
//   -harness-scenario=LIST start conditions, comma separated, applied at frame 30:
//                            freeroam         load data/main_freeroam.scm (no missions)
//                            armed            all hand weapons, 500 rounds each
//                            wanted=N         wanted level 1-6
//                            car=MODEL        spawn MODEL (e.g. taxi, police, rhino, dodo) and warp in
//                            boat=MODEL       find deep water nearby and start in boat MODEL (e.g. predator)
//                            at=portland|staunton|shoreside|X:Y   teleport (nearest road)
//                            hour=H           set the clock
//                            weather=sunny|cloudy|rain|fog
//                            menu             open the pause menu and navigate it with
//                                             random D-pad / Cross / back / Start presses
//                            remote           steer a remote-controlled car near the player; a new one
//                                             is given some time after the last is gone
//                            remote=back      the same, and it is taken back every 250 frames
//                            peds             three peds of different kinds in front of the player
//                                             every 200 frames, and when aiming begins
//                            followers        the player leads three gang peds
//                            gang             a gang ped leads three others, with changing objectives
//                            acts=crime|walk|car   every 150 frames a new ped steals a car or mugs
//                                             someone; flees, guards, goes or follows; or uses a car
//                            blasts           every 40 frames an explosion of the next kind near the player
//                            escort           a police boat follows the player's boat
//                            cesna|cesna=drop the drug plane comes in, or the one that drops packages
//                            train            ride trains: in at one stop, out at the next
//                            menu=tour        open every page of the menu in turn, with random buttons, keys,
//                                             mouse positions and clicks
//                            menu=rare        pages of the menu that cannot be opened any more, and every value
//                                             of the settings on them
//                            menu=keys        bind every key and mouse button in turn on the keyboard page
//                            input=keys       play with keyboard and mouse: each key and button in turn, bound
//                                             to one action after the other
//                            cheats           type the cheats, one every 40 frames
//                            input=look       more looking left, right and behind, also on foot
//                            input=aim        often aim while turning, zooming and firing single shots
//                            input=stick      often the right stick far out while standing
//                                             (with controls=classic)
//                            carview=far|top  start with the far or the top-down car camera
//   -harness-scenario-frame=N   apply the scenario at frame N instead of 30
//   -harness-userfiles=PATH user files (savegames) folder; default: a fresh empty
//                          folder harness_userfiles/p<process id> per run
//   -harness-expect=PATH   compare every frame with this baseline trace and stop at the
//                          first difference ("# diverged at frame N"); for mutation testing
//   -harness-fill=N       new objects get memory filled with the byte N instead of 0, to find
//                          fields that the game reads and never sets
//   -harness-state        also write <trace>.state.csv: a hash per frame of what the trace
//                         does not hold (35 kinds: shadows, pickups, garages, peds' timers, ...)
//   -harness-state=FROM:TO  the same, and every field by its name for these frames
//   -harness-detail        also write <trace>.detail.txt: scripts, changed script
//                          variables and vehicle fields per frame, for diagnosis

#ifdef REPLAY_HARNESS

class CHarness
{
public:
	static bool bActive;

	static bool IsActive(void) { return bActive; }

	// Returns true if arg was a harness option.
	static bool ParseArg(const char *arg);

	// Called after the INI settings are loaded: forces windowed 1280x720, no movies,
	// no frame limiter, no vsync, muted audio.
	static void ApplySettingsOverrides(void);

	// Replaces the front end. Returns true if a save game should be loaded.
	static bool PrepareStart(void);

	// Called at the start of CGame::Initialise: reseeds the game RNG.
	static void OnGameInitialise(void);

	// Elapsed real time is replaced by this many milliseconds per frame.
	static double GetFixedFrameMs(void) { return 20.0; }

	// Called in CPad::UpdatePads before pad 0 is updated: replaces all real input.
	static void InjectInput(void);

	// Called right after CStreaming::Update: finishes every pending model load now.
	static void AfterStreamingUpdate(void);

	// Called after the game logic and audio of each frame: hashes state, writes the
	// trace line, and requests quit after the last frame.
	static void EndFrame(void);

	static void Shutdown(void);

	// Harness mode keeps savegames and other user files in a fresh, empty folder per run
	// (or the one given with -harness-userfiles=PATH), never the player's own.
	static const char *GetUserFilesFolder(void);

	// Audio column: the audio code feeds every sound request of the frame in here.
	static void AddAudioRequest(const void *data, size_t size);

	// Diagnostic: appends the call stack to harness_stack.txt.
	static void ReportStack(const char *why);
};

#endif
