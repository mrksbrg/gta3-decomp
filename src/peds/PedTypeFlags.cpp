#include "common.h"

#include "General.h"
#include "FileMgr.h"
#include "PedType.h"
#include "SaveBuf.h"

uint32
CPedType::FindPedFlag(char *type)
{
	struct tPedFlagName
	{
		const char *name;
		uint32 flag;
	};
	static const tPedFlagName aPedFlagNames[] = {
		{ "PLAYER1", PED_FLAG_PLAYER1 },
		{ "PLAYER2", PED_FLAG_PLAYER2 },
		{ "PLAYER3", PED_FLAG_PLAYER3 },
		{ "PLAYER4", PED_FLAG_PLAYER4 },
		{ "CIVMALE", PED_FLAG_CIVMALE },
		{ "CIVFEMALE", PED_FLAG_CIVFEMALE },
		{ "COP", PED_FLAG_COP },
		{ "GANG1", PED_FLAG_GANG1 },
		{ "GANG2", PED_FLAG_GANG2 },
		{ "GANG3", PED_FLAG_GANG3 },
		{ "GANG4", PED_FLAG_GANG4 },
		{ "GANG5", PED_FLAG_GANG5 },
		{ "GANG6", PED_FLAG_GANG6 },
		{ "GANG7", PED_FLAG_GANG7 },
		{ "GANG8", PED_FLAG_GANG8 },
		{ "GANG9", PED_FLAG_GANG9 },
		{ "EMERGENCY", PED_FLAG_EMERGENCY },
		{ "FIREMAN", PED_FLAG_FIREMAN },
		{ "CRIMINAL", PED_FLAG_CRIMINAL },
		{ "SPECIAL", PED_FLAG_SPECIAL },
		{ "GUN", PED_FLAG_GUN },
		{ "COP_CAR", PED_FLAG_COP_CAR },
		{ "FAST_CAR", PED_FLAG_FAST_CAR },
		{ "EXPLOSION", PED_FLAG_EXPLOSION },
		{ "PROSTITUTE", PED_FLAG_PROSTITUTE },
		{ "DEADPEDS", PED_FLAG_DEADPEDS },
	};

	for(const tPedFlagName &pedFlag : aPedFlagNames)
		if(strcmp(type, pedFlag.name) == 0)
			return pedFlag.flag;
	return 0;
}
