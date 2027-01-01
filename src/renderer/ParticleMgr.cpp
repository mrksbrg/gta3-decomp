#include "common.h"

#include "main.h"
#include "FileMgr.h"
#include "ParticleMgr.h"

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
