#include "common.h"

#include "main.h"
#include "DMAudio.h"
#include "World.h"
#include "Ped.h"
#include "Automobile.h"

static bool
HasOpened(CDoor &door, float wasClosed)
{
	return wasClosed && door.RetAngleWhenClosed() != door.m_fAngle;
}

static bool
HasClosed(float wasClosed, float openRatio)
{
	return !wasClosed && openRatio == 0.0f;
}

static void
StopSwinging(CAutomobile *car, eDoors door)
{
	if(car->Damage.GetDoorStatus(door) == DOOR_STATUS_SWINGING)
		car->Damage.SetDoorStatus(door, DOOR_STATUS_OK);	// huh?
}

void
CAutomobile::OpenDoor(int32 component, eDoors door, float openRatio)
{
	CMatrix mat(RwFrameGetMatrix(m_aCarNodes[component]));
	CVector pos = mat.GetPosition();
	float axes[3] = { 0.0f, 0.0f, 0.0f };
	float wasClosed = false;

	if(Doors[door].IsClosed()){
		// enable angle cull for closed doors
		RwFrameForAllObjects(m_aCarNodes[component], CVehicleModelInfo::ClearAtomicFlagCB, (void*)ATOMIC_FLAG_NOCULL);
		wasClosed = true;
	}

	Doors[door].Open(openRatio);

	if(HasOpened(Doors[door], wasClosed)){
		// door opened
		HideAllComps();
		// turn off angle cull for swinging door
		RwFrameForAllObjects(m_aCarNodes[component], CVehicleModelInfo::SetAtomicFlagCB, (void*)ATOMIC_FLAG_NOCULL);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_DOOR_OPEN_BONNET + door, 0.0f);
	}

	if(HasClosed(wasClosed, openRatio)){
		// door closed
		StopSwinging(this, door);
		ShowAllComps();
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_DOOR_CLOSE_BONNET + door, 0.0f);
	}

	axes[Doors[door].m_nAxis] = Doors[door].m_fAngle;
	mat.SetRotate(axes[0], axes[1], axes[2]);
	mat.Translate(pos);
	mat.UpdateRW();
}

static bool
IsOutOfUse(CAutomobile *car, eDoors door)
{
	return car->Doors[door].IsClosed() || car->IsDoorMissing(door);
}

static int
FindDoorFlag(eDoors door)
{
	int doorflag = 0;
	switch(door){
	case DOOR_FRONT_LEFT: doorflag = CAR_DOOR_FLAG_LF; break;
	case DOOR_FRONT_RIGHT: doorflag = CAR_DOOR_FLAG_RF; break;
	case DOOR_REAR_LEFT: doorflag = CAR_DOOR_FLAG_LR; break;
	case DOOR_REAR_RIGHT: doorflag = CAR_DOOR_FLAG_RR; break;
	default: break;
	}
	return doorflag;
}

bool
CAutomobile::IsDoorReady(eDoors door)
{
	if(IsOutOfUse(this, door))
		return true;
	int doorflag = 0;
	doorflag = FindDoorFlag(door);
	return (doorflag & m_nGettingInFlags) == 0;
}

bool
CAutomobile::IsDoorFullyOpen(eDoors door)
{
	return Doors[door].IsFullyOpen() || IsDoorMissing(door);
}

bool
CAutomobile::IsDoorClosed(eDoors door)
{
	return !!Doors[door].IsClosed();
}

bool
CAutomobile::IsDoorMissing(eDoors door)
{
	return Damage.GetDoorStatus(door) == DOOR_STATUS_MISSING;
}

static CVector
GetSeatPosition(CVehicleModelInfo *mi, uint32 component)
{
	CVector seatPos;
	switch(component){
	case CAR_DOOR_RF:
		seatPos = mi->GetFrontSeatPosn();
		break;
	case CAR_DOOR_LF:
		seatPos = mi->GetFrontSeatPosn();
		seatPos.x = -seatPos.x;
		break;
	case CAR_DOOR_RR:
		seatPos = mi->m_positions[CAR_POS_BACKSEAT];
		break;
	case CAR_DOOR_LR:
		seatPos = mi->m_positions[CAR_POS_BACKSEAT];
		seatPos.x = -seatPos.x;
		break;
	}
	return seatPos;
}

static bool
IsDoorOnRightSide(uint32 component)
{
	return component == CAR_DOOR_RF || component == CAR_DOOR_RR;
}

static bool
IsJustAboveDoor(const CColPoint &colpoint, const CVector &doorPos)
{
	return colpoint.point.z > doorPos.z && colpoint.point.z < doorPos.z + 0.6f;
}

static void
AddDoorOffset(CAutomobile *car, uint32 component, CVector *doorOffset, CVector &doorPos)
{
	if(doorOffset){
		CVector off = *doorOffset;
		if(IsDoorOnRightSide(component))
			off.x = -off.x;
		doorPos += Multiply3x3(car->GetMatrix(), off);
	}
}

static void
RaiseForUpsideDownCar(CAutomobile *car, CVector &seatPos, CVector &doorPos)
{
	if(car->GetUp().z < 0.0f){
		seatPos.z += 0.5f;
		doorPos.z += 0.5f;
	}
}

bool
CAutomobile::IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset)
{
	CColPoint colpoint;
	CEntity *ent;
	colpoint.point = CVector(0.0f, 0.0f, 0.0f);
	CVehicleModelInfo *mi = (CVehicleModelInfo*)CModelInfo::GetModelInfo(GetModelIndex());

	CVector seatPos = GetSeatPosition(mi, component);
	seatPos = GetMatrix() * seatPos;

	CVector doorPos = CPed::GetPositionToOpenCarDoor(this, component);
	AddDoorOffset(this, component, doorOffset, doorPos);

	RaiseForUpsideDownCar(this, seatPos, doorPos);

	CVector dist = doorPos - seatPos;

	// Removing that makes this func. return false for van doors.
	doorPos.z += 0.5f;
	float length = dist.Magnitude();
	CVector pedPos = seatPos + dist*((length+0.6f)/length);

	if(!CWorld::GetIsLineOfSightClear(seatPos, pedPos, { true, false, false, true, false, false, false }))
		return false;
	if(CWorld::TestSphereAgainstWorld(doorPos, 0.6f, this, { true, true, false, true, false, false }))
		return false;
	if(CWorld::ProcessVerticalLine(doorPos, 1000.0f, { &colpoint, &ent, true, false, false, true, false, false }, nil))
		if(IsJustAboveDoor(colpoint, doorPos))
			return false;
	float upperZ = colpoint.point.z;
	if(!CWorld::ProcessVerticalLine(doorPos, -1000.0f, { &colpoint, &ent, true, false, false, true, false, false }, nil))
		return false;
	if(upperZ != 0.0f && upperZ < colpoint.point.z)
		return false;
	return true;
}

void
CAutomobile::ProcessSwingingDoor(int32 component, eDoors door)
{
	if(Damage.GetDoorStatus(door) != DOOR_STATUS_SWINGING)
		return;

	CMatrix mat(RwFrameGetMatrix(m_aCarNodes[component]));
	CVector pos = mat.GetPosition();
	float axes[3] = { 0.0f, 0.0f, 0.0f };

	Doors[door].Process(this);
	axes[Doors[door].m_nAxis] = Doors[door].m_fAngle;
	mat.SetRotate(axes[0], axes[1], axes[2]);
	mat.Translate(pos);
	mat.UpdateRW();
}
