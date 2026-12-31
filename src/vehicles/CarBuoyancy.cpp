#include "common.h"
#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "DMAudio.h"
#include "Timecycle.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "World.h"
#include "SurfaceTable.h"
#include "Ped.h"
#include "Object.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "PlayerPed.h"

static void
SplashRaindropsAround(CAutomobile *car, uint32 &nGenerateRaindrops)
{
	if(nGenerateRaindrops > 0 && nGenerateRaindrops <= CTimer::GetTimeInMilliseconds()){
		CVector pos = car->GetPosition();
		float waterLevel = 0.0f;
		if(CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false))
			pos.z = waterLevel;
		static RwRGBA black;
		if(pos.z >= 0.0f){
			nGenerateRaindrops = 0;
			pos.z += 0.5f;
			CParticleObject::AddObject(POBJECT_SPLASHES_AROUND,
				pos, CVector(0.0f, 0.0f, 0.0f), 6.5f, 2500, black, true);
		}
	}
}

static void
DrownPed(CAutomobile *car, CPed *ped)
{
	ped->bIsInWater = true;
	if(ped->IsPlayer() || !car->bWaterTight)
		ped->InflictDamage(nil, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
}

static void
SplashIntoWater(CAutomobile *car, const CVector &initialSpeed, const CVector &point)
{
#if defined(PC_PARTICLE) || defined (PS2_ALTERNATIVE_CARSPLASH)
	RwRGBA color;
	color.red = (0.5f * CTimeCycle::GetDirectionalRed() + CTimeCycle::GetAmbientRed())*0.45f*255;
	color.green = (0.5f * CTimeCycle::GetDirectionalGreen() + CTimeCycle::GetAmbientGreen())*0.45f*255;
	color.blue = (0.5f * CTimeCycle::GetDirectionalBlue() + CTimeCycle::GetAmbientBlue())*0.45f*255;
	color.alpha = CGeneral::GetRandomNumberInRange(0, 32) + 128;
	CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, car->GetPosition(),
		CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.15f, 0.3f)),
		0.0f, 75, color, true);
#else
	CVector pos = (initialSpeed * 2.0f) + (car->GetPosition() + point);
	
	for ( int32 i = 0; i < 360; i += 4 )
	{
		float fSin = Sin(float(i));
		float fCos = Cos(float(i));
		
		CVector dir(fSin*0.01f, fCos*0.01f, CGeneral::GetRandomNumberInRange(0.25f, 0.45f));
		
		CParticle::AddParticle(PARTICLE_CAR_SPLASH,
			pos + CVector(fSin*4.5f, fCos*4.5f, 0.0f),
			dir, NULL, 0.0f, CRGBA(225, 225, 255, 180));
	
		for ( int32 j = 0; j < 3; j++ )
		{
			float fMul = 1.5f * float(j + 1);
			
			CParticle::AddParticle(PARTICLE_CAR_SPLASH,
				pos + CVector(fSin * fMul, fCos * fMul, 0.0f),
				dir, NULL, 0.0f, CRGBA(225, 225, 255, 180));                      
		}
	}
#endif
}

static void
AddWaterCircles(CVector pos)
{
	static RwRGBA black;

	pos.z += 1.0f;
	for(int i = 0; i < 4; i++){
		CVector p = pos;
		p.x += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
		p.y += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
		CParticle::AddParticle(PARTICLE_RAIN_SPLASH_BIGGROW,
			p, CVector(0.0f, 0.0f, 0.0f),
			nil, 0.0f, black, 0, 0, 0, 0);
	}
}

static void
MakeWaterCircles(CAutomobile *car, uint32 &nGenerateWaterCircles)
{
	if(nGenerateWaterCircles > 0 && nGenerateWaterCircles <= CTimer::GetTimeInMilliseconds()){
		CVector pos = car->GetPosition();
		float waterLevel = 0.0f;
		if(CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false))
			pos.z = waterLevel;
		if(pos.z != 0.0f){
			nGenerateWaterCircles = 0;
			AddWaterCircles(pos);
		}
	}
}

static void
DrownOccupants(CAutomobile *car)
{
	if(car->pDriver){
		DrownPed(car, car->pDriver);
	}
	for(int i = 0; i < car->m_nNumMaxPassengers; i++)
		if(car->pPassengers[i]){
			DrownPed(car, car->pPassengers[i]);
		}
}

static void
FloatOrSink(CAutomobile *car, float impulseRatio)
{
	if(impulseRatio > 0.5f){
		car->bIsInWater = true;
		if(car->m_vecMoveSpeed.z < -0.1f)
			car->m_vecMoveSpeed.z = -0.1f;

		DrownOccupants(car);
	}else
		car->bIsInWater = false;
}

static void
LimitFall(CAutomobile *car)
{
	if(car->m_vecMoveSpeed.z < -0.2f)
		car->m_vecMoveSpeed.z = -0.2f;
}

#ifndef PC_PARTICLE
static void
SplashInFrontOfCar(CAutomobile *car, int i)
{
	CRGBA color(155, 185, 155, 255);
	float boxY = car->GetColModel()->boundingBox.max.y;
	CVector right = 0.5f * car->GetRight();
	
	if ( i == 2 )
	{
		CParticle::AddParticle(PARTICLE_PED_SPLASH,
			car->GetPosition() + (boxY * car->GetForward()) + right,
			0.75f*car->m_vecMoveSpeed, NULL, 0.0f, color);

	}
	else if ( i == 0 )
	{
		CParticle::AddParticle(PARTICLE_PED_SPLASH,
			car->GetPosition() + (boxY * car->GetForward()) - right,
			0.75f*car->m_vecMoveSpeed, NULL, 0.0f, color);
	}
}
#endif

#ifndef PC_PARTICLE
static void
SplashFromWheel(CAutomobile *car, int i, float &fSpeed)
{
	if ( ( (CTimer::GetFrameCounter() + i) & 3 ) == 0 )
	{
		if(fSpeed > sq(0.05f))
		{
			fSpeed = Sqrt(fSpeed);
			SplashInFrontOfCar(car, i);
			
			if((CTimer::GetFrameCounter() & 0xF) == 0)
				DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_SPLASH, 2000.0f*fSpeed);
		}
	}
}
#endif

#ifdef PC_PARTICLE
static void
PlaySplashNowAndThen(CAutomobile *car, float fSpeed)
{
	if((CTimer::GetFrameCounter() & 0xF) == 0)
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_SPLASH, 2000.0f*fSpeed);
}
#endif

static bool
IsWheelInPuddle(CAutomobile *car, int i)
{
	return car->m_aSuspensionSpringRatio[i] < 1.0f && car->m_aWheelColPoints[i].surfaceB == SURFACE_WATER;
}

static bool
IsFallingIntoWater(const CVector &initialSpeed, const CVector &impulse)
{
	return initialSpeed.z < -0.3f && impulse.z > 0.3f;
}

static void
SplashAround(CAutomobile *car, const CVector &initialSpeed, const CVector &impulse, const CVector &point)
{
	static uint32 nGenerateRaindrops = 0;
	static uint32 nGenerateWaterCircles = 0;

	if(IsFallingIntoWater(initialSpeed, impulse)){
		SplashIntoWater(car, initialSpeed, point);

		nGenerateRaindrops = CTimer::GetTimeInMilliseconds() + 300;
		nGenerateWaterCircles = CTimer::GetTimeInMilliseconds() + 60;
		LimitFall(car);
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_WATER_FALL, 0.0f);
	}

	MakeWaterCircles(car, nGenerateWaterCircles);

	SplashRaindropsAround(car, nGenerateRaindrops);
}

void
CAutomobile::ProcessBuoyancy(void)	
{
	int i;
	CVector impulse, point;

	if(mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancy, &point, &impulse)){
		bTouchingWater = true;
		ApplyMoveForce(impulse);
		ApplyTurnForce(impulse, point);

		CVector initialSpeed = m_vecMoveSpeed;
		float timeStep = Max(CTimer::GetTimeStep(), 0.01f);
		float impulseRatio = impulse.z / (GRAVITY * m_fMass * timeStep);
		float waterResistance = Pow(1.0f - 0.05f*impulseRatio, CTimer::GetTimeStep());
		m_vecMoveSpeed *= waterResistance;
		m_vecTurnSpeed *= waterResistance;

		FloatOrSink(this, impulseRatio);

		SplashAround(this, initialSpeed, impulse, point);
	}else{
		bIsInWater = false;
		bTouchingWater = false;

		static RwRGBA splashCol = {155, 155, 185, 196};
		static RwRGBA smokeCol = {255, 255, 255, 255};

		for(i = 0; i < 4; i++){
			if(IsWheelInPuddle(this, i)){
				CVector pos = m_aWheelColPoints[i].point + 0.3f*GetUp() - GetPosition();
				CVector vSpeed = GetSpeed(pos);
				vSpeed.z = 0.0f;
#ifdef GTA_PS2_STUFF
				// ps2 puddle physics
				CVector moveForce = CTimer::GetTimeStep() * (m_fMass * (vSpeed * -0.003f));
				ApplyMoveForce(moveForce.x, moveForce.y, moveForce.z);
#endif
				float fSpeed = vSpeed.MagnitudeSqr();
#ifdef PC_PARTICLE
				if(fSpeed > sq(0.05f)){
					fSpeed = Sqrt(fSpeed);

					float size = Min((fSpeed < 0.15f ? 0.25f : 0.75f)*fSpeed, 0.6f);
					CVector right = 0.2f*fSpeed*GetRight() + 0.2f*vSpeed;

					CParticle::AddParticle(PARTICLE_PED_SPLASH,
						pos + GetPosition(), -0.5f*right,
						nil, size, splashCol,
						CGeneral::GetRandomNumberInRange(0.0f, 10.0f),
						CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1, 0);

					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
						pos + GetPosition(), -0.6f*right,
						nil, size, smokeCol, 0, 0, 0, 0);
				
					PlaySplashNowAndThen(this, fSpeed);
				}
#else
				SplashFromWheel(this, i, fSpeed);
#endif	
			}
		}
	}
}
