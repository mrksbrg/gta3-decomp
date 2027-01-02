// The old and the new reader of PARTICLE.CFG side by side: made-up files, and every byte of every particle compared
// drawn: src/renderer/ParticleMgr.cpp c4e241ee7 7f8576277
// missed: ParticleMgr.cpp:777 `break;` -> `nothing` break;, the last case of the switch
// missed: ParticleMgr.cpp:774 `break;` -> `nothing` break;, the last case of the switch
// missed: cParticleSystemMgr::FillParticleColour: `;` for `break;` in `break;`, the last case of the switch, or the one before it, which then runs on into default, where no function knows its number
// missed: cParticleSystemMgr::FillParticleFadeColour: `;` for `break;` in `break;`, the last case of the switch, or the one before it, which then runs on into default, where no function knows its number
// missed: cParticleSystemMgr::FillParticle: `;` for `break;` in `break;`, the last case of the switch, or the one before it, which then runs on into default, where no function knows its number
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#include <cstdlib>
#include <new>
#define BIT(n) (1<<(n))
#define ASSERT(x) do{if(!(x))L(999);}while(0)
#define VALIDATE_SIZE(a,b)
#define SQR(x) ((x)*(x))
enum tParticleType{PARTICLE_FIRST};enum{MAX_PARTICLES=68};struct RwRGBA{uint8 red,green,blue,alpha;};struct RwRaster;struct CParticle;char work_buff[55000];char text[55000];struct CFileMgr{static void SetDir(const char*s){L(1);S(s);}static void LoadFile(const char*n,void*b,int c,const char*){L(2);S(n);L(c);memcpy(b,text,sizeof text);}};
namespace Old {



enum
{
	ZCHECK_FIRST      = BIT(0),
	ZCHECK_STEP       = BIT(1),
	DRAW_OPAQUE       = BIT(2),
	SCREEN_TRAIL      = BIT(3),
	SPEED_TRAIL       = BIT(4),
	RAND_VERT_V       = BIT(5),
	CYCLE_ANIM        = BIT(6),
	DRAW_DARK         = BIT(7),
	VERT_TRAIL        = BIT(8),
	_FLAG9            = BIT(9),		// unused
	DRAWTOP2D         = BIT(10),
	CLIPOUT2D         = BIT(11),
	ZCHECK_BUMP       = BIT(12),
	ZCHECK_BUMP_FIRST = BIT(13)
};


struct tParticleSystemData
{
	tParticleType m_Type;
	char          m_aName[20];
	float         m_fCreateRange;
	float         m_fDefaultInitialRadius;
	float         m_fExpansionRate;
	uint16        m_nZRotationInitialAngle;
	int16         m_nZRotationAngleChangeAmount;
	uint16        m_nZRotationChangeTime;
	uint16        m_nZRadiusChangeTime;
	float         m_fInitialZRadius;
	float         m_fZRadiusChangeAmount;
	uint16        m_nFadeToBlackTime;
	int16         m_nFadeToBlackAmount;
	uint8         m_nFadeToBlackInitialIntensity;
	uint8         m_nFadeAlphaInitialIntensity;
	uint16        m_nFadeAlphaTime;
	int16         m_nFadeAlphaAmount;
	uint16        m_nStartAnimationFrame;
	uint16        m_nFinalAnimationFrame;
	uint16        m_nAnimationSpeed;
	uint16        m_nRotationSpeed;
	float         m_fGravitationalAcceleration;
	int32         m_nFrictionDecceleration;
	int32         m_nLifeSpan;
	float         m_fPositionRandomError;
	float         m_fVelocityRandomError;
	float         m_fExpansionRateError;
	int32         m_nRotationRateError;
	uint32        m_nLifeSpanErrorShape;
	float         m_fTrailLengthMultiplier;
	uint32        Flags;
	RwRGBA        m_RenderColouring;
	uint8         m_InitialColorVariation;
	RwRGBA        m_FadeDestinationColor;
	uint32        m_ColorFadeTime;

	RwRaster      **m_ppRaster;
	CParticle     *m_pParticles;
};

VALIDATE_SIZE(tParticleSystemData, 0x88);

class cParticleSystemMgr
{
	enum
	{
		CFG_PARAM_PARTICLE_TYPE_NAME = 0,
		CFG_PARAM_RENDER_COLOURING_R,
		CFG_PARAM_RENDER_COLOURING_G,
		CFG_PARAM_RENDER_COLOURING_B,
		CFG_PARAM_INITIAL_COLOR_VARIATION,
		CFG_PARAM_FADE_DESTINATION_COLOR_R,
		CFG_PARAM_FADE_DESTINATION_COLOR_G,
		CFG_PARAM_FADE_DESTINATION_COLOR_B,
		CFG_PARAM_COLOR_FADE_TIME,
		CFG_PARAM_DEFAULT_INITIAL_RADIUS,
		CFG_PARAM_EXPANSION_RATE,
		CFG_PARAM_INITIAL_INTENSITY,
		CFG_PARAM_FADE_TIME,
		CFG_PARAM_FADE_AMOUNT,
		CFG_PARAM_INITIAL_ALPHA_INTENSITY,
		CFG_PARAM_FADE_ALPHA_TIME,
		CFG_PARAM_FADE_ALPHA_AMOUNT,
		CFG_PARAM_INITIAL_ANGLE,
		CFG_PARAM_CHANGE_TIME,
		CFG_PARAM_ANGLE_CHANGE_AMOUNT,
		CFG_PARAM_INITIAL_Z_RADIUS,
		CFG_PARAM_Z_RADIUS_CHANGE_TIME,
		CFG_PARAM_Z_RADIUS_CHANGE_AMOUNT,
		CFG_PARAM_ANIMATION_SPEED,
		CFG_PARAM_START_ANIMATION_FRAME,
		CFG_PARAM_FINAL_ANIMATION_FRAME,
		CFG_PARAM_ROTATION_SPEED,
		CFG_PARAM_GRAVITATIONAL_ACCELERATION,
		CFG_PARAM_FRICTION_DECCELERATION,
		CFG_PARAM_LIFE_SPAN,
		CFG_PARAM_POSITION_RANDOM_ERROR,
		CFG_PARAM_VELOCITY_RANDOM_ERROR,
		CFG_PARAM_EXPANSION_RATE_ERROR,
		CFG_PARAM_ROTATION_RATE_ERROR,
		CFG_PARAM_LIFE_SPAN_ERROR_SHAPE,
		CFG_PARAM_TRAIL_LENGTH_MULTIPLIER,
		CFG_PARAM_PARTICLE_CREATE_RANGE,
		CFG_PARAM_FLAGS,

		MAX_CFG_PARAMS,
		CFG_PARAM_FIRST = CFG_PARAM_PARTICLE_TYPE_NAME,
		CFG_PARAM_LAST = CFG_PARAM_FLAGS
	};

public:
	tParticleSystemData m_aParticles[MAX_PARTICLES];

	cParticleSystemMgr();

	void Initialise();
	void LoadParticleData();
	void LoadParticleLine(char *line, tParticleSystemData *&entry, int32 &type);
	void FillParticleAnimation(int32 param, char *value, tParticleSystemData *entry);
	void FillParticleMovement(int32 param, char *value, tParticleSystemData *entry);
	void FillParticleRotation(int32 param, char *value, tParticleSystemData *entry);
	void FillParticleSize(int32 param, char *value, tParticleSystemData *entry);
	void FillParticleFade(int32 param, char *value, tParticleSystemData *entry);
	void FillParticleFadeColour(int32 param, char *value, tParticleSystemData *entry);
	void FillParticleColour(int32 param, char *value, tParticleSystemData *entry);
	void FillParticle(int32 param, char *value, tParticleSystemData *&entry, int32 &type);
	void RangeCheck(tParticleSystemData *pData) { }
};

VALIDATE_SIZE(cParticleSystemMgr, 0x2420);

extern cParticleSystemMgr mod_ParticleSystemManager;



cParticleSystemMgr mod_ParticleSystemManager;

const char *ParticleFilename = "PARTICLE.CFG";

cParticleSystemMgr::cParticleSystemMgr()
{
	memset(this, 0, sizeof(*this));
}

void cParticleSystemMgr::Initialise()
{
	LoadParticleData();
	
	for ( int32 i = 0; i < MAX_PARTICLES; i++ )
		m_aParticles[i].m_pParticles = nil;
}

void cParticleSystemMgr::LoadParticleData()
{
	CFileMgr::SetDir("DATA");
	CFileMgr::LoadFile(ParticleFilename, work_buff, ARRAY_SIZE(work_buff), "r");
	CFileMgr::SetDir("");
	
	tParticleSystemData *entry = nil;
	int32 type = PARTICLE_FIRST;
	
	char *lineStart = (char *)work_buff;
	char *lineEnd = lineStart + 1;
	
	char line[500];

	while ( true )
	{
		ASSERT(lineStart != nil);
		ASSERT(lineEnd != nil);
		
		while ( *lineEnd != '\n' )
			++lineEnd;
		
		int32 lineLength = lineEnd - lineStart;
#ifdef GTA_PS2
		// CRs are left untouched. we assume every line ends in one
		lineLength--;
#endif
		
		ASSERT(lineLength < 500);

		strncpy(line, lineStart, lineLength);
		
		line[lineLength] = '\0';
		
		if ( !strcmp(line, ";the end") )
			break;
		
		if ( *line != ';' )
		{
			LoadParticleLine(line, entry, type);
		}
		
		lineEnd++;
		lineStart = lineEnd;
		lineEnd++;
	}
}

void
cParticleSystemMgr::FillParticleAnimation(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_ANIMATION_SPEED:
			entry->m_nAnimationSpeed = atoi(value);
			break;

		case CFG_PARAM_START_ANIMATION_FRAME:
			entry->m_nStartAnimationFrame = atoi(value);
			break;

		case CFG_PARAM_FINAL_ANIMATION_FRAME:
			entry->m_nFinalAnimationFrame = atoi(value);
			break;
	}
}

void
cParticleSystemMgr::FillParticleMovement(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_GRAVITATIONAL_ACCELERATION:
			entry->m_fGravitationalAcceleration = atof(value);
			break;

		case CFG_PARAM_FRICTION_DECCELERATION:
			entry->m_nFrictionDecceleration = atoi(value);
			break;

		case CFG_PARAM_POSITION_RANDOM_ERROR:
			entry->m_fPositionRandomError = atof(value);
			break;

		case CFG_PARAM_VELOCITY_RANDOM_ERROR:
			entry->m_fVelocityRandomError = atof(value);
			break;

		case CFG_PARAM_TRAIL_LENGTH_MULTIPLIER:
			entry->m_fTrailLengthMultiplier = atof(value);
			break;

		case CFG_PARAM_PARTICLE_CREATE_RANGE:
			entry->m_fCreateRange = SQR(atof(value));
			break;
		default:
			FillParticleAnimation(param, value, entry);
			break;
	}
}

void
cParticleSystemMgr::FillParticleRotation(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_INITIAL_ANGLE:
			entry->m_nZRotationInitialAngle = atoi(value);
			break;

		case CFG_PARAM_CHANGE_TIME:
			entry->m_nZRotationChangeTime = atoi(value);
			break;

		case CFG_PARAM_ANGLE_CHANGE_AMOUNT:
			entry->m_nZRotationAngleChangeAmount = atoi(value);
			break;

		case CFG_PARAM_ROTATION_SPEED:
			entry->m_nRotationSpeed = atoi(value);
			break;

		case CFG_PARAM_ROTATION_RATE_ERROR:
			entry->m_nRotationRateError = atoi(value);
			break;
		default:
			FillParticleMovement(param, value, entry);
			break;
	}
}

void
cParticleSystemMgr::FillParticleSize(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_DEFAULT_INITIAL_RADIUS:
			entry->m_fDefaultInitialRadius = atof(value);
			break;

		case CFG_PARAM_EXPANSION_RATE:
			entry->m_fExpansionRate = atof(value);
			break;

		case CFG_PARAM_INITIAL_Z_RADIUS:
			entry->m_fInitialZRadius = atof(value);
			break;

		case CFG_PARAM_Z_RADIUS_CHANGE_TIME:
			entry->m_nZRadiusChangeTime = atoi(value);
			break;

		case CFG_PARAM_Z_RADIUS_CHANGE_AMOUNT:
			entry->m_fZRadiusChangeAmount = atof(value);
			break;

		case CFG_PARAM_EXPANSION_RATE_ERROR:
			entry->m_fExpansionRateError = atof(value);
			break;
		default:
			FillParticleRotation(param, value, entry);
			break;
	}
}

void
cParticleSystemMgr::FillParticleFade(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_INITIAL_INTENSITY:
			entry->m_nFadeToBlackInitialIntensity = atoi(value);
			break;

		case CFG_PARAM_FADE_TIME:
			entry->m_nFadeToBlackTime = atoi(value);
			break;

		case CFG_PARAM_FADE_AMOUNT:
			entry->m_nFadeToBlackAmount = atoi(value);
			break;

		case CFG_PARAM_INITIAL_ALPHA_INTENSITY:
			entry->m_nFadeAlphaInitialIntensity = atoi(value);
			break;

		case CFG_PARAM_FADE_ALPHA_TIME:
			entry->m_nFadeAlphaTime = atoi(value);
			break;

		case CFG_PARAM_FADE_ALPHA_AMOUNT:
			entry->m_nFadeAlphaAmount = atoi(value);
			break;
		default:
			FillParticleSize(param, value, entry);
			break;
	}
}

void
cParticleSystemMgr::FillParticleFadeColour(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_FADE_DESTINATION_COLOR_R:
			entry->m_FadeDestinationColor.red = atoi(value);
			break;

		case CFG_PARAM_FADE_DESTINATION_COLOR_G:
			entry->m_FadeDestinationColor.green = atoi(value);
			break;

		case CFG_PARAM_FADE_DESTINATION_COLOR_B:
			entry->m_FadeDestinationColor.blue = atoi(value);
			break;

		case CFG_PARAM_COLOR_FADE_TIME:
			entry->m_ColorFadeTime = atoi(value);
			break;
		default:
			FillParticleFade(param, value, entry);
			break;
	}
}

void
cParticleSystemMgr::FillParticleColour(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_RENDER_COLOURING_R:
			entry->m_RenderColouring.red = atoi(value);
			break;

		case CFG_PARAM_RENDER_COLOURING_G:
			entry->m_RenderColouring.green = atoi(value);
			break;

		case CFG_PARAM_RENDER_COLOURING_B:
			entry->m_RenderColouring.blue = atoi(value);
			break;

		case CFG_PARAM_INITIAL_COLOR_VARIATION:
			entry->m_InitialColorVariation = Min(atoi(value), 100);
			break;
		default:
			FillParticleFadeColour(param, value, entry);
			break;
	}
}

void
cParticleSystemMgr::FillParticle(int32 param, char *value, tParticleSystemData *&entry, int32 &type)
{
	switch ( param )
	{
		case CFG_PARAM_PARTICLE_TYPE_NAME:
			ASSERT(type < MAX_PARTICLES);
			entry = &m_aParticles[type];
			ASSERT(entry != nil);
			entry->m_Type = (tParticleType)type++;
			strcpy(entry->m_aName, value);
			break;

		case CFG_PARAM_LIFE_SPAN:
			entry->m_nLifeSpan = atoi(value);
			break;

		case CFG_PARAM_LIFE_SPAN_ERROR_SHAPE:
			entry->m_nLifeSpanErrorShape = atoi(value);
			break;

		case CFG_PARAM_FLAGS:
			entry->Flags = atoi(value);
			break;
		default:
			FillParticleColour(param, value, entry);
			break;
	}
}

void cParticleSystemMgr::LoadParticleLine(char *line, tParticleSystemData *&entry, int32 &type)
{
	char delims[4];
	int32 param = CFG_PARAM_FIRST;

	strcpy(delims, " \t");
	
	char *value = strtok(line, delims);
	
	ASSERT(value != nil);
	
	do
	{	
		FillParticle(param, value, entry, type);
		
		value = strtok(nil, delims);

		param++;

		if ( param > CFG_PARAM_LAST )
			param = CFG_PARAM_FIRST;

	} while ( value != nil );
}
}
namespace New {
// NEW CODE: above stand the stand-ins, below the words of the draft



enum
{
	ZCHECK_FIRST      = BIT(0),
	ZCHECK_STEP       = BIT(1),
	DRAW_OPAQUE       = BIT(2),
	SCREEN_TRAIL      = BIT(3),
	SPEED_TRAIL       = BIT(4),
	RAND_VERT_V       = BIT(5),
	CYCLE_ANIM        = BIT(6),
	DRAW_DARK         = BIT(7),
	VERT_TRAIL        = BIT(8),
	_FLAG9            = BIT(9),		// unused
	DRAWTOP2D         = BIT(10),
	CLIPOUT2D         = BIT(11),
	ZCHECK_BUMP       = BIT(12),
	ZCHECK_BUMP_FIRST = BIT(13)
};


struct tParticleSystemData
{
	tParticleType m_Type;
	char          m_aName[20];
	float         m_fCreateRange;
	float         m_fDefaultInitialRadius;
	float         m_fExpansionRate;
	uint16        m_nZRotationInitialAngle;
	int16         m_nZRotationAngleChangeAmount;
	uint16        m_nZRotationChangeTime;
	uint16        m_nZRadiusChangeTime;
	float         m_fInitialZRadius;
	float         m_fZRadiusChangeAmount;
	uint16        m_nFadeToBlackTime;
	int16         m_nFadeToBlackAmount;
	uint8         m_nFadeToBlackInitialIntensity;
	uint8         m_nFadeAlphaInitialIntensity;
	uint16        m_nFadeAlphaTime;
	int16         m_nFadeAlphaAmount;
	uint16        m_nStartAnimationFrame;
	uint16        m_nFinalAnimationFrame;
	uint16        m_nAnimationSpeed;
	uint16        m_nRotationSpeed;
	float         m_fGravitationalAcceleration;
	int32         m_nFrictionDecceleration;
	int32         m_nLifeSpan;
	float         m_fPositionRandomError;
	float         m_fVelocityRandomError;
	float         m_fExpansionRateError;
	int32         m_nRotationRateError;
	uint32        m_nLifeSpanErrorShape;
	float         m_fTrailLengthMultiplier;
	uint32        Flags;
	RwRGBA        m_RenderColouring;
	uint8         m_InitialColorVariation;
	RwRGBA        m_FadeDestinationColor;
	uint32        m_ColorFadeTime;

	RwRaster      **m_ppRaster;
	CParticle     *m_pParticles;
};

VALIDATE_SIZE(tParticleSystemData, 0x88);

class cParticleSystemMgr
{
	enum
	{
		CFG_PARAM_PARTICLE_TYPE_NAME = 0,
		CFG_PARAM_RENDER_COLOURING_R,
		CFG_PARAM_RENDER_COLOURING_G,
		CFG_PARAM_RENDER_COLOURING_B,
		CFG_PARAM_INITIAL_COLOR_VARIATION,
		CFG_PARAM_FADE_DESTINATION_COLOR_R,
		CFG_PARAM_FADE_DESTINATION_COLOR_G,
		CFG_PARAM_FADE_DESTINATION_COLOR_B,
		CFG_PARAM_COLOR_FADE_TIME,
		CFG_PARAM_DEFAULT_INITIAL_RADIUS,
		CFG_PARAM_EXPANSION_RATE,
		CFG_PARAM_INITIAL_INTENSITY,
		CFG_PARAM_FADE_TIME,
		CFG_PARAM_FADE_AMOUNT,
		CFG_PARAM_INITIAL_ALPHA_INTENSITY,
		CFG_PARAM_FADE_ALPHA_TIME,
		CFG_PARAM_FADE_ALPHA_AMOUNT,
		CFG_PARAM_INITIAL_ANGLE,
		CFG_PARAM_CHANGE_TIME,
		CFG_PARAM_ANGLE_CHANGE_AMOUNT,
		CFG_PARAM_INITIAL_Z_RADIUS,
		CFG_PARAM_Z_RADIUS_CHANGE_TIME,
		CFG_PARAM_Z_RADIUS_CHANGE_AMOUNT,
		CFG_PARAM_ANIMATION_SPEED,
		CFG_PARAM_START_ANIMATION_FRAME,
		CFG_PARAM_FINAL_ANIMATION_FRAME,
		CFG_PARAM_ROTATION_SPEED,
		CFG_PARAM_GRAVITATIONAL_ACCELERATION,
		CFG_PARAM_FRICTION_DECCELERATION,
		CFG_PARAM_LIFE_SPAN,
		CFG_PARAM_POSITION_RANDOM_ERROR,
		CFG_PARAM_VELOCITY_RANDOM_ERROR,
		CFG_PARAM_EXPANSION_RATE_ERROR,
		CFG_PARAM_ROTATION_RATE_ERROR,
		CFG_PARAM_LIFE_SPAN_ERROR_SHAPE,
		CFG_PARAM_TRAIL_LENGTH_MULTIPLIER,
		CFG_PARAM_PARTICLE_CREATE_RANGE,
		CFG_PARAM_FLAGS,

		MAX_CFG_PARAMS,
		CFG_PARAM_FIRST = CFG_PARAM_PARTICLE_TYPE_NAME,
		CFG_PARAM_LAST = CFG_PARAM_FLAGS
	};

public:
	tParticleSystemData m_aParticles[MAX_PARTICLES];

	cParticleSystemMgr();

	void Initialise();
	void LoadParticleData();
	void LoadParticleLine(char *line, tParticleSystemData *&entry, int32 &type);
	void FillParticleColumn(int32 param, char *value, tParticleSystemData *entry);
	void FillParticleFadeColour(int32 param, char *value, tParticleSystemData *entry);
	void FillParticleColour(int32 param, char *value, tParticleSystemData *entry);
	void FillParticle(int32 param, char *value, tParticleSystemData *&entry, int32 &type);
	void RangeCheck(tParticleSystemData *pData) { }
};

VALIDATE_SIZE(cParticleSystemMgr, 0x2420);

extern cParticleSystemMgr mod_ParticleSystemManager;



cParticleSystemMgr mod_ParticleSystemManager;

const char *ParticleFilename = "PARTICLE.CFG";

cParticleSystemMgr::cParticleSystemMgr()
{
	memset(this, 0, sizeof(*this));
}

void cParticleSystemMgr::Initialise()
{
	LoadParticleData();
	
	for ( int32 i = 0; i < MAX_PARTICLES; i++ )
		m_aParticles[i].m_pParticles = nil;
}

void cParticleSystemMgr::LoadParticleData()
{
	CFileMgr::SetDir("DATA");
	CFileMgr::LoadFile(ParticleFilename, work_buff, ARRAY_SIZE(work_buff), "r");
	CFileMgr::SetDir("");
	
	tParticleSystemData *entry = nil;
	int32 type = PARTICLE_FIRST;
	
	char *lineStart = (char *)work_buff;
	char *lineEnd = lineStart + 1;
	
	char line[500];

	while ( true )
	{
		ASSERT(lineStart != nil);
		ASSERT(lineEnd != nil);
		
		while ( *lineEnd != '\n' )
			++lineEnd;
		
		int32 lineLength = lineEnd - lineStart;
#ifdef GTA_PS2
		// CRs are left untouched. we assume every line ends in one
		lineLength--;
#endif
		
		ASSERT(lineLength < 500);

		strncpy(line, lineStart, lineLength);
		
		line[lineLength] = '\0';
		
		if ( !strcmp(line, ";the end") )
			break;
		
		if ( *line != ';' )
		{
			LoadParticleLine(line, entry, type);
		}
		
		lineEnd++;
		lineStart = lineEnd;
		lineEnd++;
	}
}

template<class T, T tParticleSystemData::*Field> static void
SetWholeNumber(tParticleSystemData *entry, const char *value)
{
	entry->*Field = atoi(value);
}

template<class T, T tParticleSystemData::*Field> static void
SetFraction(tParticleSystemData *entry, const char *value)
{
	entry->*Field = atof(value);
}

static void
SetCreateRange(tParticleSystemData *entry, const char *value)
{
	entry->m_fCreateRange = SQR(atof(value));
}

// How a column of the file gets into the field of the particle
struct ParticleColumn
{
	int32 param;
	void (*set)(tParticleSystemData *entry, const char *value);
};

void
cParticleSystemMgr::FillParticleColumn(int32 param, char *value, tParticleSystemData *entry)
{
	static const ParticleColumn aParticleColumns[] = {
		{ CFG_PARAM_ANIMATION_SPEED, SetWholeNumber<uint16, &tParticleSystemData::m_nAnimationSpeed> },
		{ CFG_PARAM_START_ANIMATION_FRAME, SetWholeNumber<uint16, &tParticleSystemData::m_nStartAnimationFrame> },
		{ CFG_PARAM_FINAL_ANIMATION_FRAME, SetWholeNumber<uint16, &tParticleSystemData::m_nFinalAnimationFrame> },
		{ CFG_PARAM_GRAVITATIONAL_ACCELERATION, SetFraction<float, &tParticleSystemData::m_fGravitationalAcceleration> },
		{ CFG_PARAM_FRICTION_DECCELERATION, SetWholeNumber<int32, &tParticleSystemData::m_nFrictionDecceleration> },
		{ CFG_PARAM_POSITION_RANDOM_ERROR, SetFraction<float, &tParticleSystemData::m_fPositionRandomError> },
		{ CFG_PARAM_VELOCITY_RANDOM_ERROR, SetFraction<float, &tParticleSystemData::m_fVelocityRandomError> },
		{ CFG_PARAM_TRAIL_LENGTH_MULTIPLIER, SetFraction<float, &tParticleSystemData::m_fTrailLengthMultiplier> },
		{ CFG_PARAM_INITIAL_ANGLE, SetWholeNumber<uint16, &tParticleSystemData::m_nZRotationInitialAngle> },
		{ CFG_PARAM_CHANGE_TIME, SetWholeNumber<uint16, &tParticleSystemData::m_nZRotationChangeTime> },
		{ CFG_PARAM_ANGLE_CHANGE_AMOUNT, SetWholeNumber<int16, &tParticleSystemData::m_nZRotationAngleChangeAmount> },
		{ CFG_PARAM_ROTATION_SPEED, SetWholeNumber<uint16, &tParticleSystemData::m_nRotationSpeed> },
		{ CFG_PARAM_ROTATION_RATE_ERROR, SetWholeNumber<int32, &tParticleSystemData::m_nRotationRateError> },
		{ CFG_PARAM_DEFAULT_INITIAL_RADIUS, SetFraction<float, &tParticleSystemData::m_fDefaultInitialRadius> },
		{ CFG_PARAM_EXPANSION_RATE, SetFraction<float, &tParticleSystemData::m_fExpansionRate> },
		{ CFG_PARAM_INITIAL_Z_RADIUS, SetFraction<float, &tParticleSystemData::m_fInitialZRadius> },
		{ CFG_PARAM_Z_RADIUS_CHANGE_TIME, SetWholeNumber<uint16, &tParticleSystemData::m_nZRadiusChangeTime> },
		{ CFG_PARAM_Z_RADIUS_CHANGE_AMOUNT, SetFraction<float, &tParticleSystemData::m_fZRadiusChangeAmount> },
		{ CFG_PARAM_EXPANSION_RATE_ERROR, SetFraction<float, &tParticleSystemData::m_fExpansionRateError> },
		{ CFG_PARAM_INITIAL_INTENSITY, SetWholeNumber<uint8, &tParticleSystemData::m_nFadeToBlackInitialIntensity> },
		{ CFG_PARAM_FADE_TIME, SetWholeNumber<uint16, &tParticleSystemData::m_nFadeToBlackTime> },
		{ CFG_PARAM_FADE_AMOUNT, SetWholeNumber<int16, &tParticleSystemData::m_nFadeToBlackAmount> },
		{ CFG_PARAM_INITIAL_ALPHA_INTENSITY, SetWholeNumber<uint8, &tParticleSystemData::m_nFadeAlphaInitialIntensity> },
		{ CFG_PARAM_FADE_ALPHA_TIME, SetWholeNumber<uint16, &tParticleSystemData::m_nFadeAlphaTime> },
		{ CFG_PARAM_FADE_ALPHA_AMOUNT, SetWholeNumber<int16, &tParticleSystemData::m_nFadeAlphaAmount> },
		{ CFG_PARAM_PARTICLE_CREATE_RANGE, SetCreateRange },
	};

	for (const ParticleColumn &column : aParticleColumns)
		if (column.param == param)
			column.set(entry, value);
}

void
cParticleSystemMgr::FillParticleFadeColour(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_FADE_DESTINATION_COLOR_R:
			entry->m_FadeDestinationColor.red = atoi(value);
			break;

		case CFG_PARAM_FADE_DESTINATION_COLOR_G:
			entry->m_FadeDestinationColor.green = atoi(value);
			break;

		case CFG_PARAM_FADE_DESTINATION_COLOR_B:
			entry->m_FadeDestinationColor.blue = atoi(value);
			break;

		case CFG_PARAM_COLOR_FADE_TIME:
			entry->m_ColorFadeTime = atoi(value);
			break;
		default:
			FillParticleColumn(param, value, entry);
			break;
	}
}

void
cParticleSystemMgr::FillParticleColour(int32 param, char *value, tParticleSystemData *entry)
{
	switch (param) {

		case CFG_PARAM_RENDER_COLOURING_R:
			entry->m_RenderColouring.red = atoi(value);
			break;

		case CFG_PARAM_RENDER_COLOURING_G:
			entry->m_RenderColouring.green = atoi(value);
			break;

		case CFG_PARAM_RENDER_COLOURING_B:
			entry->m_RenderColouring.blue = atoi(value);
			break;

		case CFG_PARAM_INITIAL_COLOR_VARIATION:
			entry->m_InitialColorVariation = Min(atoi(value), 100);
			break;
		default:
			FillParticleFadeColour(param, value, entry);
			break;
	}
}

void
cParticleSystemMgr::FillParticle(int32 param, char *value, tParticleSystemData *&entry, int32 &type)
{
	switch ( param )
	{
		case CFG_PARAM_PARTICLE_TYPE_NAME:
			ASSERT(type < MAX_PARTICLES);
			entry = &m_aParticles[type];
			ASSERT(entry != nil);
			entry->m_Type = (tParticleType)type++;
			strcpy(entry->m_aName, value);
			break;

		case CFG_PARAM_LIFE_SPAN:
			entry->m_nLifeSpan = atoi(value);
			break;

		case CFG_PARAM_LIFE_SPAN_ERROR_SHAPE:
			entry->m_nLifeSpanErrorShape = atoi(value);
			break;

		case CFG_PARAM_FLAGS:
			entry->Flags = atoi(value);
			break;
		default:
			FillParticleColour(param, value, entry);
			break;
	}
}

void cParticleSystemMgr::LoadParticleLine(char *line, tParticleSystemData *&entry, int32 &type)
{
	char delims[4];
	int32 param = CFG_PARAM_FIRST;

	strcpy(delims, " \t");
	
	char *value = strtok(line, delims);
	
	ASSERT(value != nil);
	
	do
	{	
		FillParticle(param, value, entry, type);
		
		value = strtok(nil, delims);

		param++;

		if ( param > CFG_PARAM_LAST )
			param = CFG_PARAM_FIRST;

	} while ( value != nil );
}
}
// END OF NEW
int main(){const int n=4000;static struct{Old::cParticleSystemMgr m;char behind[512];}oo;static struct{New::cParticleSystemMgr m;char behind[512];}ww;auto&o=oo.m;auto&w=ww.m;std::vector<uint32>a,b;long v=0;for(int k=0;k<n;k++){char*t=text;bool full=R(8)==0;int lines=full?69:R(60);for(int i=0;i<lines;i++){if(!full&&R(5)==0)t+=sprintf(t,";a comment");else{t+=sprintf(t,"NAME%d",i);int c=R(20)?37:(int)R(37);for(int j=0;j<c;j++,v++){t+=sprintf(t,R(2)?"\t":"  ");switch(R(4)){case 0:t+=sprintf(t,"%d",(int)R(200000)-100000);break;case 1:t+=sprintf(t,"%d",(int)R(300));break;case 2:{int a=R(99);t+=sprintf(t,"-%d.%05d",a,(int)R(99999));}break;default:{int a=R(2000);t+=sprintf(t,"%d.%03d",a,(int)R(999));}}}}*t++='\n';}strcpy(t,";the end\n");
 memset((void*)&oo,0x5A,sizeof oo);memset((void*)&ww,0x5A,sizeof ww);if(k%2){new((void*)&o)Old::cParticleSystemMgr;new((void*)&w)New::cParticleSystemMgr;}a.clear();b.clear();lg=&a;o.Initialise();lg=&b;w.Initialise();if(a!=b||sizeof o!=sizeof w||memcmp((void*)&oo,(void*)&ww,sizeof oo)){printf("differs at file %d\n",k);return 1;}}printf("same: %d files with %ld numbers\n",n,v);}
