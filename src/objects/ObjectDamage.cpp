#include "common.h"
#include "main.h"
#include "Lights.h"
#include "Pools.h"
#include "Radar.h"
#include "Object.h"
#include "DummyObject.h"
#include "Particle.h"
#include "General.h"
#include "ObjectData.h"
#include "World.h"
#include "Floater.h"
#include "soundlist.h"

static void
HideAndFreeze(CObject *object)
{
	object->bIsVisible = false;
	object->bUsesCollision = false;
	object->SetIsStatic(true);
	object->bExplosionProof = true;
}

static void
HurtBodyInPlaster(CObject *object, float &amount, bool &bBodyCastDamageEffect)
{
	if (object->GetModelIndex() == MI_BODYCAST) {
		if (amount > 50.0f)
			CObject::nBodyCastHealth = (int16)(CObject::nBodyCastHealth - 0.5f * amount);
		if (CObject::nBodyCastHealth < 0)
			CObject::nBodyCastHealth = 0;
		if (CObject::nBodyCastHealth < 200)
			bBodyCastDamageEffect = true;
		amount = 0.0f;
	}
}

static void
ThrowCardboardPieces(const CVector &vecPos, float fDirectionZ, int8 &nFrameGen)
{
	const RwRGBA color = { 96, 48, 0, 255 };
	for (int32 i = 0; i < 25; i++) {
		float fRandomZ = CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		float fRandomY = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		float fRandomX = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		CVector vecDir(fRandomX, fRandomY, fRandomZ + fDirectionZ);
		++nFrameGen;
		int32 currentFrame = nFrameGen & 3;
		float fRandom = CGeneral::GetRandomNumberInRange(0.01f, 1.0f);
		RwRGBA randomColor = { uint8(color.red * fRandom), uint8(color.green * fRandom) , color.blue, color.alpha };
		float fSize = CGeneral::GetRandomNumberInRange(0.02f, 0.20f);
		int32 nRotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, vecPos, vecDir, nil, fSize, randomColor, nRotationSpeed, 0, currentFrame, 0);
	}
}

static void
ThrowWoodenPieces(const CVector &vecPos, float fDirectionZ, int8 &nFrameGen)
{
	const RwRGBA color = { 128, 128, 128, 255 };
	for (int32 i = 0; i < 45; i++) {
		float fRandomY = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		float fRandomZ = CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		float fRandomX = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		CVector vecDir(fRandomX, fRandomY, fRandomZ + fDirectionZ);
		++nFrameGen;
		int32 currentFrame = nFrameGen & 3;
		float fRandom = CGeneral::GetRandomNumberInRange(0.5f, 1.0f);
		RwRGBA randomColor = { uint8(color.red * fRandom), uint8(color.green * fRandom), uint8(color.blue * fRandom), color.alpha };
		float fSize = CGeneral::GetRandomNumberInRange(0.02f, 0.20f);
		int32 nRotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, vecPos, vecDir, nil, fSize, randomColor, nRotationSpeed, 0, currentFrame, 0);
	}
}

static void
ThrowConePieces(const CVector &vecPos, float fDirectionZ, int8 &nFrameGen)
{
	const RwRGBA color1 = { 200, 0, 0, 255 };
	const RwRGBA color2 = { 200, 200, 200, 255 };
	for (int32 i = 0; i < 10; i++) {
		float fRandomZ = CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		float fRandomY = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		float fRandomX = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		CVector vecDir(fRandomX, fRandomY, fRandomZ + fDirectionZ);
		++nFrameGen;
		int32 currentFrame = nFrameGen & 3;
		RwRGBA color = color2;
		if (nFrameGen & 1)
			color = color1;
		float fSize = CGeneral::GetRandomNumberInRange(0.02f, 0.20f);
		int32 nRotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, vecPos, vecDir, nil, fSize, color, nRotationSpeed, 0, currentFrame, 0);
	}
}

static void
ThrowBarpostPieces(const CVector &vecPos, float fDirectionZ, int8 &nFrameGen)
{
	const RwRGBA color1 = { 200, 0, 0, 255 };
	const RwRGBA color2 = { 200, 200, 200, 255 };
	for (int32 i = 0; i < 32; i++) {
		float fRandomY = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		float fRandomX = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		float fRandomZ = CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		CVector vecDir(fRandomX, fRandomY, fRandomZ + fDirectionZ);
		++nFrameGen;
		int32 currentFrame = nFrameGen & 3;
		RwRGBA color = color2;
		if (nFrameGen & 1)
			color = color1;
		float fSize = CGeneral::GetRandomNumberInRange(0.02f, 0.20f);
		int32 nRotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		CParticle::AddParticle(PARTICLE_CAR_DEBRIS, vecPos, vecDir, nil, fSize, color, nRotationSpeed, 0, currentFrame, 0);
	}
}

void 
CObject::ObjectDamage(float amount) 
{
	if (!m_nCollisionDamageEffect || !bUsesCollision)
		return;
	static int8 nFrameGen = 0;
	bool bBodyCastDamageEffect = false;
	HurtBodyInPlaster(this, amount, bBodyCastDamageEffect);
	if (!((amount * m_fCollisionDamageMultiplier > 150.0f || bBodyCastDamageEffect) && m_nCollisionDamageEffect))
		return;

	const CVector& vecPos = GetMatrix().GetPosition();
	const float fDirectionZ = 0.0002f * amount;
	switch (m_nCollisionDamageEffect)
	{
	case DAMAGE_EFFECT_CHANGE_MODEL: 
		bRenderDamaged = true;
		break;
	case DAMAGE_EFFECT_SPLIT_MODEL:
		break;
	case DAMAGE_EFFECT_SMASH_COMPLETELY:
		HideAndFreeze(this);
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
		SetTurnSpeed(0.0f, 0.0f, 0.0f);
		break;
	case DAMAGE_EFFECT_CHANGE_THEN_SMASH:
		if (!bRenderDamaged) {
			bRenderDamaged = true;
		}
		else {
			HideAndFreeze(this);
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
			SetTurnSpeed(0.0f, 0.0f, 0.0f);
		}
		break;
	case DAMAGE_EFFECT_SMASH_CARDBOARD_COMPLETELY: {
		HideAndFreeze(this);
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
		SetTurnSpeed(0.0f, 0.0f, 0.0f);
		ThrowCardboardPieces(vecPos, fDirectionZ, nFrameGen);
		PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_2, vecPos);
		break;
	}
	case DAMAGE_EFFECT_SMASH_WOODENBOX_COMPLETELY: {
		HideAndFreeze(this);
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
		SetTurnSpeed(0.0f, 0.0f, 0.0f);
		ThrowWoodenPieces(vecPos, fDirectionZ, nFrameGen);
		PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_1, vecPos);
		break;
	}
	case DAMAGE_EFFECT_SMASH_TRAFFICCONE_COMPLETELY: {
		HideAndFreeze(this);
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
		SetTurnSpeed(0.0f, 0.0f, 0.0f);
		ThrowConePieces(vecPos, fDirectionZ, nFrameGen);
		PlayOneShotScriptObject(SCRIPT_SOUND_TIRE_COLLISION, vecPos);
		break;
	}
	case DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY: {
		HideAndFreeze(this);
		SetMoveSpeed(0.0f, 0.0f, 0.0f);
		SetTurnSpeed(0.0f, 0.0f, 0.0f);
		ThrowBarpostPieces(vecPos, fDirectionZ, nFrameGen);
		PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, vecPos);
		break;
	}
	}
}
