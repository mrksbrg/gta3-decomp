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
IsBetween(float time, float start, float end)
{
	return time > start && time < end;
}

inline void OpenDoorFurther(CAutomobile *car, uint32 component, eDoors door, float ratio)
{
	if(car->Doors[door].GetAngleOpenRatio() < ratio)
		car->OpenDoor(component, door, ratio);
}

inline void ProcessDoorOpenAnimation(CAutomobile *car, uint32 component, eDoors door, float time, float start, float end)
{
	if(IsBetween(time, start, end)){
		float ratio = (time - start)/(end - start);
		OpenDoorFurther(car, component, door, ratio);
	}else if(time > end){
		car->OpenDoor(component, door, 1.0f);
	}
}

inline void ProcessDoorCloseAnimation(CAutomobile *car, uint32 component, eDoors door, float time, float start, float end)
{
	if(IsBetween(time, start, end)){
		float ratio = 1.0f - (time - start)/(end - start);
		if(car->Doors[door].GetAngleOpenRatio() > ratio)
			car->OpenDoor(component, door, ratio);
	}else if(time > end){
		car->OpenDoor(component, door, 0.0f);
	}
}

inline void ProcessDoorOpenCloseAnimation(CAutomobile *car, uint32 component, eDoors door, float time, float start, float mid, float end)
{
	if(IsBetween(time, start, mid)){
		// open
		float ratio = (time - start)/(mid - start);
		OpenDoorFurther(car, component, door, ratio);
	}else if(IsBetween(time, mid, end)){
		// close
		float ratio = 1.0f - (time - mid)/(end - mid);
		if(car->Doors[door].GetAngleOpenRatio() > ratio)
			car->OpenDoor(component, door, ratio);
	}else if(time > end){
		car->OpenDoor(component, door, 0.0f);
	}
}
static eDoors
FindDoor(uint32 component)
{
	eDoors door;

	switch(component){
	case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
	case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
	case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; break;
	case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
	default: assert(0);
	}
	return door;
}

void
CAutomobile::ProcessOpenDoor(uint32 component, uint32 anim, float time)
{
	eDoors door = FindDoor(component);

	if(IsDoorMissing(door))
		return;

	switch(anim){
	case ANIM_STD_QUICKJACK:
	case ANIM_STD_CAR_OPEN_DOOR_LHS:
	case ANIM_STD_CAR_OPEN_DOOR_RHS:
		ProcessDoorOpenAnimation(this, component, door, time, 0.66f, 0.8f);
		break;
	case ANIM_STD_CAR_CLOSE_DOOR_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_LO_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_RHS:
	case ANIM_STD_CAR_CLOSE_DOOR_LO_RHS:
		ProcessDoorCloseAnimation(this, component, door, time, 0.2f, 0.63f);
		break;
	case ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS:
		ProcessDoorOpenCloseAnimation(this, component, door, time, 0.1f, 0.6f, 0.95f);
		break;
	case ANIM_STD_GETOUT_LHS:
	case ANIM_STD_GETOUT_LO_LHS:
	case ANIM_STD_GETOUT_RHS:
	case ANIM_STD_GETOUT_LO_RHS:
		ProcessDoorOpenAnimation(this, component, door, time, 0.06f, 0.43f);
		break;
	case ANIM_STD_CAR_CLOSE_LHS:
	case ANIM_STD_CAR_CLOSE_RHS:
		ProcessDoorCloseAnimation(this, component, door, time, 0.1f, 0.23f);
		break;
	case ANIM_STD_CAR_PULL_OUT_PED_RHS:
	case ANIM_STD_CAR_PULL_OUT_PED_LO_RHS:
		OpenDoor(component, door, 1.0f);
		break;
	case ANIM_STD_COACH_OPEN_LHS:
	case ANIM_STD_COACH_OPEN_RHS:
		ProcessDoorOpenAnimation(this, component, door, time, 0.66f, 0.8f);
		break;
	case ANIM_STD_COACH_GET_OUT_LHS:
		ProcessDoorOpenAnimation(this, component, door, time, 0.0f, 0.3f);
		break;
	case ANIM_STD_VAN_OPEN_DOOR_REAR_LHS:
	case ANIM_STD_VAN_OPEN_DOOR_REAR_RHS:
		ProcessDoorOpenAnimation(this, component, door, time, 0.37f, 0.55f);
		break;
	case ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS:
	case ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS:
		ProcessDoorCloseAnimation(this, component, door, time, 0.5f, 0.8f);
		break;
	case ANIM_STD_VAN_GET_OUT_REAR_LHS:
	case ANIM_STD_VAN_GET_OUT_REAR_RHS:
		ProcessDoorOpenAnimation(this, component, door, time, 0.5f, 0.6f);
		break;
	case ANIM_STD_NUM:
		OpenDoor(component, door, time);
		break;
	}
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

	if(!CWorld::GetIsLineOfSightClear(seatPos, pedPos, true, false, false, true, false, false))
		return false;
	if(CWorld::TestSphereAgainstWorld(doorPos, 0.6f, this, true, true, false, true, false, false))
		return false;
	if(CWorld::ProcessVerticalLine(doorPos, 1000.0f, colpoint, ent, true, false, false, true, false, false, nil))
		if(IsJustAboveDoor(colpoint, doorPos))
			return false;
	float upperZ = colpoint.point.z;
	if(!CWorld::ProcessVerticalLine(doorPos, -1000.0f, colpoint, ent, true, false, false, true, false, false, nil))
		return false;
	if(upperZ != 0.0f && upperZ < colpoint.point.z)
		return false;
	return true;
}

static uint32
GetMinimumTimer(uint32 timer)
{
	if(timer < 1000)
		timer = 1000;
	return timer;
}

void
CAutomobile::SetBusDoorTimer(uint32 timer, uint8 type)
{
	timer = GetMinimumTimer(timer);
	if(type == 0)
		// open and close
		m_nBusDoorTimerStart = CTimer::GetTimeInMilliseconds();
	else
		// only close
		m_nBusDoorTimerStart = CTimer::GetTimeInMilliseconds() - 500;
	m_nBusDoorTimerEnd = m_nBusDoorTimerStart + timer;
}

static void
CloseBusDoor(CAutomobile *car, int32 component, eDoors door)
{
	if(car->IsDoorClosed(door)){
		car->m_nBusDoorTimerEnd = CTimer::GetTimeInMilliseconds();
		car->OpenDoor(component, door, 0.0f);
	}else{
		car->OpenDoor(component, door,
			1.0f - (CTimer::GetTimeInMilliseconds() - (car->m_nBusDoorTimerEnd-500))/500.0f);
	}
}

static void
FinishClosingBusDoors(CAutomobile *car)
{
	if(!car->IsDoorMissing(DOOR_FRONT_LEFT) && (car->m_nGettingInFlags & CAR_DOOR_FLAG_LF) == 0)
		car->OpenDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT, 0.0f);
	if(!car->IsDoorMissing(DOOR_FRONT_RIGHT) && (car->m_nGettingInFlags & CAR_DOOR_FLAG_RF) == 0)
		car->OpenDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT, 0.0f);
	car->m_nBusDoorTimerStart = 0;
	car->m_nBusDoorTimerEnd = 0;
}

static bool
IsTimeToCloseBusDoors(CAutomobile *car)
{
	return car->m_nBusDoorTimerEnd != 0 && CTimer::GetTimeInMilliseconds() > car->m_nBusDoorTimerEnd-500;
}

static void
CloseBusDoorsAfterTimer(CAutomobile *car)
{
	if(IsTimeToCloseBusDoors(car)){
		// close door
		if(!car->IsDoorMissing(DOOR_FRONT_LEFT) && (car->m_nGettingInFlags & CAR_DOOR_FLAG_LF) == 0){
			CloseBusDoor(car, CAR_DOOR_LF, DOOR_FRONT_LEFT);
		}

		if(!car->IsDoorMissing(DOOR_FRONT_RIGHT) && (car->m_nGettingInFlags & CAR_DOOR_FLAG_RF) == 0){
			CloseBusDoor(car, CAR_DOOR_RF, DOOR_FRONT_RIGHT);
		}
	}
}

static void
FinishBusStop(CAutomobile *car)
{
	if(car->m_nBusDoorTimerStart){
		FinishClosingBusDoors(car);
	}
}

void
CAutomobile::ProcessAutoBusDoors(void)
{
	if(CTimer::GetTimeInMilliseconds() < m_nBusDoorTimerEnd){
		CloseBusDoorsAfterTimer(this);
	}else{
		// ended
		FinishBusStop(this);
	}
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
