#pragma once

// A helicopter that a mission can switch on: its place in the list, its model and how that is loaded, and its type
struct MissionHeli
{
	int i;
	int model;
	int32 flags;
	bool catalina;
	int type;
};

void UpdateHeliOfMission(bool isOn, const MissionHeli &heli);
void SpawnRequiredHelis(int numHelisRequired);
