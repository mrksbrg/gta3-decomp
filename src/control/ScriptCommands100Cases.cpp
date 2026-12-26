#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Clock.h"
#include "Messages.h"
#include "Replay.h"

int8 CRunningScript::GetCarCoordinates()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	*(CVector*)&ScriptParams[0] = car->GetPosition();
	StoreParameters(&m_nIp, 3);
	return 0;
}

int8 CRunningScript::SetCarDrivingStyle()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(car);
	car->AutoPilot.m_nDrivingStyle = (uint8)ScriptParams[1];
	return 0;
}

int8 CRunningScript::PrintNow()
{
	wchar* key = TheText.Get((char*)&CTheScripts::ScriptSpace[m_nIp]);
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	CollectParameters(&m_nIp, 2);
	CMessages::AddMessageJumpQ(key, ScriptParams[0], ScriptParams[1]);
	return 0;
}

int8 CRunningScript::GetTimeOfDay()
{
	ScriptParams[0] = CClock::GetHours();
	ScriptParams[1] = CClock::GetMinutes();
	StoreParameters(&m_nIp, 2);
	return 0;
}
