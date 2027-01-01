#include "common.h"
#include "harness.h"
#include "main.h"
#include "Coronas.h"
#include "Darkel.h"
#include "Garages.h"
#include "General.h"
#include "Pickups.h"
#include "PointLights.h"
#include "Pools.h"
#include "Script.h"
#include "Shadows.h"
#include "Sprite.h"
#include "World.h"

extern uint16 CostOfWeapon[20];

uint8 aWeaponReds[] = { 255, 0, 128, 255, 255, 0, 255, 0, 128, 128, 255, 255, 128, 0, 255, 0 };
uint8 aWeaponGreens[] = { 0, 255, 128, 255, 0, 255, 128, 255, 0, 255, 255, 0, 255, 0, 255, 0 };
uint8 aWeaponBlues[] = { 0, 0, 255, 0, 255, 255, 0, 128, 255, 0, 255, 0, 128, 255, 0, 0 };
float aWeaponScale[] = { 1.0f, 2.0f, 1.5f, 1.0f, 1.0f, 1.5f, 1.0f, 2.0f, 1.0f, 2.0f, 2.5f, 1.0f, 1.0f, 1.0f, 1.0f };

// The glow pulse phase is taken from the entity's address. Under 64-bit ASLR that
// changes between runs, so harness mode uses the object pool slot instead.
#ifdef REPLAY_HARNESS
static uintptr
PickupPhase(CEntity *entity)
{
	if (CHarness::IsActive() && entity->IsObject())
		return (uintptr)CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject*)entity) * 0x1A0;
	return (uintptr)entity;
}
#define PICKUP_PHASE(e) PickupPhase(e)
#else
#define PICKUP_PHASE(e) ((uintptr)(e))
#endif

static bool
HasMessageOrBonus(CObject *object)
{
	return object->bPickupObjWithMessage || object->bOutOfStock || object->m_nBonusValue;
}

static bool
IsHealthOrBonus(CEntity *entity)
{
	return entity->GetModelIndex() == MI_PICKUP_HEALTH || entity->GetModelIndex() == MI_PICKUP_BONUS;
}

static int16
GetPickupColour(CEntity *entity)
{
	int16 colorId;

	if (entity->GetModelIndex() == MI_PICKUP_ADRENALINE || entity->GetModelIndex() == MI_PICKUP_CAMERA)
		colorId = 11;
	else if (entity->GetModelIndex() == MI_PICKUP_BODYARMOUR || entity->GetModelIndex() == MI_PICKUP_BRIBE)
		colorId = 12;
	else if (entity->GetModelIndex() == MI_PICKUP_INFO || entity->GetModelIndex() == MI_PICKUP_KILLFRENZY)
		colorId = 13;
	else if (IsHealthOrBonus(entity))
		colorId = 14;
	else
		colorId = CPickups::FindColourIndexForWeaponMI(entity->GetModelIndex());
	return colorId;
}

void
CPickups::AddPickupMessage(CObject *object, const CVector &pos, int16 colorId)
{
	float dist = Distance2D(pos, TheCamera.GetPosition());
	const float MAXDIST = 12.0f;

	if (dist < MAXDIST && NumMessages < NUMPICKUPMESSAGES) {
		RwV3d vecOut;
		float fDistX, fDistY;
		if (CSprite::CalcScreenCoors(object->GetPosition() + CVector(0.0f, 0.0f, 0.7f), &vecOut, { &fDistX, &fDistY }, true)) {
			aMessages[NumMessages].m_pos.x = vecOut.x;
			aMessages[NumMessages].m_pos.y = vecOut.y;
			aMessages[NumMessages].m_dist.x = fDistX;
			aMessages[NumMessages].m_dist.y = fDistY;
			aMessages[NumMessages].m_weaponType = WeaponForModel(object->GetModelIndex());
			aMessages[NumMessages].m_color.red = aWeaponReds[colorId];
			aMessages[NumMessages].m_color.green = aWeaponGreens[colorId];
			aMessages[NumMessages].m_color.blue = aWeaponBlues[colorId];
			aMessages[NumMessages].m_color.alpha = (1.0f - dist / MAXDIST) * 128.0f;
			aMessages[NumMessages].m_bOutOfStock = object->bOutOfStock;
			aMessages[NumMessages].m_quantity = object->m_nBonusValue;
			NumMessages++;
		}
	}
}

static void
SpinPickup(CEntity *entity, int16 colorId)
{
	float angle = (float)(CTimer::GetTimeInMilliseconds() & 0x7FF) * DEGTORAD(360.0f / 0x800);
	float c = Cos(angle) * aWeaponScale[colorId];
	float s = Sin(angle) * aWeaponScale[colorId];

	// we know from SA they were setting each field manually like this
	entity->GetMatrix().rx = c;
	entity->GetMatrix().ry = s;
	entity->GetMatrix().rz = 0.0f;
	entity->GetMatrix().fx = -s;
	entity->GetMatrix().fy = c;
	entity->GetMatrix().fz = 0.0f;
	entity->GetMatrix().ux = 0.0f;
	entity->GetMatrix().uy = 0.0f;
	entity->GetMatrix().uz = aWeaponScale[colorId];
}

void
CPickups::DoPickUpEffects(CEntity *entity)
{
	if (entity->GetModelIndex() == MI_PICKUP_KILLFRENZY)
		entity->bDoNotRender = CTheScripts::IsPlayerOnAMission() || CDarkel::FrenzyOnGoing() || !CGame::nastyGame;

	if (!entity->bDoNotRender) {
		float modifiedSin = 0.3f * (Sin((float)((CTimer::GetTimeInMilliseconds() + PICKUP_PHASE(entity)) & 0x7FF) * DEGTORAD(360.0f / 0x800)) + 1.0f);


		int16 colorId = GetPickupColour(entity);

		assert(colorId >= 0);

		const CVector &pos = entity->GetPosition();

		float colorModifier = ((CGeneral::GetRandomNumber() & 0x1F) * 0.015f + 1.0f) * modifiedSin * 0.15f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0,
		                            aWeaponReds[colorId] * colorModifier, aWeaponGreens[colorId] * colorModifier, aWeaponBlues[colorId] * colorModifier, 4.0f,
		                            1.0f, 40.0f, false, 0.0f);

		float radius = (CGeneral::GetRandomNumber() & 0xF) * 0.1f + 3.0f;
		CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), radius, aWeaponReds[colorId] * modifiedSin / 256.0f, aWeaponGreens[colorId] * modifiedSin / 256.0f, aWeaponBlues[colorId] * modifiedSin / 256.0f, CPointLights::FOG_NONE, true);
		float size = (CGeneral::GetRandomNumber() & 0xF) * 0.0005f + 0.6f;
		CCoronas::RegisterCorona( (uintptr)entity,
			aWeaponReds[colorId] * modifiedSin / 2.0f, aWeaponGreens[colorId] * modifiedSin / 2.0f, aWeaponBlues[colorId] * modifiedSin / 2.0f,
			255,
			pos,
			size, 65.0f, CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);

		CObject *object = (CObject*)entity;
		if (HasMessageOrBonus(object)) {
			AddPickupMessage(object, pos, colorId);
		}

		SpinPickup(entity, colorId);
	}
}

void
CPickups::DoMineEffects(CEntity *entity)
{
	const CVector &pos = entity->GetPosition();
	float dist = Distance(pos, TheCamera.GetPosition());
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		float s = Sin((float)((CTimer::GetTimeInMilliseconds() + PICKUP_PHASE(entity)) & 0x1FF) * DEGTORAD(360.0f / 0x200));

		int32 red = (MAXDIST - dist) * (0.5f * s + 0.5f) / MAXDIST * 64.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, red, 0, 0, 4.0f, 1.0f, 40.0f,
		                            false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, red, 0, 0, 255, pos, 0.6f, 60.0f, CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	entity->GetMatrix().SetRotateZOnly((float)(CTimer::GetTimeInMilliseconds() & 0x3FF) * DEGTORAD(360.0f / 0x400));
}

void
CPickups::DoMoneyEffects(CEntity *entity)
{
	const CVector &pos = entity->GetPosition();
	float dist = Distance(pos, TheCamera.GetPosition());
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		float s = Sin((float)((CTimer::GetTimeInMilliseconds() + PICKUP_PHASE(entity)) & 0x3FF) * DEGTORAD(360.0f / 0x400));

		int32 green = (MAXDIST - dist) * (0.2f * s + 0.3f) / MAXDIST * 64.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, 0, green, 0, 4.0f, 1.0f,
		                            40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, 0, green, 0, 255, pos, 0.4f, 40.0f, CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	entity->GetMatrix().SetRotateZOnly((float)(CTimer::GetTimeInMilliseconds() & 0x7FF) * DEGTORAD(360.0f / 0x800));
}

void
CPickups::DoCollectableEffects(CEntity *entity)
{
	const CVector &pos = entity->GetPosition();
	float dist = Distance(pos, TheCamera.GetPosition());
	const float MAXDIST = 14.0f;

	if (dist < MAXDIST) {
		float s = Sin((float)((CTimer::GetTimeInMilliseconds() + PICKUP_PHASE(entity)) & 0x7FF) * DEGTORAD(360.0f / 0x800));

		int32 color = (MAXDIST - dist) * (0.5f * s + 0.5f) / MAXDIST * 255.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, color, color, color, 4.0f,
		                            1.0f, 40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, color, color, color, 255, pos, 0.6f, 40.0f, CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	entity->GetMatrix().SetRotateZOnly((float)(CTimer::GetTimeInMilliseconds() & 0xFFF) * DEGTORAD(360.0f / 0x1000));
}
