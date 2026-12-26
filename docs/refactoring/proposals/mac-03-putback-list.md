# Lane mac, note 3: drafts that only `putback.py` can decide

Written 2026-12-26. The owner allows a retry of steps that were refused only because the compiled code differed, if `step.py`
accepts them now, by replayed lines or by `putback.py`. On the Mac only replayed lines can be looked at. Of the drafts below at
least one changed line has no run that is known to execute it, so `putback.py` has to say whether they mean the same, and it
needs the Windows compiler. `trials.py` does not call it: it compares the machine code without putting the function back.

**Wish:** run `python tools/refactoring/putback.py COMMIT` on these commits and write the answers into `mac-results.md`. They are
on the trial branches. Lane mac then draws each accepted one again from the current file, one per commit.

Listed are Recipes C, E and P whose score still rises, sorted by that. Left out: steps listed as "undo", steps refused for another
reason than differing code, and 38 drafts of other recipes or with a jump that leaves the block, which Recipe E does not take on
replayed lines or a put-back function. "Redrawn" means that the draft no longer applies as it is, and its score was taken from a
new drawing. Not checked by eye: the conditions of Recipe P for `putback.py` (one place, word for word).

| Commit | File | Score | Recipe | Function | What it does | |
|---|---|---|---|---|---|---|
| `40670c79610a5cf4074989460e1b816ebb44bf87` | ParticleRender.cpp | 8.67 -> 9.24 | E | `CParticle::Render` | Draws the particles of one system in their own function. |  |
| `60db0bc646c7ea1f3e10778504d32d6ad139a773` | RadioStation.cpp | 8.50 -> 9.04 | P | `cMusicManager::GetRadioInCar` | Names the check for a radio that is off. |  |
| `8f27865acea1ab2245022628d413673fe03fc26a` | RadioStation.cpp | 8.50 -> 9.04 | P | `cMusicManager::GetRadioInCar` | Names the check for a radio that is off. |  |
| `0a4088de70ad5067a96f00d0065e244109e42985` | MessageInsert.cpp | 8.10 -> 8.62 | P | `IsKeyToken` | Names the test for the token of a key in Japanese text. |  |
| `7cffbec4e285ba3c5457b1b50d01d5c8597fa12c` | MessageInsert.cpp | 8.10 -> 8.62 | P | `IsNumberToken` | Names the test for the place of a number in a Japanese text. | redrawn |
| `18f4af5d84d0ee3eb7d71f5c9c3b391e969bd8db` | SampleBanks.cpp | 9.53 -> 10.00 | E | `cSampleManager::LoadPedComment` | Checks whether peds may talk now in its own function. |  |
| `a199f5bacb104f5cdf4724953cdfa7ca4133ac15` | WaterCannon.cpp | 9.53 -> 10.00 | E | `CWaterCannon::PushPeds` | Pushes the peds in the box around the jet in its own function. |  |
| `7d5eeddda004e4510c59ac3af53d17aac5460cc9` | debugmenu.cpp | 7.77 -> 8.15 | E | `drawArrow` | Sets the vertices behind an arrow in its own function. |  |
| `6ce79d919366d7d3380599cd56d26f40d4f9abf2` | stream.cpp | 7.64 -> 8.00 | E | `audioFileOpsThread` | Fills the buffers of one stream in its own function. |  |
| `224a563e26526049e1ba37e811e7bdb15067ebee` | ScriptCommands200.cpp | 6.17 -> 6.50 | E | `CRunningScript::ProcessCommands200To299` | Releases the vehicle that was stored before in its own function. |  |
| `287e446947a0cf0345dd74eab9f59884332736ed` | RadioStation.cpp | 8.50 -> 8.82 | P | `cMusicManager::GetRadioInCar` | Names the condition for a running replay. | redrawn |
| `8f4b899a0d79ecc77c1f4ed81ae77a59921efa95` | Script5.cpp | 7.70 -> 8.02 | E | `CTheScripts::SaveAllScripts` | Saves the invisibility settings in their own function. | redrawn |
| `780196df536f050183c9a479a99ac94eb1ddb20d` | Script5Collective.cpp | 3.47 -> 3.76 | E | `CRunningScript::CollectiveInAreaCheckCommand` | Finds the result for a ped in the area in its own function. | redrawn |
| `e84ef1cf699347b5d78f4fe8c88df6aee4b59dae` | Script5Collective.cpp | 3.47 -> 3.74 | P | `CTheScripts::AddPedsInVehicleToCollective` | Names the test for a ped who may join a collective. |  |
| `7d185d8d57a454588a1b47bf565dfbd6f9f25215` | ScriptCommands200.cpp | 6.17 -> 6.43 | E | `CRunningScript::ProcessCommands200To299` | Stores the vehicle the player is in in its own function. |  |
| `0584962689087dc54c0e079b7bf0b9d2dcac39e7` | sampman_oal.cpp | 8.26 -> 8.47 | E | `cSampleManager::InitialiseChannel` | Stops a channel in use in its own function. |  |
| `657a0c9d622922636f2dbc9ae0a5cd93298e0bc8` | AudioLogicWorld.cpp | 6.09 -> 6.29 | E | `cAudioManager::ProcessGarages` | Sets the sound of a car being crushed in its own function. |  |
| `3e48344337c11edf3ac15b9580c96445cd92ccc8` | CameraControl.cpp | 3.24 -> 3.41 | P | `CCamera::CamControl` | Names the condition for a weapon that is aimed in first person. | redrawn |
| `e121583594c23c59325a1992f887c43716c10d1e` | CameraControl.cpp | 3.24 -> 3.41 | P | `CCamera::CamControl` | Names the condition for a weapon that is used in first person. | redrawn |
| `2ca3894b48ca72f60ba4e8539c9010766f3f1082` | CameraControl.cpp | 3.24 -> 3.41 | P | `CCamera::CamControl` | Names the condition for the next zoom of the car camera. | redrawn |
| `715ff206dfca021ba45fd75da8a1bce803363c75` | AudioCollisionSound.cpp | 8.04 -> 8.20 | E | `cAudioManager::SetUpOneShotCollisionSound` | Picks one of the variants of a collision sound in its own function. |  |
| `3ef132e97de50894b979aea5158ed5c84b1bd073` | AudioLogicPed.cpp | 7.00 -> 7.15 | E | `cAudioManager::ProcessPedOneShots` | Plays the second channel of a stereo sound of a ped in its own function. | redrawn |
| `3ff73df0323185023e48df22b03250d334293cc7` | AudioLogicWorld.cpp | 6.09 -> 6.24 | E | `cAudioManager::ProcessBridge` | Plays the sounds of a bridge within hearing distance in its own function. |  |
| `f0d8e121936e0a35fb221b74327ad10ad0cde3b8` | Restart.cpp | 9.53 -> 9.68 | E | `CRestart::FindClosestPoliceRestartPoint` | Looks for a station on any level in its own function. |  |
| `ee53d4fcc9ca2c7a68142ccbd4c83b5e032ea9e0` | WaterLevel.cpp | 6.21 -> 6.36 | P | `CWaterLevel::Initialise` | Names the check for a point of water that is blocked. |  |
| `5509148a6fa405e0c8c3fc72e82a957f1b14ee74` | Renderer.cpp | 9.38 -> 9.53 | E | `CRenderer::PreRender` | Prepares the invisible entities in their own function. |  |
| `d9157e0b20c79b321e556d911540a899be2c0a04` | Script5.cpp | 7.70 -> 7.83 | E | `CTheScripts::LoadAllScripts` | Finds an invisible entity by its type and handle in its own function. |  |
| `57bb4c7f2ba4cb064e6f562fed48d01b0b057a32` | WaterLevel.cpp | 6.21 -> 6.34 | E | `CWaterLevel::RemoveIsolatedWater` | Connects the water blocks beside connected ones in its own function. |  |
| `64205a460ab48aa5a037a667fb2ded85ed4ca349` | AudioLogicPed.cpp | 7.00 -> 7.12 | E | `cAudioManager::ProcessPedOneShots` | Takes the next counter for a sound of a ped in its own function. | redrawn |
| `c83d91bd631d1b43031f96e761d508ba5bc67d82` | CameraControl.cpp | 3.24 -> 3.36 | P | `CCamera::CamControl` | Names the test for a place near the bomb shop. | redrawn |
| `f089d4b471c762292c31dacfb33d354ec4c62693` | Script5.cpp | 7.70 -> 7.79 | E | `CTheScripts::LoadAllScripts` | Finds a swapped building by its type and handle in its own function. |  |
| `fafb6f2c65db206123864ee58f44d5597622c5b0` | CameraControl.cpp | 3.08 -> 3.16 | P | `CCamera::CamControl` | Names the condition for a script that starts a transition during another one. |  |
| `1214237b23527aef9578bcc1e2c216786d616b50` | Script5.cpp | 7.70 -> 7.78 | E | `CTheScripts::SaveAllScripts` | Saves a building swap in its own function. | redrawn |
| `9a0a945942f06b4b7d4ee85a1480567a51786e13` | StreamPlayback.cpp | 9.13 -> 9.21 | E | `CStream::Update` | Starts the track again, unless buffers are left, in its own function. | redrawn |
| `f02f5ed24390ccb6c19415259c4c66d5dea1bfaf` | CameraControl.cpp | 3.24 -> 3.32 | P | `CCamera::CamControl` | Names the test for a big vehicle in a tunnel. | redrawn |
| `033e108619847ef9ee2c6d8280a1f570143315d4` | CameraControl.cpp | 3.24 -> 3.32 | P | `CCamera::CamControl` | Names the condition for aiming at a criminal in front of the player. | redrawn |
| `527c9249c3a2edfd6de63cba0493f358b3a33be6` | CameraControl.cpp | 3.24 -> 3.32 | P | `CCamera::CamControl` | Names the test for an ice cream van in a bomb shop. | redrawn |
| `1dee0d39b1f9da0eb01d598a9f20b3b865aa1d9c` | CameraControl.cpp | 3.24 -> 3.32 | P | `CCamera::CamControl` | Names the test for a criminal in front of the player. | redrawn |
| `76ae711603f9712965e9f7627e0fe0f125da68ac` | Script3Commands700.cpp | 6.02 -> 6.09 | E | `CRunningScript::ProcessCommands700To799` | Checks for a projectile in an area that the script names in its own function. | redrawn |
| `0584be773d3a9385aa11cb903e346bb9991da56c` | Script4Commands900.cpp | 5.07 -> 5.13 | P | `CRunningScript::ProcessCommands900To999` | Names the test for a help text that is skipped when the player aims with the mouse. |  |
| `720774f84e6e310a635c882724857ce353a43ff3` | CraneUpdate.cpp | 8.75 -> 8.80 | E | `CCrane::Update` | Looks for a car in the pickup area of the crane in its own function. |  |
| `b52b8a0ce0ff599f5308665231a17433df00ee65` | GenericGameStorage.cpp | 7.10 -> 7.15 | E | `GenericSave` | Makes the name of the saved game in its own function. | redrawn |
| `ceb8beff3c9fd5ddfde6e7d547587928539669d7` | WaterLevelRender.cpp | 7.69 -> 7.73 | E | `CWaterLevel::RenderWater` | Moves the texture of the water in its own function. |  |
| `89f17d36ba844c1e4f2bbba5335794d69a5d2e25` | WaterLevelRender.cpp | 7.69 -> 7.73 | E | `CWaterLevel::RenderWater` | Moves the texture of the water with the wind in its own function. |  |
| `67e1978d6f91c14922c7a621d1344792fa846fb9` | Script5Collective.cpp | 3.47 -> 3.51 | E | `CTheScripts::AddPedsInVehicleToCollective` | Adds a passenger to a collective in its own function. |  |
| `61aae3431d402f1ce67a715d0cde5a3f38248856` | AudioLogicWorld.cpp | 6.09 -> 6.12 | E | `cAudioManager::ProcessGarages` | Plays the sound of a garage door that opened or closed in its own function. |  |
| `864455a961caeffa3a82c4f178b078969101572b` | Script3Commands700.cpp | 6.02 -> 6.05 | E | `CRunningScript::ProcessCommands700To799` | Checks in its own function whether a weapon has damaged a car. | redrawn |
| `35735e5a025b25c48b861f8db550491cad3271ab` | Script3Commands700.cpp | 6.02 -> 6.05 | E | `CRunningScript::ProcessCommands700To799` | Checks in its own function whether a weapon has damaged a ped. | redrawn |
| `e5494704b54c9adfee2a611d77026e04f6a6cbbe` | Script3Commands700.cpp | 6.02 -> 6.05 | E | `CRunningScript::ProcessCommands700To799` | Activates the crane of the crusher in its own function. | redrawn |
| `f56b28dcfda175f7207eb534f68c89355741bb90` | CraneUpdate.cpp | 8.75 -> 8.78 | P | `CCrane::Update` | Names the test for a crane that has to move or look for a car. |  |
| `cd52b2b7896bae18d2736662072e561d6f6b22e2` | PolRadio.cpp | 8.40 -> 8.43 | P | `cAudioManager::PlaySuspectLastSeen` | Names the test for a police radio that can't take a new message. |  |
| `86af046b625ea775f098d3977b8de07bf07c3108` | StreamPlayback.cpp | 9.13 -> 9.16 | E | `CStream::Update` | Reads the buffer counts of both sources in its own function. | redrawn |
| `84f99600d66e4501cb7f8d86c0733452badc9fb8` | stream.cpp | 7.64 -> 7.66 | P | `CStream::Open` | Names the test for a sound file that could be opened. |  |
| `e75cc1ec2412e9cf6a6b583a5cf3ee07f4e445c2` | AudioLogicPedTalkSpecial.cpp | 8.24 -> 8.26 | P | `cAudioManager::GetSpecialCharacterTalkSfx` | Names the check for the two models of 8-Ball. |  |
| `a8c55a29dfd55a3f98795a0aa735ec5b44503461` | AudioLogicPedTalkSpecial.cpp | 8.24 -> 8.26 | P | `cAudioManager::GetSpecialCharacterTalkSfx` | Names the check for the two models of the old Japanese man. | redrawn |
| `71300bbc25c39daab51d96cab8de9a22cc1a608e` | CameraControl.cpp | 3.24 -> 3.26 | E | `CCamera::CamControl` | Sets the angle of the transition to the camera behind a ped in its own function. | redrawn |
| `fd69d735c18756bcc5e93fef9aeec01802d08f92` | CameraControl.cpp | 3.24 -> 3.26 | E | `CCamera::CamControl` | Starts the camera of an arrest in its own function. | redrawn |
| `14d73ae08d029033c539633d530dc2903abace62` | CameraControl.cpp | 3.24 -> 3.26 | E | `CCamera::CamControl` | Starts the transition of a script in its own function. | redrawn |
| `3f93a437ce4adaf5b9d2ce8f1855c53458182715` | CameraControl.cpp | 3.24 -> 3.26 | E | `CCamera::CamControl` | Finds the angle of the camera for a jump cut to a ped in its own function. | redrawn |
| `bffd96a85cc0f3c75d14c863ded7f71abedb8c2e` | CameraControl.cpp | 3.24 -> 3.26 | E | `CCamera::CamControl` | Chooses the camera for an arrest in its own function. | redrawn |
| `857e199c444014e731aed820d97dd0ce7bf5cb07` | CarCtrlModels.cpp | 9.26 -> 9.28 | E | `CCarCtrl::ChooseModel` | Chooses a model at random by the shares of the zone in its own function. |  |
| `0a537dc2b42598ffca0d93358cbe29403fc42670` | CameraControl.cpp | 3.24 -> 3.25 | E | `CCamera::CamControl` | Waits for the camera to reach a player who is too far away in its own function. | redrawn |

## Second list, 2026-12-26 19:35

Three drafts that were refused for differing code and whose code has moved since, drawn again from the current files. Each is the
only commit of its trial branch. **Wish:** if the comparison calls one NOT IDENTICAL, run `putback.py` on it as well.

| Commit | File | Score | Recipe | Function | What it does | Earlier draft |
|---|---|---|---|---|---|---|
| `5ac1e8740014225cedad57beb0f168e3f8aa0d60` | PolRadio.cpp | 8.43 -> 8.88 | E | `cAudioManager::SetupCrimeReport` | Says in which part of a zone a crime happened in its own function. | `1d867aebb` |
| `55f5a3e30589c0334bfebf68ce8c31dfe583dd73` | GaragesSave.cpp | 9.53 -> 9.84 | E | `CGarage::TidyUpGarageClose` | Removes a car that is outside the garage in its own function. | `7be8005b0` |
| `ac29b5fe13037d89c8c93fd952e6ac9d18b054d4` | StreamPlayback.cpp | 9.13 -> 9.16 | E | `CStream::Update` | Takes the buffers that were played out of both sources in its own function. | `c118332c7` |

If the first one is proven, `PlaySuspectLastSeen` can use the same helper (Recipe D, PolRadio.cpp 8.88 -> 9.09).
