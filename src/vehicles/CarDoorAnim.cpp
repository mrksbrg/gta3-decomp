#include "common.h"
#include "main.h"
#include "DMAudio.h"
#include "World.h"
#include "Ped.h"
#include "Automobile.h"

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

inline float GetMovedPart(float time, float start, float end)
{
	return (time - start)/(end - start);
}

// when an animation begins to open a door and is done with it
struct DoorOpening
{
	float time;
	float start;
	float end;
};

inline void ProcessDoorOpenAnimation(CAutomobile *car, uint32 component, eDoors door, const DoorOpening &when)
{
	if(IsBetween(when.time, when.start, when.end)){
		float ratio = GetMovedPart(when.time, when.start, when.end);
		OpenDoorFurther(car, component, door, ratio);
	}else if(when.time > when.end){
		car->OpenDoor(component, door, 1.0f);
	}
}

static void
CloseDoorFurther(CAutomobile *car, uint32 component, eDoors door, float ratio)
{
	if(car->Doors[door].GetAngleOpenRatio() > ratio)
		car->OpenDoor(component, door, ratio);
}

static void
CloseDoorFully(CAutomobile *car, uint32 component, eDoors door)
{
	car->OpenDoor(component, door, 0.0f);
}

// when an animation begins to close a door and is done with it
struct DoorClosing
{
	float time;
	float start;
	float end;
};

inline void ProcessDoorCloseAnimation(CAutomobile *car, uint32 component, eDoors door, const DoorClosing &when)
{
	if(IsBetween(when.time, when.start, when.end)){
		float ratio = 1.0f - GetMovedPart(when.time, when.start, when.end);
		CloseDoorFurther(car, component, door, ratio);
	}else if(when.time > when.end){
		CloseDoorFully(car, component, door);
	}
}

// when an animation opens a door, turns it back and is done with it
struct DoorSwing
{
	float time;
	float start;
	float mid;
	float end;
};

inline void ProcessDoorOpenCloseAnimation(CAutomobile *car, uint32 component, eDoors door, const DoorSwing &when)
{
	if(IsBetween(when.time, when.start, when.mid)){
		// open
		float ratio = GetMovedPart(when.time, when.start, when.mid);
		OpenDoorFurther(car, component, door, ratio);
	}else if(IsBetween(when.time, when.mid, when.end)){
		// close
		float ratio = 1.0f - GetMovedPart(when.time, when.mid, when.end);
		CloseDoorFurther(car, component, door, ratio);
	}else if(when.time > when.end){
		CloseDoorFully(car, component, door);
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

// The animations that only open a door, and when they begin and end with it
struct tOpeningAnim
{
	uint32 anim;
	float start;
	float end;
};

static const tOpeningAnim aOpeningAnims[] = {
	{ ANIM_STD_QUICKJACK, 0.66f, 0.8f },
	{ ANIM_STD_CAR_OPEN_DOOR_LHS, 0.66f, 0.8f },
	{ ANIM_STD_CAR_OPEN_DOOR_RHS, 0.66f, 0.8f },
	{ ANIM_STD_GETOUT_LHS, 0.06f, 0.43f },
	{ ANIM_STD_GETOUT_LO_LHS, 0.06f, 0.43f },
	{ ANIM_STD_GETOUT_RHS, 0.06f, 0.43f },
	{ ANIM_STD_GETOUT_LO_RHS, 0.06f, 0.43f },
	{ ANIM_STD_COACH_OPEN_LHS, 0.66f, 0.8f },
	{ ANIM_STD_COACH_OPEN_RHS, 0.66f, 0.8f },
	{ ANIM_STD_COACH_GET_OUT_LHS, 0.0f, 0.3f },
	{ ANIM_STD_VAN_OPEN_DOOR_REAR_LHS, 0.37f, 0.55f },
	{ ANIM_STD_VAN_OPEN_DOOR_REAR_RHS, 0.37f, 0.55f },
	{ ANIM_STD_VAN_GET_OUT_REAR_LHS, 0.5f, 0.6f },
	{ ANIM_STD_VAN_GET_OUT_REAR_RHS, 0.5f, 0.6f },
};

// The animations that only close a door, and when they begin and end with it
struct tClosingAnim
{
	uint32 anim;
	float start;
	float end;
};

static const tClosingAnim aClosingAnims[] = {
	{ ANIM_STD_CAR_CLOSE_DOOR_LHS, 0.2f, 0.63f },
	{ ANIM_STD_CAR_CLOSE_DOOR_LO_LHS, 0.2f, 0.63f },
	{ ANIM_STD_CAR_CLOSE_DOOR_RHS, 0.2f, 0.63f },
	{ ANIM_STD_CAR_CLOSE_DOOR_LO_RHS, 0.2f, 0.63f },
	{ ANIM_STD_CAR_CLOSE_LHS, 0.1f, 0.23f },
	{ ANIM_STD_CAR_CLOSE_RHS, 0.1f, 0.23f },
	{ ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS, 0.5f, 0.8f },
	{ ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS, 0.5f, 0.8f },
};

struct tSwungDoor
{
	uint32 component;
	eDoors door;
	uint32 anim;
	float time;
};

static void
SwingDoor(CAutomobile *car, const tSwungDoor &swing)
{
	switch(swing.anim){
	case ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS:
		ProcessDoorOpenCloseAnimation(car, swing.component, swing.door, {swing.time, 0.1f, 0.6f, 0.95f});
		break;
	case ANIM_STD_CAR_PULL_OUT_PED_RHS:
	case ANIM_STD_CAR_PULL_OUT_PED_LO_RHS:
		car->OpenDoor(swing.component, swing.door, 1.0f);
		break;
	case ANIM_STD_NUM:
		car->OpenDoor(swing.component, swing.door, swing.time);
		break;
	}
}

static void
CloseOrSwingDoor(CAutomobile *car, const tSwungDoor &swing)
{
	for(const tClosingAnim &closing : aClosingAnims)
		if(closing.anim == swing.anim){
			ProcessDoorCloseAnimation(car, swing.component, swing.door, {swing.time, closing.start, closing.end});
			return;
		}

	SwingDoor(car, swing);
}

void
CAutomobile::ProcessOpenDoor(uint32 component, uint32 anim, float time)
{
	eDoors door = FindDoor(component);

	if(IsDoorMissing(door))
		return;

	for(const tOpeningAnim &opening : aOpeningAnims)
		if(opening.anim == anim){
			ProcessDoorOpenAnimation(this, component, door, {time, opening.start, opening.end});
			return;
		}

	CloseOrSwingDoor(this, { component, door, anim, time });
}
