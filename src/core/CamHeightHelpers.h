#pragma once

bool ShouldCheckRoadHeight(CCam *cam, bool Inside, bool OnRoad, bool PreviouslyFailedRoadHeightCheck);
bool IsOnRoadSurface(CEntity *target);
void RaiseCamForZoom(CCam *cam);
float FindHeightAbovePlayer(CPed *Ped, CPed *Player);
bool IsPlayerOnBoat(void);
bool MovesUpForVehicles(CCam *cam);
bool MovesUpForRoad(int mode);
void GetOffsetOverClosePed(float PedZDist, float &Offset, float DistScale);
