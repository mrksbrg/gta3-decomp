#include "common.h"

#include "Cranes.h"

#include "Camera.h"
#include "DMAudio.h"
#include "Garages.h"
#include "General.h"
#include "Entity.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Object.h"
#include "World.h"
#include "SaveBuf.h"

#define MAX_DISTANCE_TO_FIND_CRANE (10.0f)
#define CRANE_UPDATE_RADIUS (300.0f)
#define CRANE_MOVEMENT_PROCESSING_RADIUS (150.0f)
#define CRUSHER_Z (-0.951f)
#define MILITARY_Z (10.7862f)
#define DISTANCE_FROM_PLAYER_TO_REMOVE_VEHICLE (5.0f)
#define DISTANCE_FROM_HOOK_TO_VEHICLE_TO_COLLECT (0.5f)
#define CAR_REWARD_MILITARY_CRANE (1500)
#define CAR_MOVING_SPEED_THRESHOLD (0.01f)
#define CRANE_SLOWDOWN_MULTIPLIER (0.3f)

#define OSCILLATION_SPEED (0.002f)
#define CAR_ROTATION_SPEED (0.0035f)
#define CRANE_MOVEMENT_SPEED (0.001f)
#define HOOK_ANGLE_MOVEMENT_SPEED (0.004f)
#define HOOK_OFFSET_MOVEMENT_SPEED (0.1f)
#define HOOK_HEIGHT_MOVEMENT_SPEED (0.06f)

#define MESSAGE_SHOW_DURATION (4000)

#define MAX_DISTANCE (99999.9f)
#define MIN_VALID_POSITION (-10000.0f)
#define DEFAULT_OFFSET (20.0f)

#ifdef COMPATIBLE_SAVES
#define CRANES_SAVE_SIZE 0x400
#else
#define CRANES_SAVE_SIZE sizeof(aCranes)
#endif

uint32 TimerForCamInterpolation;

uint32 CCranes::CarsCollectedMilitaryCrane;
int32 CCranes::NumCranes;
CCrane CCranes::aCranes[NUM_CRANES];

static bool
IsCrane(CEntity *pEntity)
{
	return MODELID_CRANE_1 == pEntity->GetModelIndex() ||
		MODELID_CRANE_2 == pEntity->GetModelIndex() ||
		MODELID_CRANE_3 == pEntity->GetModelIndex();
}

static void
AddCranesOfSector(int i, int j)
{
	for (CPtrNode* pNode = CWorld::GetSector(i, j)->m_lists[ENTITYLIST_BUILDINGS].first; pNode; pNode = pNode->next) {
		CEntity* pEntity = (CEntity*)pNode->item;
		if (IsCrane(pEntity))
			CCranes::AddThisOneCrane(pEntity);
	}
}

static void
AddCranesOfMap()
{
	for (int i = 0; i < NUMSECTORS_X; i++) {
		for (int j = 0; j < NUMSECTORS_Y; j++) {
			AddCranesOfSector(i, j);
		}
	}
}

void CCranes::InitCranes(void)
{
	CarsCollectedMilitaryCrane = 0;
	NumCranes = 0;
	AddCranesOfMap();
	for (CPtrNode* pNode = CWorld::GetBigBuildingList(LEVEL_INDUSTRIAL).first; pNode; pNode = pNode->next) {
		CEntity* pEntity = (CEntity*)pNode->item;
		if (IsCrane(pEntity))
			AddThisOneCrane(pEntity);
	}
}

static bool
HasMagnet(CCrane *pCrane, CEntity *pEntity)
{
	return pCrane->m_bIsTop || pEntity->GetPosition().y > 0.0f;
}

static void
AddMagnet(CCrane *pCrane)
{
	CObject* pHook = new CObject(MI_MAGNET, false);
	pHook->ObjectCreatedBy = MISSION_OBJECT;
	pHook->bUsesCollision = false;
	pHook->bExplosionProof = true;
	pHook->bAffectedByGravity = false;
	pCrane->m_pHook = pHook;
	pCrane->CalcHookCoordinates(&pCrane->m_vecHookCurPos.x, &pCrane->m_vecHookCurPos.y, &pCrane->m_vecHookCurPos.z);
	pCrane->SetHookMatrix();
}

static void
LimitHookAngle(CCrane *pCrane)
{
	while (pCrane->m_fHookAngle > TWOPI)
		pCrane->m_fHookAngle -= TWOPI;
}

static void
ResetCrane(CCrane *pCrane)
{
	pCrane->m_fHookOffset = DEFAULT_OFFSET;
	pCrane->m_fHookHeight = DEFAULT_OFFSET;
	pCrane->m_nTimeForNextCheck = 0;
	pCrane->m_nCraneState = CCrane::IDLE;
	pCrane->m_bWasMilitaryCrane = false;
}

static void
SwitchOnSound(CCrane *pCrane)
{
	if (pCrane->m_nAudioEntity >= 0)
		DMAudio.SetEntityStatus(pCrane->m_nAudioEntity, TRUE);
}

void CCranes::AddThisOneCrane(CEntity* pEntity)
{
	pEntity->GetMatrix().ResetOrientation();
	if (NumCranes >= NUM_CRANES)
		return;
	CCrane* pCrane = &aCranes[NumCranes];
	pCrane->Init();
	pCrane->m_pCraneEntity = (CBuilding*)pEntity;
	pCrane->m_nCraneStatus = CCrane::NONE;
	pCrane->m_fHookAngle = NumCranes; // lol wtf
	LimitHookAngle(pCrane);
	ResetCrane(pCrane);
	pCrane->m_nAudioEntity = DMAudio.CreateEntity(AUDIOTYPE_CRANE, &aCranes[NumCranes]);
	SwitchOnSound(pCrane);
	pCrane->m_bIsTop = (MODELID_CRANE_1 != pEntity->GetModelIndex());
	// Is this used to avoid military crane?
	if (HasMagnet(pCrane, pEntity)) {
		AddMagnet(pCrane);
	}
	else
		pCrane->m_pHook = nil;
	NumCranes++;
}

static void
SetMilitary(bool bIsMilitary, CCrane *pCrane, bool military)
{
	if (!bIsMilitary && !pCrane->m_bWasMilitaryCrane)
		military = false;
	pCrane->m_bWasMilitaryCrane = military;
	pCrane->m_nTimeForNextCheck = 0;
}

static bool
IsPositionMissing(float X, float Y)
{
	return X <= MIN_VALID_POSITION || Y <= MIN_VALID_POSITION;
}

static float
FindPickupHeight(bool bIsCrusher, bool bIsMilitary, float X, float Y)
{
	float Z;

	if (bIsCrusher)
		Z = CRUSHER_Z;
	else if (bIsMilitary)
		Z = MILITARY_Z;
	else
		Z = CWorld::FindGroundZForCoord(X, Y);
	return Z;
}

static void
CollectNothingYet(CCrane *pCrane)
{
	pCrane->m_nCraneStatus = CCrane::ACTIVATED;
	pCrane->m_pVehiclePickedUp = nil;
	pCrane->m_nVehiclesCollected = 0;
}

void CCranes::ActivateCrane(float fInfX, float fSupX, float fInfY, float fSupY, float fDropOffX, float fDropOffY, float fDropOffZ, float fHeading, bool bIsCrusher, bool bIsMilitary, float fPosX, float fPosY)
{
	float fMinDistance = MAX_DISTANCE;
	float X = fPosX, Y = fPosY;
	if (IsPositionMissing(X, Y)) {
		X = fDropOffX;
		Y = fDropOffY;
	}
	int index = 0;
	for (int i = 0; i < NumCranes; i++) {
		float distance = (CVector2D(X, Y) - aCranes[i].m_pCraneEntity->GetPosition()).Magnitude();
		if (distance < fMinDistance && distance < MAX_DISTANCE_TO_FIND_CRANE) {
			fMinDistance = distance;
			index = i;
		}
	}
#ifdef FIX_BUGS // classic
	if (fMinDistance == MAX_DISTANCE)
		return;
#endif
	CCrane* pCrane = &aCranes[index];
	pCrane->m_fPickupX1 = fInfX;
	pCrane->m_fPickupX2 = fSupX;
	pCrane->m_fPickupY1 = fInfY;
	pCrane->m_fPickupY2 = fSupY;
	pCrane->m_vecDropoffTarget.x = fDropOffX;
	pCrane->m_vecDropoffTarget.y = fDropOffY;
	pCrane->m_vecDropoffTarget.z = fDropOffZ;
	CollectNothingYet(pCrane);
	pCrane->m_fDropoffHeading = fHeading;
	pCrane->m_bIsCrusher = bIsCrusher;
	pCrane->m_bIsMilitaryCrane = bIsMilitary;
	bool military = true;
	SetMilitary(bIsMilitary, pCrane, military);
	pCrane->m_nCraneState = CCrane::IDLE;
	float Z;
	Z = FindPickupHeight(bIsCrusher, bIsMilitary, (fInfX + fSupX) / 2, (fInfY + fSupY) / 2);
	pCrane->FindParametersForTarget((fInfX + fSupX) / 2, (fInfY + fSupY) / 2, Z, &pCrane->m_fPickupAngle, &pCrane->m_fPickupDistance, &pCrane->m_fPickupHeight);
	pCrane->FindParametersForTarget(fDropOffX, fDropOffY, fDropOffZ, &pCrane->m_fDropoffAngle, &pCrane->m_fDropoffDistance, &pCrane->m_fDropoffHeight);
}

static void
CloseDownCrane(CCrane &crane)
{
	crane.m_nCraneStatus = CCrane::DEACTIVATED;
	crane.m_nCraneState = CCrane::IDLE;
}

void CCranes::DeActivateCrane(float X, float Y)
{
	float fMinDistance = MAX_DISTANCE;
	int index = 0;
	for (int i = 0; i < NumCranes; i++) {
		float distance = (CVector2D(X, Y) - aCranes[i].m_pCraneEntity->GetPosition()).Magnitude();
		if (distance < fMinDistance && distance < MAX_DISTANCE_TO_FIND_CRANE) {
			fMinDistance = distance;
			index = i;
		}
	}
#ifdef FIX_BUGS // classic
	if (fMinDistance == MAX_DISTANCE)
		return;
#endif
	CloseDownCrane(aCranes[index]);
}

bool CCranes::IsThisCarPickedUp(float X, float Y, CVehicle* pVehicle)
{
	int index = 0;
	bool result = false;
	for (int i = 0; i < NumCranes; i++) {
		float distance = (CVector2D(X, Y) - aCranes[i].m_pCraneEntity->GetPosition()).Magnitude();
		if (distance < MAX_DISTANCE_TO_FIND_CRANE && aCranes[i].m_pVehiclePickedUp == pVehicle) {
			if (aCranes[i].m_nCraneState == CCrane::LIFTING_TARGET || aCranes[i].m_nCraneState == CCrane::ROTATING_TARGET)
				result = true;
		}
	}
	return result;
}

static bool
IsNearCamera(int i)
{
	return TheCamera.GetPosition().x + CRANE_UPDATE_RADIUS > CCranes::aCranes[i].m_pCraneEntity->GetPosition().x &&
		TheCamera.GetPosition().x - CRANE_UPDATE_RADIUS < CCranes::aCranes[i].m_pCraneEntity->GetPosition().x &&
		TheCamera.GetPosition().y + CRANE_UPDATE_RADIUS > CCranes::aCranes[i].m_pCraneEntity->GetPosition().y &&
		TheCamera.GetPosition().y + CRANE_UPDATE_RADIUS < CCranes::aCranes[i].m_pCraneEntity->GetPosition().y;
}

static bool
IsCraneToUpdate(int i)
{
	return CCranes::aCranes[i].m_bIsTop || CCranes::aCranes[i].m_bIsCrusher ||
		(IsNearCamera(i));
}

void CCranes::UpdateCranes(void)
{
	for (int i = 0; i < NumCranes; i++) {
		if (IsCraneToUpdate(i))
			aCranes[i].Update();
	}
}

static bool
IsMoving(CVehicle *pVehicle)
{
	return Abs(pVehicle->GetMoveSpeed().x) >= CAR_MOVING_SPEED_THRESHOLD ||
		Abs(pVehicle->GetMoveSpeed().y) >= CAR_MOVING_SPEED_THRESHOLD ||
		Abs(pVehicle->GetMoveSpeed().z) >= CAR_MOVING_SPEED_THRESHOLD;
}

static bool
IsOutOfUse(CVehicle *pVehicle)
{
	return pVehicle->GetStatus() == STATUS_WRECKED || pVehicle->m_fHealth < 250.0f;
}

static bool
IsNoUsableCar(CVehicle *pVehicle)
{
	return !pVehicle->IsCar() || IsOutOfUse(pVehicle);
}

static bool
IsOutsidePickupArea(CCrane *crane, CVehicle *pVehicle)
{
	return pVehicle->GetPosition().x < crane->m_fPickupX1 || pVehicle->GetPosition().x > crane->m_fPickupX2 ||
		pVehicle->GetPosition().y < crane->m_fPickupY1 || pVehicle->GetPosition().y > crane->m_fPickupY2;
}

static void
ExplainModelRefusal(CCrane *crane, CVehicle *pVehicle)
{
	if (!crane->m_bIsMilitaryCrane)
		CGarages::TriggerMessage("CR_1", -1, MESSAGE_SHOW_DURATION, -1); // Crane cannot lift this vehicle.
	else if (crane->DoesCranePickUpThisCarType(pVehicle->GetModelIndex()))
		CGarages::TriggerMessage("GA_20", -1, MESSAGE_SHOW_DURATION, -1); // We got more of these than we can shift. Sorry man, no deal.
	else
		CGarages::TriggerMessage("GA_19", -1, MESSAGE_SHOW_DURATION, -1); // We're not interested in that model.
}

static void
ExplainRefusal(CCrane *crane, CVehicle *pVehicle)
{
	if (!pVehicle->bCraneMessageDone) {
		pVehicle->bCraneMessageDone = true;
		ExplainModelRefusal(crane, pVehicle);
	}
}

static bool
IsTakenByMilitary(CCrane *crane, CVehicle *pVehicle)
{
	return crane->m_bIsMilitaryCrane && CCranes::DoesMilitaryCraneHaveThisOneAlready(pVehicle->GetModelIndex());
}

static bool
IsCarOfNoUse(CCrane *crane, CVehicle *pVehicle)
{
	return !crane->DoesCranePickUpThisCarType(pVehicle->GetModelIndex()) ||
		IsTakenByMilitary(crane, pVehicle);
}

static void
PickUpVehicle(CCrane *crane, CVehicle *pVehicle)
{
	crane->m_pVehiclePickedUp = pVehicle;
	pVehicle->RegisterReference((CEntity**)&crane->m_pVehiclePickedUp);
	crane->m_nCraneState = CCrane::GOING_TOWARDS_TARGET;
}

void CCrane::FindCarInSectorList(CPtrList* pList)
{
	CPtrNode* node;
	for (node = pList->first; node; node = node->next) {
		CVehicle* pVehicle = (CVehicle*)node->item;
		if (pVehicle->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		pVehicle->m_scanCode = CWorld::GetCurrentScanCode();
		if (IsOutsidePickupArea(this, pVehicle))
			continue;
		if (pVehicle->pDriver)
			continue;
		if (IsMoving(pVehicle))
			continue;
		if (IsNoUsableCar(pVehicle))
			continue;
		if (IsCarOfNoUse(this, pVehicle)) {
			ExplainRefusal(this, pVehicle);
		}
		else {
			PickUpVehicle(this, pVehicle);
		}
	}
}

bool CCrane::DoesCranePickUpThisCarType(uint32 mi)
{
	if (m_bIsCrusher) {
		return mi != MI_FIRETRUCK &&
			mi != MI_TRASH &&
#ifdef FIX_BUGS
			mi != MI_COACH &&
#else
			mi != MI_BLISTA &&
#endif
			mi != MI_SECURICA &&
			mi != MI_BUS &&
			mi != MI_DODO &&
			mi != MI_RHINO;
	}
	if (m_bIsMilitaryCrane) {
		return mi == MI_FIRETRUCK ||
			mi == MI_AMBULAN ||
			mi == MI_ENFORCER ||
			mi == MI_FBICAR ||
			mi == MI_RHINO ||
			mi == MI_BARRACKS ||
			mi == MI_POLICE;
	}
	return true;
}

bool CCranes::DoesMilitaryCraneHaveThisOneAlready(uint32 mi)
{
	switch (mi) {
	case MI_FIRETRUCK: return (CarsCollectedMilitaryCrane & 1);
	case MI_AMBULAN: return (CarsCollectedMilitaryCrane & 2);
	case MI_ENFORCER: return (CarsCollectedMilitaryCrane & 4);
	case MI_FBICAR: return (CarsCollectedMilitaryCrane & 8);
	case MI_RHINO: return (CarsCollectedMilitaryCrane & 0x10);
	case MI_BARRACKS: return (CarsCollectedMilitaryCrane & 0x20);
	case MI_POLICE: return (CarsCollectedMilitaryCrane & 0x40);
	default: break;
	}
	return false;
}

void CCranes::RegisterCarForMilitaryCrane(uint32 mi)
{
	switch (mi) {
	case MI_FIRETRUCK: CarsCollectedMilitaryCrane |= 1; break;
	case MI_AMBULAN: CarsCollectedMilitaryCrane |= 2; break;
	case MI_ENFORCER: CarsCollectedMilitaryCrane |= 4; break;
	case MI_FBICAR: CarsCollectedMilitaryCrane |= 8; break;
	case MI_RHINO: CarsCollectedMilitaryCrane |= 0x10; break;
	case MI_BARRACKS: CarsCollectedMilitaryCrane |= 0x20; break;
	case MI_POLICE: CarsCollectedMilitaryCrane |= 0x40; break;
	default: break;
	}
}

bool CCranes::HaveAllCarsBeenCollectedByMilitaryCrane()
{
	return (CarsCollectedMilitaryCrane & 0x7F) == 0x7F;
}

bool CCranes::IsThisCarBeingCarriedByAnyCrane(CVehicle* pVehicle)
{
	for (int i = 0; i < NumCranes; i++) {
		if (pVehicle == aCranes[i].m_pVehiclePickedUp) {
			switch (aCranes[i].m_nCraneState) {
			case CCrane::GOING_TOWARDS_TARGET_ONLY_HEIGHT:
			case CCrane::LIFTING_TARGET:
			case CCrane::ROTATING_TARGET:
				return true;
			default:
				break;
			}
		}
	}
	return false;
}

bool CCranes::IsThisCarBeingTargettedByAnyCrane(CVehicle* pVehicle)
{
	for (int i = 0; i < NumCranes; i++) {
		if (pVehicle == aCranes[i].m_pVehiclePickedUp)
			return true;
	}
	return false;
}

void CCranes::Save(uint8* buf, uint32* size)
{
	INITSAVEBUF

	*size = 2 * sizeof(uint32) + CRANES_SAVE_SIZE;
	WriteSaveBuf(buf, NumCranes);
	WriteSaveBuf(buf, CarsCollectedMilitaryCrane);
	for (int i = 0; i < NUM_CRANES; i++) {
#ifdef COMPATIBLE_SAVES
		int32 tmp = aCranes[i].m_pCraneEntity != nil ? CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert(aCranes[i].m_pCraneEntity) + 1 : 0;
		WriteSaveBuf(buf, tmp);
		tmp = aCranes[i].m_pHook != nil ? CPools::GetObjectPool()->GetJustIndex_NoFreeAssert(aCranes[i].m_pHook) + 1 : 0;
		WriteSaveBuf(buf, tmp);
		WriteSaveBuf(buf, aCranes[i].m_nAudioEntity);
		WriteSaveBuf(buf, aCranes[i].m_fPickupX1);
		WriteSaveBuf(buf, aCranes[i].m_fPickupX2);
		WriteSaveBuf(buf, aCranes[i].m_fPickupY1);
		WriteSaveBuf(buf, aCranes[i].m_fPickupY2);
		WriteSaveBuf(buf, aCranes[i].m_vecDropoffTarget);
		WriteSaveBuf(buf, aCranes[i].m_fDropoffHeading);
		WriteSaveBuf(buf, aCranes[i].m_fPickupAngle);
		WriteSaveBuf(buf, aCranes[i].m_fDropoffAngle);
		WriteSaveBuf(buf, aCranes[i].m_fPickupDistance);
		WriteSaveBuf(buf, aCranes[i].m_fDropoffDistance);
		WriteSaveBuf(buf, aCranes[i].m_fPickupHeight);
		WriteSaveBuf(buf, aCranes[i].m_fDropoffHeight);
		WriteSaveBuf(buf, aCranes[i].m_fHookAngle);
		WriteSaveBuf(buf, aCranes[i].m_fHookOffset);
		WriteSaveBuf(buf, aCranes[i].m_fHookHeight);
		WriteSaveBuf(buf, aCranes[i].m_vecHookInitPos);
		WriteSaveBuf(buf, aCranes[i].m_vecHookCurPos);
		WriteSaveBuf(buf, aCranes[i].m_vecHookVelocity);
		tmp = aCranes[i].m_pVehiclePickedUp != nil ? CPools::GetVehiclePool()->GetJustIndex_NoFreeAssert(aCranes[i].m_pVehiclePickedUp) + 1 : 0;
		WriteSaveBuf(buf, tmp);
		WriteSaveBuf(buf, aCranes[i].m_nTimeForNextCheck);
		WriteSaveBuf(buf, aCranes[i].m_nCraneStatus);
		WriteSaveBuf(buf, aCranes[i].m_nCraneState);
		WriteSaveBuf(buf, aCranes[i].m_nVehiclesCollected);
		WriteSaveBuf(buf, aCranes[i].m_bIsCrusher);
		WriteSaveBuf(buf, aCranes[i].m_bIsMilitaryCrane);
		WriteSaveBuf(buf, aCranes[i].m_bWasMilitaryCrane);
		WriteSaveBuf(buf, aCranes[i].m_bIsTop);
		ZeroSaveBuf(buf, 1);
#else
		CCrane *pCrane = WriteSaveBuf(buf, aCranes[i]);
		if (pCrane->m_pCraneEntity != nil)
			pCrane->m_pCraneEntity = (CBuilding*)(CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert(pCrane->m_pCraneEntity) + 1);
		if (pCrane->m_pHook != nil)
			pCrane->m_pHook = (CObject*)(CPools::GetObjectPool()->GetJustIndex_NoFreeAssert(pCrane->m_pHook) + 1);
		if (pCrane->m_pVehiclePickedUp != nil)
			pCrane->m_pVehiclePickedUp = (CVehicle*)(CPools::GetVehiclePool()->GetJustIndex_NoFreeAssert(pCrane->m_pVehiclePickedUp) + 1);
#endif
	}

	VALIDATESAVEBUF(*size);
}

static void
CreateCraneAudio()
{
	for (int i = 0; i < NUM_CRANES; i++) {
		CCranes::aCranes[i].m_nAudioEntity = DMAudio.CreateEntity(AUDIOTYPE_CRANE, &CCranes::aCranes[i]);
		if (CCranes::aCranes[i].m_nAudioEntity != 0)
			DMAudio.SetEntityStatus(CCranes::aCranes[i].m_nAudioEntity, TRUE);
	}
}

void CCranes::Load(uint8* buf, uint32 size)
{
	INITSAVEBUF

	ReadSaveBuf(&NumCranes, buf);
	ReadSaveBuf(&CarsCollectedMilitaryCrane, buf);
	for (int i = 0; i < NUM_CRANES; i++) {
#ifdef COMPATIBLE_SAVES
		int32 tmp;
		ReadSaveBuf(&tmp, buf);
		aCranes[i].m_pCraneEntity = tmp != 0 ? CPools::GetBuildingPool()->GetSlot(tmp - 1) : nil;
		ReadSaveBuf(&tmp, buf);
		aCranes[i].m_pHook = tmp != 0 ? CPools::GetObjectPool()->GetSlot(tmp - 1) : nil;
		ReadSaveBuf(&aCranes[i].m_nAudioEntity, buf);
		ReadSaveBuf(&aCranes[i].m_fPickupX1, buf);
		ReadSaveBuf(&aCranes[i].m_fPickupX2, buf);
		ReadSaveBuf(&aCranes[i].m_fPickupY1, buf);
		ReadSaveBuf(&aCranes[i].m_fPickupY2, buf);
		ReadSaveBuf(&aCranes[i].m_vecDropoffTarget, buf);
		ReadSaveBuf(&aCranes[i].m_fDropoffHeading, buf);
		ReadSaveBuf(&aCranes[i].m_fPickupAngle, buf);
		ReadSaveBuf(&aCranes[i].m_fDropoffAngle, buf);
		ReadSaveBuf(&aCranes[i].m_fPickupDistance, buf);
		ReadSaveBuf(&aCranes[i].m_fDropoffDistance, buf);
		ReadSaveBuf(&aCranes[i].m_fPickupHeight, buf);
		ReadSaveBuf(&aCranes[i].m_fDropoffHeight, buf);
		ReadSaveBuf(&aCranes[i].m_fHookAngle, buf);
		ReadSaveBuf(&aCranes[i].m_fHookOffset, buf);
		ReadSaveBuf(&aCranes[i].m_fHookHeight, buf);
		ReadSaveBuf(&aCranes[i].m_vecHookInitPos, buf);
		ReadSaveBuf(&aCranes[i].m_vecHookCurPos, buf);
		ReadSaveBuf(&aCranes[i].m_vecHookVelocity, buf);
		ReadSaveBuf(&tmp, buf);
		aCranes[i].m_pVehiclePickedUp = tmp != 0 ? CPools::GetVehiclePool()->GetSlot(tmp - 1) : nil;
		ReadSaveBuf(&aCranes[i].m_nTimeForNextCheck, buf);
		ReadSaveBuf(&aCranes[i].m_nCraneStatus, buf);
		ReadSaveBuf(&aCranes[i].m_nCraneState, buf);
		ReadSaveBuf(&aCranes[i].m_nVehiclesCollected, buf);
		ReadSaveBuf(&aCranes[i].m_bIsCrusher, buf);
		ReadSaveBuf(&aCranes[i].m_bIsMilitaryCrane, buf);
		ReadSaveBuf(&aCranes[i].m_bWasMilitaryCrane, buf);
		ReadSaveBuf(&aCranes[i].m_bIsTop, buf);
		SkipSaveBuf(buf, 1);
#else
		ReadSaveBuf(&aCranes[i], buf);
	}
	for (int i = 0; i < NUM_CRANES; i++) {
		CCrane *pCrane = &aCranes[i];
		if (pCrane->m_pCraneEntity != nil)
			pCrane->m_pCraneEntity = CPools::GetBuildingPool()->GetSlot((uintptr)pCrane->m_pCraneEntity - 1);
		if (pCrane->m_pHook != nil)
			pCrane->m_pHook = CPools::GetObjectPool()->GetSlot((uintptr)pCrane->m_pHook - 1);
		if (pCrane->m_pVehiclePickedUp != nil)
			pCrane->m_pVehiclePickedUp = CPools::GetVehiclePool()->GetSlot((uintptr)pCrane->m_pVehiclePickedUp - 1);
#endif
	}
	CreateCraneAudio();

	VALIDATESAVEBUF(size);
}
