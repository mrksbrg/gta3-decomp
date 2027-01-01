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
#include "CarLights.h"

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

static void
LeaveSkidmark(CAutomobile *car, int i)
{
	if(car->m_aWheelTimer[i] > 0.0f)
		CSkidmarks::RegisterOne((uintptr)car + i, car->m_aWheelColPoints[i].point,
			CVector2D(car->GetForward().x, car->GetForward().y),
			{ &car->m_aWheelSkidmarkMuddy[i], &car->m_aWheelSkidmarkBloody[i] });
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

struct SpinningWheel
{
	int i;
	int drawParticles;
};

static void
BurnRubber(CAutomobile *car, const SpinningWheel &wheel)
{
	if(car->AddWheelDirtAndWater(&car->m_aWheelColPoints[wheel.i], wheel.drawParticles)){
		CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
			car->m_aWheelColPoints[wheel.i].point + CVector(0.0f, 0.0f, 0.25f),
			CVector(0.0f, 0.0f, 0.0f));

		CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
			car->m_aWheelColPoints[wheel.i].point + CVector(0.0f, 0.0f, 0.25f),
			CVector(0.0f, 0.0f, 0.05f));
	}
}

static bool
LeavesMark(int i, bool rearSkidding)
{
	return i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT || rearSkidding;
}

struct SkiddingWheel
{
	int i;
	int drawParticles;
};

static void
SkidWithWheel(CAutomobile *car, const SkiddingWheel &wheel)
{
	car->AddWheelDirtAndWater(&car->m_aWheelColPoints[wheel.i], wheel.drawParticles);

	AddRubberSmoke(car, wheel.i);

	LeaveSkidmark(car, wheel.i);
}

// How the front of a car is seen, and whether its lights are off for a moment
// How the back of a car is seen, and whether its lights are off for a moment
struct RollingWheel
{
	int i;
	float fwdSpeed;
	int drawParticles;
};

static void
RollOnWheel(CAutomobile *car, const RollingWheel &wheel)
{
	if(Abs(wheel.fwdSpeed) > 5.0f)
		car->AddWheelDirtAndWater(&car->m_aWheelColPoints[wheel.i], wheel.drawParticles);
	if(car->m_aWheelSkidmarkBloody[wheel.i])
		LeaveSkidmark(car, wheel.i);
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
				CVector2D(car->GetForward().x, car->GetForward().y),
				{ &car->m_aWheelSkidmarkMuddy[wheel], &car->m_aWheelSkidmarkBloody[wheel] });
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

struct tSirenLight
{
	uint8 r;
	uint8 g;
	uint8 b;
};

static void
ShineWithSiren(CAutomobile *car, CVector &pos, const tSirenLight &light)
{
	float angle = (CTimer::GetTimeInMilliseconds() & 0x3FF)*TWOPI/0x3FF;
	float s = 8.0f*Sin(angle);
	float c = 8.0f*Cos(angle);
	CShadows::StoreCarLightShadow(car, (uintptr)car + 21, &pos,
		{ gpShadowHeadLightsTex, c, s, s, -c, light.r, light.g, light.b, 8.0f });

	CPointLights::AddLight(CPointLights::LIGHT_POINT,
		pos + car->GetUp()*2.0f, CVector(0.0f, 0.0f, 0.0f), 12.0f,
		light.r*0.02f, light.g*0.02f, light.b*0.02f, CPointLights::FOG_NONE, true);
}

// The two ends of the siren of a car and their colours
struct tSirenOfModel
{
	int32 modelIndex;
	float x;
	float y;
	float z;
	tSirenLight light1;
	tSirenLight light2;
};

static const tSirenOfModel aSirens[] = {
	{ MI_FIRETRUCK, 1.1f, 1.7f, 2.0f, { 255, 0, 0 }, { 255, 255, 0 } },
	{ MI_AMBULAN, 1.1f, 0.9f, 1.6f, { 255, 0, 0 }, { 255, 255, 255 } },
	{ MI_POLICE, 0.7f, -0.4f, 1.0f, { 255, 0, 0 }, { 0, 0, 255 } },
	{ MI_ENFORCER, 1.1f, 0.8f, 1.2f, { 255, 0, 0 }, { 0, 0, 255 } },
};

static const tSirenOfModel &
FindSirenOfModel(int32 modelIndex)
{
	uint32 i = 0;
	while(i < ARRAY_SIZE(aSirens)-1 && aSirens[i].modelIndex != modelIndex)
		i++;
	return aSirens[i];
}

static void
DimSirenLight(tSirenLight &light, float f)
{
	light.r *= f;
	light.g *= f;
	light.b *= f;
}

static tSirenLight
FindSirenLightNow(const tSirenOfModel &siren)
{
	uint32 t = CTimer::GetTimeInMilliseconds() & 0x3FF; // 1023
	tSirenLight light = t < 512 ? siren.light1 : siren.light2;
	light.r /= 6;
	light.g /= 6;
	light.b /= 6;

	t = CTimer::GetTimeInMilliseconds() & 0x1FF; // 511
	if(t < 100)
		DimSirenLight(light, t/100.0f);
	else if(t > (512-100))
		DimSirenLight(light, (512-t)/100.0f);
	return light;
}

static void
RegisterSirenCorona(uint32 id, const CVector &pos, const tSirenLight &light, int8 flareType)
{
	CCoronas::RegisterCorona(id,
		light.r, light.g, light.b, 255,
		pos, 0.4f, 50.0f,
		CCoronas::TYPE_STAR,
		flareType,
		CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
}

static void
ShowSirenCorona(CAutomobile *car, int i, const CVector &pos, const tSirenOfModel &siren)
{
	uint8 sirenTimer = ((CTimer::GetTimeInMilliseconds() + (i<<6))>>8) & 3;

	switch(sirenTimer){
	case 0:
		RegisterSirenCorona((uintptr)car + 21 + i, pos, siren.light1, i == 1 ? CCoronas::FLARE_HEADLIGHTS : CCoronas::FLARE_NONE);
		break;
	case 2:
		RegisterSirenCorona((uintptr)car + 21 + i, pos, siren.light2, CCoronas::FLARE_NONE);
		break;
	default:
		CCoronas::UpdateCoronaCoors((uintptr)car + 21 + i, pos, 50.0f, 0.0f);
		break;
	}
}

static void
ShowSiren(CAutomobile *car)
{
	const tSirenOfModel &siren = FindSirenOfModel(car->GetModelIndex());

	CVector pos = car->GetPosition();
	ShineWithSiren(car, pos, FindSirenLightNow(siren));

	CVector pos1 = car->GetMatrix() * CVector(siren.x, siren.y, siren.z);
	CVector pos2 = car->GetMatrix() * CVector(-siren.x, siren.y, siren.z);

	for(int i = 0; i < 4; i++)
		ShowSirenCorona(car, i, (pos1*i + pos2*(3.0f-i))/3.0f, siren);
}

static void
DriveOnWheels(CAutomobile *car, float fwdSpeed, int drawParticles)
{
	int i;
	bool rearSkidding = false;
	if(IsRearWheelSkidding(car))
		rearSkidding = true;

	for(i = 0; i < 4; i++){
		switch(car->m_aWheelState[i]){
		case WHEEL_STATE_SPINNING:
			BurnRubber(car, { i, drawParticles });

			AddRubberSmoke(car, i);

			LeaveSkidmark(car, i);
			break;

		case WHEEL_STATE_SKIDDING:
			if(LeavesMark(i, rearSkidding)){
				SkidWithWheel(car, { i, drawParticles });
			}
			break;

		case WHEEL_STATE_FIXED:
			SkidWithWheel(car, { i, drawParticles });
			break;

		default:
			RollOnWheel(car, { i, fwdSpeed, drawParticles });
		}
	}
}

static void
AddFumesOfTwoPipes(int n, const CVector &pos1, const CVector &pos2, const CVector &dir)
{
	int i;

	for(i = 0; i <= n; i++){
		CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir);
		CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos2, dir);
	}
}

static void
AddFumesOfOnePipe(int n, const CVector &pos1, const CVector &dir)
{
	int i;

	for(i = 0; i <= n; i++)
		CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir);
}

static void
SmokeFromExhaust(CAutomobile *car, CVehicleModelInfo *mi, float fwdSpeed)
{
	int n;
	CVector exhaustPos = mi->m_positions[CAR_POS_EXHAUST];
	CVector pos1, pos2, dir;

	if(exhaustPos != CVector(0.0f, 0.0f, 0.0f)){
		dir.z = 0.0f;
		FindDirectionOfSmoke(car, fwdSpeed, dir);


		bool dblExhaust = false;
		pos1 = car->GetMatrix() * exhaustPos;
		if(car->pHandling->Flags & HANDLING_DBL_EXHAUST){
			dblExhaust = true;
			pos2 = exhaustPos;
			pos2.x = -pos2.x;
			pos2 = car->GetMatrix() * pos2;
		}

		n = 4.0f*car->m_fGasPedal;
		if(dblExhaust)
			AddFumesOfTwoPipes(n, pos1, pos2, dir);
		else
			AddFumesOfOnePipe(n, pos1, dir);
	}
}

static void
ShowSirenIfOn(CAutomobile *car)
{
	if(car->m_bSirenOrAlarm){
		ShowSiren(car);
	}
}

static void
ShowLightOfFbiCar(CAutomobile *car)
{
	if(car->m_bSirenOrAlarm){
		AddFbiLight(car);
	}
}

static void
ShowTaxiSignIfOn(CAutomobile *car)
{
	if(car->bTaxiLight){
		ShowTaxiSign(car);
	}
}

static void
ShowSignOnRoof(CAutomobile *car)
{
	switch(car->GetModelIndex()){
	case MI_FBICAR:
		ShowLightOfFbiCar(car);
		break;

	case MI_TAXI:
	case MI_CABBIE:
	case MI_BORGNINE:
		ShowTaxiSignIfOn(car);
		break;
	}
}

static void
ShowSirenOrSign(CAutomobile *car)
{
	switch(car->GetModelIndex()){
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_POLICE:
	case MI_ENFORCER:
		ShowSirenIfOn(car);
		break;

	default:
		ShowSignOnRoof(car);
		break;
	}
}

static void
SmokeFromToyWheels(CAutomobile *car)
{
	int i;

	for(i = 0; i < 4; i++){
		SmokeFromToyWheel(car, i);
	}
}

static void
SmokeFromWheels(CAutomobile *car, float fwdSpeed)
{
	if(car->GetModelIndex() == MI_DODO){
		; // nothing
	}else if(car->GetModelIndex() == MI_RCBANDIT){
		SmokeFromToyWheels(car);
	}else{
		if(car->GetStatus() == STATUS_SIMPLE){
			PlaceWheelsOfSimpleCar(car);
		}

		int drawParticles = Abs(fwdSpeed) < 90.0f;
		if(HasActiveStatus(car)){
			DriveOnWheels(car, fwdSpeed, drawParticles);
		}
	}
}

static void
SplashOnTriangle(CAutomobile *car, CColModel *colModel, int triangle)
{
	int j, n;
	CVector p1, p2, p3, c;

	colModel->GetTrianglePoint(p1, colModel->triangles[triangle].a);
	p1 = car->GetMatrix() * p1;
	colModel->GetTrianglePoint(p2, colModel->triangles[triangle].b);
	p2 = car->GetMatrix() * p2;
	colModel->GetTrianglePoint(p3, colModel->triangles[triangle].c);
	p3 = car->GetMatrix() * p3;
	c = (p1 + p2 + p3)/3.0f;

	n = 6.0f*CWeather::Rain;
	for(j = 0; j <= n; j++)
		CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP,
			c + CVector(CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), CGeneral::GetRandomNumberInRange(-0.4f, 0.4f), 0.0f),
			CVector(0.0f, 0.0f, 0.0f),
			nil, 0.0f, 0, 0, CGeneral::GetRandomNumber() & 1);
}

void
CAutomobile::PreRender(void)
{
	int i;
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());

	if(GetModelIndex() == MI_RCBANDIT){
		CVector pos = GetMatrix() * CVector(0.218f, -0.444f, 0.391f);
		CAntennas::RegisterOne((uintptr)this, GetUp(), pos, 1.0f);
	}

	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward())*180.0f;


	// Wheel particles

	SmokeFromWheels(this, fwdSpeed);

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
			SplashOnTriangle(this, colModel, i);
		}
	}

	AddDamagedVehicleParticles();

	// Exhaust smoke
	if(bEngineOn && fwdSpeed < 90.0f){
		SmokeFromExhaust(this, mi, fwdSpeed);
	}


	// Siren and taxi lights
	ShowSirenOrSign(this);

	if(HasCarLights(this)) {
	ShowLights(this, mi);
	// end of lights
	}

	CShadows::StoreShadowForCar(this);
}
