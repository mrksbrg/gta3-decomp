#include "common.h"
#include "Pickups.h"
#include "Pools.h"

struct tPickupMarks
{
	uint8 type;
	bool withMessage;
	bool outOfStock;
};

static const tPickupMarks aPickupMarks[] = {
	{ PICKUP_IN_SHOP, true, false },
	{ PICKUP_ON_STREET, false, false },
	{ PICKUP_ONCE, false, false },
	{ PICKUP_ONCE_TIMEOUT, false, false },
	{ PICKUP_COLLECTABLE1, false, false },
	{ PICKUP_MONEY, false, false },
	{ PICKUP_MINE_INACTIVE, false, false },
	{ PICKUP_MINE_ARMED, false, false },
	{ PICKUP_NAUTICAL_MINE_INACTIVE, false, false },
	{ PICKUP_NAUTICAL_MINE_ARMED, false, false },
	{ PICKUP_FLOATINGPACKAGE, false, false },
	{ PICKUP_ON_STREET_SLOW, false, false },
};

static void
MarkUsualPickup(uint8 type, CObject *object)
{
	for (const tPickupMarks &row : aPickupMarks)
		if (row.type == type) {
			object->bPickupObjWithMessage = row.withMessage;
			object->bOutOfStock = row.outOfStock;
			return;
		}
}

static void
MarkObjectForSale(uint8 type, CObject *object)
{
	switch (type)
	{
	case PICKUP_IN_SHOP_OUT_OF_STOCK:
		object->bPickupObjWithMessage = false;
		object->bOutOfStock = true;
		object->bRenderScorched = true;
		break;
	default:
		MarkUsualPickup(type, object);
		break;
	}
}

CObject *
CPickup::GiveUsAPickUpObject(int32 handle)
{
	CObject *object;

	if (handle >= 0) {
		CPools::MakeSureSlotInObjectPoolIsEmpty(handle);
		object = new (handle) CObject(m_eModelIndex, false);
	} else
		object = new CObject(m_eModelIndex, false);

	if (object == nil) return nil;
	object->ObjectCreatedBy = MISSION_OBJECT;
	object->SetPosition(m_vecPos);
	object->SetOrientation(0.0f, 0.0f, -HALFPI);
	object->GetMatrix().UpdateRW();
	object->UpdateRwFrame();

	object->bAffectedByGravity = false;
	object->bExplosionProof = true;
	object->bUsesCollision = false;
	object->bIsPickup = true;

	object->m_nBonusValue = m_eModelIndex == MI_PICKUP_BONUS ? m_nQuantity : 0;

	MarkObjectForSale(m_eType, object);
	return object;
}
