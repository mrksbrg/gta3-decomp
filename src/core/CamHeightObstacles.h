#pragma once

void FindClosestPed(CPed *Player, bool &FoundPed, int &ClosestPed, float &ClosestPedDist);
void MoveUpForVehicles(CCam *cam, float DistOnGround, float BetaAngle, CColPoint &colPoint);
