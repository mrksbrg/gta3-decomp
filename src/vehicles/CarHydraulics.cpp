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
#include "CarSuspension.h"

struct tHydraulicsStart
{
	CVehicleModelInfo *mi;
	CColModel *normalColModel;
	float normalUpperLimit;
	float normalSpringLength;
	float extendedLowerLimit;
	float wheelRadius;
};

static void
FitHydraulics(CAutomobile *car, CColModel *specialColModel, const tHydraulicsStart &set)
{
	int i;
	float wheelPositions[4];
	// Setup suspension
	float normalLineLength = set.normalSpringLength + set.wheelRadius;
	CVector pos;
	for(i = 0; i < 4; i++){
		wheelPositions[i] = GetWheelHeight(car, set.normalColModel, i);
		set.mi->GetWheelPosn(i, pos);
		PlaceWheelLine(specialColModel->lines[i], pos, { set.normalUpperLimit, normalLineLength });
		SetSuspensionLength(car, i, { set.normalSpringLength, normalLineLength });

		KeepWheelAtHeight(car, specialColModel, { i, wheelPositions[i] });
	}
	DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);

	// Adjust col model
	set.mi->GetWheelPosn(0, pos);
	float minz = pos.z + set.extendedLowerLimit - set.wheelRadius;
	GrowForLowWheels(specialColModel, minz);
}

struct tExtendedHeight
{
	CColModel *specialColModel;
	CVehicleModelInfo *mi;
	float extendedUpperLimit;
	float extendedSpringLength;
	float extendedLineLength;
};

static void
SetExtendedHeight(CAutomobile *car, const tExtendedHeight &set, bool &setPrevRatio)
{
	int i;
	float wheelPositions[4];
	CVector pos;
	for(i = 0; i < 4; i++){
		wheelPositions[i] = GetWheelHeight(car, set.specialColModel, i);
		set.mi->GetWheelPosn(i, pos);
		PlaceWheelLine(set.specialColModel->lines[i], pos, { set.extendedUpperLimit, set.extendedLineLength });
		SetSuspensionLength(car, i, { set.extendedSpringLength, set.extendedLineLength });

		KeepWheelAtHeight(car, set.specialColModel, { i, wheelPositions[i] });

		setPrevRatio = true;
		car->m_aWheelPosition[i] -= 0.05f;
	}
}

static void
StopHydraulics(CAutomobile *car, CPlayerInfo *playerInfo, CColModel *normalColModel, CColModel *specialColModel)
{
	if(!car->bUsingSpecialColModel)
		return;
	TakeNormalColModel(car, playerInfo, normalColModel, specialColModel);
}

// Where a wheel was before its line moved
// Where the line of a wheel starts, and how long it is
// How far the wheels go, normally and raised
struct HydraulicLimits
{
	CColModel *specialColModel;
	CVehicleModelInfo *mi;
	float normalUpperLimit;
	float normalLowerLimit;
	float normalSpringLength;
	float extendedUpperLimit;
	float extendedLowerLimit;
	float extendedSpringLength;
	float wheelRadius;
};

static void
ChangeHeightWithHorn(CAutomobile *car, HydraulicLimits limits, bool &setPrevRatio)
{
	// Switch between normal and extended

	SwitchHeight(car);

	if(car->m_hydraulicState < 100){
		if(car->m_hydraulicState == 0){
			LowerSuspensionLimits(limits.normalUpperLimit, limits.normalLowerLimit);
			limits.normalSpringLength = limits.normalUpperLimit - limits.normalLowerLimit;
		}

		// Reset suspension to normal
		float normalLineLength = limits.normalSpringLength + limits.wheelRadius;
		SetNormalHeight(car, limits.specialColModel, limits.mi, { limits.normalUpperLimit, limits.normalSpringLength, normalLineLength });
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
	}else{
		// Reset suspension to extended
		float extendedLineLength = limits.extendedSpringLength + limits.wheelRadius;
		SetExtendedHeight(car, { limits.specialColModel, limits.mi, limits.extendedUpperLimit, limits.extendedSpringLength, extendedLineLength }, setPrevRatio);
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
	}
}

static void
MoveWheelsWithStick(CAutomobile *car, HydraulicLimits limits, bool &setPrevRatio)
{
	float suspChange[4];
	float maxDelta = 0.0f;
	ReadSuspensionStick(suspChange);

	if(car->m_hydraulicState < 100){
		// Lowered, move wheels up

		if(car->m_hydraulicState == 0){
			LowerSuspensionLimits(limits.normalUpperLimit, limits.normalLowerLimit);
			limits.normalSpringLength = limits.normalUpperLimit - limits.normalLowerLimit;
		}

		RaiseWithStick(car, { limits.specialColModel, limits.mi, suspChange, limits.normalUpperLimit, limits.normalSpringLength, limits.extendedUpperLimit, limits.extendedSpringLength, limits.wheelRadius }, maxDelta);
	}else{
		RiseFurther(car);

		if(car->m_fVelocityChangeForAudio < 0.1f){
			LowerSuspensionLimits(limits.normalUpperLimit, limits.normalLowerLimit);
			limits.normalSpringLength = limits.normalUpperLimit - limits.normalLowerLimit;
		}

		LowerWithStick(car, { limits.specialColModel, limits.mi, suspChange, limits.normalUpperLimit, limits.normalSpringLength, limits.extendedUpperLimit, limits.extendedSpringLength, limits.wheelRadius }, maxDelta);
	}

	float limitDiff = limits.extendedLowerLimit - limits.normalLowerLimit;
	CreakWhenMoved(car, { maxDelta, limitDiff }, setPrevRatio);
}

void
CAutomobile::HydraulicControl(void)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());
	CColModel *normalColModel = mi->GetColModel();
	float wheelRadius = 0.5f*mi->m_wheelScale;
	CPlayerInfo *playerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	CColModel *specialColModel = &playerInfo->m_ColModel;

	if(GetStatus() != STATUS_PLAYER){
		// reset hydraulics for non-player cars

		StopHydraulics(this, playerInfo, normalColModel, specialColModel);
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


		FitHydraulics(this, specialColModel, { mi, normalColModel, normalUpperLimit, normalSpringLength, extendedLowerLimit, wheelRadius });
		return;
	}

	if(playerInfo->m_WBState != WBSTATE_PLAYING)
		return;

	bool setPrevRatio = false;
	ReactToBumps(this, setPrevRatio);

	if(CPad::GetPad(0)->HornJustDown()){
		ChangeHeightWithHorn(this, { specialColModel, mi, normalUpperLimit, normalLowerLimit, normalSpringLength, extendedUpperLimit, extendedLowerLimit, extendedSpringLength, wheelRadius }, setPrevRatio);
	}else{
		MoveWheelsWithStick(this, { specialColModel, mi, normalUpperLimit, normalLowerLimit, normalSpringLength, extendedUpperLimit, extendedLowerLimit, extendedSpringLength, wheelRadius }, setPrevRatio);
	}

	if(setPrevRatio)
		KeepSpringRatios(this);
}
