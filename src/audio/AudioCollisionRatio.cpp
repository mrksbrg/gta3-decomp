#include "common.h"
#include "DMAudio.h"
#include "Entity.h"
#include "AudioCollision.h"
#include "AudioManager.h"
#include "AudioSamples.h"
#include "SurfaceTable.h"
#include "sampman.h"

float
cAudioManager::GetCollisionOneShotRatio(uint32 a, float b)
{
	struct tCollisionRatio
	{
		uint32 surface;
		float min;
		float max;
		float range;
	};
	static const tCollisionRatio aCollisionRatios[] = {
		{ SURFACE_DEFAULT, 10.f, 60.f, 50.f },
		{ SURFACE_TARMAC, 10.f, 60.f, 50.f },
		{ SURFACE_PAVEMENT, 10.f, 60.f, 50.f },
		{ SURFACE_STEEP_CLIFF, 10.f, 60.f, 50.f },
		{ SURFACE_TRANSPARENT_STONE, 10.f, 60.f, 50.f },
		{ SURFACE_GRASS, 0.f, 2.f, 2.f },
		{ SURFACE_CARDBOARDBOX, 0.f, 2.f, 2.f },
		{ SURFACE_GRAVEL, 0.f, 2.f, 2.f },
		{ SURFACE_MUD_DRY, 0.f, 2.f, 2.f },
		{ SURFACE_CAR, 6.f, 50.f, 44.f },
		{ SURFACE_GLASS, 0.1f, 10.f, 9.9f },
		{ SURFACE_METAL_CHAIN_FENCE, 0.1f, 10.f, 9.9f },
		{ SURFACE_TRANSPARENT_CLOTH, 30.f, 130.f, 100.f },
		{ SURFACE_THICK_METAL_PLATE, 30.f, 130.f, 100.f },
		{ SURFACE_GARAGE_DOOR, 20.f, 100.f, 80.f },
		{ SURFACE_CAR_PANEL, 0.f, 4.f, 4.f },
		{ SURFACE_SCAFFOLD_POLE, 1.f, 10.f, 9.f },
		{ SURFACE_METAL_GATE, 1.f, 10.f, 9.f },
		{ SURFACE_LAMP_POST, 1.f, 10.f, 9.f },
		{ SURFACE_FIRE_HYDRANT, 1.f, 15.f, 14.f },
		{ SURFACE_GIRDER, 8.f, 50.f, 42.f },
		{ SURFACE_PED, 0.f, 20.f, 20.f },
		{ SURFACE_SAND, 0.f, 10.f, 10.f },
		{ SURFACE_WATER, 0.f, 10.f, 10.f },
		{ SURFACE_RUBBER, 0.f, 10.f, 10.f },
		{ SURFACE_WHEELBASE, 0.f, 10.f, 10.f },
		{ SURFACE_WOOD_CRATES, 1.f, 4.f, 3.f },
		{ SURFACE_WOOD_BENCH, 0.1f, 5.f, 4.9f },
		{ SURFACE_WOOD_SOLID, 0.1f, 40.f, 39.9f },
		{ SURFACE_PLASTIC, 0.1f, 4.f, 3.9f },
		{ SURFACE_HEDGE, 0.f, 0.5f, 0.5f },
		{ SURFACE_CONTAINER, 4.f, 40.f, 36.f },
		{ SURFACE_NEWS_VENDOR, 0.f, 5.f, 5.f },
	};

	for(const tCollisionRatio &ratio : aCollisionRatios)
		if(ratio.surface == a)
			return GetCollisionRatio(b, ratio.min, ratio.max, ratio.range);

	return 0.f;
}

float
cAudioManager::GetCollisionLoopingRatio(uint32 a, uint32 b, float c)
{
	return GetCollisionRatio(c, 0.0f, 0.02f, 0.02f);
}

float
cAudioManager::GetCollisionRatio(float a, float b, float c, float d)
{
	float e;
	e = a;
	if(a <= b) return 0.0f;
	if(c <= a) e = c;
	return (e - b) / d;
}
