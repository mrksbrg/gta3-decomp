#include "common.h"
#include "main.h"
#include "DMAudio.h"
#include "World.h"
#include "Ped.h"
#include "Automobile.h"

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
