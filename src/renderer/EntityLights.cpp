#include "common.h"
#include "Entity.h"
#include "Timer.h"
#include "Weather.h"
#include "Timecycle.h"
#include "Coronas.h"
#include "PointLights.h"
#include "Shadows.h"
#include "Clock.h"
#include "Bridge.h"

struct LightState
{
	CEntity *entity;
	int i;
	bool lightOn;
	bool lightFlickering;
};

static bool
AreLightsBroken(CEntity *entity)
{
	return entity->bRenderDamaged || !entity->bIsVisible || entity->GetUp().z < 0.96f;
}

static bool
IsBlack(C2dEffect *effect)
{
	return effect->col.r == 0 && effect->col.g == 0 && effect->col.b == 0;
}

static bool
IsBridgeFlash2On(void)
{
	return CBridge::ShouldLightsBeFlashing() && (CTimer::GetTimeInMilliseconds() & 0x1FF) < 60;
}

// Where to put whether a light is on now, and whether it flickers
struct LightNow
{
	bool *lightOn;
	bool *lightFlickering;
};

static void
UpdateFlicker(uint32 seed, const LightNow &light)
{
	if((CTimer::GetTimeInMilliseconds() ^ seed) & 0x60)
		*light.lightOn = true;
	else
		*light.lightFlickering = true;
	if((CTimer::GetTimeInMilliseconds()>>11 ^ seed) & 3)
		*light.lightOn = true;
}

static bool
IsNight(void)
{
	return CClock::GetHours() > 18 || CClock::GetHours() < 7;
}

static bool
ShinesOnlyInFog(C2dEffect *effect, bool lightOn)
{
	return effect->light.flags & LIGHTFLAG_FOG_NORMAL && lightOn && effect->light.range == 0.0f;
}

static void
AddLightPoint(C2dEffect *effect, const CVector &pos, bool lightOn)
{
	if(effect->light.flags & LIGHTFLAG_FOG_ALWAYS){
		CPointLights::AddLight(CPointLights::LIGHT_FOGONLY_ALWAYS,
			pos, CVector(0.0f, 0.0f, 0.0f),
			effect->light.range,
			effect->col.r/255.0f, effect->col.g/255.0f, effect->col.b/255.0f,
			CPointLights::FOG_ALWAYS, true);
	}else if(ShinesOnlyInFog(effect, lightOn)){
		CPointLights::AddLight(CPointLights::LIGHT_FOGONLY,
			pos, CVector(0.0f, 0.0f, 0.0f),
			effect->light.range,
			effect->col.r/255.0f, effect->col.g/255.0f, effect->col.b/255.0f,
			CPointLights::FOG_NORMAL, true);
	}else if(lightOn && effect->light.range != 0.0f){
		if(IsBlack(effect)){
			CPointLights::AddLight(CPointLights::LIGHT_POINT,
				pos, CVector(0.0f, 0.0f, 0.0f),
				effect->light.range,
				0.0f, 0.0f, 0.0f,
				CPointLights::FOG_NONE, true);
		}else{
			CPointLights::AddLight(CPointLights::LIGHT_POINT,
				pos, CVector(0.0f, 0.0f, 0.0f),
				effect->light.range,
				effect->col.r*CTimeCycle::GetSpriteBrightness()/255.0f,
				effect->col.g*CTimeCycle::GetSpriteBrightness()/255.0f,
				effect->col.b*CTimeCycle::GetSpriteBrightness()/255.0f,
				// half-useless because LIGHTFLAG_FOG_ALWAYS can't be on
				(effect->light.flags & LIGHTFLAG_FOG) >> 1,
				true);
		}
	}
}

static void
FlashLight(uint32 flashTimer, uint32 period, bool &lightOn)
{
	if((CTimer::GetTimeInMilliseconds() + flashTimer) & period)
		lightOn = true;
}

static void
FlickerAtRandom(uint16 seed, const LightNow &light)
{
	if(seed > 16)
		*light.lightOn = true;
	else{
		UpdateFlicker(seed*8, light);
	}
}

static void
RegisterLightCorona(C2dEffect *effect, const CVector &pos, const LightState &state)
{
	if(state.lightOn)
		CCoronas::RegisterCorona((uintptr)state.entity + state.i,
			effect->col.r, effect->col.g, effect->col.b, 255,
			pos, effect->light.size, effect->light.dist,
			effect->light.corona, effect->light.flareType, effect->light.roadReflection,
			effect->light.flags&LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f);
	else if(state.lightFlickering)
		CCoronas::RegisterCorona((uintptr)state.entity + state.i,
			0, 0, 0, 255,
			pos, effect->light.size, effect->light.dist,
			effect->light.corona, effect->light.flareType, effect->light.roadReflection,
			effect->light.flags&LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f);
}

static void
StoreLightShadow(C2dEffect *effect, CVector &pos, const LightState &state)
{
	if(effect->light.shadowSize != 0.0f){
		if(state.lightOn){
			CShadows::StoreStaticShadow((uintptr)state.entity + state.i, SHADOWTYPE_ADDITIVE,
				effect->light.shadow, &pos,
				effect->light.shadowSize, 0.0f,
				0.0f, -effect->light.shadowSize,
				128,
				effect->col.r*CTimeCycle::GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
				effect->col.g*CTimeCycle::GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
				effect->col.b*CTimeCycle::GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
				15.0f, 1.0f, 40.0f, false, 0.0f);
		}else if(state.lightFlickering){
			CShadows::StoreStaticShadow((uintptr)state.entity + state.i, SHADOWTYPE_ADDITIVE,
				effect->light.shadow, &pos,
				effect->light.shadowSize, 0.0f,
				0.0f, -effect->light.shadowSize,
				0, 0.0f, 0.0f, 0.0f,
				15.0f, 1.0f, 40.0f, false, 0.0f);
		}
	}
}

struct LightSource
{
	CEntity *entity;
	C2dEffect *effect;
	uint32 flashTimer1;
	uint32 flashTimer2;
	uint32 flashTimer3;
};

static bool
IsBridgeFlash1On(void)
{
	return CBridge::ShouldLightsBeFlashing() && CTimer::GetTimeInMilliseconds() & 0x200;
}

static void
FlashLightAtNight(uint32 flashTimer, uint32 period, bool &lightOn)
{
	if(IsNight())
		FlashLight(flashTimer, period, lightOn);
}

static bool
IsNightOrWet(void)
{
	return IsNight() || CWeather::WetRoads > 0.5f;
}

static void
FindStateOfBridgeLight(const LightSource &source, bool &lightOn)
{
	switch(source.effect->light.lightType){
	case LIGHT_BRIDGE_FLASH1:
		if(IsBridgeFlash1On())
			lightOn = true;
		break;
	case LIGHT_BRIDGE_FLASH2:
		if(IsBridgeFlash2On())
			lightOn = true;
		break;
	}
}

static void
FindStateOfFlicker(const LightSource &source, const LightNow &light)
{
	switch(source.effect->light.lightType){
	case LIGHT_FLICKER:
		UpdateFlicker(source.entity->m_randomSeed, light);
		break;
	case LIGHT_FLICKER_NIGHT:
		if(IsNightOrWet()){
			UpdateFlicker(source.entity->m_randomSeed, light);
		}
		break;
	case LIGHT_RANDOM_FLICKER:
		FlickerAtRandom(source.entity->m_randomSeed, light);
		break;
	case LIGHT_RANDOM_FLICKER_NIGHT:
		if(IsNight()){
			FlickerAtRandom(source.entity->m_randomSeed, light);
		}
		break;
	default:
		FindStateOfBridgeLight(source, *light.lightOn);
		break;
	}
}

static void
FindStateOfFlash(const LightSource &source, const LightNow &light)
{
	switch(source.effect->light.lightType){
	case LIGHT_FLASH1:
		FlashLight(source.flashTimer1, 0x200, *light.lightOn);
		break;
	case LIGHT_FLASH1_NIGHT:
		FlashLightAtNight(source.flashTimer1, 0x200, *light.lightOn);
		break;
	case LIGHT_FLASH2:
		FlashLight(source.flashTimer2, 0x400, *light.lightOn);
		break;
	case LIGHT_FLASH2_NIGHT:
		FlashLightAtNight(source.flashTimer2, 0x400, *light.lightOn);
		break;
	case LIGHT_FLASH3:
		FlashLight(source.flashTimer3, 0x800, *light.lightOn);
		break;
	case LIGHT_FLASH3_NIGHT:
		FlashLightAtNight(source.flashTimer3, 0x800, *light.lightOn);
		break;
	default:
		FindStateOfFlicker(source, light);
		break;
	}
}

static void
FindLightState(const LightSource &source, const LightNow &light)
{
	switch(source.effect->light.lightType){
	case LIGHT_ON:
		*light.lightOn = true;
		break;
	case LIGHT_ON_NIGHT:
		if(IsNight())
			*light.lightOn = true;
		break;
	default:
		FindStateOfFlash(source, light);
		break;
	}
}

void
CEntity::ProcessLightsForEntity(void)
{
	int i, n;
	C2dEffect *effect;
	CVector pos;
	bool lightOn, lightFlickering;
	uint32 flashTimer1, flashTimer2, flashTimer3;

	if(AreLightsBroken(this))
		return;

	flashTimer1 = 0;
	flashTimer2 = 0;
	flashTimer3 = 0;

	n = CModelInfo::GetModelInfo(GetModelIndex())->GetNum2dEffects();
	for(i = 0; i < n; i++, flashTimer1 += 0x80, flashTimer2 += 0x100, flashTimer3 += 0x200){
		effect = CModelInfo::GetModelInfo(GetModelIndex())->Get2dEffect(i);

		if(effect->type != EFFECT_LIGHT)
			continue;

		pos = GetMatrix() * effect->pos;

		lightOn = false;
		lightFlickering = false;
		FindLightState({ this, effect, flashTimer1, flashTimer2, flashTimer3 }, { &lightOn, &lightFlickering });

		// Corona
		RegisterLightCorona(effect, pos, { this, i, lightOn, lightFlickering });

		// Pointlight
		AddLightPoint(effect, pos, lightOn);

		// Light shadow
		StoreLightShadow(effect, pos, { this, i, lightOn, lightFlickering });

	}
}
