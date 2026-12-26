# What to play by hand, on one page

No test and no compiler shows that the steps behind this page are right. A script and a reader have compared them with the old code.
Go through the list once, from the top: the riskiest come first. Half an hour should do for all of it.

**If something looks wrong or the game crashes:** write down the number, where you were and what you did. That is enough to find the step
and take it back. The full list with commits is in [`not-proven-play.md`](not-proven-play.md).

| | What to do | What would look wrong |
| --- | --- | --- |
| 1 | Pick up an adrenaline pill. Walk, run and sprint, and wait until it ends. | You move as slowly as everybody else while it lasts, or the player's steps or the game do not go back to normal speed afterwards. |
| 2 | Bring a car that a crane wants to its place: the crane at Portland harbour or the military one. | The hook misses the car's roof, does not take it, hangs in the wrong place, sets it down somewhere else, or stops halfway when you walk off. |
| 3 | Switch the free camera on in the settings. Aim a pistol, an M16 and a rocket launcher while you turn the camera. | The arm, or with a heavy weapon the whole player, does not follow the camera, or shots go another way. |
| 4 | Walk and run into people on the pavement, into gang members and into people who stand still. Lead somebody through a crowd in a mission. | People walk through each other or through you, get stuck, or nobody steps aside, pushes back or falls over. |
| 5 | Get into a car, a van and a bus from both sides, also into a low sports car. Pull drivers out. | The wrong movement plays, the player stands in the door, or gets in on the right and does not move over to the wheel. |
| 6 | Hit and shoot somebody who already lies on the ground, on the back and on the front. Go on with the bat until they die. | The body does not twitch or turns over, or the last hit does not push it away. |
| 7 | Shoot the sniper rifle, and then other weapons, at a wall, a car, a loose box and a person. Shoot at the same things out of a car's window. | You do not hit what you aim at, or a hit makes no sound, sparks, mark or blood. |
| 8 | At night and in rain, look at a car from the front, the back and the side: brake, reverse, siren, alarm, a taxi, a truck with six wheels. | Lights, smoke or skid marks are missing, stand beside the car, or stay on. |
| 9 | Push one car onto another. Stand on a moving boat, and steer a boat into people. | Things stick inside each other or are thrown far away, or you fall through the boat. |
| 10 | Get wanted and fight armed police from behind a car, also with the bat and out of a car. | They never duck, never get up again, or stand there without shooting. |
| 11 | Drive fast into traffic, into two cars at once and along a wall. | Cars do not bounce, dent or sound, or never slide to a stop. |
| 12 | Park a car across the pavement and watch people come. Watch somebody in a mission walk a route to its end. | They walk into the car for good, or do not stop or turn at the end of the route. |

One step cannot be seen by playing: `IsWaterPointBlocked` in `WaterLevel.cpp` only works when the game's file `data/waterpro.dat` is missing and
the game has to work out the water by itself.
