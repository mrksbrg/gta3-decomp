#include "common.h"

#include "main.h"
#include "FileMgr.h"
#include "Weather.h"
#include "Collision.h"
#include "SurfaceTable.h"
#include "SurfaceTableRead.h"

float
CSurfaceTable::GetWetMultiplier(uint8 surfaceType)
{
	struct tWetSurface
	{
		uint8 surfaceType;
		float slipperiness;
	};
	static const tWetSurface aWetSurfaces[] = {
		{ SURFACE_DEFAULT, 0.25f },
		{ SURFACE_TARMAC, 0.25f },
		{ SURFACE_MUD_DRY, 0.25f },
		{ SURFACE_PAVEMENT, 0.25f },
		{ SURFACE_TRANSPARENT_CLOTH, 0.25f },
		{ SURFACE_WOOD_CRATES, 0.25f },
		{ SURFACE_WOOD_BENCH, 0.25f },
		{ SURFACE_WOOD_SOLID, 0.25f },
		{ SURFACE_HEDGE, 0.25f },
		{ SURFACE_CARDBOARDBOX, 0.25f },
		{ SURFACE_TRANSPARENT_STONE, 0.25f },
		{ SURFACE_GRASS, 0.4f },
		{ SURFACE_CAR, 0.4f },
		{ SURFACE_GLASS, 0.4f },
		{ SURFACE_GARAGE_DOOR, 0.4f },
		{ SURFACE_CAR_PANEL, 0.4f },
		{ SURFACE_THICK_METAL_PLATE, 0.4f },
		{ SURFACE_SCAFFOLD_POLE, 0.4f },
		{ SURFACE_LAMP_POST, 0.4f },
		{ SURFACE_FIRE_HYDRANT, 0.4f },
		{ SURFACE_GIRDER, 0.4f },
		{ SURFACE_METAL_CHAIN_FENCE, 0.4f },
		{ SURFACE_PED, 0.4f },
		{ SURFACE_RUBBER, 0.4f },
		{ SURFACE_PLASTIC, 0.4f },
		{ SURFACE_STEEP_CLIFF, 0.4f },
		{ SURFACE_CONTAINER, 0.4f },
		{ SURFACE_NEWS_VENDOR, 0.4f },
		{ SURFACE_WHEELBASE, 0.4f },
		{ SURFACE_METAL_GATE, 0.4f },
	};

	for(const tWetSurface &surface : aWetSurfaces)
		if(surface.surfaceType == surfaceType)
			return 1.0f - CWeather::WetRoads*surface.slipperiness;

	return 1.0f;
}
