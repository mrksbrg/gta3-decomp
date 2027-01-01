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
AddPiece(const CVector &vecPos, const CVector &vecDir, const RwRGBA &color, int32 currentFrame)
{
	float fSize = CGeneral::GetRandomNumberInRange(0.02f, 0.20f);
	int32 nRotationSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
	CParticle::AddParticle(PARTICLE_CAR_DEBRIS, vecPos, vecDir, nil, fSize, color, nRotationSpeed, 0, currentFrame, 0);
}

static CVector
FindDirectionOfPiece(float fDirectionZ)
{
	float fRandomZ = CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
	float fRandomY = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
	float fRandomX = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
	return CVector(fRandomX, fRandomY, fRandomZ + fDirectionZ);
}

struct PlaceOfDamage
{
	const CVector *vecPos;
	float fDirectionZ;
};

static void
ThrowCardboardPieces(const PlaceOfDamage &place, int8 &nFrameGen)
{
	const RwRGBA color = { 96, 48, 0, 255 };
	for (int32 i = 0; i < 25; i++) {
		CVector vecDir = FindDirectionOfPiece(place.fDirectionZ);
		++nFrameGen;
		int32 currentFrame = nFrameGen & 3;
		float fRandom = CGeneral::GetRandomNumberInRange(0.01f, 1.0f);
		RwRGBA randomColor = { uint8(color.red * fRandom), uint8(color.green * fRandom) , color.blue, color.alpha };
		AddPiece(*place.vecPos, vecDir, randomColor, currentFrame);
	}
}

static void
ThrowWoodenPieces(const PlaceOfDamage &place, int8 &nFrameGen)
{
	const RwRGBA color = { 128, 128, 128, 255 };
	for (int32 i = 0; i < 45; i++) {
		float fRandomY = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		float fRandomZ = CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		float fRandomX = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
		CVector vecDir(fRandomX, fRandomY, fRandomZ + place.fDirectionZ);
		++nFrameGen;
		int32 currentFrame = nFrameGen & 3;
		float fRandom = CGeneral::GetRandomNumberInRange(0.5f, 1.0f);
		RwRGBA randomColor = { uint8(color.red * fRandom), uint8(color.green * fRandom), uint8(color.blue * fRandom), color.alpha };
		AddPiece(*place.vecPos, vecDir, randomColor, currentFrame);
	}
}

static void
ThrowStripedPiece(const CVector &vecPos, const CVector &vecDir, int8 &nFrameGen)
{
	const RwRGBA color1 = { 200, 0, 0, 255 };
	const RwRGBA color2 = { 200, 200, 200, 255 };
	++nFrameGen;
	int32 currentFrame = nFrameGen & 3;
	RwRGBA color = color2;
	if (nFrameGen & 1)
		color = color1;
	AddPiece(vecPos, vecDir, color, currentFrame);
}

static void
ThrowConePieces(const PlaceOfDamage &place, int8 &nFrameGen)
{
	for (int32 i = 0; i < 10; i++) {
		CVector vecDir = FindDirectionOfPiece(place.fDirectionZ);
		ThrowStripedPiece(*place.vecPos, vecDir, nFrameGen);
	}
}

static CVector
FindDirectionOfBarpost(float fDirectionZ)
{
	float fRandomY = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
	float fRandomX = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
	float fRandomZ = CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
	return CVector(fRandomX, fRandomY, fRandomZ + fDirectionZ);
}

static void
ThrowBarpostPieces(const PlaceOfDamage &place, int8 &nFrameGen)
{
	for (int32 i = 0; i < 32; i++) {
		CVector vecDir = FindDirectionOfBarpost(place.fDirectionZ);
		ThrowStripedPiece(*place.vecPos, vecDir, nFrameGen);
	}
}

static bool
IsHitHardEnough(CObject *object, float amount, bool bBodyCastDamageEffect)
{
	return (amount * object->m_fCollisionDamageMultiplier > 150.0f || bBodyCastDamageEffect) && object->m_nCollisionDamageEffect;
}

static bool
CannotBeDamaged(CObject *object)
{
	return !object->m_nCollisionDamageEffect || !object->bUsesCollision;
}

static void
HideAtRest(CObject *object)
{
	HideAndFreeze(object);
	object->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	object->SetTurnSpeed(0.0f, 0.0f, 0.0f);
}

static void
SmashIntoPieces(CObject *object, const CVector &vecPos, float fDirectionZ, int8 &nFrameGen)
{
	switch (object->m_nCollisionDamageEffect)
	{
	case DAMAGE_EFFECT_SMASH_CARDBOARD_COMPLETELY: {
		HideAtRest(object);
		ThrowCardboardPieces({ &vecPos, fDirectionZ }, nFrameGen);
		PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_2, vecPos);
		break;
	}
	case DAMAGE_EFFECT_SMASH_WOODENBOX_COMPLETELY: {
		HideAtRest(object);
		ThrowWoodenPieces({ &vecPos, fDirectionZ }, nFrameGen);
		PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_1, vecPos);
		break;
	}
	case DAMAGE_EFFECT_SMASH_TRAFFICCONE_COMPLETELY: {
		HideAtRest(object);
		ThrowConePieces({ &vecPos, fDirectionZ }, nFrameGen);
		PlayOneShotScriptObject(SCRIPT_SOUND_TIRE_COLLISION, vecPos);
		break;
	}
	case DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY: {
		HideAtRest(object);
		ThrowBarpostPieces({ &vecPos, fDirectionZ }, nFrameGen);
		PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, vecPos);
		break;
	}
	}
}

static void
SmashIfDamagedAlready(CObject *object)
{
	if (!object->bRenderDamaged) {
		object->bRenderDamaged = true;
	}
	else {
		HideAtRest(object);
	}
}

void 
CObject::ObjectDamage(float amount) 
{
	if (CannotBeDamaged(this))
		return;
	static int8 nFrameGen = 0;
	bool bBodyCastDamageEffect = false;
	HurtBodyInPlaster(this, amount, bBodyCastDamageEffect);
	if (!IsHitHardEnough(this, amount, bBodyCastDamageEffect))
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
		HideAtRest(this);
		break;
	case DAMAGE_EFFECT_CHANGE_THEN_SMASH:
		SmashIfDamagedAlready(this);
		break;
	default:
		SmashIntoPieces(this, vecPos, fDirectionZ, nFrameGen);
		break;
	}
}
