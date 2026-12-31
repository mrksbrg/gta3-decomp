#include "common.h"
#include "Pad.h"
#include "DMAudio.h"
#include "World.h"
#include "Automobile.h"
#include "HandlingMgr.h"
#include "CarSuspension.h"

#define HYDRAULIC_UPPER_EXT (-0.12f)
#define HYDRAULIC_LOWER_EXT (0.14f)

void
KeepWheelAtHeight(CAutomobile *car, CColModel *colModel, const WheelAtHeight &kept)
{
	if(car->m_aSuspensionSpringRatio[kept.wheel] < 1.0f){
		car->m_aSuspensionSpringRatio[kept.wheel] = (colModel->lines[kept.wheel].p0.z - kept.height)/car->m_aSuspensionLineLength[kept.wheel];
		if(car->m_aSuspensionSpringRatio[kept.wheel] > 1.0f)
			car->m_aSuspensionSpringRatio[kept.wheel] = 1.0f;
	}
}

void
GrowForLowWheels(CColModel *colModel, float minz)
{
	if(minz < colModel->boundingBox.min.z)
		colModel->boundingBox.min.z = minz;
	float radius = Max(colModel->boundingBox.min.Magnitude(), colModel->boundingBox.max.Magnitude());
	if(colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;
}

static void
PlayCreak(CAutomobile *car, const SuspensionMove &move, bool &setPrevRatio)
{
	float f = (move.maxDelta + move.limitDiff)/2.0f/move.limitDiff;
	f = Clamp(f, 0.0f, 1.0f);
	DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_3, f);
	if(f < 0.4f || f > 0.6f)
		setPrevRatio = true;
	if(f < 0.25f)
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
	else if(f > 0.75f)
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
}

void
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

void
TakeSpecialColModel(CAutomobile *car, CPlayerInfo *playerInfo, CColModel *normalColModel)
{
	if(playerInfo->m_pVehicleEx && playerInfo->m_pVehicleEx == car)
		playerInfo->m_pVehicleEx->bUsingSpecialColModel = false;
	playerInfo->m_pVehicleEx = car;
	playerInfo->m_ColModel = *normalColModel;
	car->bUsingSpecialColModel = true;
}

struct ChangeOfWheel
{
	float *suspChange;
	int wheel;
};

static void
LimitSuspensionChange(const ChangeOfWheel &change)
{
if(change.suspChange[change.wheel] > 1.0f)
	change.suspChange[change.wheel] = 1.0f;
}

struct MoveOfWheel
{
	float oldZ;
	float newZ;
};

static void
KeepLargestMove(const MoveOfWheel &moved, float &maxDelta)
{
if(Abs(moved.newZ - moved.oldZ) > Abs(maxDelta))
	maxDelta = moved.newZ - moved.oldZ;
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

void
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

void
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

void
RiseFurther(CAutomobile *car)
{
	int i;

	if(car->m_hydraulicState < 104){
		car->m_hydraulicState++;
		for(i = 0; i < 4; i++)
			car->m_aWheelPosition[i] -= 0.1f;
	}
}

void
LowerSuspensionLimits(float &upperLimit, float &lowerLimit)
{
	upperLimit += HYDRAULIC_UPPER_EXT;
	lowerLimit += HYDRAULIC_LOWER_EXT;
}

void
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

void
KeepSpringRatios(CAutomobile *car)
{
	int i;

	for(i = 0; i < 4; i++){
		// wheel radius in relation to suspension line
		float wheelRadius = 1.0f - car->m_aSuspensionSpringLength[i]/car->m_aSuspensionLineLength[i];
		car->m_aSuspensionSpringRatioPrev[i] = (car->m_aSuspensionSpringRatio[i]-wheelRadius)/(1.0f-wheelRadius);
	}
}

void
CreakWhenMoved(CAutomobile *car, const SuspensionMove &move, bool &setPrevRatio)
{
	if(move.limitDiff != 0.0f && Abs(move.maxDelta/move.limitDiff) > 0.01f){
		PlayCreak(car, { move.maxDelta, move.limitDiff }, setPrevRatio);
	}
}

float
GetWheelHeight(CAutomobile *car, CColModel *colModel, int wheel)
{
	return colModel->lines[wheel].p0.z - car->m_aSuspensionSpringRatio[wheel]*car->m_aSuspensionLineLength[wheel];
}

struct WheelBefore
{
	float height;
	float oldZ;
};

static void
HoldWheelOnGround(CAutomobile *car, CColModel *colModel, int wheel, const WheelBefore &before)
{
	if(car->m_aSuspensionSpringRatio[wheel] < 1.0f){
		KeepWheelAtHeight(car, colModel, { wheel, before.height });
		car->m_aWheelPosition[wheel] -= (before.oldZ - colModel->lines[wheel].p1.z)*0.3f;
	}
}

void
SetSuspensionLength(CAutomobile *car, int wheel, const WheelLengths &lengths)
{
	car->m_aSuspensionSpringLength[wheel] = lengths.springLength;
	car->m_aSuspensionLineLength[wheel] = lengths.lineLength;
}

void
PlaceWheelLine(CColLine &line, CVector &pos, const PlaceOfWheelLine &place)
{
	pos.z += place.upperLimit;
	line.p0 = pos;
	pos.z -= place.lineLength;
	line.p1 = pos;
}

void
SetNormalHeight(CAutomobile *car, CColModel *colModel, CVehicleModelInfo *mi, const SuspensionLengths &lengths)
{
	int i;
	float wheelPositions[4];
	CVector pos;

	for(i = 0; i < 4; i++){
		wheelPositions[i] = GetWheelHeight(car, colModel, i);
		mi->GetWheelPosn(i, pos);
		PlaceWheelLine(colModel->lines[i], pos, { lengths.upperLimit, lengths.lineLength });
		SetSuspensionLength(car, i, { lengths.springLength, lengths.lineLength });

		KeepWheelAtHeight(car, colModel, { i, wheelPositions[i] });
	}
}

void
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
	KeepLargestMove({ line.p1.z, pos.z }, maxDelta);
	line.p1 = pos;
}

void
RaiseWithStick(CAutomobile *car, const StickRange &range, float &maxDelta)
{
	int i;
	float wheelPositions[4];

	// Set suspension
	CVector pos;
	for(i = 0; i < 4; i++){
		LimitSuspensionChange({ range.suspChange, i });

		float oldZ = range.colModel->lines[i].p1.z;
		float upperLimit = range.suspChange[i]*(range.extendedUpperLimit-range.normalUpperLimit) + range.normalUpperLimit;
		float springLength = range.suspChange[i]*(range.extendedSpringLength-range.normalSpringLength) + range.normalSpringLength;
		float lineLength = springLength + range.wheelRadius;

		wheelPositions[i] = GetWheelHeight(car, range.colModel, i);
		range.mi->GetWheelPosn(i, pos);
		MoveWheelLine(range.colModel->lines[i], pos, { upperLimit, lineLength }, maxDelta);
		SetSuspensionLength(car, i, { springLength, lineLength });

		HoldWheelOnGround(car, range.colModel, i, { wheelPositions[i], oldZ });
	}
}

void
LowerWithStick(CAutomobile *car, const StickRange &range, float &maxDelta)
{
	int i;
	float wheelPositions[4];

	// Set suspension
	CVector pos;
	for(i = 0; i < 4; i++){
		LimitSuspensionChange({ range.suspChange, i });

		float upperLimit = range.suspChange[i]*(range.normalUpperLimit-range.extendedUpperLimit) + range.extendedUpperLimit;
		float springLength = range.suspChange[i]*(range.normalSpringLength-range.extendedSpringLength) + range.extendedSpringLength;
		float lineLength = springLength + range.wheelRadius;

		wheelPositions[i] = GetWheelHeight(car, range.colModel, i);
		range.mi->GetWheelPosn(i, pos);
		MoveWheelLine(range.colModel->lines[i], pos, { upperLimit, lineLength }, maxDelta);
		SetSuspensionLength(car, i, { springLength, lineLength });

		KeepWheelAtHeight(car, range.colModel, { i, wheelPositions[i] });
	}
}
