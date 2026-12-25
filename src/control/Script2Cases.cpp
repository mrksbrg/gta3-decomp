#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "DMAudio.h"
#include "Garages.h"
#include "General.h"
#include "Pools.h"
#include "Radar.h"
#include "Restart.h"
#include "User.h"
#include "World.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
}

static void
ReturnBlipOfNormalSize(int handle)
{
	CRadar::ChangeBlipScale(handle, 3);
	ScriptParams[0] = handle;
}

static cAudioScriptObject*
CreateAudioScriptObject(void)
{
	cAudioScriptObject* obj = new cAudioScriptObject();
	obj->Posn = *(CVector*)&ScriptParams[0];
	obj->AudioId = ScriptParams[3];
	return obj;
}

static float
CollectRestartPoint(CRunningScript *script, CVector &pos)
{
	script->CollectParameters(&script->m_nIp, 4);
	pos = *(CVector*)&ScriptParams[0];
	float angle = *(float*)&ScriptParams[3];
	PutOnGroundIfNoHeight(pos);
	return angle;
}

int8 CRunningScript::SetObjectHeading()
{
	CollectParameters(&m_nIp, 2);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	CWorld::Remove(pObject);
	pObject->SetHeading(DEGTORAD(*(float*)&ScriptParams[1]));
	pObject->GetMatrix().UpdateRW();
	pObject->UpdateRwFrame();
	CWorld::Add(pObject);
	return 0;
}

int8 CRunningScript::AddBlipForCar()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	// Useless call.
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int handle = CRadar::SetEntityBlip(BLIP_CAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
	ReturnBlipOfNormalSize(handle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForChar()
{
	CollectParameters(&m_nIp, 1);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	// Useless call.
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int handle = CRadar::SetEntityBlip(BLIP_CHAR, ScriptParams[0], 1, BLIP_DISPLAY_BOTH);
	ReturnBlipOfNormalSize(handle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::AddBlipForCoord()
{
	CollectParameters(&m_nIp, 3);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	// Useless call
	CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
	int handle = CRadar::SetCoordBlip(BLIP_COORD, pos, 5, BLIP_DISPLAY_BOTH);
	ReturnBlipOfNormalSize(handle);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::GetCarHeading()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	float angle = pVehicle->GetForward().Heading();
	*(float*)&ScriptParams[0] = CGeneral::LimitAngle(RADTODEG(angle));
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::IsCarInAir()
{
	CollectParameters(&m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle && pVehicle->IsCar());
	CAutomobile* pCar = (CAutomobile*)pVehicle;
	UpdateCompareFlag(pCar->GetAllWheelsOffGround());
	return 0;
}

int8 CRunningScript::AddContinuousSound()
{
	CollectParameters(&m_nIp, 4);
	cAudioScriptObject* obj = CreateAudioScriptObject();
	obj->AudioEntity = DMAudio.CreateLoopingScriptObject(obj);
	ScriptParams[0] = CPools::GetAudioScriptObjectPool()->GetIndex(obj);
	StoreParameters(&m_nIp, 1);
	return 0;
}

int8 CRunningScript::IsCarModel()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	UpdateCompareFlag(pVehicle->GetModelIndex() == ScriptParams[1]);
	return 0;
}

int8 CRunningScript::PointCameraAtChar()
{
	CollectParameters(&m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	TheCamera.TakeControl(pPed, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
	return 0;
}

int8 CRunningScript::SetFixedCameraPosition()
{
	CollectParameters(&m_nIp, 6);
	TheCamera.SetCamPositionForFixedMode(
		CVector(*(float*)&ScriptParams[0], *(float*)&ScriptParams[1], *(float*)&ScriptParams[2]),
		CVector(*(float*)&ScriptParams[3], *(float*)&ScriptParams[4], *(float*)&ScriptParams[5]));
	return 0;
}

int8 CRunningScript::PointCameraAtPoint()
{
	CollectParameters(&m_nIp, 4);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	TheCamera.TakeControlNoEntity(pos, ScriptParams[3], CAMCONTROL_SCRIPT);
	return 0;
}

int8 CRunningScript::SetCarHeading()
{
	CollectParameters(&m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->SetHeading(DEGTORAD(*(float*)&ScriptParams[1]));
	return 0;
}

int8 CRunningScript::DisplayOnscreenTimer()
{
	script_assert(CTheScripts::ScriptSpace[m_nIp] == ARGUMENT_GLOBALVAR);
	m_nIp++;
	CUserDisplay::OnscnTimer.AddClock((uint16)CTheScripts::Read2BytesFromScript(&m_nIp), nil);
	return 0;
}

int8 CRunningScript::ClearOnscreenTimer()
{
	script_assert(CTheScripts::ScriptSpace[m_nIp] == ARGUMENT_GLOBALVAR);
	m_nIp++;
	CUserDisplay::OnscnTimer.ClearClock((uint16)CTheScripts::Read2BytesFromScript(&m_nIp));
	return 0;
}

int8 CRunningScript::AddHospitalRestart()
{
	CVector pos;
	float angle = CollectRestartPoint(this, pos);
	CRestart::AddHospitalRestartPoint(pos, angle);
	return 0;
}

int8 CRunningScript::AddPoliceRestart()
{
	CVector pos;
	float angle = CollectRestartPoint(this, pos);
	CRestart::AddPoliceRestartPoint(pos, angle);
	return 0;
}
