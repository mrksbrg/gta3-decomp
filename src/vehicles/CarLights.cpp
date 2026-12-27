#include "common.h"
#include "Clock.h"
#include "Shadows.h"
#include "PointLights.h"
#include "Coronas.h"
#include "SpecialFX.h"
#include "World.h"
#include "Weather.h"
#include "HandlingMgr.h"
#include "Garages.h"
#include "Automobile.h"
#include "CarLights.h"

static bool
AreLightsVisible(CAutomobile *car, bool alarmOn, bool alarmOff)
{
	return car->bEngineOn && car->bLightsOn || alarmOn || alarmOff;
}

static void
ShineHeadlights(CAutomobile *car, const CVector &lightL, const CVector &lightR)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK && !car->bNoBrightHeadLights)
		CBrightLights::RegisterOne(lightL, car->GetUp(), car->GetRight(), car->GetForward(), car->pHandling->FrontLights + BRIGHTLIGHT_FRONT);
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK && !car->bNoBrightHeadLights)
		CBrightLights::RegisterOne(lightR, car->GetUp(), car->GetRight(), car->GetForward(), car->pHandling->FrontLights + BRIGHTLIGHT_FRONT);
}

static bool
ShouldLightsBeOn(CAutomobile *car)
{
	return CClock::GetHours() > 20 ||
		CClock::GetHours() > 19 && CClock::GetMinutes() > (car->m_randomSeed & 0x3F) ||
		CClock::GetHours() < 7 ||
		CClock::GetHours() < 8 && CClock::GetMinutes() < (car->m_randomSeed & 0x3F) ||
		car->m_randomSeed/50000.0f < CWeather::Foggyness ||
		car->m_randomSeed/50000.0f < CWeather::WetRoads;
}

static void
MoveTailLights(CAutomobile *car, const CVector &lightL, const CVector &lightR)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car + 14, lightL, 50.0f*TheCamera.LODDistMultiplier, 0.0f);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car + 15, lightR, 50.0f*TheCamera.LODDistMultiplier, 0.0f);
}

static void
MoveHeadLights(CAutomobile *car, const CVector &lightL, const CVector &lightR, float angle)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car, lightL, 50.0f*TheCamera.LODDistMultiplier, angle);
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car + 1, lightR, 50.0f*TheCamera.LODDistMultiplier, angle);
}

static void
RegisterBrightTailLights(CAutomobile *car, const CVector &lightL, const CVector &lightR)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CBrightLights::RegisterOne(lightL, car->GetUp(), car->GetRight(), car->GetForward(), car->pHandling->RearLights + BRIGHTLIGHT_REAR);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CBrightLights::RegisterOne(lightR, car->GetUp(), car->GetRight(), car->GetForward(), car->pHandling->RearLights + BRIGHTLIGHT_REAR);
}

static void
ShowReversingLights(CAutomobile *car, const CVector &lightL, const CVector &lightR)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CCoronas::RegisterCorona((uintptr)car + 14, 120, 120, 120, 255,
			lightL, 1.2f, 50.0f*TheCamera.LODDistMultiplier,
			CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::RegisterCorona((uintptr)car + 15, 120, 120, 120, 255,
			lightR, 1.2f, 50.0f*TheCamera.LODDistMultiplier,
			CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CBrightLights::RegisterOne(lightL, car->GetUp(), car->GetRight(), car->GetForward(), car->pHandling->RearLights + BRIGHTLIGHT_FRONT);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CBrightLights::RegisterOne(lightR, car->GetUp(), car->GetRight(), car->GetForward(), car->pHandling->RearLights + BRIGHTLIGHT_FRONT);
}

static void
ShowBrakeLights(CAutomobile *car, const CVector &lightL, const CVector &lightR)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CCoronas::RegisterCorona((uintptr)car + 14, 120, 0, 0, 255,
			lightL, 1.2f, 50.0f*TheCamera.LODDistMultiplier,
			CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::RegisterCorona((uintptr)car + 15, 120, 0, 0, 255,
			lightR, 1.2f, 50.0f*TheCamera.LODDistMultiplier,
			CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	RegisterBrightTailLights(car, lightL, lightR);
}

static bool
MustSwitchLights(CAutomobile *car, bool shouldLightsBeOn)
{
	return shouldLightsBeOn != car->bLightsOn && car->GetStatus() != STATUS_WRECKED;
}

static void
MoveTailLightsBehind(CAutomobile *car, const CVector &lightL, const CVector &lightR, float angle)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car + 14, lightL, 50.0f, angle);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car + 15, lightR, 50.0f, angle);
}

void
AddFbiLight(CAutomobile *car)
{
	CVector pos = car->GetMatrix() * CVector(0.4f, 0.6f, 0.3f);
	if(CTimer::GetTimeInMilliseconds() & 0x100 &&
	   DotProduct(car->GetForward(), car->GetPosition() - TheCamera.GetPosition()) < 0.0f)
		CCoronas::RegisterCorona((uintptr)car + 21,
			0, 0, 255, 255,
			pos, 0.4f, 50.0f,
			CCoronas::TYPE_STAR,
			CCoronas::FLARE_NONE,
			CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	else
		CCoronas::UpdateCoronaCoors((uintptr)car + 21, pos, 50.0f, 0.0f);
}

static void
ShowBrakeAndReversingLights(CAutomobile *car, CVehicleModelInfo *mi)
{
	CVector lightPos = mi->m_positions[CAR_POS_TAILLIGHTS];
	CVector lightR = car->GetMatrix() * lightPos;
	CVector lightL = lightR;
	lightL -= car->GetRight()*2.0f*lightPos.x;

	if(car->m_fBrakePedal > 0.0f || car->m_fGasPedal < 0.0f){
		CVector lookVector = car->GetPosition() - TheCamera.GetPosition();
		lookVector.Normalise();
		float behindness = DotProduct(lookVector, car->GetForward());
		if(behindness > 0.0f){
			if(car->m_fGasPedal < 0.0f){
				// reversing
				ShowReversingLights(car, lightL, lightR);
			}else{
				// braking
				ShowBrakeLights(car, lightL, lightR);
			}
		}else{
			MoveTailLights(car, lightL, lightR);
		}
	}else{
		MoveTailLights(car, lightL, lightR);
	}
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

static void
CastLightsOnRoad(CAutomobile *car, const CVector &headLightPos, const CVector &tailLightPos)
{
	CVector pos = car->GetPosition();
	CVector2D fwd(car->GetForward());
	fwd.Normalise();
	float f = headLightPos.y + 6.0f;
	pos += CVector(f*fwd.x, f*fwd.y, 2.0f);

	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK ||
	   car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
		CShadows::StoreCarLightShadow(car, (uintptr)car + 22, gpShadowHeadLightsTex, &pos,
			7.0f*fwd.x, 7.0f*fwd.y, 7.0f*fwd.y, -7.0f*fwd.x, 45, 45, 45, 7.0f);

	f = (tailLightPos.y - 2.5f) - (headLightPos.y + 6.0f);
	pos += CVector(f*fwd.x, f*fwd.y, 0.0f);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK ||
	   car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CShadows::StoreCarLightShadow(car, (uintptr)car + 25, gpShadowExplosionTex, &pos,
			3.0f, 0.0f, 0.0f, -3.0f, 35, 0, 0, 4.0f);
}

static bool
LightsWayOfPlayer(CAutomobile *car, bool alarmOff)
{
	return car == FindPlayerVehicle() && !alarmOff;
}

static void
SwitchLightsOnOrOff(CAutomobile *car)
{
	bool shouldLightsBeOn = ShouldLightsBeOn(car);
	if(MustSwitchLights(car, shouldLightsBeOn)){
		if(car->GetStatus() == STATUS_ABANDONED){
			// Turn off lights on abandoned vehicles only when we they're far away
			if(car->bLightsOn &&
			   Abs(TheCamera.GetPosition().x - car->GetPosition().x) + Abs(TheCamera.GetPosition().y - car->GetPosition().y) > 100.0f)
				car->bLightsOn = false;
		}else
			car->bLightsOn = shouldLightsBeOn;
	}
}

void
ShowTaxiSign(CAutomobile *car)
{
	CVector pos = car->GetPosition() + car->GetUp()*0.95f;
	CCoronas::RegisterCorona((uintptr)car + 21,
		128, 128, 0, 255,
		pos, 0.8f, 50.0f,
		CCoronas::TYPE_NORMAL,
		CCoronas::FLARE_NONE,
		CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	CPointLights::AddLight(CPointLights::LIGHT_POINT,
		pos, CVector(0.0f, 0.0f, 0.0f), 10.0f,
		1.0f, 1.0f, 0.5f, CPointLights::FOG_NONE, true);
}

static void
LightWayOfPlayer(CAutomobile *car)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK ||
	   car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
		CPointLights::AddLight(CPointLights::LIGHT_DIRECTIONAL, car->GetPosition(), car->GetForward(),
			20.0f, 1.0f, 1.0f, 1.0f,
			FindPlayerVehicle()->m_vecMoveSpeed.MagnitudeSqr2D() < sq(0.45f) ? CPointLights::FOG_NORMAL : CPointLights::FOG_NONE,
			false);
	CVector pos = car->GetPosition() - 4.0f*car->GetForward();
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK ||
	   car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK) {
		if(car->m_fBrakePedal > 0.0f)
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
				10.0f, 1.0f, 0.0f, 0.0f,
				CPointLights::FOG_NONE, false);
		else
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
				7.0f, 0.6f, 0.0f, 0.0f,
				CPointLights::FOG_NONE, false);
	}
}

struct HeadLightView
{
	float behindness;
	float camDist;
	float angle;
	bool alarmOff;
};

static void
ShowHeadLightsFromAhead(CAutomobile *car, const CVector &lightL, const CVector &lightR, const HeadLightView &view)
{
	float intensity = -0.5f*view.behindness + 0.3f;
	float size = 1.0f - view.behindness;

	if(view.behindness < -0.97f && view.camDist < 30.0f){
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
		if(car->pHandling->Flags & HANDLING_HALOGEN_LIGHTS){
			if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car, 190*intensity, 190*intensity, 255*intensity, 255,
					lightL, size, 50.0f*TheCamera.LODDistMultiplier,
					CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
			if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car + 1, 190*intensity, 190*intensity, 255*intensity, 255,
					lightR, size, 50.0f*TheCamera.LODDistMultiplier,
					CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
		}else{
			if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car, 210*intensity, 210*intensity, 195*intensity, 255,
					lightL, size, 50.0f*TheCamera.LODDistMultiplier,
					CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
			if(car->Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car + 1, 210*intensity, 210*intensity, 195*intensity, 255,
					lightR, size, 50.0f*TheCamera.LODDistMultiplier,
					CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
		}
	}
}

struct TailLightView
{
	float behindness;
	float angle;
	bool alarmOff;
};

static void
ShowTailLightsFromBehind(CAutomobile *car, const CVector &lightL, const CVector &lightR, const TailLightView &view)
{
	float intensity = (view.behindness + 1.0f)*0.4f;
	float size = (view.behindness + 1.0f)*0.5f;

	if(car->m_fGasPedal < 0.0f){
		// reversing
		intensity += 0.4f;
		size += 0.3f;
		if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
			CCoronas::RegisterCorona((uintptr)car + 14, 128*intensity, 128*intensity, 128*intensity, 255,
				lightL, size, 50.0f*TheCamera.LODDistMultiplier,
				CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
		if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
			CCoronas::RegisterCorona((uintptr)car + 15, 128*intensity, 128*intensity, 128*intensity, 255,
				lightR, size, 50.0f*TheCamera.LODDistMultiplier,
				CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
	}else{
		if(car->m_fBrakePedal > 0.0f){
			intensity += 0.4f;
			size += 0.3f;
		}

		if(view.alarmOff){
			if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car + 14, 0, 0, 0, 0,
					lightL, size, 0.0f,
					CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
			if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car + 15, 0, 0, 0, 0,
					lightR, size, 0.0f,
					CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
		}else{
			if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car + 14, 128*intensity, 0, 0, 255,
					lightL, size, 50.0f*TheCamera.LODDistMultiplier,
					CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
			if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
				CCoronas::RegisterCorona((uintptr)car + 15, 128*intensity, 0, 0, 255,
					lightR, size, 50.0f*TheCamera.LODDistMultiplier,
					CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, view.angle);
		}
	}
}

static void
FindAlarmState(CAutomobile *car, bool &alarmOn, bool &alarmOff)
{
	if(car->IsAlarmOn()){
		if(CTimer::GetTimeInMilliseconds() & 0x100)
			alarmOn = true;
		else
			alarmOff = true;
	}
}

static void
NormaliseView(CVector &lookVector, float camDist)
{
	if(camDist != 0.0f)
		lookVector *= 1.0f/camDist;
	else
		lookVector = CVector(1.0f, 0.0f, 0.0f);
}

void
ShowLights(CAutomobile *car, CVehicleModelInfo *mi)
{
	// Process lights

	// Turn lights on/off
	SwitchLightsOnOrOff(car);

	// Actually render the lights
	bool alarmOn = false;
	bool alarmOff = false;
	FindAlarmState(car, alarmOn, alarmOff);
	if(AreLightsVisible(car, alarmOn, alarmOff)){
		CVector lookVector = car->GetPosition() - TheCamera.GetPosition();
		float camDist = lookVector.Magnitude();
		NormaliseView(lookVector, camDist);


		// 1.0 if directly behind car, -1.0 if in front
		// BUG on PC: Abs of DotProduct is taken
		float behindness = DotProduct(lookVector, car->GetForward());
		behindness = Clamp(behindness, -1.0f, 1.0f);	// shouldn't be necessary
		// 0.0 if behind car, PI if in front
		// Abs not necessary
		float angle = Abs(Acos(behindness));

		// Headlights

		CVector headLightPos = mi->m_positions[CAR_POS_HEADLIGHTS];
		CVector lightR = car->GetMatrix() * headLightPos;
		CVector lightL = lightR;
		lightL -= car->GetRight()*2.0f*headLightPos.x;

		// Headlight coronas
		if(behindness < 0.0f){
			// In front of car
			ShowHeadLightsFromAhead(car, lightL, lightR, { behindness, camDist, angle, alarmOff });
		}else{
			// Behind car
			MoveHeadLights(car, lightL, lightR, angle);
		}

		// bright lights
		ShineHeadlights(car, lightL, lightR);

		// Taillights

		CVector tailLightPos = mi->m_positions[CAR_POS_TAILLIGHTS];
		lightR = car->GetMatrix() * tailLightPos;
		lightL = lightR;
		lightL -= car->GetRight()*2.0f*tailLightPos.x;

		// Taillight coronas
		if(behindness > 0.0f){
			// Behind car
			ShowTailLightsFromBehind(car, lightL, lightR, { behindness, angle, alarmOff });
		}else{
			// In front of car
			// missing LODDistMultiplier probably a BUG
			MoveTailLightsBehind(car, lightL, lightR, angle);
		}

		// bright lights
		RegisterBrightTailLights(car, lightL, lightR);

		// Light shadows
		if(!alarmOff){
			CastLightsOnRoad(car, headLightPos, tailLightPos);
		}

		if(LightsWayOfPlayer(car, alarmOff)){
			LightWayOfPlayer(car);
		}
	}else if(car->GetStatus() != STATUS_ABANDONED && car->GetStatus() != STATUS_WRECKED){
		// Lights off

		ShowBrakeAndReversingLights(car, mi);
	}
}
