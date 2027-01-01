# Replay harness

Deterministic, input-driven runs of re3 for checking that a refactoring did not change
behaviour. Two builds given the same seed must write byte-identical per-frame state
traces. The first frame where they differ, and which state component differs, localises
the change.

The harness code is `src/extras/harness.{h,cpp}` plus small `#ifdef REPLAY_HARNESS` hooks.
It is compiled into Windows, D3D9, OpenAL builds with `FIX_BUGS` (see the guard at the end
of `src/core/config.h`) and does nothing unless the game is started with `-harness`.

## What harness mode changes

| Concern | What the harness does | Hook |
| --- | --- | --- |
| Start-up | Skips movies and menu, starts a new game or loads a save | `win.cpp` `GS_INIT_FRONTEND` |
| Settings | Windowed 1280x720, no frame limiter, no vsync, muted, standard controls; never written back to `re3.ini` | `Frontend.cpp` `LoadSettings`, `re3.cpp` `SaveINISettings` |
| Clock | Every frame advances exactly 20 ms of real time (timescale still applies) | `Timer.cpp` `CTimer::Update` |
| Game RNG | `myrand` reseeded with the harness seed at the start of `CGame::Initialise` | `Game.cpp` |
| Streaming | Every stream read completes before `CdStreamRead` returns, and every requested model is loaded in the frame it was requested, so load order (and so eviction) does not depend on thread timing | `CdStream_win.cpp`, `Game.cpp` after `CStreaming::Update` |
| Input | Keyboard, joystick and mouse replaced by a seeded open-loop generator (walk, sprint, mouse camera, enter/exit, fire, jump/brake, target, reverse, weapon, camera-view cycling, look left/right/behind) that never presses Start outside the `menu` scenario | `Pad.cpp` `CPad::UpdatePads` |
| Audio feedback | Whether a stream or any sample channel is still playing is decided by game time and sample length, frequency and loop count, not by the sound card | `sampman_oal.cpp` |
| Trace | One CSV line per frame after logic and audio, before rendering | `main.cpp` `Idle` |
| Audio column | Every sound request (sample, volume, pitch, position, looping, ...) the audio logic makes, hashed field by field as it enters the request queue | `AudioManager.cpp` `AddSampleToRequestedQueue` |
| Crashes | Function, line and stack written to `harness_crash.txt` and the trace | `harness.cpp` |
| 2D draw column | Every immediate-mode 2D primitive (HUD, radar, text, fades, coronas, menus): vertices and indices, via a hook pointer | `fakerw/fake.cpp` |
| User files | Savegames and other user files go to a fresh, empty `harness_userfiles\p<pid>` per run (or `-harness-userfiles=PATH`), never the player's own; settings and controller bindings are never written back to `re3.ini` | `win.cpp` `_psGetUserFilesFolder`, `re3.cpp` |
| Menu side effects | Video-mode changes from the menu are ignored (the window stays 1280x720); real mouse movement over the window is ignored; a menu Quit ends the trace with `# game quit at frame N`; "Start new game" restarts without reopening the trace | `win.cpp`, `harness.cpp` |
| Pickup glow phase | The pulse phase uses the entity's address (varies with ASLR); harness mode uses the object pool slot | `Pickups.cpp` |
| Uninitialised door target | `GoToNearestDoor` seeks an unset position when neither front door has room; harness mode zeroes it (normal play unchanged) | `PedAI.cpp` |

## Command line

```
re3.exe -harness [-harness-seed=N] [-harness-frames=N] [-harness-trace=PATH]
        [-harness-load=SLOT] [-harness-idle] [-harness-detail]
        [-harness-scenario=LIST] [-harness-scenario-frame=N]
        [-harness-jitter=MS] [-harness-stack-draw=FRAME:CALL]
```

- `-harness-seed` (default 1): seeds both the input generator and the game RNG.
- `-harness-frames` (default 3000, 60 s of game time): quit after this many frames.
- `-harness-trace` (default `harness_trace.csv`): output path.
- `-harness-load=N`: start from save slot N (1-8). Not yet verified.
- `-harness-idle`: no input at all.
- `-harness-scenario=LIST`: comma-separated start conditions, applied at frame 30
  (`-harness-scenario-frame=N` to change), after the start-up scripts have settled:
  - `freeroam`: load `data/main_freeroam.scm` (re3's mission-free script) instead of the story
  - `armed`: bat, pistol, Uzi, shotgun, AK, M16, sniper, rocket launcher, flamethrower,
    Molotovs and grenades, 500 rounds each
  - `wanted=N`: wanted level 1-6
  - `car=MODEL`: spawn MODEL (`taxi`, `police`, `rhino`, `dodo`, `firetruk`, ...) on the
    nearest road and warp in
  - `boat=MODEL`: search outward from the player for water at least 3 m deep, move there
    and start in boat MODEL (`predator`, `reefer`, ...)
  - `at=portland|staunton|shoreside|X:Y`: teleport to the nearest road, loading that level
  - `hour=H`, `weather=sunny|cloudy|rain|fog`
  - `menu`: open the pause menu and switch input to single taps of D-pad, Cross,
    Triangle, Circle and Start, so the run wanders through the menu pages (and sometimes
    resumes, restarts or quits)
  - `menu=tour`: open every page of the menu in turn, with random buttons, keys, mouse
    positions and clicks; `menu=keys`: bind every key and mouse button on the keyboard page;
    `menu=rare`: pages of the menu that nobody can open any more, or only for a moment, once in the game and once as
    before a game, then every setting with every value, changed with the buttons (use it with 3000 frames);
    `input=keys`: play with each key and button in turn; `cheats`: type the cheats;
    `hud`: everything scripts put on the screen and the radar.
    `saves`: save, load, also a broken, a cut-off and an empty slot, delete, and start a new game.
    `fate`: every 350 frames the player is arrested, killed or fails a critical mission, on foot and
    in a car, at different wanted levels, with restart points and ways out as scripts set them.
    `views`: look behind from eight directions with the camera behind and in front of the player,
    then give the camera to a script and back; `roofs`: the car on roads where the camera has only
    a roof above it; `garage`: in and out of six garages added behind doors of the map;
    `carview=cinema`: the cinematic camera;
    `ambulance` (without `freeroam`): the first story mission is ended, and the ambulance mission of
    the story script started as a player does, with the button in an ambulance; the ambulance is then
    put beside every patient and at the hospital; `zones`: the game computes what three pairs of
    neighbouring cull zones hide, as it does without its finished zone file;
    `cubes`: every 10 frames the world is searched in cubes at and beside the player, for each kind
    of entity and for those of scripts, as two script commands do;
    `planes`: the game's time is set forward six times, to a little before a plane takes off, lands or
    comes to the end of its path and starts again (use it with 3000 frames, `cesna` and `cesna=drop`);
    `helis`: police helicopters come, hover, look for the player under a roof and shoot, and one is
    shot down (use it with 3000 frames and a car);
    `memory`: every 40 frames the player turns a quarter and the game removes models behind the camera, as
    when the memory for models is full, until a little, much or more than there is has been freed;
    `obbe`: the cinematic camera is asked for each of its 14 positions, also those the game never uses, and
    then in every frame if it is time for another (use it with 3000 frames and a car);
    `cams`: every 60 frames the camera gets the next of 30 modes, with the switch of the debug menu, also
    modes that no mission uses (use it with 3000 frames, on foot and in a car);
    `colpolys`: the collision shapes are drawn instead of the models;
    `islands=medium|high`: island loading is set to medium or high, in memory only and before the map is
    loaded, and every 300 frames the player on foot is on the next island (use it with 2000 frames; it
    takes about 140 or 190 MB more memory than a run without it);
    `floor`: every 100 frames the player with a bat, the player with bare hands or another ped with a bat
    starts an attack beside others who lie on the ground, are dead, get up or stand; the last rounds are
    without the violence of the uncensored game, set in memory only (use it with 3000 frames and `armed`);
    `seats`: every 20 frames the car of the player is asked to make room for one more, with each choice of taken
    seats and of doors in use; the passengers are only there during the call (use it with a car for four);
    `rolldoor` (use it with a car): the driver's door stands open for 40 frames of every 120 while nobody
    touches the controls, so the driver pulls it shut; a low car such as `cheetah` has its own animation;
    `runover`: every 60 frames a ped is hit by a car that is thrown at it, from the right, from the left,
    straight and with its front pointing up, or by the nearest moving train;
    `smash`: every 40 frames such a car hits an object that breaks, in each way that the game knows, also
    those that no object in the game's data has, and the body in plaster;
    `bullets`: every 40 frames a sniper's bullet flies at a ped, at a car, at an object and at
    the same ped once more, now dead, with the same call as the sniper rifle's;
    `roadblocks` (use it with a car): every 60 frames the car is put beside another place for road blocks,
    at wanted level 3 to 6. The game puts up a road block there about once in ten times; here always;
    `adrenaline`: every 100 frames a ped stands right in front of the player, who hits with bare hands,
    every other time with adrenaline;
    `opendoors`: every 120 frames a van, a bus, a low car or an ordinary one stands near the player with all
    its doors open, and a ped gets in from the left or the right, as the driver or as a passenger;
    `shots`: a ped with a pistol shoots again and again at a ped that lies dead, and with a shotgun at an
    object; two peds of the same type would not do, since the game ignores shots between them;
    `rub`: every 40 frames a loose object is thrown past a ped so that it scrapes along it, or a ped is
    pushed along the object;
    `meet`: every 120 frames two mission peds walk towards each other, or one towards one that stands.
    `brawl`: every 100 frames a ped fights with bare hands, with or without an order to attack the other, who
    is held where one move is chosen: near, far, on the ground or dead. The kinds of peds may use different moves.
    The last eleven keep the player from getting in or out of a car by himself.
    `signs`: every 60 frames the city's signs with running text and its clocks stand in front of the camera, near
    and far, with another weather, hour and language and more of the city open; the player goes on as usual.
    `effects`: every 30 frames another lasting particle effect starts in front of the camera, one after another
    in several sizes and directions;
    `glass`: every 70 frames a window stands near the player and breaks or cracks, by a hit, shots or an explosion.
    `scrape`: in the first 1080 frames, every 30 frames a ped or an object moves past another one, and the friction
    between them is calculated with a loose or a tight limit;
    `onlook`: every 300 frames ten peds around the player investigate one event each: a fire with and without a
    camera, a dead ped, an accident or a stall; some have to walk or run there first;
    `follow`: every 70 frames a ped follows a leader, who waits, walks, fights, drives, dies or gets out of sight;
    `errand`: every 45 frames a ped gets an order that he cannot follow at once: steal a car where none is, get into a
    car that is full or gone, ram, rob or kill somebody far away or in a car, go to a far place. Every fourth turn two
    peds warp nearer to another one while nobody looks, and in two turns somebody looks at a fire. Planted faults at
    these places did not show, so they do not count as noticed: the door of the left back seat, the shoot timer, how long
    a robber or somebody without a car flees, and that a ped may only appear where the camera does not look;
    `attack`: every 45 frames a ped attacks somebody in a situation of its own: the player where no police may come, a
    victim without health, on the left back seat, on the roof of a car, behind an object or out of reach of bullets;
    a gunman ducks; and somebody wants the car that his friend already drives. Planted faults at these places did not
    show, so they do not count as noticed: the attack and shoot timers of a gunman who is too close, that he stops ducking,
    that the script hears of the end of an attack on a victim without health, and that the friend's car is no longer
    marked as being stolen;
    `dents`: every 3 frames a parked car gets a blow on one of its pieces, first light, then hard ones, and after 51
    blows the next car comes: normal and sturdy ones, a buggy with little health, a security van and a taxi. The world
    column also holds which pieces of that car are dented, open or gone. Two planted faults did not show, so
    these places do not count as noticed: at how much health the engine of the buggy gets worse the second time, and
    that an engine catches fire;
    `wounds`: every 12 frames a ped is hurt by another kind of weapon, at another part of the body, from another side, by
    the player, by somebody else or by nobody, on foot or in a car, with armour, or protected from it; six frames
    later an object breaks, in each way that the game knows. The world column also holds the ped's health, armour and
    lost limbs, and what is left of the object. One planted fault did not show, so it does not count as noticed: that the
    game counts a shot in the head;
    `deliver`: one garage of the map is each kind of garage in turn, 33 times: paint shops, bomb shops, garages that a
    mission uses and garages that collect cars. The player brings the right or a wrong car, with and without money,
    wanted by the police, upside down or burning, gets out and walks off, or drives away; the crusher of the map shuts
    on empty cars and once on the player (use it with 3000 frames). The world column also holds the state of every
    garage, its messages, the money, the wanted level and the car. 58 of 70 planted faults showed. These did not, so no
    step may rest on them: which sound a refused paint job plays; that a new colour is drawn again when it is the old
    one; the text `GA_16`; that a mission's garage refuses a car that is wrecked or about to blow up as the game reads it;
    that a garage which opens with the player inside keeps the car; that a garage remembers to shut without a car;
    and that the crusher stops the car, takes its gravity and shakes the camera;
    `nudge`: every 8 frames, in turn, one of two parked cars meets the other one or a smashed car, with every mix of
    what decides the way they bump (which one is alone, was touched, slides faster); a small pane breaks, whole or
    cracked, by a hit or an explosion; or a pedestrian gets the order it already has, with the same or another place,
    person or distance (use it with 3000 frames). The world column also holds the cars, their damage, the pieces of
    glass and the orders. 63 of 64 planted faults showed. This one did not, so no step may rest on it: that the
    other car is noted as touched too when only the first one was touched before the two rub each other;
    `lamps`: ten kinds of parked cars, among them taxis, police cars, fire engines and trucks with six wheels, stand for the
    moment of the drawing in front of the camera, 5 frames at a time, and turn round for the last two: from the front, the
    back or the side, near or far, with the lamps on, off or broken on one side or both, with the alarm or the siren, while
    they brake, reverse or skid, and as the car of the player (use it with 3000 frames). The world column also holds the
    point lights and shadows that the lamps cast, and whether the lamps are on. 80 of 85 planted faults showed, 7 of them only in what
    is drawn. These did not, so no step may rest on them: where the lamp of the left headlight goes when the car is seen
    from behind, and the four lamps that `CAutomobile::PreRender` registers with a drawing distance of 0, for which
    `RegisterCorona` always returns at once;
    `ram`: every 4 frames one thing hits another: a car, a pedestrian or a box runs into a pane of glass, a hydrant, a cone, a box
    that breaks, another car or another pedestrian, softly or hard, standing still or moving, stuck, heavy, too heavy to
    move, or after it has hit a wall; in between a heavy gun or a shotgun hits a pedestrian, and a car runs one over from any side
    (use it with 3000 frames). The world column also holds the speeds, the forces and the state of both. 47 of 54 planted faults
    showed. These did not, so no step may rest on them: the
    part of `CanComeToRest` about bikes, that a pedestrian no longer stands when a heavy shot throws him, the upper limit of
    how fast the pad shakes in `ShakePadOfDriver`, and what `IsHardHit` and `IsCarriedByVehicle` ask about the player
    (that a hydrant that has been hit already doesn't spray again shows in `words`);
    `beside`: every 240 frames a car with a passenger in front stands near the player, and a pedestrian who is closer to the
    right door gets in as the driver, round the car to the left door if the passenger has a reason to stay. Before that he is
    asked for the nearest door from both sides of the car, for all kinds of taken seats and doors and with other cars close by
    (use it with 3000 frames). The world column also holds the doors that were chosen. 43 of 44 planted faults
    showed. This one did not, so no step may rest on it: that `CAutomobile::IsRoomForPedToLeaveCar` looks for a wall between
    the seat and the door;
    `drift`: every 60 frames another speeder, reefer or predator is near the player's boat: with simple steering, at anchor,
    on fire, smoking, falling from above, hit, wrecked or far away; every other time some of them lie on dry land. The
    player's boat is hit too, and now and then the camera looks from above (use it with 3000 frames and `boat=ghost`).
    62 of 64 planted faults showed. These two did not, so no step may rest on them: that `CBoat::ProcessControl` clears
    `bIsInWater` when the boat is out of the water (`CPhysical::ProcessControl` has done so before), and the start value
    of `splash1Size`;
    `words`: every 375 frames, as in the English, French, German, Spanish and Italian game in turn, the result of a mission
    stays on the screen until it has faded out; a script's rectangle or picture, the names of a place and a car, the words
    for a dead player and the sight of the gun in a car follow. In between a hydrant is torn loose twice, and must
    spray only once (use it with 3000 frames and `car=taxi`). 21 of 22 planted faults showed. This one did not, so no step
    may rest on it: that `BigMessageInUse[0]` stays at 120 while the result fades out;
    `alight`: 23 times a coach, a van or a car stands near the player with people in it, and one of them gets out: through
    each door, with another car close to one side or to both, in low cars, and from a seat behind the third passenger; a
    random pedestrian stays where a mission's one climbs over. Ten frames later the next one wants to get out through the
    same door (use it with 3000 frames). The world column also holds the doors, how far they stand open and the states of
    the pedestrian and the car. 35 of 38 planted faults showed. These did not, so no step may rest on them: that
    `CPed::SetExitCar` gives a pedestrian who flees the last movement `PEDMOVE_RUN` and the movement `PEDMOVE_SPRINT`, and
    that a car whose driver gets out becomes `STATUS_ABANDONED` (it is that already);
    `boxes`: use it with `armed`. Every ten frames a script opens, closes or marks the roads of cars or of people in a box
    around a node of the map, and in boxes that end just before it on each of the six sides; the same boxes look for an
    explosion (and two zones of the map do), and look for and destroy a grenade. The lift bridge comes down, is down, is about
    to go up and is up. The player looks for the best target among people and things in eight directions and changes it to the
    left and to the right. People and loose things rub against each other, as the faster and as the slower one, with a tight
    and a loose limit. A ped gets the order for a place that is already his. All roads that a script changed are put back;
    `pill`: every 200 frames the player takes an adrenaline pill and walks, runs or sprints with it until it ends, and a
    while after; in every fourth part the player hits a pedestrian who lies on the ground with the bat until it dies (use it
    with 3000 frames). The world column also holds the speeds of the player's movements, the time scale and the movement of
    the pedestrian. 16 of 17 planted faults showed. This one did not, so no step may rest on it: `!anim2Playing` in
    `DiesOnGround`;
    `opcodes`: the driver writes commands into the unused end of the script space and runs them one by one, as a script would:
    nearly all commands that the missions of the other runs never reach, each round in other surroundings. The answers, the
    variables and how far the script has moved go into the world column;
    `commands`: as `opcodes`, but the commands 500 to 599 and 800 to 899: health, looking and stopping, turning, running and
    walking to a place, touching an object, special characters and dresses, getting people out of cars, cars and their
    bombs, lights and fires, objects that slide and turn, garages, phones, texts, pickups and frenzies (use it with 3000
    frames). After each command one hash for each kind of thing that it may change goes into the world column too. All but
    one of 83 planted faults showed. This one did not, so no step may rest on it: the radius that
    `COMMAND_SET_CHAR_OBJ_RUN_TO_AREA` hands over, which the game never uses for that order;
    `buttons`: each frame sets the pad in 40 ways, in turn in each of the four modes of the controller and sometimes as if
    the keyboard was used, and hashes what each question about the pad answers: every button held, just pressed and let go,
    alone and with others, and the sticks on both sides, weaker and stronger than the cross. The pad is put back
    afterwards. All of 58 planted faults showed;
    `cranes`: a crane takes cars, for the army too, refuses some, loses some and puts others down;
    `finds`: things to pick up of 29 kinds, first on foot, then from a car, among them mines and packages in the water;
    `pursuit`: cars with each of 33 missions, near and far, with and without the police after the player;
    `figures`: every line of the statistics and every name for the player's rank, for many figures;
    `echoes`, `input=messages`, `input=debugmenu`, `widgets`, `questions` (s133 to s137, since 2026-12-28): the driver calls code
    that no game reaches by itself, and only the answers go into the player's hash: the rooms of a sound card with EAX; the
    keys and buttons that Windows reports; the menu for debugging, with numbers of every type in a menu of the driver's
    own; the parts that a menu's pages are made of; and questions about letters, keys, places, animations, numbers and the
    police radio. What they change is put back. All of 22 planted faults showed;
    s134 (`input=messages`) and s136 (`widgets`) are not among the recordings: on 2026-12-28 the original game crashed once in
    each, in frame 308 of a play with delays and in frame 1823. In 360 later plays neither came back. It is a fault of the
    original, or of the driver in it, and it is not understood;
    `mishaps` (s138): the player drives one car after another, and to each something rare happens: burst tyres, a bomb for the
    next driver, a siren, a fire, a car that jumps or flies, every kind of damage, the edge of the world;
    `sky` (s139): Catalina's helicopter on all of its paths, police helicopters that dodge walls and get shot at, aeroplanes
    that land or are hit. None gets as far as Catalina's last explosion: there the game reads colours from beyond the end
    of a table, and what stands there is not the same in every build;
    `garagekinds` (s140, s141): a real garage becomes one of every type in every state, with its door shut, half open and
    open, with and without a car and a ped inside, and is asked all the questions that the game has about garages. All of 33
    planted faults showed in these four;
    `rampages` (s142): one rampage after another, for nine weapons, with and without a limit in time, passed and failed; kills
    that count and some that do not; the pad shakes as near a blast or a train. The player stands still, since a shot with
    the mouse camera and no target reads an unset variable of the original (`suspected-bugs.md`): with the random keys 1 play
    in 4 went another way from frame 2366 on, and with that variable set for a try 24 of 24 were alike;
    `company` (s143): somebody of the trade rides in the player's car, on grass, metal and road, standing and rolling, with
    much money, little and none, and people of one kind stand together;
    `texts` (s144): made-up texts, measured and printed in all ways with the letters of four languages and the pictures of
    three kinds of pad. They go into the hashes, not to the screen;
    `sights` (s145): the cameras for aiming, turned and zoomed with the mouse, its wheel, the buttons, the sticks and the
    cross, in all four modes of the pad. 45 of 46 planted faults showed in these four. This one did not, so no step may rest
    on it: `AimingAngle > 0.0f` in `Process_Syphon_Crim_In_Front` of `Cam.cpp`;
    `strays` (s146): commands of scripts and functions of the game that no other scenario comes across, one after the other:
    a chase called off, floating packages taken away, a boat on its anchor, a drug run, letters made large in six languages;
    `outlines` (s147, with `opcodes`): the lines that the game draws around a place while a script asks about it;
    `songs` (s148): the player's own music. The driver writes silent files into the user files and makes lists of them, also
    with files that are missing or hold no music. 14 of 16 planted faults showed in these three. These two did not, so no
    step may rest on them, both in `sampman_oal.cpp`: `position != 0` in `StartStreamAt` (a thread of its own moves the song
    there, so the place is not in the recording) and `nPos > nStreamLength[...]` in `PlayMP3s`;
    `medics`: people who are hurt, medics, an ambulance. Not in scenarios.txt: 1 of 5 plays with delays goes another way,
    in the original too; the random numbers and the sound differ first. The cause is not known;
    `voices`: each frame asks for what one kind of ped, or a special character, says to an event; the player and a ped nearby
    make the same sounds in turn. `places`: the sounds that scripts give to places, ten at a time, near and far, and every
    sound that a script plays once. Of 3,876 faults planted in lines that only these two runs reach, 942 did not show; these
    lines are in `docs/refactoring/weak-lines.csv`, so no step may rest on them;
    `scrape`, `onlook`, `follow`, `errand`, `attack`, `dents` and `wounds` keep the player from getting in or out of a car by
    himself, and all but `dents` add the animations of one ped (the
    one that moves, looks, follows, attacks or has the order) to the world column. Until 2026-12-25 only the README said so of
    `scrape`, `onlook` and `follow`: traces of them from before then lack the animations.
    With `runover`, `bullets`, `shots` and `brawl` the world column also holds the animations of the ped that is hit
    or shot, or fights, because nothing else in the trace says how a dead ped lies.
    `scene`: the scene editor of the debug menu makes a movie with actors and cars, saves and loads it in the run's own
    folder, never in the game's, and plays it; the player stands still (use it with 3000 frames and `armed`, which
    loads the weapons);
    `phone`: every 420 frames another phone of the map rings as scripts let it, once, again and again or without a
    message, and the player picks it up; once the player sits in a car beside it;
    `firemen`: every 600 frames a fire truck with two men stands near two fires (once near one), and they get out;
    some fires get another one beside them, and some are out before the men are there;
    `fate=passenger`: as `fate`, always in a car that somebody else drives;
    `credits`: the credits of the end of the game run faster over the screen, every other time with the spaces of the
    Italian version and the bars of a cutscene (use it with 3000 frames).
    The settings file is never written and saves go to the run's own folder

  Teleports run first. Each modifier's result and the player's resulting position are
  written as `#` comment lines in the trace. `scenarios.txt` is the standard suite.
- `-harness-userfiles=PATH`: user-files folder (savegames) for the run, e.g. a copy of a
  folder with savegames for `-harness-load`. Default: a fresh empty folder per run.
- `-harness-jitter=MS`: sleep a random 0..MS ms at several points of every frame, seeded
  from the wall clock. A correct harness writes the same trace anyway; use it for the
  self-check (`compare.py --jitter 3`).
- `-harness-fill=N`: new objects get memory filled with the byte N instead of 0. The game reads
  some fields that it never sets; without a fixed value about one start in ten went its own way.
- `<trace>.draws.csv` is written beside every trace: per frame a hash of the texture names and
  render states of the 2D draws, the same for the immediate-mode 3D draws (shadows, particles,
  glass, water), and a hash of the vertices of those. Bullet trails are left out: the original
  draws them differently from run to run. `gate.py` compares it and
  refuses a build that wrote none. `draws_baseline.py` installs the baseline's files and marks what varies in the original. With `-harness-detail` the detail log has one `T2` or `T3` line per draw. Models
  (atomics) are not covered.
- `-harness-state`: also writes `<trace>.state.csv`, the third file: what no column of the trace
  holds. It has one hash per frame for each of 38 kinds of things, so that a difference names its
  kind. See "The third file" below. `gate.py` asks for it and compares it if the computer has the
  original's (`state_baseline_dir`); a round refuses to start without them. The mutation tests
  never ask for it, so that all their scores are measured alike.
  `-harness-state=FROM:TO` also writes every field by its name for these frames to
  `<trace>.fields.txt`: play both builds with it around the first different frame and compare.
- The computer's own mouse stays out of a run, also when a game window comes to the foreground and
  somebody clicks (since 2026-12-24; `TEST_REAL_MOUSE` in `harness.cpp` builds a game that
  pretends this). `icons` puts radar icons on cars, people and objects; `probe` asks about every key.
- `-harness-stack-draw=FRAME:CALL`: write the call stack of one 2D draw to
  `harness_stack.txt` (with the detail log's `D` lines, this finds who draws what).
- `-harness-detail`: also writes `<trace>.detail.txt` with, per frame, each running
  script's instruction pointer and locals, every changed script-space word, and the fields
  of every vehicle and ped (seek position, path nodes, cop state), and one `D` line per 2D
  draw. Use it to find which variable diverged.

Trace columns: `frame, time_ms, rng`, then one 64-bit FNV-1a hash per component
(`peds, vehicles, objects, player, script, camera, world, audio, draw2d`), then counts
(`n_audio` sound requests, `n_draw2d` 2D draw calls) and the player position for
orientation. `audio` covers what the audio code asks for and `draw2d` what is drawn in 2D,
not what the sound card or GPU does with it, so both are machine independent. Draws happen
while rendering, after the frame's line is written, so `draw2d` on line N is frame N-1's
drawing. The trace ends with `# end frames=N`; re3's exit code at shutdown is unreliable
(sometimes 1 after a finished run), so `compare.py` checks the marker instead. Hashes cover values only, never pointers; entities are
identified by pool slot.

## The third file

`<trace>.state.csv` was added on 2026-12-26, after the split 30a11fb501 had passed every round although
it swapped two random numbers: they place the blood under a wounded pedestrian, which was only in the
file of drawings, and the run that has such a pedestrian draws hardly anything in 3D. A run gets about
13% slower with it and the file has about 1 MB.

| Columns | What they hold |
| --- | --- |
| `shadows`, `skidmarks`, `particles`, `rubbish`, `glass`, `coronas` | all in use, also when nothing is drawn |
| `lights` | point lights, bright lights, shining texts, streaks behind cars, antennas |
| `markers` | 3D markers, water cannons, money messages |
| `pickups`, `projectiles`, `shots`, `fires`, `explosions`, `effects` | all in use; `shots` are bullets in flight and the flame-thrower's, `effects` the lasting particle objects |
| `garages`, `cranes`, `cargens`, `phones` | all, with the cars stored in the safe houses |
| `roads` | roadblocks, the lift bridge, which path nodes are switched off |
| `darkel`, `stats` | rampages, statistics |
| `zones` | the player's zone, densities of cars, peds and gangs, the gangs' cars and weapons |
| `population` | counters of peds and cars, when the last police car, fire engine and ambulance came |
| `peds`, `vehicles`, `objects` | flags, timers, weapons, targets, routes, damage, doors, passengers |
| `police` | crimes reported, how many cops may come and do, roadblocks asked for |
| `buildings` | of every building, road and dummy: its model, whether it is visible, solid, damaged |
| `weather`, `colours` | rain, fog, lightning, stored weather; the colours and shadows of the time of day |
| `player` | the player's counters, wasted or busted, restart points |
| `messages`, `camera`, `blips`, `events` | texts that wait, the camera's stored modes and fades, radar blips, events and accidents |
| `streaming` | since 2026-12-28: which models and textures are loaded or asked for, in the order of the lists |
| `sounds` | since 2026-12-28: what the game asks the sound card for, channel by channel |
| `fades` | since 2026-12-28: how the camera fades the music, where it listens for sounds, and the heights of its three views |

Only entries in use count. A pointer counts as the pool and the slot that it points to, and is never
followed, because it may point to something that is gone. The numbers that the game makes from addresses
(of lights, shadows, marks, crimes) are treated in the same way. A text counts by its letters.

Left out, by name:

- never set by the game, found with `-harness-fill=205`: `CPed::m_level`, `m_fBuoyancy`,
  `m_ped_flagI40`, `m_crimeToReportOnPhone`, `CVehicle::m_level` (planes set it, always to
  the same), `m_nMissionValue`, and of vehicles that
  are no cars `bIsVan`, `bIsBus`, `bIsBig`, `bLowVehicle`;
- unused in the source, some never set: `CPed::m_pPathNodesStates`, `m_stateUnused`, `m_timerUnused`,
  `m_wanderRangeBounds`; `CPlayerPed::field_1367`, `field_1413`; `CCopPed::field_1350`, `field_1364`,
  `m_fAbseilPos`; `CEmergencyPed::field_1360`; `CPhysical::m_phys_unused1`, `m_phys_unused2`,
  `m_phy_flagA10`, `m_phy_flagA20`; `CEntity::m_flagE2`; `CVehicle::field_1D0`;
  `CAutomobile::m_auto_unused1`, `m_auto_unused2`, `m_auto_unk1`, `stuff4`; `CBoat::m_boat_unused1` to
  `m_boat_unused4`; `CTrainDoor::field_14`; `CObject::m_obj_unused1`; `CGarage::field_2`, `field_96`,
  `m_sStoredCar`; `CFire::field_20`; `CPlayerInfo::field_248`, `field_268`, `field_272`;
  `CDamageManager::field_18`; `CMessages::PreviousMissionTitle`;
- pointers to things of the engine, or to lists: `m_rwObject`, `m_pFirstReference`, `m_treadable`,
  `m_entryInfoList`, `m_movingListNode`, `m_pFrames`, `m_aCarNodes`, `m_aBoatNodes`, `m_aHeliNodes`,
  `m_aTrainNodes`, `pHandling`, `m_pAtomic`, `m_pMaterial`, `m_pPolyBunch`, `m_ppRaster`; of
  `m_pWeaponModel` and `m_pVehicleAnim` only whether there is one;
- padding between fields, and `CEntity::m_scanCode`, which only says which search saw a thing last;
- the trails of bullets (`CBulletTraces`), whose end the game does not always set;
- what repeats something else: `CParticle::m_vecScreenPosition` (where the last drawing put it),
  `CAutomobile::m_aWheelColPoints` (where the springs, which are held, touch the ground), the text of
  `CMoneyMessage` and the messages of `CPickups`, `CHud`, `CPager` and `COnscreenTimer` (the 2D draws),
  `CPlayerInfo::m_ColModel`, and what the trace holds already.

Fields that the game sets only later or only for some things are held (for example `CPed::m_eventType`
and `CVehicle::m_vecDestinationCoors`): new memory is always 0 in a run, so they are the same in every run
of the same code. A step that starts to set such a field earlier shows here although the game plays the
same.

## The verify gate (one command per refactoring)

```
python tools/replay_harness/verify.py --game-dir F:/gta3              # HEAD vs working tree
python tools/replay_harness/verify.py --game-dir F:/gta3 --quick      # 1 seed x 1000 frames
python tools/replay_harness/verify.py --game-dir F:/gta3 --base master~3 --seeds 3
```

It checks out and builds the baseline ref in a worktree next to the repo
(`<repo>-verify-base`, reused and built incrementally; `vendor/` is copied in once), builds
the working tree as the candidate, then runs every scenario in `scenarios.txt` for N seeds
(default 2 x 2000 frames) under 3 ms jitter. It stops at the first difference (unless
`--keep-going`), prints the scenario, seed, frame and differing columns, where the traces
are, and the `compare.py --detail` command that reruns that case with per-frame detail
logs. Exit code 0 = pass, 1 = behaviour difference, 2 = build or setup error. Prebuilt
executables can be passed with `--baseline-exe` / `--candidate-exe`. The baseline must
contain the harness.

Tested 2026-11-21 with a baseline built from a snapshot of the harness tree: unchanged
working tree PASS (8 scenarios, quick, 263 s including a 67 s full baseline build); the
`0.99f` -> `0.9901f` turn-speed mutation FAIL at new game, seed 1, frame 458, `vehicles`
(33 s, stops at the first difference).

## Comparing two builds

The game folder must be a GTA III PC install with re3's `gamefiles/` copied in, the Play
disc's `audio/` folder copied into `audio/`, and `OpenAL32.dll` and `libmpg123-0.dll`
from `vendor/*/dist/Win64/`. If the radio files were missing on an earlier run, delete
`audio/sound.cache`, which caches zero lengths.

```
python tools/replay_harness/compare.py BASE.exe CANDIDATE.exe --game-dir F:/gta3 --seeds 8 --frames 3000
python tools/replay_harness/compare.py BASE.exe CANDIDATE.exe --game-dir F:/gta3 --seeds 3 --scenario freeroam,armed,wanted=3
python tools/replay_harness/compare.py BASE.exe CANDIDATE.exe --game-dir F:/gta3 --seeds 3 --frames 2000 --jitter 3
```

Each run takes about 6 s for 3000 frames. The script copies both executables into the game
folder (re3 loads data and DLLs from there) and prints one line per seed. Exit code 0 means
every seed matched.

Build the baseline from a separate worktree so the candidate tree stays untouched:

```
git worktree add --detach ../gta3-base <base-ref>
cd ../gta3-base && git submodule update --init
./premake5.exe vs2019 --with-librw
MSBuild build/re3.sln -m -p:Configuration=Release -p:Platform=win-amd64-librw_d3d9-oal -p:PlatformToolset=v143 -p:WindowsTargetPlatformVersion=10.0
```

Both builds must contain the harness, so the baseline must be at or after the commit that
added it.

## Validation (2026-11-21)

- Self-check: one build against itself, 8 seeds x 3000 frames: 8 of 8 identical.
- Scenario self-check: the 7 scenarios in `scenarios.txt` x 3 seeds x 3000 frames:
  21 of 21 identical (after the `GoToNearestDoor` fix below).
- Mutation check: `m_vecTurnSpeed *= 0.99f` changed to `0.9901f` in
  `CPhysical::ApplyAirResistance`: 4 of 4 seeds differ, first at frames 184-458, in the
  `vehicles` column.
- Jitter self-check (all columns, random sleeps of up to 3 ms at several points per frame):
  the scenario suite x 3 seeds x 2000 frames, 21 of 21 identical. This is the strongest
  check: it showed that the earlier unjittered 21/21 results had hidden timing dependence
  (sources 4-6 below).
- Audio mutation check: the road-noise pitch factor `* 0.5f` changed to `* 0.501f` in
  `cAudioManager::ProcessVehicleRoadNoise` (`freeroam,car=taxi`, 3 seeds): all 3 differ from
  frame 2, in the `audio` column only; every other column stays identical for the whole run,
  and audio differs on 821-2532 of 3000 frames.
- Full jitter self-check, 13 scenarios x 2 seeds x 2000 frames: 26 of 26 identical.
- Menu jitter self-check: `freeroam,menu` x 4 seeds x 2000 frames under jitter: 4 of 4
  identical, including a seed that quits through the menu at frame 1048 in both runs.
- HUD mutation check: `MONEY_COLOR(89, 115, 150)` changed to `(90, 115, 150)` in `Hud.cpp`
  (`freeroam,car=taxi`, 3 seeds): all 3 differ from frame 1 in `draw2d` only.

Sources of run-to-run variation found and removed in harness mode:

1. Mission-script waits on audio used real playback: now game-time emulation (`sampman_oal.cpp`).
2. Trains and planes never initialise their steer, gas and brake fields: left out of the hash.
3. `CPed::GoToNearestDoor` passes an uninitialised `CVector` to `SetSeek` when neither front
   door has room (found with a cop chasing a player entering a car). The garbage was a heap
   pointer read as floats, so it changed with ASLR. Harness mode zeroes it. This is a real
   re3 bug and is not fixed for normal play.
4. Streamed models arrived in an order set by the streaming thread, which changed which
   models were evicted and so which peds and cars spawned: reads now complete synchronously.
5. The audio manager asked the sound card whether one-shot samples had finished: all
   channels are now emulated in game time.
6. Pickup glows pulse with a phase taken from the entity's memory address: harness mode
   uses the pool slot.

### Scenarios added 2026-12-23

Scenarios 20 to 26 and seed 168 of 3 and 10, mostly for the camera: `new_runs.py` records each
run, repeats it with jitter and measures its coverage. 21 of 23 runs are kept; the two left out
read an unset variable of the game (`docs/refactoring/suspected-bugs.md`). Lines executed:
53.3% to 54.4%. The earlier 57 runs, their baselines and their map entries are unchanged.

### Hangs

Now and then a game stops responding, with every thread waiting and no processor use. Seen on
2026-12-23: scenario 11 seed 1 at frame 2397 of a refactored build (then 32 of 32 repeats
fine, 16 of them on the baseline build), and once before the first frame. The cause is unknown,
and the baseline build has not been seen to hang, in few repeats. About 2 in 100 starts also
end before the first frame, with an access violation.

A hang decides nothing. `gate.py` repeats the run up to twice and logs it in
`<state>/failed_starts.log`; three hangs are a FAIL. The mutation runner repeats a hang or an
early end once: a kill needs two in a row or a real difference, and the first is kept in the
result as `undecided`. Results before that rule count one hang as a kill: 175 of 5,645 kills. If
all were wrong, the score of tested mutants would be 64.4% instead of 66.5% (AudioLogic.cpp 65.4%
instead of 73.4%, any other file at most 2 points less), and no further file would fall under 50%.
`night.py hangs` tests them all again.

## Coverage

`coverage_build.sh` builds an LLVM source-coverage instrumented copy into `bin/coverage/`
with MSYS2's `clang-cl` (the normal build output is untouched). MSYS2's profile runtime
is built for the MinGW C runtime, so `clang_rt_msvc_shim.c` bridges the few symbols it
needs and runs its initialiser. `coverage_run.sh GAME_DIR OUT_DIR [SEEDS] [FRAMES] [SCENARIO_FILE]` runs
the harness with it and writes `report_*.txt` and `html/index.html`.

Measured 2026-11-21 (new game, re3 `src/` only, librw and vendor excluded):

| Runs | Lines | Branches | Functions |
| --- | --- | --- | --- |
| Startup only (2 idle frames) | 20.0% | 13.9% | 38.9% |
| 1 seed x 3000 frames | 34.0% | 25.3% | |
| 8 seeds x 3000 frames | 40.1% | 31.8% | 59.9% |
| `scenarios.txt`: 7 scenarios x 3 seeds x 3000 frames | 48.9% | 41.2% | |
| `scenarios.txt` with `freeroam,menu`: 8 scenarios x 3 seeds | 49.6% | 42.2% | |
| `scenarios.txt`, 13 scenarios (adds story menu, two boats, Dodo, fire truck) and camera input, x 3 seeds | 51.8% | 43.9% | |

More seeds give diminishing returns (2 seeds 34.7%, 4 seeds 38.0%); scenarios do not.
With the scenario suite, line coverage of the large files moved: `Ped.cpp` 35% to 70%,
`PedFight.cpp` 23% to 65%, `CarCtrl.cpp` 42% to 83%, `PedAI.cpp` 24% to 46%,
`Automobile.cpp` 49% to 66%, `AudioLogic.cpp` 26% to 35%, `Weapon.cpp` 5% to 33%,
`CopPed.cpp` 0% to 59%. The menu scenario lifts `Frontend.cpp` from 1.8% to 20.2% and `PCSave.cpp` from 2.5% to 19%.
Boats, the Dodo, the fire truck and camera-view input then lift `Boat.cpp` 2% to 69%,
`Heli.cpp` 6% to 44%, `WaterCannon.cpp` 21% to 89%, `Cam.cpp` 25% to 33% and `AudioLogic.cpp`
36% to 43%.
Still weak: `Cam.cpp` 33%,
mission scripts (`Script*.cpp` 17-35%), `Garages.cpp` 26%, `save/`.

## Known limits

- **Coverage.** About 49% of lines with the scenario suite (see Coverage). Missions, the
  menu, garages and saving are barely reached; save-game starts (`-harness-load`, untested)
  or menu driving would be needed.
- **Not in the trace:** models (cars, people, buildings); of the drawing, only the 2D and
  immediate-mode 3D draws are compared, the latter and all textures and render states in
  `<trace>.draws.csv`. Audio is checked as requests; the mixing, streaming and radio code
  in the sample manager and music manager is not.
- **The menu (`Frontend.cpp`, 20% covered).** The random walk reaches the pages near the
  top of the menu; deep option pages, the load/delete flows (the user-files folder is
  empty) and controller redefinition are mostly unreached.
- **One configuration.** Only the configuration you run is checked. Code compiled out of it,
  for example `#ifndef FIX_BUGS` branches, needs the build matrix and the literal guard.
- **Same machine and settings.** Traces are compared between builds on one machine with one
  `re3.ini`. Visibility checks depend on the fixed 1280x720 window.
- **Train and plane driving fields** (`m_fSteerAngle`, `m_fGasPedal`, `m_fBrakePedal`) are
  never initialised and are left out of the hash. If a refactoring starts reading them,
  the harness will not notice.
- **Uninitialised reads elsewhere.** Each one found so far was a real bug that showed up as
  a run-to-run difference. More may exist on paths the suite has not reached yet; when a
  self-check fails, use `-harness-detail` and `CHarness::ReportStack` to find the writer.

## Lines that no step may rest on

`docs/refactoring/weak-lines.csv` has all of them, and `replayed.py` reads it: a changed line of the list counts as not
executed. It is found by its text, in that function, in a helper made later, and in a file split off later. When
another run notices a fault in the line, write that run into `shown_by`. If a step has to move such a line with much
else, prove the line alone: on the step's parent, a small helper around it that `putback.py` finds equal. Then add the
step, the line and the proof to `docs/refactoring/weak-proofs.csv`. The sections below keep the reasons.

## Lines of PedObjective.cpp that no step may rest on

Taken out one by one and played with 165 runs; one run executes them, and the record stays the
same: `bScriptObjectiveCompleted = true;` (line 1075 of `campaign/lap2-tools` on 2026-12-25),
`bIsDucking = false;` (1161), `SetShootTimer(time - 500);` (1226) and
`m_carInObjective->bIsBeingCarJacked = false;` (1346). `SetAttackTimer(time);` (1225) shows in s108.

## Lines of Garages.cpp that no step may rest on

The run `deliver` (s114) executes them, but the record stays the same when they are taken out. 12 of 70 planted
faults did not show. Line numbers of master c0b269c925:

- `GARAGE_RESPRAY`: the sound without money (194) and the one for a refused car (200); drawing a new colour again when it
  is the old one (264 to 266); the text `GA_16` (299).
- `GARAGE_COLLECTCARS_*`: the test `m_fFireBlowUpTimer == 0.0f` (604, 607); the test for a wrecked car (609); that an opened
  garage sets `m_pTarget`, with `RegisterReference`, to the player's car (590, 591).
- `GARAGE_CRUSHER`: `bAffectedByGravity = false` (728); `SetMoveSpeed(0.0f, 0.0f, 0.0f)` (729); `UpdateCrusherShake`, both the one
  with random numbers (752) and the one at rest (755).
- `GARAGE_MISSION_KEEPCAR*`: `m_bClosingWithoutTargetCar = true` (783).

`CGarages::SetTargetCarForMissonGarage` also keeps a pointer that is not registered (see suspected-bugs.md): no step may
move, add or drop a read of `m_pTarget`.

What `deliver` proves of the drafts in `campaign/mac-try-200`: 46b0836de (`GARAGE_MISSION`), every line. 63d5c692b (car to come
out of) and d3db39dad (bomb shops) are the same machine code with the function put back. The other four contain
lines of this list. Of 7f0e26f6f (crusher) and e7db09073 (keep car) runs execute all but `default: break;`; 80e6dfb5e
(collect cars) and 987a14dc0 (paint shop) also have a branch that is not built, and in the paint shop no run puts `pos`
at a random place (608 to 610 of that commit).

In `wounds` (s113) no step may rest on the count of shots in the head.
