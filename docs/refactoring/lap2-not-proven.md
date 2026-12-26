# Lane lap2: steps that nothing proves, and how to see them in the game

No test, no run and no compiler shows that these steps are right. Each was compared word for word with the old code by a script
(the new function put back into its place, or the struct's fields by the old arguments), and read by eye.
Play the places in the last column once; what is written there is what the old game does.

| Commit | Function | File | Not proven | What to do in the game |
| --- | --- | --- | --- | --- |
| d59f220ec | `CWeapon::FireInstantHitFromCar` | `src/weapons/WeaponCar.cpp` | 14 of 39 lines executed by no known run | Shoot out of a car's window at a crate, a barrel or another loose object, and listen: a bullet has to sound on it as it does on a wall. (Lines for dummies can't be reached in play.) |
| e0f1729c3 | `CWeapon::FireMelee` | `src/weapons/WeaponMelee.cpp` | 8 of 25 lines executed by no known run; 1 of 25 lines in weak-lines.csv | Hit people with the bat until one lies on the ground, and go on hitting that one until they die: the last hit pushes the body away. |
| d9bbe9eca | `CPhysical::ProcessCollisionSectorList_SimpleCar` | `src/entities/PhysicalSimpleCar.cpp` | 1 of 63 lines executed by no known run; 3 of 63 lines in weak-lines.csv | Drive fast into cars in the traffic, two at a time and next to a wall. They have to bounce, dent and sound as always, and slide to a stop. |
| 56aaa938c | `CCrane::FindParametersForTarget` | `src/vehicles/CraneMove.cpp` | 4 of 16 lines executed by no known run | Bring a car to a crane, the one at Portland Harbor or the military one: the hook has to come down on the car's roof, pick it up and let it down at the usual place. |
| 274b2bd89 | `SetMoveAnimSpeeds` | `src/peds/PlayerMove.cpp` | 22 of 22 lines executed by no known run | Pick up an adrenaline pill and walk, run and sprint: the player's own steps have to stay fast while everything else is slow. Wait until it ends: everything goes back to normal speed. |
| 38eeb0932 | `ProcessAdrenaline` | `src/peds/PlayerMove.cpp` | 4 of 8 lines executed by no known run | Pick up an adrenaline pill and walk, run and sprint: the player's own steps have to stay fast while everything else is slow. Wait until it ends: everything goes back to normal speed. |
