# What holds files of lane lap2 back

One line per file. Written by hand on 2026-12-24 from the refused steps of the nights before; a
file can move on as soon as its reason is gone. "Not executed" means that no replay runs the
lines, so a helper is only accepted when the compiled code stays identical.

## Scenarios that would help

| File | What stops it | Scenario that would help |
| --- | --- | --- |
| `src/weapons/WeaponSpread.cpp` | the shotgun's hits are not executed | shotgun shots at a ped, a cop, a car, a wall and an object |
| `src/weapons/WeaponImpact.cpp` | shots at dead peds, and peds knocked over, are not executed | shots at a body on the ground |
| `src/audio/PolRadio.cpp` | not executed | a wanted level, so that the police radio speaks |
| `src/audio/RadioStation.cpp` | switching the radio off is not executed | the player turns the radio through all stations and off |
| `src/vehicles/Plane.cpp` | mostly not executed | a run near the airport, with planes that land and start |
| `src/vehicles/Heli.cpp` | mostly not executed | a high wanted level, until the helicopter comes |
| `src/peds/PopulationAdd.cpp` | cops with their weapons and gang members are not executed | streets with gangs, and with a wanted level |
| `src/peds/PedLeader.cpp` | peds that follow a leader into a car or in formation are not executed | a ped that follows the player on foot and into a car |
| `src/renderer/Glass.cpp` | `GeneratePanesForWindow` is mostly not executed | a window that breaks in big panes, by an explosion and by a car |
| `src/weapons/BulletInfo.cpp` | hits of bullets are not executed | sniper shots at a ped, a car, a building and an object |
| `src/weapons/ProjectileInfo.cpp` | `Update` is mostly not executed | a rocket and a petrol bomb that hit something |
| `src/peds/PedGetInCar.cpp` | moving over to the driver's seat is not executed | getting in on the right side, with a driver who stays |
| `src/weapons/WeaponInstantHit.cpp` | two of the four guns are not executed | shots with the AK-47 and the M16 |
| `src/peds/PedCollide.cpp` | the rarer branches are not executed | peds that bump into cars and walls |
| `src/vehicles/VehicleFlying.cpp` | not executed | the player flies the Dodo and a toy helicopter |
| `src/peds/PedFormation.cpp` | peds that are moved next to their leader are not executed | a gang that follows the player around a corner |
| `src/peds/PedOpenCarDoor.cpp`, `src/peds/PedCloseCarDoor.cpp`, `src/peds/PedAlignToCar.cpp` | locked cars and cars that drive off are not executed | a ped that tries a locked car, and one whose car leaves |

## Scenarios that would unlock most

Each line is a helper that is drafted or found by the searches, and compiles differently. It can go in
when a run executes the lines that are named here. The gain is for the file.

| File | Gain | Lines not executed | What a run has to do |
| --- | --- | --- | --- |
| `src/peds/PlayerProcess.cpp` | +0.96 | 454 | the player gets into a low car, and its door rolls shut |
| `src/peds/PedHitByCar.cpp` | +0.47 | 295 to 297, 308, 339 to 341 | a train hits a ped, and a car hits one from behind |
| `src/entities/PhysicalForces.cpp` | +0.42 | 224, 225, 257, 258 | friction between a ped and a loose object, both ways round |
| `src/weapons/BulletInfo.cpp` | +0.42 | 269 to 275 | a sniper shot hits a ped |
| `src/peds/PedFightStrike.cpp` | +0.39 | 225 | the player hits someone after taking adrenaline |
| `src/peds/PedAlignToCar.cpp` | +0.51 | 171, 173, 182, 184 | a ped gets into a van and a bus whose door is already open, on both sides |
| `src/peds/PedAttack.cpp` | +0.38 | 609 to 612 | an attack with a weapon ends in the ways that no run shows |
| `src/weapons/WeaponImpact.cpp` | +0.37 | 363 to 373 | shots at a dead ped on the ground |
| `src/peds/PedCollide.cpp` | +0.23 | 464 to 469 | a mission ped on its way to a place meets another ped |
| `src/entities/PhysicalImpact.cpp` | +0.21 | 256 to 258 | an object breaks when a body hits it, and loses its collision |
| `src/weapons/WeaponSpread.cpp` | +0.13 | 423 to 433 | shotgun shots at a wall and an object |
| `src/peds/PedStartAttack.cpp` | +0.12 | 464, 470, 471 | a ped shoots while it crouches, and at someone on the ground |
| `src/peds/PlayerMove.cpp` | +0.09 | 414, 418 | the player stops while out of breath, and gets the breath back |
| `src/peds/PedInvestigate.cpp` | +0.09 | 314 to 319 | a ped that watches an explosion moves its hands |

Two more runs would check steps that are already in. The runs execute these steps, but no run uses
their whole result.

| File | What a run has to do |
| --- | --- |
| `src/control/RoadBlocks.cpp`, with `src/control/PathPrepare.cpp` | the police put up a road block (lines 122 to 175), which reads the roads and the direction that `PathPrepare.cpp` stores |
| `src/vehicles/CraneSave.cpp` | a game is loaded that was saved while a crane held a vehicle |

## Other reasons

| File | What stops it |
| --- | --- |
| `src/collision/Collision.cpp`, `CollisionLine.cpp`, `CollisionLineModel.cpp`, `CollisionVertical.cpp`, `CollisionModels.cpp`, `CollisionTestLine.cpp` | the code stands in the `#else` of `VU_COLLISION`; the guard counts what each branch holds, so nothing can leave it |
| `src/renderer/HudAfterFade.cpp`, `src/audio/MusicManager.cpp`, `src/audio/AudioActive.cpp`, `src/text/MessageText.cpp`, `src/peds/PedLineUp.cpp`, `src/weapons/BulletInfo.cpp` | long functions with `#ifdef` blocks inside; code is not moved into or out of those |
| `src/renderer/FluffScrollBar.cpp` | the messages of the signs are chosen in long `switch` blocks; helpers for them compile differently, and most messages are not executed |
| `src/peds/PedObjective.cpp` | the large functions wait until a series of steps can be larger |
| `src/entities/PhysicalImpact.cpp` and other callers with many arguments | long argument lists wait for the mutation results |
| `src/vehicles/VehicleDamage.cpp` | the doors compile differently when their four blocks become one |
| `src/peds/PedCloseCarDoor.cpp` | a helper that finds the door (8.67 to 9.24) changes only the function name in the text of an `assert`, and no run executes that line |
| `src/vehicles/CarPreRender.cpp`, `src/vehicles/Boat.cpp`, `src/weapons/WeaponCar.cpp`, `src/objects/ObjectDamage.cpp`, `src/peds/PedFightHit.cpp` | expressions with several random numbers; the checks refuse every step in such a function that compiles differently |
| `src/peds/PedFight.cpp` | `Fight` chooses the next move in one block of 200 lines; a helper for the parts that only scripted fights use compiles differently, and no run executes them |
| `src/peds/PlayerControl.cpp` | the three loops of `CPlayerPed::ProcessWeaponSwitch` end with a `goto`; they stay out unless the owner asks for them |
| `src/audio/sampman_miles.cpp` | stands inside `AUDIO_MSS`; waits for a check that can compile it |
| `src/vehicles/CarHit.cpp` | one helper for the four doors compiles differently, and it needs a new `struct` for its arguments |
| `src/vehicles/CarHydraulics.cpp` | two helpers for the four wheels are in (8.09 to 8.16), shown by replayed lines; larger parts take six or seven arguments |
| `src/weapons/WeaponProjectile.cpp` | a name for the camera modes in first person (8.54 to 9.24) compiles differently, and not all modes are executed |
| `src/peds/PedStartFight.cpp`, `src/peds/PedFightStrike.cpp`, `src/peds/PedFormation.cpp` | what is left are conditions that only a comparison could name, and pairs of helpers that would look alike |
| `src/vehicles/Heli.cpp`, `src/vehicles/Plane.cpp` | a split is blocked by random numbers or by names that only this file knows |
| `src/entities/PhysicalSectors.cpp`, `src/peds/PedRoute.cpp` | every helper tried compiles differently, and no run is known to execute the lines |
| `src/peds/PedCollide.cpp` | the next helpers bring the file to seven functions, and then its average complexity counts against it |
| `src/peds/PlayerAnim.cpp` | one helper for the three groups of walking animations (9.84 to 10.00) compiles the same, but it takes several values, so it needs fault tests |
| `src/weapons/ExplosionUpdate.cpp` | a series cannot change `Explosion.h`, which other files share, so only single steps can add members |
| `src/vehicles/Plane.cpp` | nothing: the end of `CPlane::ProcessControl` (lines 588 to 592) can become a helper, +0.01 |
| `src/peds/PopulationManage.cpp` | nothing: lines 152 to 161 of `CPopulation::ManagePopulation` can become a helper, +0.07 |
| `src/collision/TempColModels.cpp` | nothing: many blocks of `CTempColModels::Initialise` can become helpers |
| `src/peds/PedInvestigate.cpp`, `src/peds/PedLeader.cpp`, `src/peds/PedAlignToCar.cpp`, `src/vehicles/CarDoorAnim.cpp`, `src/objects/ParticleObjectUpdate.cpp`, `src/renderer/GlassPane.cpp`, `src/entities/PhysicalSectorList.cpp` | the helpers that can be proved lower the score, because each is still complicated itself |
| `src/peds/PlayerMove.cpp`, `src/peds/PlayerProcess.cpp`, `src/peds/PedAttack.cpp`, `src/peds/PedStartAttack.cpp`, `src/weapons/WeaponImpact.cpp`, `src/peds/PedHitByCar.cpp`, `src/control/PathLinks.cpp` | the larger blocks compile differently and hold lines that no run executes |

## New runs for these files

Added on 2026-12-25 on the branch campaign/lap2-tools. Steps that need them can be tried again as
soon as the map of executed lines includes them.

| Run | Files whose lines it executes |
| --- | --- |
| s89 `rolldoor` | `src/vehicles/CarDoorAnim.cpp` |
| s90 `runover` | `src/peds/PedHitByCar.cpp` |
| s91 `smash` | `src/objects/ObjectDamage.cpp` |
| s92 `bullets` | `src/weapons/BulletInfo.cpp` |
| s93 `roadblocks` | the road blocks of the police and the army |
| s94 `adrenaline` | `src/peds/PedFightStrike.cpp`, `src/peds/PlayerProcess.cpp` |
| s95 `opendoors` | `src/peds/PedAlignToCar.cpp`, `src/vehicles/CarDoorAnim.cpp` |
| s96 `shots` | `src/weapons/WeaponImpact.cpp` |
| s97 `rub`, `meet` | `src/entities/PhysicalForces.cpp`, `src/peds/PedCollide.cpp` |
| s98 `brawl` | `src/peds/PedFight.cpp`, `src/peds/PedFightHit.cpp` |
| s102 `signs` | `src/renderer/FluffScrollBar.cpp`, `src/renderer/FluffClocks.cpp` |
| s103 `effects`, `glass` | `src/objects/ParticleObjectUpdate.cpp`, `src/renderer/Glass.cpp`, `src/renderer/GlassPane.cpp` |
| s104 `onlook` | `src/peds/PedInvestigate.cpp` |
| s105 `follow` | `src/peds/PedFormation.cpp`, `src/peds/PedLeader.cpp`. No fault test notices the end of a group and the jump back to the leader, so those lines do not count as used |
| s106 `scrape` | `src/entities/PhysicalForces.cpp` |

## Animation steps checked by putting the helper back

The runs do not record the animations of every ped. For these steps `putback.py` finds the same
compiled code as before when the new helper is put back into its caller.

| Step | Result |
| --- | --- |
| 265d578a7 `TakePhotoOfFire` in `src/peds/PedInvestigate.cpp` | identical, with /O1 /Ob1 |
| 42255b6ad `ActAtStall` in `src/peds/PedInvestigate.cpp` | identical, with /O1 /Ob1 |
| 5fbcbfc0e `PassOnMission` in `src/peds/PedCollide.cpp` | identical, with /Ob1. It replaces d0b960cc1, which copied `waitTime` and was not |
| f32ea23ee `AttackVictim` in `src/peds/PedStartAttack.cpp` | identical, with /Ob1 |
| 0fa23da23 `LookAtStall` in `src/peds/PedInvestigate.cpp` | identical, with /O1 /Ob1 |
| 54e836f8d `StandGuardAtSpot`, taken from `src/peds/PedObjective.cpp` | identical, with /O1 /Ob1 |
| 66f58b0f0 `GuardAgainstIntruder`, taken from `src/peds/PedObjective.cpp` | identical, with /Ob1 |

ccbe17fe2 (`CWeapon::FireMelee`) has no new helper, so this check cannot judge it. It is undone
until the runs record those animations.

## Lines that a run executes but that no step may rest on

Taken out or changed one at a time, these leave the record as it was. Replayed lines are no
evidence for them; the compiled code has to be identical.

| Objective in `src/peds/PedObjective.cpp` | Statement | Run |
| --- | --- | --- |
| `OBJECTIVE_KILL_CHAR_ON_FOOT` | `bScriptObjectiveCompleted = true;` | s108 |
| `OBJECTIVE_KILL_CHAR_ON_FOOT` | `bIsDucking = false;`, the first of the two | s108 |
| `OBJECTIVE_KILL_CHAR_ON_FOOT` | `SetShootTimer(time - 500);` | s108 |
| `OBJECTIVE_ENTER_CAR_AS_DRIVER` | `m_carInObjective->bIsBeingCarJacked = false;` | s108 |
| `OBJECTIVE_DESTROY_CAR` | `SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));` | s107 |

`SetAttackTimer(time);` beside the shoot timer does show in s108. In `src/peds/PedDamage.cpp` the
count of head shots does not show in s113.

### Steps that move these lines, checked by putting the helper back

`step.py` logged replayed lines for both steps, which is no evidence for the lines above.

| Step | Lines | Result of `putback.py` |
| --- | --- | --- |
| 9e90da697 `HitTargetWithGun` | `SetShootTimer(time - 500);` | identical, with /O1 /Ob1 |
| 5202e5c97 `KillOnFoot`, a whole case | all three of `OBJECTIVE_KILL_CHAR_ON_FOOT` | says nothing about the whole case; see below |

For `KillOnFoot` the three places were checked one by one in the parent of 5202e5c97, in commits
that are not on this branch. Each place was put into a small helper, one after the other, and
`putback.py` compared each with the step before:

| Helper | Line | Result |
| --- | --- | --- |
| `StandsUpFromDucking` | `bIsDucking = false;` | identical, with /O1 /Ob1, and with the other setting of `VC_PED_PORTS` |
| `HitTargetWithGun` | `SetShootTimer(time - 500);` | identical, with /O1 /Ob1, and with the other setting of `VC_PED_PORTS` |
| `FinishKilling` | `bScriptObjectiveCompleted = true;` | identical, with /Ob1, and with the other setting of `VC_PED_PORTS` |

With these helpers in place first, moving the case moves only their calls. d979fcd6c and 9e90da697
have the first two helpers on this branch; `FinishKilling` was for the check only.

bf71231f5 `ShootAtCarToDestroy` moves the shoot timer of `OBJECTIVE_DESTROY_CAR`, and `putback.py` says
nothing about it. In its parent this one line was put into a helper `WaitForNextShot`: identical,
with /O1 /Ob1, and with the other setting of `VC_PED_PORTS`.

On 2026-12-25 `putback.py` was run for the 49 steps of campaign/lap2-21 with a new helper that did not
have identical code: 45 are identical. The other four are 5202e5c97 and bf71231f5, both above, and
a5bdb7b4e `EnterCarAsDriver` and fbb4ba50f `FindCarToHuntWith`, which were read by hand and hold none of
the places that the runs s105, s107 to s109, s113 and s114 miss.

## Steps that stay in

These change how a value is written, and the result is the same.

| Step | What is different | Why it does no harm |
| --- | --- | --- |
| c5e4c631 in `src/renderer/HudDraw.cpp` | the transparency of a name at the bottom becomes a whole number once, and both colours use it | before, it became the same whole number twice |
| 2211bcb8 in `src/vehicles/CarDamage.cpp` | `doubleMoney` is also written when a wing is not damaged, with `false` | it is still `false` there: one hit damages one part |
| 85da33e8 in `src/vehicles/CarHit.cpp` | the same step, on the code after the split | the same |

## Clean up later

These steps are in master. Their helpers write to three variables of the caller, which is more
than Recipe E, point 4, allows. The behaviour is unchanged, so nothing was undone.

| Step | Helper | What to improve |
| --- | --- | --- |
| 26052e6b7 in `src/peds/PedDamage.cpp` | `IsNotDownYet` (`dieAnim`, `dieDelta`, `dieSpeed`) | fewer outputs, and a name that says that it chooses how the ped dies |
| eb2e70154 in `src/renderer/HeliRender.cpp` | `ChooseDustColour` (`r`, `g`, `b`) | fewer outputs, for example one colour |

## Wishes collected on 2026-12-26, for the morning

- A new run, s117 `freeroam,ram`: branch campaign/lap2-tools at 279f768d. The same trace and drawing twice, 47 of 54 planted
  faults noticed; the seven others are in `tools/replay_harness/README.md` and no step may rest on them. It reaches 38 statements
  of `PhysicalImpact.cpp`, `WeaponImpact.cpp` and `PedHitByCar.cpp` that no other run reaches.
- `putback.py` prints the reason of its second, weaker try. The strict one, which decides, had another reason for four pieces of
  `CHud::Draw`: the code differs with `XBOX_SUBTITLES` on or `GTA_PC` off.
- `logic.py` doesn't follow `{ intensity, size, angle }` into the helper's `glow.intensity` when the caller changed `intensity` before
  the call (`CAutomobile::PreRender`, the lamps of a shining headlight). It does for values that are set once.
- `src/peds/PedAlignToCar.cpp`: the step f52038050 was undone, because `itsLow` exists only with `FIX_BUGS`.
  A version that passes the car instead reads the car later than before, and no run proves it.
- `src/vehicles/CarPreRender.cpp`: larger blocks (the siren, the lights of the player's car, the switching of the lights, the lamps
  seen from the front and from behind) are ready up to 6.29. What stops them is the order of the random numbers of the rain splashes, which
  changes with every new helper, and four lamps with a drawing distance of 0.
- `starts.py`: a constant start value that is used by several blocks of which only one can run (`PhysicalSimpleCar.cpp`, `impulseA` and `impulseB` in the four branches) could move into each helper. Four steps wait for it, about 8.48 to 9.0 and higher.
- `identical.py`: a block that moves together with its `#else` lines, where the played build stays the same and the `#else` lines are word for word the same after the argument names are put in, is refused because the build with `FIX_BUGS` off differs. `PhysicalForces.cpp` (8.44, the direction of friction in four places, then four whole branches), `WeaponSpread.cpp` and `ExplosionAdd.cpp` wait for it.
- Lines for `ENTITY_TYPE_DUMMY` can't be reached, because a dummy never uses collision. The sound of a hit waits for a rule about them: `BulletInfo.cpp` 8.59 to 8.74, `WeaponCar.cpp` 9.50 to 9.68.
- A run is missing in which a ped gets into a car as its driver while a passenger who has to stay sits at the right front door, and the left door has room (`PedCarDoor.cpp`, 9.24 to 9.53).
- `putback.py`: a function with a variable that may be unset is refused even when the variable isn't touched by the step. Waiting: `CWeapon::DoDoomAiming` (`closestEntity`, 9.38 to 10) and `CPed::PedAnimDoorCloseCB` (`door`, 9.48 to 9.51).
- An `assert` that moves into a helper is refused, because it prints the name of the function it stands in (`__FUNCTION__`). `PedCloseCarDoor.cpp` 9.48 to 9.84 waits for it, and `CPhysical::Add`.
- `members.py` doesn't count `m_type`, which is protected in `CEntity`, as private. `CPhysical::RemoveAndAdd` (8.50 to 8.70) could get two members that pick the list of a sector.
- `drawn.py`: `CObject::ObjectDamage` has the same expression with three random numbers in four cases, compiled with several orders, so no case may move, although put back each compiles to the same code (8.91 to about 9.4). Run s91 breaks all four; could its random numbers decide?
- `putback.py`: a helper that itself stands inside an `#if` is refused when the build with that switch on differs. `ParticleObjectUpdate.cpp` has four blocks of splashes inside `#ifdef PC_PARTICLE` that could come out of `EmitParticles` (LoC 187); for three of them the build with the switch on differs, for the fourth put back gives the same code and only the step check refuses.
- `CPed::SetObjective` with a place (`PedSetObjective.cpp`, 8.33 to 8.41): "already goes to this place" as a helper compiles differently, also put back, and no run is known to reach its two early returns.

## Paused on 2026-12-26: drafts that aren't committed yet

The code of every draft is in `docs/refactoring/lap2-drafts/`, one patch per file, with the steps in their order at the top.
They apply to the commit that adds them (`git apply --ignore-whitespace`). A patch holds several steps: commit them one by one with `step.py`.

Ready. The code is the same, the runs execute the lines, or put back it is the same; only the step check itself hasn't run:

| Patch | Steps | Score |
| --- | --- | --- |
| `PhysicalShift` | 2 | 9.28 to 9.58 |
| `CarWeapons` | 8 | 8.71 to 8.93 |
| `WeaponSpread` | 1 | 9.11 to 9.53 |

Waiting for a rule, a tool or a run:

| Patch | Steps | Score | What it waits for |
| --- | --- | --- | --- |
| `PedCarObjective` | 2 | 9.24 to 10 | put-back proof for recipe P |
| `PedCollide` | 4 | from 7.32; 8.54 with a fifth step that isn't proven | put-back proof for recipe P |
| `PlayerMove` | 1 | 9.24 to 9.53 | put-back proof for recipe P |
| `PedFightStrike` | 4 | 7.47 to 7.85 | `nearPed` in checked-variables.csv, which has been added on the tools branch: try it first |
| `PhysicalImpact` | 1 | 7.16 to 7.58 | the map with run s120, and the line of the hydrant off weak-lines.csv |
| `PhysicalSimpleCar` | 3 | from 8.48 | declarations with a start value in a moved block |
| `PedKillObjective` | 2 | from 7.08 | several equal lines `return true;` |
| `WeaponImpact` | 2 | 7.50 to 8.67 | `logic.py` |
| `PedCloseCarDoor`, `PedOpenCarDoor` | 1 each | 9.48 to 9.51, 9.43 to 9.60 | `door` may be unset: put-back proof isn't accepted for it |
| `ParticleObjectAdd` | 2 | 8.60 to 8.78 | nothing, but each step alone lowers the score |
| `BulletInfo` | 2 | 8.66 to 9.51 | the sound of a hit (a dummy is never hit), and a helper with three outputs, one more than allowed |
| `WeaponCar` | 2 | 9.50 to 10 | the sound of a hit, as above. The other step has the same code |

Other wishes:

- Run s120 `words` (campaign/lap2-tools at 550a026c) isn't in the map yet. `BigMessageInUse[0] = 120.0f` in `FadeOutBigMessage` belongs on the weak lines: the run didn't notice a fault there.
- `HudDraw.cpp` (7.60): `FadeVehicleName` gives the same code put back, but lowers the score.
- Tried without gain: `PhysicalForces.cpp` in four parts (8.28), `WeaponFire.cpp`, `PedInvestigate.cpp`, and the left door in `PedAlignToCar.cpp` (8.80).

## Left out on 2026-12-26

Tried or read on the branch campaign/lap2-25, with the rule for steps that nothing proves.

| File | What stops the next step |
| --- | --- |
| `src/vehicles/CarPreRender.cpp` | the random numbers of the rain splashes: some helpers in `PreRender` change the order in which the compiler draws them. Moving the lights first keeps it; one helper for what each wheel leaves behind (a further 0.3) changes it in every order tried, and `SmokeFromExhaust` changes its own `i` |
| `src/objects/ProjectileAdd.cpp`, `src/peds/PedCloseCarDoor.cpp`, `src/peds/PedFightStrike.cpp` | a variable that some path leaves unset (`time`, `door`, `nearPed`) would be handed over |
| `src/weapons/WeaponProjectile.cpp`, `src/weapons/WeaponInstantHit.cpp`, `src/weapons/WeaponSpread.cpp` | the function with five or more arguments was copied by a split, and packing its arguments in both files is refused |
| `src/weapons/WeaponSpread.cpp` | a helper that hands a struct on compares the address of a field with the field, so its words differ |
| `src/entities/PhysicalSectorList.cpp`, `src/entities/PhysicalImpact.cpp`, `src/peds/PedDamage.cpp`, `src/peds/PedStartExitCar.cpp`, `src/peds/PedFight.cpp` | the blocks set three or more variables of their function |
| `src/peds/PedLineUp.cpp`, `src/peds/PedAlignToCar.cpp` | the blocks use variables that exist only under a setting, so the head of a helper would need an `#ifdef` |
| `src/vehicles/CarDoorAnim.cpp`, `src/vehicles/CarHit.cpp`, `src/weapons/WeaponFire.cpp`, `src/weapons/ExplosionUpdate.cpp`, `src/peds/PedFormation.cpp`, `src/peds/PedFight.cpp`, `src/peds/PlayerProcess.cpp`, `src/peds/PedInvestigate.cpp` | plain `switch` blocks with many labels; every label counts, and a table is not a recipe |
| `src/control/PathSwitch.cpp`, `src/control/PathSearch.cpp`, `src/control/PathWander.cpp`, `src/weapons/BulletSniper.cpp`, `src/peds/PedInvestigate.cpp` | functions with many arguments whose calls stand in files of other lanes |
| `src/weapons/BulletSniper.cpp`, `src/objects/ParticleObjectUpdate.cpp` | the code is never compiled with the settings of the game that is played |
| `src/vehicles/CarHydraulics.cpp` | a helper for the raised height would look like the one for a new model (8.67 to 8.57) |
| `src/entities/PhysicalForces.cpp` | a helper for the friction of a thing on a person would look like the other two (8.81 to 8.28) |
| `src/weapons/ExplosionAdd.cpp` | the search for a free slot needs a static member function |
| `src/peds/PlayerTarget.cpp`, `src/peds/PedHitByCar.cpp`, `src/entities/PhysicalWallImpact.cpp`, `src/entities/PhysicalCollision.cpp` | the helpers tried give no better score |
| `src/vehicles/CarInput.cpp` | the steering of a drunk player stands in the `#else` of an `#if 0`, so a helper would need an `#if` of its own |
| `src/objects/ObjectDamage.cpp` | putting the splinters into helpers changes the order of the random numbers in the played build |
| `src/weapons/BulletSniper.cpp` | the numbers handed over in `LocateSniperBulletCommand` may themselves be unset (`Z`, `dZ`) |
| `src/weapons/WeaponInstantHit.cpp` | the shot of the AK-47 in a helper would look like the one of the Colt (8.80 to 8.31) |
| `src/control/PathPedRoute.cpp`, `src/peds/PedSetEntityObjective.cpp`, `src/renderer/HudDraw.cpp`, `src/entities/PhysicalImpact.cpp` | the helpers tried lower the score or gain almost nothing |
| `src/control/PathSearch.cpp` | results of a function would need a struct, which the playbook forbids |
| `src/vehicles/CarPreRender.cpp` | the wheels and the siren: each alone changes the order of the random numbers of the rain |
| `src/vehicles/CarPreRender.cpp` | the exhaust smoke uses the function's own `i` and `n`: a helper would need five arguments, two of them only counters |
| `src/vehicles/CarGen.cpp` | `pCar` may be unset for a motorbike, so parking a car and a boat needs identical code |
| `src/control/PathPrepare.cpp` | the numbers of the file loader would have to become smaller types inside braces, which doesn't compile |
| `src/peds/PedInvestigate.cpp`, `src/renderer/GlassPane.cpp` | the driver of the runs calls the function with the many arguments |
| `src/weapons/WeaponSpread.cpp`, `src/peds/PedAlignToCar.cpp`, `src/entities/PhysicalSectorList.cpp` | the script that compares the words can't follow the step |
| `src/audio/DMAudio.cpp`, `src/control/PathNodes.cpp` | drafts are ready and wait for a tool: a new `#include` for the struct, and addresses of variables that are set only by the call |
| `src/core/Pad.cpp` | the four numbers of `StartShake_Distance` in a struct would bring the file to 10, but a call in `WeaponCar.cpp` asks for the player's vehicle several times in one list of arguments; waits for a check that allows several calls of a function that only reads |
| `src/collision/ColTriangle.cpp` | `CColTriangle::Set` with its corners in a struct would bring the file to 10, but it has a parameter without a name, which the check of the arguments can't read |
| `src/weapons/BulletInfo.cpp` | what a bullet does when it hits something: the script that compares the words can't follow the step |
| `src/core/GameTidy.cpp` | a split needs one declaration in both files, and the file doesn't compile with `USE_CUSTOM_ALLOCATOR` switched on, before the change either |
| `src/core/Fire.cpp` | the helpers tried give no better score, since both functions keep two bumps |
| `src/collision/CollisionModels.cpp` | the blocks for `VU_COLLISION` can't be compiled here |
