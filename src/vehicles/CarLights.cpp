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
#include "CarHeadlights.h"

static bool
AreLightsVisible(CAutomobile *car, bool alarmOn, bool alarmOff)
{
	return car->bEngineOn && car->bLightsOn || alarmOn || alarmOff;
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
RegisterBrightTailLights(CAutomobile *car, const CVector &lightL, const CVector &lightR)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CBrightLights::RegisterOne({ lightL, car->GetUp(), car->GetRight(), car->GetForward(), (uint8)(car->pHandling->RearLights + BRIGHTLIGHT_REAR) });
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CBrightLights::RegisterOne({ lightR, car->GetUp(), car->GetRight(), car->GetForward(), (uint8)(car->pHandling->RearLights + BRIGHTLIGHT_REAR) });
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
		CBrightLights::RegisterOne({ lightL, car->GetUp(), car->GetRight(), car->GetForward(), (uint8)(car->pHandling->RearLights + BRIGHTLIGHT_FRONT) });
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CBrightLights::RegisterOne({ lightR, car->GetUp(), car->GetRight(), car->GetForward(), (uint8)(car->pHandling->RearLights + BRIGHTLIGHT_FRONT) });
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
FindBothLights(CAutomobile *car, const CVector &lightPos, CVector &lightL, CVector &lightR)
{
	lightR = car->GetMatrix() * lightPos;
	lightL = lightR;
	lightL -= car->GetRight()*2.0f*lightPos.x;
}

static void
ShowBrakeAndReversingLights(CAutomobile *car, CVehicleModelInfo *mi)
{
	CVector lightPos = mi->m_positions[CAR_POS_TAILLIGHTS];
	CVector lightL, lightR;
	FindBothLights(car, lightPos, lightL, lightR);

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

static bool
IsFarFromCamera(CAutomobile *car)
{
	return Abs(TheCamera.GetPosition().x - car->GetPosition().x) + Abs(TheCamera.GetPosition().y - car->GetPosition().y) > 100.0f;
}

static void
SwitchLightsOnOrOff(CAutomobile *car)
{
	bool shouldLightsBeOn = ShouldLightsBeOn(car);
	if(MustSwitchLights(car, shouldLightsBeOn)){
		if(car->GetStatus() == STATUS_ABANDONED){
			// Turn off lights on abandoned vehicles only when we they're far away
			if(car->bLightsOn &&
			   IsFarFromCamera(car))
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

struct TailLightView
{
	float behindness;
	float angle;
	bool alarmOff;
};

struct tTailCorona
{
	float intensity;
	float size;
	float angle;
};

static void
ShowReversingCoronas(CAutomobile *car, const CVector &lightL, const CVector &lightR, const tTailCorona &corona)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CCoronas::RegisterCorona((uintptr)car + 14, 128*corona.intensity, 128*corona.intensity, 128*corona.intensity, 255,
			lightL, corona.size, 50.0f*TheCamera.LODDistMultiplier,
			CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, corona.angle);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::RegisterCorona((uintptr)car + 15, 128*corona.intensity, 128*corona.intensity, 128*corona.intensity, 255,
			lightR, corona.size, 50.0f*TheCamera.LODDistMultiplier,
			CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, corona.angle);
}

static void
ShowRedTailStreak(uintptr id, const CVector &light, const tTailCorona &corona)
{
	CCoronas::RegisterCorona(id, 128*corona.intensity, 0, 0, 255,
		light, corona.size, 50.0f*TheCamera.LODDistMultiplier,
		CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
		CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, corona.angle);
}

static void
ShowRedTailStreaks(CAutomobile *car, const CVector &lightL, const CVector &lightR, const tTailCorona &corona)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		ShowRedTailStreak((uintptr)car + 14, lightL, corona);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		ShowRedTailStreak((uintptr)car + 15, lightR, corona);
}

struct tTailStreak
{
	float intensity;
	float size;
	const TailLightView *view;
};

static void
ShowTailStreaks(CAutomobile *car, const CVector &lightL, const CVector &lightR, const tTailStreak &streak)
{
	if(streak.view->alarmOff){
		if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
			CCoronas::RegisterCorona((uintptr)car + 14, 0, 0, 0, 0,
				lightL, streak.size, 0.0f,
				CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, streak.view->angle);
		if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
			CCoronas::RegisterCorona((uintptr)car + 15, 0, 0, 0, 0,
				lightR, streak.size, 0.0f,
				CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, streak.view->angle);
	}else{
		ShowRedTailStreaks(car, lightL, lightR, { streak.intensity, streak.size, streak.view->angle });
	}
}

static void
ShowTailLightsFromBehind(CAutomobile *car, const CVector &lightL, const CVector &lightR, const TailLightView &view)
{
	float intensity = (view.behindness + 1.0f)*0.4f;
	float size = (view.behindness + 1.0f)*0.5f;

	if(car->m_fGasPedal < 0.0f){
		// reversing
		intensity += 0.4f;
		size += 0.3f;
		ShowReversingCoronas(car, lightL, lightR, { intensity, size, view.angle });
	}else{
		if(car->m_fBrakePedal > 0.0f){
			intensity += 0.4f;
			size += 0.3f;
		}

		ShowTailStreaks(car, lightL, lightR, { intensity, size, &view });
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
		CVector lightL, lightR;
		FindBothLights(car, headLightPos, lightL, lightR);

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
		FindBothLights(car, tailLightPos, lightL, lightR);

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
