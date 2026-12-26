#include "common.h"
#include "main.h"
#include "General.h"
#include "RwHelper.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Clock.h"
#include "Timecycle.h"
#include "ZoneCull.h"
#include "Camera.h"
#include "Darkel.h"
#include "Rubbish.h"
#include "Fire.h"
#include "Explosion.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "Antennas.h"
#include "Skidmarks.h"
#include "Shadows.h"
#include "PointLights.h"
#include "Coronas.h"
#include "SpecialFX.h"
#include "WaterCannon.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "World.h"
#include "SurfaceTable.h"
#include "Weather.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "Remote.h"
#include "Population.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Garages.h"
#include "PathFind.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Object.h"
#include "Automobile.h"
#include "Wanted.h"
#include "SaveBuf.h"

static bool
HasActiveStatus(CAutomobile *car)
{
	return car->GetStatus() == STATUS_SIMPLE || car->GetStatus() == STATUS_PHYSICS ||
	       car->GetStatus() == STATUS_PLAYER || car->GetStatus() == STATUS_PLAYER_PLAYBACKFROMBUFFER;
}

static bool
HasCarLights(CAutomobile *car)
{
	return car->GetModelIndex() != MI_RCBANDIT && car->GetModelIndex() != MI_DODO &&
	       car->GetModelIndex() != MI_RHINO;
}

static bool
ShouldAddRainOnCar(float fwdSpeed)
{
	return !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() &&
	       Abs(fwdSpeed) < 20.0f && CWeather::Rain > 0.02f;
}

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

static void
LeaveSkidmark(CAutomobile *car, int i)
{
	if(car->m_aWheelTimer[i] > 0.0f)
		CSkidmarks::RegisterOne((uintptr)car + i, car->m_aWheelColPoints[i].point,
			car->GetForward().x, car->GetForward().y,
			&car->m_aWheelSkidmarkMuddy[i], &car->m_aWheelSkidmarkBloody[i]);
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
PlaceWheelsOfSimpleCar(CAutomobile *car)
{
	CMatrix mat;
	CVector pos;

	mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WHEEL_RB]));
	pos = mat.GetPosition();
	pos.z = 1.5f*car->m_aWheelPosition[CARWHEEL_REAR_RIGHT];
	car->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point = car->GetMatrix() * pos;
	car->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].surfaceB = SURFACE_DEFAULT;

	mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WHEEL_LB]));
	pos = mat.GetPosition();
	pos.z = 1.5f*car->m_aWheelPosition[CARWHEEL_REAR_LEFT];
	car->m_aWheelColPoints[CARWHEEL_REAR_LEFT].point = car->GetMatrix() * pos;
	car->m_aWheelColPoints[CARWHEEL_REAR_LEFT].surfaceB = SURFACE_DEFAULT;

	mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WHEEL_RF]));
	pos = mat.GetPosition();
	pos.z = 1.5f*car->m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
	car->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].point = car->GetMatrix() * pos;
	car->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].surfaceB = SURFACE_DEFAULT;

	mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WHEEL_LF]));
	pos = mat.GetPosition();
	pos.z = 1.5f*car->m_aWheelPosition[CARWHEEL_FRONT_LEFT];
	car->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].point = car->GetMatrix() * pos;
	car->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].surfaceB = SURFACE_DEFAULT;
}

static void
AddRubberSmoke(CAutomobile *car, int i)
{
	CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
		car->m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f),
		CVector(0.0f, 0.0f, 0.0f));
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
BurnRubber(CAutomobile *car, int i, int drawParticles)
{
	if(car->AddWheelDirtAndWater(&car->m_aWheelColPoints[i], drawParticles)){
		CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
			car->m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f),
			CVector(0.0f, 0.0f, 0.0f));

		CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
			car->m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f),
			CVector(0.0f, 0.0f, 0.05f));
	}
}

static bool
LeavesMark(int i, bool rearSkidding)
{
	return i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT || rearSkidding;
}

static void
MoveTailLightsBehind(CAutomobile *car, const CVector &lightL, const CVector &lightR, float angle)
{
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car + 14, lightL, 50.0f, angle);
	if(car->Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
		CCoronas::UpdateCoronaCoors((uintptr)car + 15, lightR, 50.0f, angle);
}

static void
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
SkidWithWheel(CAutomobile *car, int i, int drawParticles)
{
	car->AddWheelDirtAndWater(&car->m_aWheelColPoints[i], drawParticles);

	AddRubberSmoke(car, i);

	LeaveSkidmark(car, i);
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

static void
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

// How the front of a car is seen, and whether its lights are off for a moment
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

// How the back of a car is seen, and whether its lights are off for a moment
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

static void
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

static void
RollOnWheel(CAutomobile *car, int i, float fwdSpeed, int drawParticles)
{
	if(Abs(fwdSpeed) > 5.0f)
		car->AddWheelDirtAndWater(&car->m_aWheelColPoints[i], drawParticles);
	if(car->m_aWheelSkidmarkBloody[i])
		LeaveSkidmark(car, i);
}

static void
FindDirectionOfSmoke(CAutomobile *car, float fwdSpeed, CVector &dir)
{
	if(fwdSpeed < 10.0f){
		CVector steerFwd(-Sin(car->m_fSteerAngle), Cos(car->m_fSteerAngle), 0.0f);
		steerFwd = Multiply3x3(car->GetMatrix(), steerFwd);
		float r = CGeneral::GetRandomNumberInRange(-0.06f, -0.03f);
		dir.x = steerFwd.x * r;
		dir.y = steerFwd.y * r;
	}else{
		dir.x = car->m_vecMoveSpeed.x;
		dir.y = car->m_vecMoveSpeed.y;
	}
}

static bool
IsRearWheelSkidding(CAutomobile *car)
{
	return car->m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SKIDDING ||
		car->m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SKIDDING;
}

static void
SmokeFromMiddleWheel(CAutomobile *car, int wheel, int id, const CVector &offset)
{
	switch(car->m_aWheelState[wheel]){
	// Game has same code three times here
	case WHEEL_STATE_SPINNING:
	case WHEEL_STATE_SKIDDING:
	case WHEEL_STATE_FIXED:
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
			car->m_aWheelColPoints[wheel].point + CVector(0.0f, 0.0f, 0.25f) + offset,
			CVector(0.0f, 0.0f, 0.0f));

		if(car->m_aWheelTimer[wheel] > 0.0f)
			CSkidmarks::RegisterOne((uintptr)car + id,
				car->m_aWheelColPoints[wheel].point + offset,
				car->GetForward().x, car->GetForward().y,
				&car->m_aWheelSkidmarkMuddy[wheel], &car->m_aWheelSkidmarkBloody[wheel]);
		break;
	default: break;
	}
}

static void
SmokeFromToyWheel(CAutomobile *car, int i)
{
	// Game has same code three times here
	switch(car->m_aWheelState[i]){
	case WHEEL_STATE_SPINNING:
	case WHEEL_STATE_SKIDDING:
	case WHEEL_STATE_FIXED:
		CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
			car->m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.05f),
			CVector(0.0f, 0.0f, 0.0f), nil, 0.1f);
		break;
	default: break;
	}
}

void
CAutomobile::PreRender(void)
{
	int i, j, n;
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());

	if(GetModelIndex() == MI_RCBANDIT){
		CVector pos = GetMatrix() * CVector(0.218f, -0.444f, 0.391f);
		CAntennas::RegisterOne((uintptr)this, GetUp(), pos, 1.0f);
	}

	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward())*180.0f;


	// Wheel particles

	if(GetModelIndex() == MI_DODO){
		; // nothing
	}else if(GetModelIndex() == MI_RCBANDIT){
		for(i = 0; i < 4; i++){
			SmokeFromToyWheel(this, i);
		}
	}else{
		if(GetStatus() == STATUS_SIMPLE){
			PlaceWheelsOfSimpleCar(this);
		}

		int drawParticles = Abs(fwdSpeed) < 90.0f;
		if(HasActiveStatus(this)){
			bool rearSkidding = false;
			if(IsRearWheelSkidding(this))
				rearSkidding = true;

			for(i = 0; i < 4; i++){
				switch(m_aWheelState[i]){
				case WHEEL_STATE_SPINNING:
					BurnRubber(this, i, drawParticles);

					AddRubberSmoke(this, i);

					LeaveSkidmark(this, i);
					break;

				case WHEEL_STATE_SKIDDING:
					if(LeavesMark(i, rearSkidding)){
						SkidWithWheel(this, i, drawParticles);
					}
					break;

				case WHEEL_STATE_FIXED:
					SkidWithWheel(this, i, drawParticles);
					break;

				default:
					RollOnWheel(this, i, fwdSpeed, drawParticles);
				}
			}
		}
	}

	if(m_aCarNodes[CAR_WHEEL_RM]){
		// assume middle wheels are two units before rear ones
		CVector offset = GetForward()*2.0f;

		SmokeFromMiddleWheel(this, CARWHEEL_REAR_LEFT, 5, offset);
		SmokeFromMiddleWheel(this, CARWHEEL_REAR_RIGHT, 6, offset);
	}


	// Rain on roof
	if(ShouldAddRainOnCar(fwdSpeed)){
		CColModel *colModel = GetColModel();

		for(i = 0; i < colModel->numTriangles; i++){
			CVector p1, p2, p3, c;

			colModel->GetTrianglePoint(p1, colModel->triangles[i].a);
			p1 = GetMatrix() * p1;
			colModel->GetTrianglePoint(p2, colModel->triangles[i].b);
			p2 = GetMatrix() * p2;
			colModel->GetTrianglePoint(p3, colModel->triangles[i].c);
			p3 = GetMatrix() * p3;
			c = (p1 + p2 + p3)/3.0f;

			n = 6.0f*CWeather::Rain;
			for(j = 0; j <= n; j++)
				CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP,
					c + CVector(CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), 0.0f),
					CVector(0.0f, 0.0f, 0.0f),
					nil, 0.0f, 0, 0, CGeneral::GetRandomNumber() & 1);
		}
	}

	AddDamagedVehicleParticles();

	// Exhaust smoke
	if(bEngineOn && fwdSpeed < 90.0f){
		CVector exhaustPos = mi->m_positions[CAR_POS_EXHAUST];
		CVector pos1, pos2, dir;

		if(exhaustPos != CVector(0.0f, 0.0f, 0.0f)){
			dir.z = 0.0f;
			FindDirectionOfSmoke(this, fwdSpeed, dir);


			bool dblExhaust = false;
			pos1 = GetMatrix() * exhaustPos;
			if(pHandling->Flags & HANDLING_DBL_EXHAUST){
				dblExhaust = true;
				pos2 = exhaustPos;
				pos2.x = -pos2.x;
				pos2 = GetMatrix() * pos2;
			}

			n = 4.0f*m_fGasPedal;
			if(dblExhaust)
				for(i = 0; i <= n; i++){
					CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir);
					CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos2, dir);
				}
			else
				for(i = 0; i <= n; i++)
					CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir);
		}
	}


	// Siren and taxi lights
	switch(GetModelIndex()){
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_POLICE:
	case MI_ENFORCER:
		if(m_bSirenOrAlarm){
			CVector pos1, pos2;
			uint8 r1, g1, b1;
			uint8 r2, g2, b2;
			uint8 r, g, b;

			switch(GetModelIndex()){
			case MI_FIRETRUCK:
				pos1 = CVector(1.1f,  1.7f, 2.0f);
				pos2 = CVector(-1.1f, 1.7f, 2.0f);
				r1 = 255; g1 = 0; b1 = 0;
				r2 = 255; g2 = 255; b2 = 0;
				break;
			case MI_AMBULAN:
				pos1 = CVector(1.1f,  0.9f, 1.6f);
				pos2 = CVector(-1.1f, 0.9f, 1.6f);
				r1 = 255; g1 = 0; b1 = 0;
				r2 = 255; g2 = 255; b2 = 255;
				break;
			case MI_POLICE:
				pos1 = CVector(0.7f,  -0.4f, 1.0f);
				pos2 = CVector(-0.7f, -0.4f, 1.0f);
				r1 = 255; g1 = 0; b1 = 0;
				r2 = 0; g2 = 0; b2 = 255;
				break;
			case MI_ENFORCER:
				pos1 = CVector(1.1f,  0.8f, 1.2f);
				pos2 = CVector(-1.1f, 0.8f, 1.2f);
				r1 = 255; g1 = 0; b1 = 0;
				r2 = 0; g2 = 0; b2 = 255;
				break;
			}

			uint32 t = CTimer::GetTimeInMilliseconds() & 0x3FF; // 1023
			if(t < 512){
				r = r1/6;
				g = g1/6;
				b = b1/6;
			}else{
				r = r2/6;
				g = g2/6;
				b = b2/6;
			}

			t = CTimer::GetTimeInMilliseconds() & 0x1FF; // 511
			if(t < 100){
				float f = t/100.0f;
				r *= f;
				g *= f;
				b *= f;
			}else if(t > (512-100)){
				float f = (512-t)/100.0f;
				r *= f;
				g *= f;
				b *= f;
			}

			CVector pos = GetPosition();
			float angle = (CTimer::GetTimeInMilliseconds() & 0x3FF)*TWOPI/0x3FF;
			float s = 8.0f*Sin(angle);
			float c = 8.0f*Cos(angle);
			CShadows::StoreCarLightShadow(this, (uintptr)this + 21, gpShadowHeadLightsTex,
				&pos, c, s, s, -c, r, g, b, 8.0f);

			CPointLights::AddLight(CPointLights::LIGHT_POINT,
				pos + GetUp()*2.0f, CVector(0.0f, 0.0f, 0.0f), 12.0f,
				r*0.02f, g*0.02f, b*0.02f, CPointLights::FOG_NONE, true);

			pos1 = GetMatrix() * pos1;
			pos2 = GetMatrix() * pos2;

			for(i = 0; i < 4; i++){
				uint8 sirenTimer = ((CTimer::GetTimeInMilliseconds() + (i<<6))>>8) & 3;
				pos = (pos1*i + pos2*(3.0f-i))/3.0f;

				switch(sirenTimer){
				case 0:
					CCoronas::RegisterCorona((uintptr)this + 21 + i,
						r1, g1, b1, 255,
						pos, 0.4f, 50.0f,
						CCoronas::TYPE_STAR,
						i == 1 ? CCoronas::FLARE_HEADLIGHTS : CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
					break;
				case 2:
					CCoronas::RegisterCorona((uintptr)this + 21 + i,
						r2, g2, b2, 255,
						pos, 0.4f, 50.0f,
						CCoronas::TYPE_STAR,
						CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
					break;
				default:
					CCoronas::UpdateCoronaCoors((uintptr)this + 21 + i, pos, 50.0f, 0.0f);
					break;
				}
			}
		}
		break;

	case MI_FBICAR:
		if(m_bSirenOrAlarm){
			AddFbiLight(this);
		}
		break;

	case MI_TAXI:
	case MI_CABBIE:
	case MI_BORGNINE:
		if(bTaxiLight){
			ShowTaxiSign(this);
		}
		break;
	}

	if(HasCarLights(this)) {
	ShowLights(this, mi);
	// end of lights
	}

	CShadows::StoreShadowForCar(this);
}
