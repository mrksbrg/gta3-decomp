# What to play by hand, on one page

No test and no compiler shows that the steps behind this page are right. A script and a reader have compared them with the old code.
Go through the list once, from the top: the riskiest come first. An hour should do for all of it.

**If something looks wrong or the game crashes:** write down the number, where you were and what you did. That is enough to find the step
and take it back. The full list with commits is in [`not-proven-play.md`](not-proven-play.md).

| | What to do | What would look wrong |
| --- | --- | --- |
| 1 | Play several missions on each island from start to end. Fail one and try it again. Choose one in which a road is closed, too. Start a taxi, a vigilante and a rampage mission. | A person, a car, a marker or a text is missing or in the wrong place, a voice does not come, a timer stands still, traffic drives on the closed road, the mission goes on too early or never, or the screen stays black. |
| 2 | Use the garages: the paint shop when you are wanted, all three bomb shops, the crusher, the garages that collect cars, and your own. Drive in and out, and walk away from an open one. | The door stays open or shut, takes the wrong car, the police go on hunting you after the paint shop, or a price or an explanation is wrong. |
| 3 | Drive with the keyboard and with a gamepad: steer, brake, horn, jump out, shoot out of the side windows, turn the tank's gun. Then walk with the same two. | A key does nothing or something else, the car pulls to one side, or the engine sounds wrong or stops. |
| 4 | Switch through all radio stations, also your own MP3s, in a car and in a police car. Pause, go on, get out and in again. | A name is missing or wrong, the station begins at the wrong place, or it stays silent. |
| 5 | Burn something with the flamethrower. Throw grenades and shoot a rocket between cars and people. | Fire, smoke or sparks are missing or stay for ever, a sound comes from the wrong side, or things near it neither burn nor fly away. |
| 6 | Go through all cameras in a car, on foot and on a train. Let the police chase you with the cinematic one, and zoom with the sniper rifle. With the free camera, aim a pistol, an M16 and a rocket launcher. | The picture jumps, looks through a wall or loses you, a camera is left out, or the arm does not follow where you aim. |
| 7 | Aim at people and at things you can target. Change the target to the left and to the right, with several of them around you, near and far. | The player locks on to the wrong one, to somebody out of range or behind you, or not at all. |
| 8 | Bring a car that a crane wants to its place: the crane at Portland harbour or the military one. Get wanted until a helicopter comes, and shoot it down. | The hook misses the car, sets it down somewhere else or stops halfway, or the helicopter does not follow, shoot or crash. |
| 9 | At night and in rain, look at street lamps, water and cars from all sides: brake, reverse, siren, alarm, a taxi, a truck with six wheels. | Lights, shadows, splashes, smoke or skid marks are missing, stand beside their place, or stay on. |
| 10 | Press F1 after a crash to see it again, F2 to save it and F3 to play the saved one. Save the game at each hideout with a car in the garage, and load it. | The replay shows wrong cars, doors or people, or after loading a car, a building, a mission or the statistics are not as before. |
| 11 | Walk and run into people on the pavement. Get into a car, a van, a bus and a low sports car from both sides, and pull drivers out. | People get stuck or walk through each other, the wrong movement plays, or the player stands in the door. |
| 12 | Hit and shoot somebody who lies on the ground. Shoot the sniper rifle at a wall, a car and a person, and other weapons out of a car. Fight armed police from behind a car. | The body does not twitch, a hit makes no sound, sparks or blood, or the police never duck or never shoot. |
| 13 | Drive fast into traffic, push one car onto another, steer a boat into people, and park across the pavement. | Things stick inside each other or fly far away, cars do not sound or never slide to a stop, or people walk into the car for good. |
| 14 | Open the settings pages from the main menu and in a game. Move every slider with the mouse and with the keys, held down too. Change options and leave the page with and without accepting. Restore the defaults on the sound, display and controller pages. Choose a skin, and change a few keys and clear one. | A slider jumps or makes the wrong sound, a value is not kept or not taken back, the defaults are wrong, the wrong skin is shown, or a key does something else afterwards. |
| 15 | Hit people with a car: slowly and fast, from the front, the side and behind, also police and gang members. Let a car roll into you, and stand between two cars. Walk people into walls, lamp posts and parked cars. | People do not jump aside or fall, fall the wrong way, get up inside the car, stay stuck at an obstacle, or do not get angry. |
| 16 | Drive a car into deep water, fast and slowly, alone and with passengers, and stay in it. Hit people with the baseball bat, standing and lying, also right after an adrenaline pill. | No splash, or a wrong one; people in the car do not drown or drown at once; the bat hits too hard, too weakly or not at all. |
| 17 | Start the game once with no `re3.ini` (put yours aside first), once in a window and once in full screen. Change the resolution and the screen mode in the settings, and switch to another program and back. | The game does not start, says that it cannot find the video mode, takes the wrong size, or the window is off the screen or cut off. |
| 18 | Shoot in the air near people and gang members, leave a body on the pavement, and drive at people who see you coming. Then stand still and watch people for a while. | Nobody flees or fights back, the wrong ones do, people dive the wrong way, or nobody chats, stops or looks around. |
| 19 | Get into and out of parked and moving cars from both sides, with somebody at the wheel and with the way to the door blocked. Listen to the radio while people get in. | People walk into the car or stand still beside it, the wrong door opens, nobody gets out, or the radio does not follow. |
| 20 | Type with every key in the game window: Shift, Ctrl, Alt, the number pad, the function keys. Click and turn the wheel of the mouse. Switch to another program while a key is held. | A key does nothing, does what another one should, or stays down. |
| 21 | Read the moving signs and the news in the streets for a few minutes, at different hours: traffic, shops, used cars, films. Drive on wet and dry ground, and hit walls, cars and fences. | A sign stays empty, shows half a text or the same one all the time; the car slips where it should hold; a crash is silent or sounds wrong. |
| 22 | Open the page with the keys of the controls, move over every row in both columns, change some keys and clear one. Then look at the map marks on the radar, throw grenades and fire bottles, blow up cars, change weapons and aim at several people in turn with the lock. | A row shows the wrong key or none, the highlight sits in the wrong column, the question marks do not blink; a mark is missing or has the wrong size; an explosion does no harm or too much, or comes at the wrong time; the lock picks nobody or the wrong one. |

14, 15, 17, 22 and 21 are the most useful after the night of 29 December. Go on to 13 even if time is short: 11 to 13 took over what stood on this page before 27 December, and their steps are still not proven. The mission with an
explosion in it is gone: a test game plays that now, just as the original does.

Some steps cannot be tried on purpose:

- In `WaterLevel.cpp`, the steps that work out the water only run when the game's file `data/waterpro.dat` is missing.
- In `TexRead.cpp`, the steps that write the picture file only run on the very first start, or after a change of the graphics card.
- Lines for people who make the game (`Debug.cpp`, `PathDisplay.cpp`) are switched off.
- About 40 more changes stand in code that this build leaves out. They have their own section at the end of `not-proven-play.md`.
