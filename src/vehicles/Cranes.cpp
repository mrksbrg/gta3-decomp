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
	pCrane->CalcHookCoordinates({ &pCrane->m_vecHookCurPos.x, &pCrane->m_vecHookCurPos.y, &pCrane->m_vecHookCurPos.z });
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
IsPositionMissing(const CCranePlace &place)
{
	return place.x <= MIN_VALID_POSITION || place.y <= MIN_VALID_POSITION;
}

static float
FindPickupHeight(const CCraneUse &use, const CCranePlace &pickup)
{
	float Z;

	if (use.isCrusher)
		Z = CRUSHER_Z;
	else if (use.isMilitary)
		Z = MILITARY_Z;
	else
		Z = CWorld::FindGroundZForCoord(pickup.x, pickup.y);
	return Z;
}

static void
CollectNothingYet(CCrane *pCrane)
{
	pCrane->m_nCraneStatus = CCrane::ACTIVATED;
	pCrane->m_pVehiclePickedUp = nil;
	pCrane->m_nVehiclesCollected = 0;
}

void CCranes::ActivateCrane(const CCranePickupArea &pickup, const CCraneDropOff &dropOff, const CCraneUse &use, const CCranePlace &crane)
{
	float fMinDistance = MAX_DISTANCE;
	float X = crane.x, Y = crane.y;
	if (IsPositionMissing({ X, Y })) {
		X = dropOff.x;
		Y = dropOff.y;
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
	pCrane->m_fPickupX1 = pickup.infX;
	pCrane->m_fPickupX2 = pickup.supX;
	pCrane->m_fPickupY1 = pickup.infY;
	pCrane->m_fPickupY2 = pickup.supY;
	pCrane->m_vecDropoffTarget.x = dropOff.x;
	pCrane->m_vecDropoffTarget.y = dropOff.y;
	pCrane->m_vecDropoffTarget.z = dropOff.z;
	CollectNothingYet(pCrane);
	pCrane->m_fDropoffHeading = dropOff.heading;
	pCrane->m_bIsCrusher = use.isCrusher;
	pCrane->m_bIsMilitaryCrane = use.isMilitary;
	bool military = true;
	SetMilitary(use.isMilitary, pCrane, military);
	pCrane->m_nCraneState = CCrane::IDLE;
	float Z;
	Z = FindPickupHeight({ use.isCrusher, use.isMilitary }, { (pickup.infX + pickup.supX) / 2, (pickup.infY + pickup.supY) / 2 });
	pCrane->FindParametersForTarget({ (pickup.infX + pickup.supX) / 2, (pickup.infY + pickup.supY) / 2, Z }, { &pCrane->m_fPickupAngle, &pCrane->m_fPickupDistance, &pCrane->m_fPickupHeight });
	pCrane->FindParametersForTarget({ dropOff.x, dropOff.y, dropOff.z }, { &pCrane->m_fDropoffAngle, &pCrane->m_fDropoffDistance, &pCrane->m_fDropoffHeight });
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

static void
CreateCraneAudio()
{
	for (int i = 0; i < NUM_CRANES; i++) {
		CCranes::aCranes[i].m_nAudioEntity = DMAudio.CreateEntity(AUDIOTYPE_CRANE, &CCranes::aCranes[i]);
		if (CCranes::aCranes[i].m_nAudioEntity != 0)
			DMAudio.SetEntityStatus(CCranes::aCranes[i].m_nAudioEntity, TRUE);
	}
}
