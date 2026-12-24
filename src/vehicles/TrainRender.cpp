#include "common.h"
#include "main.h"
#include "Timer.h"
#include "ModelIndices.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "Pad.h"
#include "Camera.h"
#include "Coronas.h"
#include "World.h"
#include "Ped.h"
#include "DMAudio.h"
#include "HandlingMgr.h"
#include "Train.h"
#include "AudioScriptObject.h"

static void
NormaliseLookVector(CVector &lookVector, float camDist)
{
	if(camDist != 0.0f)
		lookVector *= 1.0f/camDist;
	else
		lookVector = CVector(1.0f, 0.0f, 0.0f);
}

static void
ShowHeadlights(CTrain *train, CVehicleModelInfo *mi, float behindness, float camDist)
{
	// In front of train
	CVector lightPos = mi->m_positions[TRAIN_POS_LIGHT_FRONT];
	CVector lightR = train->GetMatrix() * lightPos;
	CVector lightL = lightR;
	lightL -= train->GetRight()*2.0f*lightPos.x;

	float intensity = -0.4f*behindness + 0.2f;
	float size = 1.0f - behindness;

	if(behindness < -0.9f && camDist < 35.0f){
		// directly in front
		CCoronas::RegisterCorona((uintptr)train + 10, 255*intensity, 255*intensity, 255*intensity, 255,
			lightL, size, 80.0f,
			CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
		CCoronas::RegisterCorona((uintptr)train + 11, 255*intensity, 255*intensity, 255*intensity, 255,
			lightR, size, 80.0f,
			CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	}else{
		CCoronas::RegisterCorona((uintptr)train + 10, 255*intensity, 255*intensity, 255*intensity, 255,
			lightL, size, 80.0f,
			CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
		CCoronas::RegisterCorona((uintptr)train + 11, 255*intensity, 255*intensity, 255*intensity, 255,
			lightR, size, 80.0f,
			CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
			CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	}
}

static void
ShowTailLights(CTrain *train, CVehicleModelInfo *mi)
{
	CVector lightPos = mi->m_positions[TRAIN_POS_LIGHT_REAR];
	CVector lightR = train->GetMatrix() * lightPos;
	CVector lightL = lightR;
	lightL -= train->GetRight()*2.0f*lightPos.x;

	CCoronas::RegisterCorona((uintptr)train + 12, 255, 0, 0, 255,
		lightL, 1.0f, 80.0f,
		CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
		CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	CCoronas::RegisterCorona((uintptr)train + 13, 255, 0, 0, 255,
		lightR, 1.0f, 80.0f,
		CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
		CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
}

void
CTrain::PreRender(void)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());

	if(m_bIsFirstWagon){
		CVector lookVector = GetPosition() - TheCamera.GetPosition();
		float camDist = lookVector.Magnitude();
		NormaliseLookVector(lookVector, camDist);
		float behindness = DotProduct(lookVector, GetForward());

		if(behindness < 0.0f){
			ShowHeadlights(this, mi, behindness, camDist);
		}
	}

	if(m_bIsLastWagon){
		ShowTailLights(this, mi);
	}
}

void
CTrain::Render(void)
{
	CEntity::Render();
}
