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

RwTexture *gpRainDropTex[MAX_RAINDROP_FILES]; // CWeather::RenderRainStreaks

RwRaster  *gpRainDropRaster[MAX_RAINDROP_FILES];

float      CParticle::ms_afRandTable[CParticle::RAND_TABLE_SIZE];

float      CParticle::m_SinTable[CParticle::SIN_COS_TABLE_SIZE];
float      CParticle::m_CosTable[CParticle::SIN_COS_TABLE_SIZE]; 

extern int32 nParticleCreationInterval = 1;
extern float fParticleScaleLimit       = 0.5f;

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
	switch ( type )
	{
		case PARTICLE_BLOOD:
			entry->m_ppRaster = &gpBloodRaster;
			break;

		case PARTICLE_BLOOD_SMALL:
		case PARTICLE_BLOOD_SPURT:
			entry->m_ppRaster = &gpBloodSmallRaster;
			break;

		case PARTICLE_DEBRIS2:
			entry->m_ppRaster = &gpGungeRaster;
			break;

		case PARTICLE_GUNFLASH:
		case PARTICLE_GUNFLASH_NOANIM:
			entry->m_ppRaster = gpGunFlashRaster;
			break;

		case PARTICLE_GUNSMOKE:
		case PARTICLE_SPLASH:
			entry->m_ppRaster = nil;
			break;

		case PARTICLE_FLAME:
		case PARTICLE_CARFLAME:
			entry->m_ppRaster = &gpFlame1Raster;
			break;

		case PARTICLE_FIREBALL:
			entry->m_ppRaster = &gpFlame5Raster;
			break;

		case PARTICLE_RAIN_SPLASH:
		case PARTICLE_RAIN_SPLASH_BIGGROW:
			entry->m_ppRaster = gpRainSplashRaster;
			break;

		case PARTICLE_RAIN_SPLASHUP:
			entry->m_ppRaster = gpRainSplashupRaster;
			break;

		case PARTICLE_WATERSPRAY:
			entry->m_ppRaster = gpWatersprayRaster;
			break;

		case PARTICLE_SHARD:
		case PARTICLE_RAINDROP:
		case PARTICLE_RAINDROP_2D:
			entry->m_ppRaster = gpRainDropRaster;
			break;

		case PARTICLE_EXPLOSION_MEDIUM:
		case PARTICLE_EXPLOSION_LARGE:
		case PARTICLE_EXPLOSION_MFAST:
		case PARTICLE_EXPLOSION_LFAST:
			entry->m_ppRaster = gpExplosionMediumRaster;
			break;

		case PARTICLE_BOAT_WAKE:
			entry->m_ppRaster = &gpWakeOldRaster;
			break;

		case PARTICLE_CAR_SPLASH:
		case PARTICLE_WATER_HYDRANT:
		case PARTICLE_PED_SPLASH:
			entry->m_ppRaster = gpCarSplashRaster;
			break;

		case PARTICLE_SPARK:
		case PARTICLE_SPARK_SMALL:
		case PARTICLE_RAINDROP_SMALL:
		case PARTICLE_HELI_ATTACK:
			entry->m_ppRaster = &gpRainDropSmallRaster;
			break;

		case PARTICLE_DEBRIS:
		case PARTICLE_TREE_LEAVES:
			entry->m_ppRaster = &gpLeafRaster;
			break;

		case PARTICLE_CAR_DEBRIS:
		case PARTICLE_HELI_DEBRIS:
			entry->m_ppRaster = gpCarDebrisRaster;
			break;

		case PARTICLE_WHEEL_DIRT:
		case PARTICLE_STEAM2:
		case PARTICLE_STEAM_NY:
		case PARTICLE_STEAM_NY_SLOWMOTION:
		case PARTICLE_ENGINE_STEAM:
		case PARTICLE_BOAT_THRUSTJET:
		case PARTICLE_PEDFOOT_DUST:
		case PARTICLE_EXHAUST_FUMES:
			entry->m_ppRaster = gpSmoke2Raster;
			break;

		case PARTICLE_GUNSMOKE2:
		case PARTICLE_RUBBER_SMOKE:
			entry->m_ppRaster = gpRubberRaster;
			break;

		case PARTICLE_CARCOLLISION_DUST:
		case PARTICLE_BURNINGRUBBER_SMOKE:
			entry->m_ppRaster = &gpCollisionSmokeRaster;
			break;

		case PARTICLE_WHEEL_WATER:
		case PARTICLE_WATER:
		case PARTICLE_SMOKE:
		case PARTICLE_SMOKE_SLOWMOTION:
		case PARTICLE_GARAGEPAINT_SPRAY:
		case PARTICLE_STEAM:
		case PARTICLE_BOAT_SPLASH:
		case PARTICLE_WATER_CANNON:
		case PARTICLE_EXTINGUISH_STEAM:
		case PARTICLE_HELI_DUST:
		case PARTICLE_PAINT_SMOKE:
		case PARTICLE_BULLETHIT_SMOKE:
			entry->m_ppRaster = gpSmokeRaster;
			break;

		case PARTICLE_GUNSHELL_FIRST:
		case PARTICLE_GUNSHELL:
		case PARTICLE_GUNSHELL_BUMP1:
		case PARTICLE_GUNSHELL_BUMP2:
			entry->m_ppRaster = &gpGunShellRaster;
			break;

		case PARTICLE_ENGINE_SMOKE:
		case PARTICLE_ENGINE_SMOKE2:
		case PARTICLE_CARFLAME_SMOKE:
		case PARTICLE_FIREBALL_SMOKE:
		case PARTICLE_TEST:
			entry->m_ppRaster = &gpCloudRaster4;
			break;

		case PARTICLE_BIRD_FRONT:
			entry->m_ppRaster = gpBirdfrontRaster;
			break;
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
