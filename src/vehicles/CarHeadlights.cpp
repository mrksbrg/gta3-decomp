#include "common.h"
#include "Shadows.h"
#include "PointLights.h"
#include "Coronas.h"
#include "SpecialFX.h"
#include "World.h"
#include "HandlingMgr.h"
#include "Garages.h"
#include "Automobile.h"
#include "CarHeadlights.h"

void
ShineHeadlights(CAutomobile *car, const CVector &lightL, const CVector &lightR)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK && !car->bNoBrightHeadLights)
		CBrightLights::RegisterOne({ lightL, car->GetUp(), car->GetRight(), car->GetForward(), (uint8)(car->pHandling->FrontLights + BRIGHTLIGHT_FRONT) });
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK && !car->bNoBrightHeadLights)
		CBrightLights::RegisterOne({ lightR, car->GetUp(), car->GetRight(), car->GetForward(), (uint8)(car->pHandling->FrontLights + BRIGHTLIGHT_FRONT) });
}

void
MoveHeadLights(CAutomobile *car, const CVector &lightL, const CVector &lightR, float angle)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car, lightL, 50.0f*TheCamera.LODDistMultiplier, angle);
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car + 1, lightR, 50.0f*TheCamera.LODDistMultiplier, angle);
}

static void
ShowWhiteHeadLights(CAutomobile *car, const CVector &lightL, const CVector &lightR, float angle)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
		CCoronas::RegisterCorona((uintptr)car + 6, 160, 160, 140, 255,
			lightL, 1.2f, 45.0f*TheCamera.LODDistMultiplier,
			CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, angle);
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::RegisterCorona((uintptr)car + 7, 160, 160, 140, 255,
			lightR, 1.2f, 45.0f*TheCamera.LODDistMultiplier,
			CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, angle);
}

static bool
HasHeadLight(CAutomobile *car)
{
	return car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK ||
	   car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK;
}

static bool
HasTailLight(CAutomobile *car)
{
	return car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK ||
	   car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK;
}

void
CastLightsOnRoad(CAutomobile *car, const CVector &headLightPos, const CVector &tailLightPos)
{
	CVector pos = car->GetPosition();
	CVector2D fwd(car->GetForward());
	fwd.Normalise();
	float f = headLightPos.y + 6.0f;
	pos += CVector(f*fwd.x, f*fwd.y, 2.0f);

	if(HasHeadLight(car))
		CShadows::StoreCarLightShadow(car, (uintptr)car + 22, &pos,
			{ gpShadowHeadLightsTex, 7.0f*fwd.x, 7.0f*fwd.y, 7.0f*fwd.y, -7.0f*fwd.x, 45, 45, 45, 7.0f });

	f = (tailLightPos.y - 2.5f) - (headLightPos.y + 6.0f);
	pos += CVector(f*fwd.x, f*fwd.y, 0.0f);
	if(HasTailLight(car))
		CShadows::StoreCarLightShadow(car, (uintptr)car + 25, &pos,
			{ gpShadowExplosionTex, 3.0f, 0.0f, 0.0f, -3.0f, 35, 0, 0, 4.0f });
}

bool
LightsWayOfPlayer(CAutomobile *car, bool alarmOff)
{
	return car == FindPlayerVehicle() && !alarmOff;
}

static void
LightRoadBehind(CAutomobile *car, const CVector &pos)
{
	if(car->m_fBrakePedal > 0.0f)
		CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
			10.0f, 1.0f, 0.0f, 0.0f,
			CPointLights::FOG_NONE, false);
	else
		CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
			7.0f, 0.6f, 0.0f, 0.0f,
			CPointLights::FOG_NONE, false);
}

void
LightWayOfPlayer(CAutomobile *car)
{
	if(HasHeadLight(car))
		CPointLights::AddLight(CPointLights::LIGHT_DIRECTIONAL, car->GetPosition(), car->GetForward(),
			20.0f, 1.0f, 1.0f, 1.0f,
			FindPlayerVehicle()->m_vecMoveSpeed.MagnitudeSqr2D() < sq(0.45f) ? CPointLights::FOG_NORMAL : CPointLights::FOG_NONE,
			false);
	CVector pos = car->GetPosition() - 4.0f*car->GetForward();
	if(HasTailLight(car)) {
		LightRoadBehind(car, pos);
	}
}

static bool
IsDazzled(const HeadLightView &view)
{
	return view.behindness < -0.97f && view.camDist < 30.0f;
}

static void
ShowDazzlingHeadLights(CAutomobile *car, const CVector &lightL, const CVector &lightR, const HeadLightView &view)
{
	if(IsDazzled(view)){
		// Directly in front and not too far away
		if(car->pHandling->Flags & HANDLING_HALOGEN_LIGHTS){
			if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car + 6, 150, 150, 195, 255,
					lightL, 1.2f, 45.0f*TheCamera.LODDistMultiplier,
					CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, view.angle);
			if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car + 7, 150, 150, 195, 255,
					lightR, 1.2f, 45.0f*TheCamera.LODDistMultiplier,
					CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, view.angle);
		}else{
			ShowWhiteHeadLights(car, lightL, lightR, view.angle);
		}
	}
}

struct HeadLightLook
{
	float intensity;
	float size;
	const HeadLightView *view;
};

static void
ShowHalogenStreak(uintptr id, const CVector &light, const HeadLightLook &look)
{
	CCoronas::RegisterCorona(id, 190*look.intensity, 190*look.intensity, 255*look.intensity, 255,
		light, look.size, 50.0f*TheCamera.LODDistMultiplier,
		CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
		CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, look.view->angle);
}

static void
ShowWhiteStreak(uintptr id, const CVector &light, const HeadLightLook &look)
{
	CCoronas::RegisterCorona(id, 210*look.intensity, 210*look.intensity, 195*look.intensity, 255,
		light, look.size, 50.0f*TheCamera.LODDistMultiplier,
		CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
		CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, look.view->angle);
}

static void
ShowHalogenStreaks(CAutomobile *car, const CVector &lightL, const CVector &lightR, const HeadLightLook &look)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
		ShowHalogenStreak((uintptr)car, lightL, look);
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
		ShowHalogenStreak((uintptr)car + 1, lightR, look);
}

static void
ShowWhiteStreaks(CAutomobile *car, const CVector &lightL, const CVector &lightR, const HeadLightLook &look)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
		ShowWhiteStreak((uintptr)car, lightL, look);
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
		ShowWhiteStreak((uintptr)car + 1, lightR, look);
}

static void
ShowHeadLightStreaks(CAutomobile *car, const CVector &lightL, const CVector &lightR, const HeadLightLook &look)
{
	if(car->pHandling->Flags & HANDLING_HALOGEN_LIGHTS){
		ShowHalogenStreaks(car, lightL, lightR, look);
	}else{
		ShowWhiteStreaks(car, lightL, lightR, look);
	}
}

void
ShowHeadLightsFromAhead(CAutomobile *car, const CVector &lightL, const CVector &lightR, const HeadLightView &view)
{
	float intensity = -0.5f*view.behindness + 0.3f;
	float size = 1.0f - view.behindness;

	ShowDazzlingHeadLights(car, lightL, lightR, view);

	if(view.alarmOff){
		if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
			CCoronas::RegisterCorona((uintptr)car, 0, 0, 0, 0,
				lightL, size, 0.0f,
				CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
		if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
			CCoronas::RegisterCorona((uintptr)car + 1, 0, 0, 0, 0,
				lightR, size, 0.0f,
				CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
	}else{
		ShowHeadLightStreaks(car, lightL, lightR, { intensity, size, &view });
	}
}
