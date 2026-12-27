#include "common.h"
#include "main.h"
#include "General.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Fire.h"
#include "Explosion.h"
#include "Particle.h"
#include "WaterCannon.h"
#include "World.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "PlayerPed.h"
#include "Automobile.h"
#include "HandlingMgr.h"

#define HYDRAULIC_UPPER_EXT (-0.12f)
#define HYDRAULIC_LOWER_EXT (0.14f)

static void
KeepWheelAtHeight(CAutomobile *car, CColModel *colModel, int wheel, float height)
{
	if(car->m_aSuspensionSpringRatio[wheel] < 1.0f){
		car->m_aSuspensionSpringRatio[wheel] = (colModel->lines[wheel].p0.z - height)/car->m_aSuspensionLineLength[wheel];
		if(car->m_aSuspensionSpringRatio[wheel] > 1.0f)
			car->m_aSuspensionSpringRatio[wheel] = 1.0f;
	}
}

static void
GrowForLowWheels(CColModel *colModel, float minz)
{
	if(minz < colModel->boundingBox.min.z)
		colModel->boundingBox.min.z = minz;
	float radius = Max(colModel->boundingBox.min.Magnitude(), colModel->boundingBox.max.Magnitude());
	if(colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;
}

static void
PlayCreak(CAutomobile *car, float maxDelta, float limitDiff, bool &setPrevRatio)
{
	float f = (maxDelta + limitDiff)/2.0f/limitDiff;
	f = Clamp(f, 0.0f, 1.0f);
	DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_3, f);
	if(f < 0.4f || f > 0.6f)
		setPrevRatio = true;
	if(f < 0.25f)
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
	else if(f > 0.75f)
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
}

static void
SwitchHeight(CAutomobile *car)
{
	if(car->m_hydraulicState < 100)
		car->m_hydraulicState = 100;
	else{
		if(car->m_fVelocityChangeForAudio > 0.1f)
			car->m_hydraulicState = 20;
		else
			car->m_hydraulicState = 0;
	}
}

static void
TakeSpecialColModel(CAutomobile *car, CPlayerInfo *playerInfo, CColModel *normalColModel)
{
	if(playerInfo->m_pVehicleEx && playerInfo->m_pVehicleEx == car)
		playerInfo->m_pVehicleEx->bUsingSpecialColModel = false;
	playerInfo->m_pVehicleEx = car;
	playerInfo->m_ColModel = *normalColModel;
	car->bUsingSpecialColModel = true;
}

static void
LimitSuspensionChange(float *suspChange, int wheel)
{
if(suspChange[wheel] > 1.0f)
	suspChange[wheel] = 1.0f;
}

static void
KeepLargestMove(const float &oldZ, const float &newZ, float &maxDelta)
{
if(Abs(newZ - oldZ) > Abs(maxDelta))
	maxDelta = newZ - oldZ;
}

static void
PlayReturnToNormal(CAutomobile *car)
{
	if(car->m_hydraulicState == 0)
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
	else if(car->m_hydraulicState >= 100)
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
}

static void
LimitSpringRatio(CAutomobile *car, int wheel)
{
	if(car->m_aSuspensionSpringRatio[wheel] > 1.0f)
		car->m_aSuspensionSpringRatio[wheel] = 1.0f;
}

static void
TakeNormalColModel(CAutomobile *car, CPlayerInfo *playerInfo, CColModel *normalColModel, CColModel *specialColModel)
{
	int i;
	float wheelPositions[4];

	if(specialColModel != nil)	// this is always true
		for(i = 0; i < 4; i++)
			wheelPositions[i] = specialColModel->lines[i].p0.z - car->m_aSuspensionSpringRatio[i]*car->m_aSuspensionLineLength[i];
	for(i = 0; i < 4; i++){
		car->m_aSuspensionSpringLength[i] = car->pHandling->fSuspensionUpperLimit - car->pHandling->fSuspensionLowerLimit;
		car->m_aSuspensionLineLength[i] = normalColModel->lines[i].p0.z - normalColModel->lines[i].p1.z;
		car->m_aSuspensionSpringRatio[i] = (normalColModel->lines[i].p0.z - wheelPositions[i]) / car->m_aSuspensionLineLength[i];
		LimitSpringRatio(car, i);
	}

	PlayReturnToNormal(car);

	if(playerInfo->m_pVehicleEx == car)
		playerInfo->m_pVehicleEx = nil;
	car->bUsingSpecialColModel = false;
	car->m_hydraulicState = 0;
}

static void
KnockOutOfLowered(CAutomobile *car)
{
	int i;

	car->m_hydraulicState = 20;
	for(i = 0; i < 4; i++)
		car->m_aWheelPosition[i] -= 0.06f;
	DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
}

static void
SinkWhenCalm(CAutomobile *car)
{
	if(car->m_hydraulicState < 21 && car->m_fVelocityChangeForAudio < 0.1f){
		car->m_hydraulicState--;
		if(car->m_hydraulicState == 0)
			DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
	}
}

static void
ReactToBumps(CAutomobile *car, bool &setPrevRatio)
{
	if(car->m_hydraulicState < 20 && car->m_fVelocityChangeForAudio > 0.2f){
		if(car->m_hydraulicState == 0){
			KnockOutOfLowered(car);
			setPrevRatio = true;
		}else{
			car->m_hydraulicState++;
		}
	}else if(car->m_hydraulicState != 0){	// must always be true
		SinkWhenCalm(car);
	}
}

static void
RiseFurther(CAutomobile *car)
{
	int i;

	if(car->m_hydraulicState < 104){
		car->m_hydraulicState++;
		for(i = 0; i < 4; i++)
			car->m_aWheelPosition[i] -= 0.1f;
	}
}

static void
LowerSuspensionLimits(float &upperLimit, float &lowerLimit)
{
	upperLimit += HYDRAULIC_UPPER_EXT;
	lowerLimit += HYDRAULIC_LOWER_EXT;
}

static void
ReadSuspensionStick(float *suspChange)
{
	float rear = CPad::GetPad(0)->GetCarGunUpDown()/128.0f;
	float front = -rear;
	float right = CPad::GetPad(0)->GetCarGunLeftRight()/128.0f;
	float left = -right;
	suspChange[CARWHEEL_FRONT_LEFT] = Max(front+left, 0.0f);
	suspChange[CARWHEEL_REAR_LEFT] = Max(rear+left, 0.0f);
	suspChange[CARWHEEL_FRONT_RIGHT] = Max(front+right, 0.0f);
	suspChange[CARWHEEL_REAR_RIGHT] = Max(rear+right, 0.0f);
}

static void
KeepSpringRatios(CAutomobile *car)
{
	int i;

	for(i = 0; i < 4; i++){
		// wheel radius in relation to suspension line
		float wheelRadius = 1.0f - car->m_aSuspensionSpringLength[i]/car->m_aSuspensionLineLength[i];
		car->m_aSuspensionSpringRatioPrev[i] = (car->m_aSuspensionSpringRatio[i]-wheelRadius)/(1.0f-wheelRadius);
	}
}

static void
CreakWhenMoved(CAutomobile *car, float maxDelta, float limitDiff, bool &setPrevRatio)
{
	if(limitDiff != 0.0f && Abs(maxDelta/limitDiff) > 0.01f){
		PlayCreak(car, maxDelta, limitDiff, setPrevRatio);
	}
}

static float
GetWheelHeight(CAutomobile *car, CColModel *colModel, int wheel)
{
	return colModel->lines[wheel].p0.z - car->m_aSuspensionSpringRatio[wheel]*car->m_aSuspensionLineLength[wheel];
}

// Where a wheel was before its line moved
struct WheelBefore
{
	float height;
	float oldZ;
};

static void
HoldWheelOnGround(CAutomobile *car, CColModel *colModel, int wheel, const WheelBefore &before)
{
	if(car->m_aSuspensionSpringRatio[wheel] < 1.0f){
		KeepWheelAtHeight(car, colModel, wheel, before.height);
		car->m_aWheelPosition[wheel] -= (before.oldZ - colModel->lines[wheel].p1.z)*0.3f;
	}
}

static void
SetSuspensionLength(CAutomobile *car, int wheel, float springLength, float lineLength)
{
	car->m_aSuspensionSpringLength[wheel] = springLength;
	car->m_aSuspensionLineLength[wheel] = lineLength;
}

static void
PlaceWheelLine(CColLine &line, CVector &pos, float upperLimit, float lineLength)
{
	pos.z += upperLimit;
	line.p0 = pos;
	pos.z -= lineLength;
	line.p1 = pos;
}

struct SuspensionLengths {
	float upperLimit;
	float springLength;
	float lineLength;
};

static void
SetNormalHeight(CAutomobile *car, CColModel *colModel, CVehicleModelInfo *mi, const SuspensionLengths &lengths)
{
	int i;
	float wheelPositions[4];
	CVector pos;

	for(i = 0; i < 4; i++){
		wheelPositions[i] = GetWheelHeight(car, colModel, i);
		mi->GetWheelPosn(i, pos);
		PlaceWheelLine(colModel->lines[i], pos, lengths.upperLimit, lengths.lineLength);
		SetSuspensionLength(car, i, lengths.springLength, lengths.lineLength);

		KeepWheelAtHeight(car, colModel, i, wheelPositions[i]);
	}
}

static void
StartRaisedOrLowered(CAutomobile *car, float &normalUpperLimit, float &normalSpringLength, float normalLowerLimit)
{
	if(car->m_fVelocityChangeForAudio > 0.1f)
		car->m_hydraulicState = 20;
	else{
		car->m_hydraulicState = 0;
		normalUpperLimit += HYDRAULIC_UPPER_EXT;
		normalSpringLength = normalUpperLimit - (normalLowerLimit+HYDRAULIC_LOWER_EXT);
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
	}
}

// Where the line of a wheel starts, and how long it is
struct WheelLine
{
	float upperLimit;
	float lineLength;
};

static void
MoveWheelLine(CColLine &line, CVector &pos, const WheelLine &moved, float &maxDelta)
{
	pos.z += moved.upperLimit;
	line.p0 = pos;
	pos.z -= moved.lineLength;
	KeepLargestMove(line.p1.z, pos.z, maxDelta);
	line.p1 = pos;
}

// How far the stick moves each wheel between the normal and the raised height
struct StickRange
{
	CColModel *colModel;
	CVehicleModelInfo *mi;
	float *suspChange;
	float normalUpperLimit;
	float normalSpringLength;
	float extendedUpperLimit;
	float extendedSpringLength;
	float wheelRadius;
};

static void
RaiseWithStick(CAutomobile *car, const StickRange &range, float &maxDelta)
{
	int i;
	float wheelPositions[4];

	// Set suspension
	CVector pos;
	for(i = 0; i < 4; i++){
		LimitSuspensionChange(range.suspChange, i);

		float oldZ = range.colModel->lines[i].p1.z;
		float upperLimit = range.suspChange[i]*(range.extendedUpperLimit-range.normalUpperLimit) + range.normalUpperLimit;
		float springLength = range.suspChange[i]*(range.extendedSpringLength-range.normalSpringLength) + range.normalSpringLength;
		float lineLength = springLength + range.wheelRadius;

		wheelPositions[i] = GetWheelHeight(car, range.colModel, i);
		range.mi->GetWheelPosn(i, pos);
		MoveWheelLine(range.colModel->lines[i], pos, { upperLimit, lineLength }, maxDelta);
		SetSuspensionLength(car, i, springLength, lineLength);

		HoldWheelOnGround(car, range.colModel, i, { wheelPositions[i], oldZ });
	}
}

static void
LowerWithStick(CAutomobile *car, const StickRange &range, float &maxDelta)
{
	int i;
	float wheelPositions[4];

	// Set suspension
	CVector pos;
	for(i = 0; i < 4; i++){
		LimitSuspensionChange(range.suspChange, i);

		float upperLimit = range.suspChange[i]*(range.normalUpperLimit-range.extendedUpperLimit) + range.extendedUpperLimit;
		float springLength = range.suspChange[i]*(range.normalSpringLength-range.extendedSpringLength) + range.extendedSpringLength;
		float lineLength = springLength + range.wheelRadius;

		wheelPositions[i] = GetWheelHeight(car, range.colModel, i);
		range.mi->GetWheelPosn(i, pos);
		MoveWheelLine(range.colModel->lines[i], pos, { upperLimit, lineLength }, maxDelta);
		SetSuspensionLength(car, i, springLength, lineLength);

		KeepWheelAtHeight(car, range.colModel, i, wheelPositions[i]);
	}
}

void
CAutomobile::HydraulicControl(void)
{
	int i;
	float wheelPositions[4];
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());
	CColModel *normalColModel = mi->GetColModel();
	float wheelRadius = 0.5f*mi->m_wheelScale;
	CPlayerInfo *playerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	CColModel *specialColModel = &playerInfo->m_ColModel;

	if(GetStatus() != STATUS_PLAYER){
		// reset hydraulics for non-player cars

		if(!bUsingSpecialColModel)
			return;
		TakeNormalColModel(this, playerInfo, normalColModel, specialColModel);
		return;
	}

	// Player car

	float normalUpperLimit = pHandling->fSuspensionUpperLimit;
	float normalLowerLimit = pHandling->fSuspensionLowerLimit;
	float normalSpringLength = normalUpperLimit - normalLowerLimit;
	float extendedUpperLimit = normalUpperLimit - 0.2f;
	float extendedLowerLimit = normalLowerLimit - 0.2f;
	float extendedSpringLength = extendedUpperLimit - extendedLowerLimit;

	if(!bUsingSpecialColModel){
		// Init special col model

		TakeSpecialColModel(this, playerInfo, normalColModel);
		specialColModel = &playerInfo->m_ColModel;

		StartRaisedOrLowered(this, normalUpperLimit, normalSpringLength, normalLowerLimit);


		// Setup suspension
		float normalLineLength = normalSpringLength + wheelRadius;
		CVector pos;
		for(i = 0; i < 4; i++){
			wheelPositions[i] = GetWheelHeight(this, normalColModel, i);
			mi->GetWheelPosn(i, pos);
			PlaceWheelLine(specialColModel->lines[i], pos, normalUpperLimit, normalLineLength);
			SetSuspensionLength(this, i, normalSpringLength, normalLineLength);

			KeepWheelAtHeight(this, specialColModel, i, wheelPositions[i]);
		}
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);

		// Adjust col model
		mi->GetWheelPosn(0, pos);
		float minz = pos.z + extendedLowerLimit - wheelRadius;
		GrowForLowWheels(specialColModel, minz);
		return;
	}

	if(playerInfo->m_WBState != WBSTATE_PLAYING)
		return;

	bool setPrevRatio = false;
	ReactToBumps(this, setPrevRatio);

	if(CPad::GetPad(0)->HornJustDown()){
		// Switch between normal and extended

		SwitchHeight(this);

		if(m_hydraulicState < 100){
			if(m_hydraulicState == 0){
				LowerSuspensionLimits(normalUpperLimit, normalLowerLimit);
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			// Reset suspension to normal
			float normalLineLength = normalSpringLength + wheelRadius;
			SetNormalHeight(this, specialColModel, mi, { normalUpperLimit, normalSpringLength, normalLineLength });
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
		}else{
			// Reset suspension to extended
			float extendedLineLength = extendedSpringLength + wheelRadius;
			CVector pos;
			for(i = 0; i < 4; i++){
				wheelPositions[i] = GetWheelHeight(this, specialColModel, i);
				mi->GetWheelPosn(i, pos);
				PlaceWheelLine(specialColModel->lines[i], pos, extendedUpperLimit, extendedLineLength);
				SetSuspensionLength(this, i, extendedSpringLength, extendedLineLength);

				KeepWheelAtHeight(this, specialColModel, i, wheelPositions[i]);

				setPrevRatio = true;
				m_aWheelPosition[i] -= 0.05f;
			}
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
		}
	}else{
		float suspChange[4];
		float maxDelta = 0.0f;
		ReadSuspensionStick(suspChange);

		if(m_hydraulicState < 100){
			// Lowered, move wheels up

			if(m_hydraulicState == 0){
				LowerSuspensionLimits(normalUpperLimit, normalLowerLimit);
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			RaiseWithStick(this, { specialColModel, mi, suspChange, normalUpperLimit, normalSpringLength, extendedUpperLimit, extendedSpringLength, wheelRadius }, maxDelta);
		}else{
			RiseFurther(this);

			if(m_fVelocityChangeForAudio < 0.1f){
				LowerSuspensionLimits(normalUpperLimit, normalLowerLimit);
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			LowerWithStick(this, { specialColModel, mi, suspChange, normalUpperLimit, normalSpringLength, extendedUpperLimit, extendedSpringLength, wheelRadius }, maxDelta);
		}

		float limitDiff = extendedLowerLimit - normalLowerLimit;
		CreakWhenMoved(this, maxDelta, limitDiff, setPrevRatio);
	}

	if(setPrevRatio)
		KeepSpringRatios(this);
}
