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

struct CMilitaryCar
{
	uint32 model;
	uint32 bit;
};

static const CMilitaryCar militaryCars[] = {
	{ MI_FIRETRUCK, 1 },
	{ MI_AMBULAN, 2 },
	{ MI_ENFORCER, 4 },
	{ MI_FBICAR, 8 },
	{ MI_RHINO, 0x10 },
	{ MI_BARRACKS, 0x20 },
	{ MI_POLICE, 0x40 },
};

void CCranes::RegisterCarForMilitaryCrane(uint32 mi)
{
	for (const CMilitaryCar &car : militaryCars)
		if (car.model == mi)
			CarsCollectedMilitaryCrane |= car.bit;
}
