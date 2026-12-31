#pragma once

struct SuspensionLengths {
	float upperLimit;
	float springLength;
	float lineLength;
};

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

struct SuspensionMove
{
	float maxDelta;
	float limitDiff;
};

struct WheelLengths
{
	float springLength;
	float lineLength;
};

struct PlaceOfWheelLine
{
	float upperLimit;
	float lineLength;
};

struct WheelAtHeight
{
	int wheel;
	float height;
};

void CreakWhenMoved(CAutomobile *car, const SuspensionMove &move, bool &setPrevRatio);
float GetWheelHeight(CAutomobile *car, CColModel *colModel, int wheel);
void GrowForLowWheels(CColModel *colModel, float minz);
void KeepSpringRatios(CAutomobile *car);
void KeepWheelAtHeight(CAutomobile *car, CColModel *colModel, const WheelAtHeight &kept);
void LowerSuspensionLimits(float &upperLimit, float &lowerLimit);
void LowerWithStick(CAutomobile *car, const StickRange &range, float &maxDelta);
void PlaceWheelLine(CColLine &line, CVector &pos, const PlaceOfWheelLine &place);
void RaiseWithStick(CAutomobile *car, const StickRange &range, float &maxDelta);
void ReactToBumps(CAutomobile *car, bool &setPrevRatio);
void ReadSuspensionStick(float *suspChange);
void RiseFurther(CAutomobile *car);
void SetNormalHeight(CAutomobile *car, CColModel *colModel, CVehicleModelInfo *mi, const SuspensionLengths &lengths);
void SetSuspensionLength(CAutomobile *car, int wheel, const WheelLengths &lengths);
void StartRaisedOrLowered(CAutomobile *car, float &normalUpperLimit, float &normalSpringLength, float normalLowerLimit);
void SwitchHeight(CAutomobile *car);
void TakeNormalColModel(CAutomobile *car, CPlayerInfo *playerInfo, CColModel *normalColModel, CColModel *specialColModel);
void TakeSpecialColModel(CAutomobile *car, CPlayerInfo *playerInfo, CColModel *normalColModel);
