#include "common.h"

#include "main.h"
#include "General.h"
#include "RwHelper.h"
#include "ModelIndices.h"
#include "Particle.h"
#include "SurfaceTable.h"
#include "Weather.h"
#include "Automobile.h"

static void
RotateRhinoTurret(CAutomobile *car)
{
	// Rotate Rhino turret
	CMatrix m;
	CVector p;
	m.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_BONNET]));
	p = m.GetPosition();
	m.SetRotateZ(car->m_fCarGunLR);
	m.Translate(p);
	m.UpdateRW();
}

static void
RenderWheelForCheat(RwFrame *wheel)
{
	if(CVehicle::bWheelsOnlyCheat)
		RpAtomicRender((RpAtomic*)GetFirstObject(wheel));
}

static void
RotatePropeller(CAutomobile *car, CMatrix &mat, CVector &pos)
{
	mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WINDSCREEN]));
	pos = mat.GetPosition();
	mat.SetRotateY(car->m_fPropellerRotation);
	mat.Translate(pos);
	mat.UpdateRW();

	car->m_fPropellerRotation += car->m_fGasPedal != 0.0f ? TWOPI/13.0f : TWOPI/26.0f;
	if(car->m_fPropellerRotation > TWOPI)
		car->m_fPropellerRotation -= TWOPI;
}

static void
TurnRudder(CAutomobile *car, CMatrix &mat, CVector &pos)
{
	mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_BOOT]));
	pos = mat.GetPosition();
	mat.SetRotate(0.0f, 0.0f, -car->m_fSteerAngle);
	mat.Rotate(0.0f, Sin(car->m_fSteerAngle)*DEGTORAD(22.0f), 0.0f);
	mat.Translate(pos);
	mat.UpdateRW();
}

static void
DrawWheel(RwFrame *wheel, CMatrix &mat, const CVector &pos, CVehicleModelInfo *mi)
{
	mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();
	RenderWheelForCheat(wheel);
}

static void
PlaceWheel(RwFrame *wheel, float height, CMatrix &mat, CVector &pos)
{
	mat.Attach(RwFrameGetMatrix(wheel));
	pos.x = mat.GetPosition().x;
	pos.y = mat.GetPosition().y;
	pos.z = height;
}

static void
TurnWheels(CAutomobile *car, CVehicleModelInfo *mi)
{
	int i;
	CVector contactPoints[4];	// relative to model
	CVector contactSpeeds[4];	// speed at contact points
	CVector frontWheelFwd = Multiply3x3(car->GetMatrix(), CVector(-Sin(car->m_fSteerAngle), Cos(car->m_fSteerAngle), 0.0f));
	CVector rearWheelFwd = car->GetForward();
	for(i = 0; i < 4; i++){
		if (car->m_aWheelTimer[i] > 0.0f) {
			contactPoints[i] = car->m_aWheelColPoints[i].point - car->GetPosition();
			contactSpeeds[i] = car->GetSpeed(contactPoints[i]);
			if (i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT)
				car->m_aWheelSpeed[i] = car->ProcessWheelRotation(car->m_aWheelState[i], frontWheelFwd, contactSpeeds[i], 0.5f*mi->m_wheelScale);
			else
				car->m_aWheelSpeed[i] = car->ProcessWheelRotation(car->m_aWheelState[i], rearWheelFwd, contactSpeeds[i], 0.5f*mi->m_wheelScale);
			car->m_aWheelRotation[i] += car->m_aWheelSpeed[i];
		}
	}
}

static void
TurnPropellerAndRudder(CAutomobile *car, CMatrix &mat)
{
	CVector pos;

	// Rotate propeller
	if(car->m_aCarNodes[CAR_WINDSCREEN]){
		RotatePropeller(car, mat, pos);
	}

	// Rudder
	if(car->Damage.GetDoorStatus(DOOR_BOOT) != DOOR_STATUS_MISSING && car->m_aCarNodes[CAR_BOOT]){
		TurnRudder(car, mat, pos);
	}
}

static void
DrawFrontWheelsOfTank(CAutomobile *car, CMatrix &mat, CVehicleModelInfo *mi)
{
	CVector pos;

	// Front right wheel
	mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WHEEL_RF]));
	pos.x = mat.GetPosition().x;
	pos.y = mat.GetPosition().y;
	pos.z = car->m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
	// no damaged wheels or steering
	mat.SetRotate(car->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, 0.0f);
	mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();
	RenderWheelForCheat(car->m_aCarNodes[CAR_WHEEL_RF]);

	// Front left wheel
	mat.Attach(RwFrameGetMatrix(car->m_aCarNodes[CAR_WHEEL_LF]));
	pos.x = mat.GetPosition().x;
	pos.y = mat.GetPosition().y;
	pos.z = car->m_aWheelPosition[CARWHEEL_FRONT_LEFT];
	// no damaged wheels or steering
	mat.SetRotate(-car->m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI);
	mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();
	RenderWheelForCheat(car->m_aCarNodes[CAR_WHEEL_LF]);
}

static void
DrawMiddleWheels(CAutomobile *car, CMatrix &mat, CVehicleModelInfo *mi)
{
	CVector pos;

	// Mid right wheel
	if(car->m_aCarNodes[CAR_WHEEL_RM]){
		PlaceWheel(car->m_aCarNodes[CAR_WHEEL_RM], car->m_aWheelPosition[CARWHEEL_REAR_RIGHT], mat, pos);
		if(car->Damage.GetWheelStatus(CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
			mat.SetRotate(car->m_aWheelRotation[CARWHEEL_REAR_RIGHT], 0.0f, 0.3f*Sin(car->m_aWheelRotation[CARWHEEL_REAR_RIGHT]));
		else
			mat.SetRotateX(car->m_aWheelRotation[CARWHEEL_REAR_RIGHT]);
		DrawWheel(car->m_aCarNodes[CAR_WHEEL_RM], mat, pos, mi);
	}

	// Mid left wheel
	if(!car->m_aCarNodes[CAR_WHEEL_LM])
		return;

	PlaceWheel(car->m_aCarNodes[CAR_WHEEL_LM], car->m_aWheelPosition[CARWHEEL_REAR_LEFT], mat, pos);
	if(car->Damage.GetWheelStatus(CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
		mat.SetRotate(-car->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI+0.3f*Sin(-car->m_aWheelRotation[CARWHEEL_REAR_LEFT]));
	else
		mat.SetRotate(-car->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI);
	DrawWheel(car->m_aCarNodes[CAR_WHEEL_LM], mat, pos, mi);
}

static void
DrawFrontWheelOfDodo(CAutomobile *car, CMatrix &mat, CVehicleModelInfo *mi)
{
	CVector pos;

	// Front wheel
	PlaceWheel(car->m_aCarNodes[CAR_WHEEL_RF], car->m_aWheelPosition[CARWHEEL_FRONT_RIGHT], mat, pos);
	if(car->Damage.GetWheelStatus(CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
		mat.SetRotate(car->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, car->m_fSteerAngle+0.3f*Sin(car->m_aWheelRotation[CARWHEEL_FRONT_RIGHT]));
	else
		mat.SetRotate(car->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, car->m_fSteerAngle);
	DrawWheel(car->m_aCarNodes[CAR_WHEEL_RF], mat, pos, mi);
}

static void
RotateRearRightWheel(CAutomobile *car, CMatrix &mat)
{
	if(car->Damage.GetWheelStatus(CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
		mat.SetRotate(car->m_aWheelRotation[CARWHEEL_REAR_RIGHT], 0.0f, 0.3f*Sin(car->m_aWheelRotation[CARWHEEL_REAR_RIGHT]));
	else
		mat.SetRotateX(car->m_aWheelRotation[CARWHEEL_REAR_RIGHT]);
}

static void
RotateRearLeftWheel(CAutomobile *car, CMatrix &mat)
{
	if(car->Damage.GetWheelStatus(CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
		mat.SetRotate(-car->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI+0.3f*Sin(-car->m_aWheelRotation[CARWHEEL_REAR_LEFT]));
	else
		mat.SetRotate(-car->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI);
}

void
CAutomobile::Render(void)
{
	CMatrix mat;
	CVector pos;
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());

	if(GetModelIndex() == MI_RHINO && m_aCarNodes[CAR_BONNET]){
		RotateRhinoTurret(this);
	}

	TurnWheels(this, mi);

	// Rear right wheel
	PlaceWheel(m_aCarNodes[CAR_WHEEL_RB], m_aWheelPosition[CARWHEEL_REAR_RIGHT], mat, pos);
	RotateRearRightWheel(this, mat);
	DrawWheel(m_aCarNodes[CAR_WHEEL_RB], mat, pos, mi);

	// Rear left wheel
	PlaceWheel(m_aCarNodes[CAR_WHEEL_LB], m_aWheelPosition[CARWHEEL_REAR_LEFT], mat, pos);
	RotateRearLeftWheel(this, mat);
	DrawWheel(m_aCarNodes[CAR_WHEEL_LB], mat, pos, mi);

	DrawMiddleWheels(this, mat, mi);

	if(GetModelIndex() == MI_DODO){
		DrawFrontWheelOfDodo(this, mat, mi);

		TurnPropellerAndRudder(this, mat);

		ProcessSwingingDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT);
		ProcessSwingingDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
	}else if(GetModelIndex() == MI_RHINO){
		DrawFrontWheelsOfTank(this, mat, mi);
	}else{
		// Front right wheel
		PlaceWheel(m_aCarNodes[CAR_WHEEL_RF], m_aWheelPosition[CARWHEEL_FRONT_RIGHT], mat, pos);
		if(Damage.GetWheelStatus(CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
			mat.SetRotate(m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, m_fSteerAngle+0.3f*Sin(m_aWheelRotation[CARWHEEL_FRONT_RIGHT]));
		else
			mat.SetRotate(m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, m_fSteerAngle);
		DrawWheel(m_aCarNodes[CAR_WHEEL_RF], mat, pos, mi);

		// Front left wheel
		PlaceWheel(m_aCarNodes[CAR_WHEEL_LF], m_aWheelPosition[CARWHEEL_FRONT_LEFT], mat, pos);
		if(Damage.GetWheelStatus(CARWHEEL_FRONT_LEFT) == WHEEL_STATUS_BURST)
			mat.SetRotate(-m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI+m_fSteerAngle+0.3f*Sin(-m_aWheelRotation[CARWHEEL_FRONT_LEFT]));
		else
			mat.SetRotate(-m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI+m_fSteerAngle);
		DrawWheel(m_aCarNodes[CAR_WHEEL_LF], mat, pos, mi);

		ProcessSwingingDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT);
		ProcessSwingingDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
		ProcessSwingingDoor(CAR_DOOR_LR, DOOR_REAR_LEFT);
		ProcessSwingingDoor(CAR_DOOR_RR, DOOR_REAR_RIGHT);
		ProcessSwingingDoor(CAR_BONNET, DOOR_BONNET);
		ProcessSwingingDoor(CAR_BOOT, DOOR_BOOT);

		mi->SetVehicleColour(m_currentColour1, m_currentColour2);
	}

	if(!CVehicle::bWheelsOnlyCheat)
		CEntity::Render();
}

static int32
AddWheelWater(CColPoint *colpoint, const RwRGBA &waterCol)
{
	if ( CWeather::WetRoads > 0.01f 
#ifdef PC_PARTICLE	
		&& CTimer::GetFrameCounter() & 1
#endif	
		)
	{
		CParticle::AddParticle(
#if defined(FIX_BUGS) && !defined(PC_PARTICLE) // looks wrong on PC particles
			PARTICLE_WHEEL_WATER,
#else
			PARTICLE_WATERSPRAY,
#endif
			colpoint->point + CVector(0.0f, 0.0f, 0.25f+0.25f),
#ifdef PC_PARTICLE
			CVector(0.0f, 0.0f, 1.0f),
#else	
			CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.005f, 0.04f)),
#endif		
			nil,
			CGeneral::GetRandomNumberInRange(0.1f, 0.5f), waterCol);
		return 0;
	}
	
	return 1;
}

int32
CAutomobile::AddWheelDirtAndWater(CColPoint *colpoint, uint32 belowEffectSpeed)
{
	int i;
	CVector dir;
	static RwRGBA grassCol = { 8, 24, 8, 255 };
	static RwRGBA gravelCol = { 64, 64, 64, 255 };
	static RwRGBA mudCol = { 64, 32, 16, 255 };
	static RwRGBA waterCol = { 48, 48, 64, 0 };

	if(!belowEffectSpeed)
		return 0;

	switch(colpoint->surfaceB){
	case SURFACE_GRASS:
		dir.x = -0.05f*m_vecMoveSpeed.x;
		dir.y = -0.05f*m_vecMoveSpeed.y;
		for(i = 0; i < 4; i++){
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
			CParticle::AddParticle(PARTICLE_WHEEL_DIRT, colpoint->point, dir, nil,
				CGeneral::GetRandomNumberInRange(0.02f, 0.1f), grassCol);
		}
		return 0;
	case SURFACE_GRAVEL:
		dir.x = -0.05f*m_vecMoveSpeed.x;
		dir.y = -0.05f*m_vecMoveSpeed.y;
		for(i = 0; i < 4; i++){
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
			CParticle::AddParticle(PARTICLE_WHEEL_DIRT, colpoint->point, dir, nil,
				CGeneral::GetRandomNumberInRange(0.02f, 0.06f), gravelCol);
		}
		return 1;
	case SURFACE_MUD_DRY:
		dir.x = -0.05f*m_vecMoveSpeed.x;
		dir.y = -0.05f*m_vecMoveSpeed.y;
		for(i = 0; i < 4; i++){
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
			CParticle::AddParticle(PARTICLE_WHEEL_DIRT, colpoint->point, dir, nil,
				CGeneral::GetRandomNumberInRange(0.02f, 0.06f), mudCol);
		}
		return 0;
	default:
		return AddWheelWater(colpoint, waterCol);
	}
}
