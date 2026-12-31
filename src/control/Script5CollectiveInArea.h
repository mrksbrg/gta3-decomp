#pragma once

#ifdef GTA_SCRIPT_COLLECTIVE

struct CheckedCollectiveArea
{
	bool b3D;
	float infX;
	float infY;
	float supX;
	float supY;
};

bool IsCollectiveInArea(int32 command, const CheckedCollectiveArea &area, const float &infZ, const float &supZ);

#endif
