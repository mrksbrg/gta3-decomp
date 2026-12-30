#include "common.h"
#include "Cranes.h"
#include "Camera.h"
#include "DMAudio.h"
#include "Garages.h"
#include "General.h"
#include "Entity.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Object.h"
#include "World.h"
#include "SaveBuf.h"

bool CCranes::DoesMilitaryCraneHaveThisOneAlready(uint32 mi)
{
	struct tMilitaryCar
	{
		uint32 model;
		int32 flag;
	};

	static const tMilitaryCar aMilitaryCars[] = {
		{ MI_FIRETRUCK, 1 },
		{ MI_AMBULAN, 2 },
		{ MI_ENFORCER, 4 },
		{ MI_FBICAR, 8 },
		{ MI_RHINO, 0x10 },
		{ MI_BARRACKS, 0x20 },
		{ MI_POLICE, 0x40 },
	};

	for (const tMilitaryCar &car : aMilitaryCars) {
		if (car.model == mi)
			return (CarsCollectedMilitaryCrane & car.flag);
	}
	return false;
}
