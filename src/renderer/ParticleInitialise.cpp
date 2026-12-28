#include "common.h"

#include "main.h"
#include "General.h"
#include "Timer.h"
#include "TxdStore.h"
#include "Entity.h"
#include "Sprite.h"
#include "Camera.h"
#include "Collision.h"
#include "World.h"
#include "Shadows.h"
#include "AudioScriptObject.h"
#include "ParticleObject.h"
#include "Particle.h"
#include "soundlist.h"
#include "debugmenu.h"


//(5)
#define MAX_SMOKE_FILES           ARRAY_SIZE(SmokeFiles)

//(5)
#define MAX_SMOKE2_FILES          ARRAY_SIZE(Smoke2Files)
//(5) 
#define MAX_RUBBER_FILES          ARRAY_SIZE(RubberFiles)
//(5)
#define MAX_RAINSPLASH_FILES      ARRAY_SIZE(RainSplashFiles)
//(3)
#define MAX_WATERSPRAY_FILES      ARRAY_SIZE(WatersprayFiles)
//(6)
#define MAX_EXPLOSIONMEDIUM_FILES ARRAY_SIZE(ExplosionMediumFiles)
//(4)
#define MAX_GUNFLASH_FILES        ARRAY_SIZE(GunFlashFiles)
//(2)
#define MAX_RAINSPLASHUP_FILES    ARRAY_SIZE(RainSplashupFiles)
//(4)
#define MAX_BIRDFRONT_FILES       ARRAY_SIZE(BirdfrontFiles)
//(4)
#define MAX_CARDEBRIS_FILES       ARRAY_SIZE(CardebrisFiles)
//(4)
#define MAX_CARSPLASH_FILES       ARRAY_SIZE(CarsplashFiles)

//(4)
#define MAX_RAINDROP_FILES        ARRAY_SIZE(RaindropFiles)

const char SmokeFiles[][6+1] =
{
	"smoke1",
	"smoke2",
	"smoke3",
	"smoke4",
	"smoke5"
};

const char Smoke2Files[][9+1] =
{
	"smokeII_1",
	"smokeII_2",
	"smokeII_3",
	"smokeII_4",
	"smokeII_5"
};

const char RubberFiles[][7+1] =
{
	"rubber1",
	"rubber2",
	"rubber3",
	"rubber4",
	"rubber5"
};

const char RainSplashFiles[][7+1] =
{
	"splash1",
	"splash2",
	"splash3",
	"splash4",
	"splash5"
};

const char WatersprayFiles[][11+1] =
{
	"waterspray1",
	"waterspray2",
	"waterspray3"
};

const char ExplosionMediumFiles[][7+1] =
{
	"explo01",
	"explo02",
	"explo03",
	"explo04",
	"explo05",
	"explo06"
};

const char GunFlashFiles[][9+1] =
{
	"gunflash1",
	"gunflash2",
	"gunflash3",
	"gunflash4"
};

const char RaindropFiles[][9+1] =
{
	"raindrop1",
	"raindrop2",
	"raindrop3",
	"raindrop4"
};

const char RainSplashupFiles[][10+1] =
{
	"splash_up1",
	"splash_up2"
};

const char BirdfrontFiles[][8+1] =
{
	"birdf_01",
	"birdf_02",
	"birdf_03",
	"birdf_04"
};

const char CardebrisFiles[][12+1] =
{
	"cardebris_01",
	"cardebris_02",
	"cardebris_03",
	"cardebris_04"
};

const char CarsplashFiles[][12+1] =
{
	"carsplash_01",
	"carsplash_02",
	"carsplash_03",
	"carsplash_04"
};

extern RwTexture *gpSmokeTex[MAX_SMOKE_FILES];
extern RwTexture *gpSmoke2Tex[MAX_SMOKE2_FILES];
extern RwTexture *gpRubberTex[MAX_RUBBER_FILES];
extern RwTexture *gpRainSplashTex[MAX_RAINSPLASH_FILES];
extern RwTexture *gpWatersprayTex[MAX_WATERSPRAY_FILES];
extern RwTexture *gpExplosionMediumTex[MAX_EXPLOSIONMEDIUM_FILES];
extern RwTexture *gpGunFlashTex[MAX_GUNFLASH_FILES];
extern RwTexture *gpRainSplashupTex[MAX_RAINSPLASHUP_FILES];
extern RwTexture *gpBirdfrontTex[MAX_BIRDFRONT_FILES];
extern RwTexture *gpCarDebrisTex[MAX_CARDEBRIS_FILES];
extern RwTexture *gpCarSplashTex[MAX_CARSPLASH_FILES];

extern RwTexture *gpFlame1Tex;
extern RwTexture *gpFlame5Tex;
extern RwTexture *gpRainDropSmallTex;
extern RwTexture *gpBloodTex;
extern RwTexture *gpLeafTex;
extern RwTexture *gpCloudTex1; // unused
extern RwTexture *gpCloudTex4;
extern RwTexture *gpBloodSmallTex;
extern RwTexture *gpGungeTex;
extern RwTexture *gpCollisionSmokeTex;
extern RwTexture *gpBulletHitTex;
extern RwTexture *gpGunShellTex;
extern RwTexture *gpWakeOldTex;
extern RwTexture *gpPointlightTex;

RwRaster  *gpSmokeRaster[MAX_SMOKE_FILES];
RwRaster  *gpSmoke2Raster[MAX_SMOKE2_FILES];
RwRaster  *gpRubberRaster[MAX_RUBBER_FILES];
RwRaster  *gpRainSplashRaster[MAX_RAINSPLASH_FILES];
RwRaster  *gpWatersprayRaster[MAX_WATERSPRAY_FILES];
RwRaster  *gpExplosionMediumRaster[MAX_EXPLOSIONMEDIUM_FILES];
RwRaster  *gpGunFlashRaster[MAX_GUNFLASH_FILES];
RwRaster  *gpRainSplashupRaster[MAX_RAINSPLASHUP_FILES];
RwRaster  *gpBirdfrontRaster[MAX_BIRDFRONT_FILES];
RwRaster  *gpCarDebrisRaster[MAX_CARDEBRIS_FILES];
RwRaster  *gpCarSplashRaster[MAX_CARSPLASH_FILES];

RwRaster  *gpFlame1Raster;
RwRaster  *gpFlame5Raster;
RwRaster  *gpRainDropSmallRaster;
RwRaster  *gpBloodRaster;
RwRaster  *gpLeafRaster;
RwRaster  *gpCloudRaster1; // unused
RwRaster  *gpCloudRaster4;
RwRaster  *gpBloodSmallRaster;
RwRaster  *gpGungeRaster;
RwRaster  *gpCollisionSmokeRaster;
RwRaster  *gpBulletHitRaster;
RwRaster  *gpGunShellRaster;
RwRaster  *gpWakeOldRaster;

RwRaster  *gpPointlightRaster;	// CPointLights::RenderFogEffect

extern RwTexture *gpRainDropTex[MAX_RAINDROP_FILES]; // CWeather::RenderRainStreaks

RwRaster  *gpRainDropRaster[MAX_RAINDROP_FILES];

float      CParticle::ms_afRandTable[CParticle::RAND_TABLE_SIZE];

float      CParticle::m_SinTable[CParticle::SIN_COS_TABLE_SIZE];
float      CParticle::m_CosTable[CParticle::SIN_COS_TABLE_SIZE]; 

extern int32 nParticleCreationInterval;
extern float fParticleScaleLimit;

template<int32 N, int32 LEN> static void
LoadTextures(RwTexture *(&textures)[N], RwRaster *(&rasters)[N], const char (&files)[N][LEN])
{
	for ( int32 i = 0; i < N; i++ )
	{
		textures[i] = RwTextureRead(files[i], nil);
		rasters[i] = RwTextureGetRaster(textures[i]);
	}
}

static void
LoadParticleTextureSequences(void)
{
	LoadTextures(gpSmoke2Tex, gpSmoke2Raster, Smoke2Files);
	
	LoadTextures(gpRubberTex, gpRubberRaster, RubberFiles);
	
	LoadTextures(gpRainSplashTex, gpRainSplashRaster, RainSplashFiles);
	
	LoadTextures(gpWatersprayTex, gpWatersprayRaster, WatersprayFiles);
	
	LoadTextures(gpExplosionMediumTex, gpExplosionMediumRaster, ExplosionMediumFiles);
	
	LoadTextures(gpGunFlashTex, gpGunFlashRaster, GunFlashFiles);
	
	LoadTextures(gpRainDropTex, gpRainDropRaster, RaindropFiles);
}

static void
LoadTexture(RwTexture *&texture, RwRaster *&raster, const char *name)
{
	texture = RwTextureRead(name, nil);
	raster = RwTextureGetRaster(texture);
}

static void
ChooseRaster(tParticleSystemData *entry, int32 type)
{
	struct tParticleRaster
	{
		int32 type;
		RwRaster **ppRaster;
	};
	static const tParticleRaster aParticleRasters[] = {
		{ PARTICLE_BLOOD, &gpBloodRaster },
		{ PARTICLE_BLOOD_SMALL, &gpBloodSmallRaster },
		{ PARTICLE_BLOOD_SPURT, &gpBloodSmallRaster },
		{ PARTICLE_DEBRIS2, &gpGungeRaster },
		{ PARTICLE_GUNFLASH, gpGunFlashRaster },
		{ PARTICLE_GUNFLASH_NOANIM, gpGunFlashRaster },
		{ PARTICLE_GUNSMOKE, nil },
		{ PARTICLE_SPLASH, nil },
		{ PARTICLE_FLAME, &gpFlame1Raster },
		{ PARTICLE_CARFLAME, &gpFlame1Raster },
		{ PARTICLE_FIREBALL, &gpFlame5Raster },
		{ PARTICLE_RAIN_SPLASH, gpRainSplashRaster },
		{ PARTICLE_RAIN_SPLASH_BIGGROW, gpRainSplashRaster },
		{ PARTICLE_RAIN_SPLASHUP, gpRainSplashupRaster },
		{ PARTICLE_WATERSPRAY, gpWatersprayRaster },
		{ PARTICLE_SHARD, gpRainDropRaster },
		{ PARTICLE_RAINDROP, gpRainDropRaster },
		{ PARTICLE_RAINDROP_2D, gpRainDropRaster },
		{ PARTICLE_EXPLOSION_MEDIUM, gpExplosionMediumRaster },
		{ PARTICLE_EXPLOSION_LARGE, gpExplosionMediumRaster },
		{ PARTICLE_EXPLOSION_MFAST, gpExplosionMediumRaster },
		{ PARTICLE_EXPLOSION_LFAST, gpExplosionMediumRaster },
		{ PARTICLE_BOAT_WAKE, &gpWakeOldRaster },
		{ PARTICLE_CAR_SPLASH, gpCarSplashRaster },
		{ PARTICLE_WATER_HYDRANT, gpCarSplashRaster },
		{ PARTICLE_PED_SPLASH, gpCarSplashRaster },
		{ PARTICLE_SPARK, &gpRainDropSmallRaster },
		{ PARTICLE_SPARK_SMALL, &gpRainDropSmallRaster },
		{ PARTICLE_RAINDROP_SMALL, &gpRainDropSmallRaster },
		{ PARTICLE_HELI_ATTACK, &gpRainDropSmallRaster },
		{ PARTICLE_DEBRIS, &gpLeafRaster },
		{ PARTICLE_TREE_LEAVES, &gpLeafRaster },
		{ PARTICLE_CAR_DEBRIS, gpCarDebrisRaster },
		{ PARTICLE_HELI_DEBRIS, gpCarDebrisRaster },
		{ PARTICLE_WHEEL_DIRT, gpSmoke2Raster },
		{ PARTICLE_STEAM2, gpSmoke2Raster },
		{ PARTICLE_STEAM_NY, gpSmoke2Raster },
		{ PARTICLE_STEAM_NY_SLOWMOTION, gpSmoke2Raster },
		{ PARTICLE_ENGINE_STEAM, gpSmoke2Raster },
		{ PARTICLE_BOAT_THRUSTJET, gpSmoke2Raster },
		{ PARTICLE_PEDFOOT_DUST, gpSmoke2Raster },
		{ PARTICLE_EXHAUST_FUMES, gpSmoke2Raster },
		{ PARTICLE_GUNSMOKE2, gpRubberRaster },
		{ PARTICLE_RUBBER_SMOKE, gpRubberRaster },
		{ PARTICLE_CARCOLLISION_DUST, &gpCollisionSmokeRaster },
		{ PARTICLE_BURNINGRUBBER_SMOKE, &gpCollisionSmokeRaster },
		{ PARTICLE_WHEEL_WATER, gpSmokeRaster },
		{ PARTICLE_WATER, gpSmokeRaster },
		{ PARTICLE_SMOKE, gpSmokeRaster },
		{ PARTICLE_SMOKE_SLOWMOTION, gpSmokeRaster },
		{ PARTICLE_GARAGEPAINT_SPRAY, gpSmokeRaster },
		{ PARTICLE_STEAM, gpSmokeRaster },
		{ PARTICLE_BOAT_SPLASH, gpSmokeRaster },
		{ PARTICLE_WATER_CANNON, gpSmokeRaster },
		{ PARTICLE_EXTINGUISH_STEAM, gpSmokeRaster },
		{ PARTICLE_HELI_DUST, gpSmokeRaster },
		{ PARTICLE_PAINT_SMOKE, gpSmokeRaster },
		{ PARTICLE_BULLETHIT_SMOKE, gpSmokeRaster },
		{ PARTICLE_GUNSHELL_FIRST, &gpGunShellRaster },
		{ PARTICLE_GUNSHELL, &gpGunShellRaster },
		{ PARTICLE_GUNSHELL_BUMP1, &gpGunShellRaster },
		{ PARTICLE_GUNSHELL_BUMP2, &gpGunShellRaster },
		{ PARTICLE_ENGINE_SMOKE, &gpCloudRaster4 },
		{ PARTICLE_ENGINE_SMOKE2, &gpCloudRaster4 },
		{ PARTICLE_CARFLAME_SMOKE, &gpCloudRaster4 },
		{ PARTICLE_FIREBALL_SMOKE, &gpCloudRaster4 },
		{ PARTICLE_TEST, &gpCloudRaster4 },
		{ PARTICLE_BIRD_FRONT, gpBirdfrontRaster },
	};

	for ( const tParticleRaster &particle : aParticleRasters )
	{
		if ( particle.type == type )
		{
			entry->m_ppRaster = particle.ppRaster;
			return;
		}
	}
}

void CParticle::Initialise()
{
	ReloadConfig();

	CParticleObject::Initialise();

	float randVal = -1.0f;
	for ( int32 i = 0; i < RAND_TABLE_SIZE; i++ )
	{
		ms_afRandTable[i] = randVal;
		randVal += 0.1f;
	}
	
	for ( int32 i = 0; i < SIN_COS_TABLE_SIZE; i++ )
	{		
		float angle = DEGTORAD(float(i) * float(360.0f / SIN_COS_TABLE_SIZE));

		m_SinTable[i] = ::Sin(angle);
		m_CosTable[i] = ::Cos(angle);
	}
	
	int32 slot = CTxdStore::FindTxdSlot("particle");

	CTxdStore::PushCurrentTxd();
	CTxdStore::SetCurrentTxd(slot);
	
	LoadTextures(gpSmokeTex, gpSmokeRaster, SmokeFiles);
	
	LoadParticleTextureSequences();
	
	LoadTextures(gpRainSplashupTex, gpRainSplashupRaster, RainSplashupFiles);
	
	LoadTextures(gpBirdfrontTex, gpBirdfrontRaster, BirdfrontFiles);
	
	LoadTextures(gpCarDebrisTex, gpCarDebrisRaster, CardebrisFiles);
	
	LoadTextures(gpCarSplashTex, gpCarSplashRaster, CarsplashFiles);

	gpFlame1Tex = RwTextureRead("flame1", NULL);
	gpFlame1Raster = RwTextureGetRaster(gpFlame1Tex);

	gpFlame5Tex = RwTextureRead("flame5", nil);
	
//#ifdef FIX_BUGS
#if 0
	gpFlame5Raster = RwTextureGetRaster(gpFlame5Tex);
#else
	// this seems to have become more of a design choice
	gpFlame5Raster = RwTextureGetRaster(gpFlame1Tex);	// copy-paste bug ?
#endif

	LoadTexture(gpRainDropSmallTex, gpRainDropSmallRaster, "rainsmall");

	LoadTexture(gpBloodTex, gpBloodRaster, "blood");

	LoadTexture(gpLeafTex, gpLeafRaster, "gameleaf01_64");

	LoadTexture(gpCloudTex1, gpCloudRaster1, "cloud3");

	LoadTexture(gpCloudTex4, gpCloudRaster4, "cloudmasked");

	LoadTexture(gpBloodSmallTex, gpBloodSmallRaster, "bloodsplat2");

	LoadTexture(gpGungeTex, gpGungeRaster, "gunge");

	LoadTexture(gpCollisionSmokeTex, gpCollisionSmokeRaster, "collisionsmoke");

	LoadTexture(gpBulletHitTex, gpBulletHitRaster, "bullethitsmoke");

	LoadTexture(gpGunShellTex, gpGunShellRaster, "gunshell");

	LoadTexture(gpWakeOldTex, gpWakeOldRaster, "wake_old");

	LoadTexture(gpPointlightTex, gpPointlightRaster, "pointlight");
	
	CTxdStore::PopCurrentTxd();
	
	for ( int32 i = 0; i < MAX_PARTICLES; i++ )
	{
		tParticleSystemData *entry = &mod_ParticleSystemManager.m_aParticles[i];
		
		ChooseRaster(entry, i);
	}

	debug("CParticle ready");
}
