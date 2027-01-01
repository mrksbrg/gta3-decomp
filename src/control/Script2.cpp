#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "Camera.h"
#include "CarCtrl.h"
#include "CarGen.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "Cranes.h"
#include "DMAudio.h"
#include "EmergencyPed.h"
#include "Garages.h"
#include "General.h"
#include "Messages.h"
#include "Pad.h"
#include "PedRoutes.h"
#include "Pools.h"
#include "Population.h"
#include "Radar.h"
#include "Restart.h"
#include "Shadows.h"
#include "User.h"
#include "Wanted.h"
#include "WaterLevel.h"
#include "Weather.h"
#include "World.h"
#include "Zones.h"

static void
PutOnGroundIfNoHeight(CVector &pos)
{
	if (pos.z <= MAP_Z_LOW_LIMIT)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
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

static int8
HasPlayerBeenArrested(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_WBState == WBSTATE_BUSTED);
	return 0;
}

static int8
ChangeCarLock(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	pVehicle->m_nDoorLock = (eCarLock)ScriptParams[1];
	return 0;
}

static int8
ShakeCamWithPoint(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 4);
	TheCamera.CamShake(ScriptParams[0] / 1000.0f,
		*(float*)&ScriptParams[1],
		*(float*)&ScriptParams[2],
		*(float*)&ScriptParams[3]);
	return 0;
}

static int8
IsCarModel(CRunningScript *script, int32)
{
	return script->IsCarModel();
}

static int8
IsCarDeadInArea2d(CRunningScript *script, int32)
{
	return script->IsCarDeadInArea2D();
}

static int8
IsCarDeadInArea3d(CRunningScript *script, int32)
{
	return script->IsCarDeadInArea3D();
}

static int8
IsCarCrushed(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	script->UpdateCompareFlag(CGarages::HasCarBeenCrushed(ScriptParams[0]));
	return 0;
}

static int8
CreateCarGenerator(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 12);
	ScriptParams[0] = CTheCarGenerators::CreateCarGenerator({
			*(float*)&ScriptParams[0], *(float*)&ScriptParams[1], *(float*)&ScriptParams[2],
			*(float*)&ScriptParams[3]
		},
		{
			ScriptParams[4], (int16)ScriptParams[5], (int16)ScriptParams[6], (uint8)ScriptParams[7],
			(uint8)ScriptParams[8], (uint8)ScriptParams[9], (uint16)ScriptParams[10],
			(uint16)ScriptParams[11]
		});
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SwitchCarGenerator(CRunningScript *script, int32)
{
	return script->SwitchCarGenerator();
}

static int8
AddPagerMessage(CRunningScript *script, int32)
{
	wchar* text = CTheScripts::GetTextByKeyFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 3);
	CUserDisplay::Pager.AddMessage(text, ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
DisplayOnscreenTimer(CRunningScript *script, int32)
{
	return script->DisplayOnscreenTimer();
}

static int8
ClearOnscreenTimer(CRunningScript *script, int32)
{
	return script->ClearOnscreenTimer();
}

static int8
DisplayOnscreenCounter(CRunningScript *script, int32)
{
	script_assert(CTheScripts::ScriptSpace[script->m_nIp] == ARGUMENT_GLOBALVAR);
	script->m_nIp++;
	uint16 counter = CTheScripts::Read2BytesFromScript(&script->m_nIp);
	script->CollectParameters(&script->m_nIp, 1);
	CUserDisplay::OnscnTimer.AddCounter(counter, ScriptParams[0], nil);
	return 0;
}

static int8
ClearOnscreenCounter(CRunningScript *script, int32)
{
	script_assert(CTheScripts::ScriptSpace[script->m_nIp] == ARGUMENT_GLOBALVAR);
	script->m_nIp++;
	CUserDisplay::OnscnTimer.ClearCounter((uint16)CTheScripts::Read2BytesFromScript(&script->m_nIp));
	return 0;
}

static int8
SetZoneCarInfo(CRunningScript *script, int32)
{
	char label[12];
	CTheScripts::ReadTextLabelFromScript(&script->m_nIp, label);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	script->CollectParameters(&script->m_nIp, 16);
	int zone = CTheZones::FindZoneByLabelAndReturnIndex(label);
	if (zone < 0) {
		debug("Couldn't find zone - %s\n", label);
		return 0;
	}
	CTheZones::SetZoneCarInfo(zone, ScriptParams[0], { (int16)ScriptParams[1], (int16)ScriptParams[2], (int16)ScriptParams[3],
		(int16)ScriptParams[4], (int16)ScriptParams[5], (int16)ScriptParams[6], (int16)ScriptParams[7], (int16)ScriptParams[8], 0, 0,
		(int16)ScriptParams[9], (int16)ScriptParams[10], (int16)ScriptParams[11], (int16)ScriptParams[12],
		(int16)ScriptParams[13], (int16)ScriptParams[14], (int16)ScriptParams[15] });
	return 0;
}

static int8
IsCharInZone(CRunningScript *script, int32)
{
	return script->IsCharInZone();
}

static int8
SetCarDensity(CRunningScript *script, int32)
{
	char label[12];
	CTheScripts::ReadTextLabelFromScript(&script->m_nIp, label);
	int16 zone = CTheZones::FindZoneByLabelAndReturnIndex(label);
	script->m_nIp += 8;
	script->CollectParameters(&script->m_nIp, 2);
	if (zone < 0) {
		debug("Couldn't find zone - %s\n", label);
		return 0;
	}
	CTheZones::SetCarDensity(zone, ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
SetPedDensity(CRunningScript *script, int32)
{
	char label[12];
	CTheScripts::ReadTextLabelFromScript(&script->m_nIp, label);
	int16 zone = CTheZones::FindZoneByLabelAndReturnIndex(label);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	script->CollectParameters(&script->m_nIp, 2);
	if (zone < 0) {
		debug("Couldn't find zone - %s\n", label);
		return 0;
	}
	CTheZones::SetPedDensity(zone, ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
PointCameraAtPlayer(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	// ScriptParams[0] is unused.
	TheCamera.TakeControl(nil, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
	return 0;
}

static int8
PointCameraAtCar(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	TheCamera.TakeControl(pVehicle, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
	return 0;
}

static int8
PointCameraAtChar(CRunningScript *script, int32)
{
	return script->PointCameraAtChar();
}

static int8
RestoreCamera(CRunningScript *script, int32)
{
	TheCamera.Restore();
	return 0;
}

static int8
ShakePad(CRunningScript *script, int32)
{
	CPad::GetPad(ScriptParams[0])->StartShake(ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
SetZonePedInfo(CRunningScript *script, int32)
{
	char label[12];
	CTheScripts::ReadTextLabelFromScript(&script->m_nIp, label);
	script->m_nIp += KEY_LENGTH_IN_SCRIPT;
	script->CollectParameters(&script->m_nIp, 10);
	int16 zone = CTheZones::FindZoneByLabelAndReturnIndex(label);
	if (zone < 0) {
		debug("Couldn't find zone - %s\n", label);
		return 0;
	}
	CTheZones::SetZonePedInfo(zone, ScriptParams[0], { (int16)ScriptParams[1], (int16)ScriptParams[2], (int16)ScriptParams[3],
		(int16)ScriptParams[4], (int16)ScriptParams[5], (int16)ScriptParams[6], (int16)ScriptParams[7], (int16)ScriptParams[8], 0, 0, (int16)ScriptParams[9] });
	return 0;
}

static int8
SetTimeScale(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTimer::SetTimeScale(*(float*)&ScriptParams[0]);
	return 0;
}

static int8
IsCarInAir(CRunningScript *script, int32)
{
	return script->IsCarInAir();
}

static int8
SetFixedCameraPosition(CRunningScript *script, int32)
{
	return script->SetFixedCameraPosition();
}

static int8
PointCameraAtPoint(CRunningScript *script, int32)
{
	return script->PointCameraAtPoint();
}

static int8
AddBlipForCarOld(CRunningScript *script, int32)
{
	return script->AddBlipForCarOld();
}

static int8
AddBlipForCharOld(CRunningScript *script, int32)
{
	return script->AddBlipForCharOld();
}

static int8
AddBlipForObjectOld(CRunningScript *script, int32)
{
	return script->AddBlipForObjectOld();
}

static int8
RemoveBlip(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CRadar::ClearBlip(ScriptParams[0]);
	return 0;
}

static int8
ChangeBlipColour(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CRadar::ChangeBlipColour(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
DimBlip(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CRadar::ChangeBlipBrightness(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
AddBlipForCoordOld(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 5);
	CVector pos = *(CVector*)&ScriptParams[0];
	PutOnGroundIfNoHeight(pos);
	// Useless call
	CRadar::GetActualBlipArrayIndex(script->CollectNextParameterWithoutIncreasingPC(script->m_nIp));
	ScriptParams[0] = CRadar::SetCoordBlip(BLIP_COORD, pos, ScriptParams[3], (eBlipDisplay)ScriptParams[4]);
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
ChangeBlipScale(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CRadar::ChangeBlipScale(ScriptParams[0], ScriptParams[1]);
	return 0;
}

static int8
SetFadingColour(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	TheCamera.SetFadeColour(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
DoFade(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	TheCamera.Fade(ScriptParams[0] / 1000.0f, ScriptParams[1]);
	return 0;
}

static int8
GetFadingStatus(CRunningScript *script, int32)
{
	script->UpdateCompareFlag(TheCamera.GetFading());
	return 0;
}

static int8
AddHospitalRestart(CRunningScript *script, int32)
{
	return script->AddHospitalRestart();
}

static int8
AddPoliceRestart(CRunningScript *script, int32)
{
	return script->AddPoliceRestart();
}

static int8
OverrideNextRestart(CRunningScript *script, int32)
{
	CVector pos;
	float angle = CollectRestartPoint(script, pos);
	CRestart::OverrideNextRestart(pos, angle);
	return 0;
}

static int8
DrawShadow(CRunningScript *script, int32)
{
	return script->DrawShadow();
}

static int8
GetPlayerHeading(CRunningScript *script, int32)
{
	return script->GetPlayerHeading();
}

static int8
SetPlayerHeading(CRunningScript *script, int32)
{
	return script->SetPlayerHeading();
}

static int8
GetCharHeading(CRunningScript *script, int32)
{
	return script->GetCharHeading();
}

static int8
SetCharHeading(CRunningScript *script, int32)
{
	return script->SetCharHeading();
}

static int8
GetCarHeading(CRunningScript *script, int32)
{
	return script->GetCarHeading();
}

static int8
SetCarHeading(CRunningScript *script, int32)
{
	return script->SetCarHeading();
}

static int8
GetObjectHeading(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CObject* pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	script_assert(pObject);
	float angle = pObject->GetForward().Heading();
	*(float*)&ScriptParams[0] = CGeneral::LimitAngle(RADTODEG(angle));
	script->StoreParameters(&script->m_nIp, 1);
	return 0;
}

static int8
SetObjectHeading(CRunningScript *script, int32)
{
	return script->SetObjectHeading();
}

static int8
IsPlayerTouchingObject(CRunningScript *script, int32)
{
	return script->IsPlayerTouchingObject();
}

static int8
IsCharTouchingObject(CRunningScript *script, int32)
{
	return script->IsCharTouchingObject();
}

static int8
SetPlayerAmmo(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CWorld::Players[0].m_pPed->SetAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
SetCharAmmo(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 3);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	pPed->SetAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
	return 0;
}

static int8
DeclareMissionFlag(CRunningScript *script, int32)
{
	CTheScripts::OnAMissionFlag = (uint16)CTheScripts::Read2BytesFromScript(&++script->m_nIp);
	return 0;
}

static int8
DeclareMissionFlagForContact(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CTheScripts::OnAMissionForContactFlag[ScriptParams[0]] = (uint16)CTheScripts::Read2BytesFromScript(&++script->m_nIp);
	return 0;
}

static int8
DeclareBaseBriefIdForContact(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CTheScripts::BaseBriefIdForContact[ScriptParams[0]] = ScriptParams[1];
	return 0;
}

static int8
IsPlayerHealthGreater(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
	script->UpdateCompareFlag(pPed->m_fHealth > ScriptParams[1]);
	return 0;
}

static int8
IsCharHealthGreater(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CPed* pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	script_assert(pPed);
	script->UpdateCompareFlag(pPed->m_fHealth > ScriptParams[1]);
	return 0;
}

static int8
IsCarHealthGreater(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(pVehicle->m_fHealth > ScriptParams[1]);
	return 0;
}

static int8
AddBlipForCar(CRunningScript *script, int32)
{
	return script->AddBlipForCar();
}

static int8
AddBlipForChar(CRunningScript *script, int32)
{
	return script->AddBlipForChar();
}

static int8
AddBlipForObject(CRunningScript *script, int32)
{
	return script->AddBlipForObject();
}

static int8
AddBlipForContactPoint(CRunningScript *script, int32)
{
	return script->AddBlipForContactPoint();
}

static int8
AddBlipForCoord(CRunningScript *script, int32)
{
	return script->AddBlipForCoord();
}

static int8
ChangeBlipDisplay(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 2);
	CRadar::ChangeBlipDisplay(ScriptParams[0], (eBlipDisplay)ScriptParams[1]);
	return 0;
}

static int8
AddOneOffSound(CRunningScript *script, int32)
{
	return script->AddOneOffSound();
}

static int8
AddContinuousSound(CRunningScript *script, int32)
{
	return script->AddContinuousSound();
}

static int8
RemoveSound(CRunningScript *script, int32)
{
	return script->RemoveSound();
}

static int8
IsCarStuckOnRoof(CRunningScript *script, int32)
{
	script->CollectParameters(&script->m_nIp, 1);
	CVehicle* pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	script_assert(pVehicle);
	script->UpdateCompareFlag(CTheScripts::UpsideDownCars.HasCarBeenUpsideDownForAWhile(ScriptParams[0]));
	return 0;
}

struct CommandHandler
{
	int32 command;
	int8 (*run)(CRunningScript *script, int32 command);
};

static const CommandHandler Handlers[] = {
	/* Not implemented.
	case COMMAND_SET_CHAR_INVINCIBLE:
	case COMMAND_SET_PLAYER_INVINCIBLE:
	case COMMAND_SET_CHAR_GRAPHIC_TYPE:
	case COMMAND_SET_PLAYER_GRAPHIC_TYPE:
	*/
	{ COMMAND_HAS_PLAYER_BEEN_ARRESTED, HasPlayerBeenArrested },
	/* Not implemented.
	case COMMAND_STOP_CHAR_DRIVING:
	case COMMAND_KILL_CHAR:
	case COMMAND_SET_FAVOURITE_CAR_MODEL_FOR_CHAR:
	case COMMAND_SET_CHAR_OCCUPATION:
	*/
	{ COMMAND_CHANGE_CAR_LOCK, ChangeCarLock },
	{ COMMAND_SHAKE_CAM_WITH_POINT, ShakeCamWithPoint },
	{ COMMAND_IS_CAR_MODEL, IsCarModel },
	/* Not implemented.
	case COMMAND_IS_CAR_REMAP:
	case COMMAND_HAS_CAR_JUST_SUNK:
	case COMMAND_SET_CAR_NO_COLLIDE:
	*/
	{ COMMAND_IS_CAR_DEAD_IN_AREA_2D, IsCarDeadInArea2d },
	{ COMMAND_IS_CAR_DEAD_IN_AREA_3D, IsCarDeadInArea3d },
	/* Not implemented.
	case COMMAND_IS_TRAILER_ATTACHED:
	case COMMAND_IS_CAR_ON_TRAILER:
	case COMMAND_HAS_CAR_GOT_WEAPON:
	case COMMAND_PARK:
	case COMMAND_HAS_PARK_FINISHED:
	case COMMAND_KILL_ALL_PASSENGERS:
	case COMMAND_SET_CAR_BULLETPROOF:
	case COMMAND_SET_CAR_FLAMEPROOF:
	case COMMAND_SET_CAR_ROCKETPROOF:
	case COMMAND_IS_CARBOMB_ACTIVE:
	case COMMAND_GIVE_CAR_ALARM:
	case COMMAND_PUT_CAR_ON_TRAILER:
	*/
	{ COMMAND_IS_CAR_CRUSHED, IsCarCrushed },
	/* Not implemented.
	case COMMAND_CREATE_GANG_CAR:
	*/
	{ COMMAND_CREATE_CAR_GENERATOR, CreateCarGenerator },
	{ COMMAND_SWITCH_CAR_GENERATOR, SwitchCarGenerator },
	{ COMMAND_ADD_PAGER_MESSAGE, AddPagerMessage },
	{ COMMAND_DISPLAY_ONSCREEN_TIMER, DisplayOnscreenTimer },
	{ COMMAND_CLEAR_ONSCREEN_TIMER, ClearOnscreenTimer },
	{ COMMAND_DISPLAY_ONSCREEN_COUNTER, DisplayOnscreenCounter },
	{ COMMAND_CLEAR_ONSCREEN_COUNTER, ClearOnscreenCounter },
	{ COMMAND_SET_ZONE_CAR_INFO, SetZoneCarInfo },
	/* Not implemented.
	case COMMAND_IS_CHAR_IN_GANG_ZONE:
	*/
	{ COMMAND_IS_CHAR_IN_ZONE, IsCharInZone },
	{ COMMAND_SET_CAR_DENSITY, SetCarDensity },
	{ COMMAND_SET_PED_DENSITY, SetPedDensity },
	{ COMMAND_POINT_CAMERA_AT_PLAYER, PointCameraAtPlayer },
	{ COMMAND_POINT_CAMERA_AT_CAR, PointCameraAtCar },
	{ COMMAND_POINT_CAMERA_AT_CHAR, PointCameraAtChar },
	{ COMMAND_RESTORE_CAMERA, RestoreCamera },
	{ COMMAND_SHAKE_PAD, ShakePad },
	{ COMMAND_SET_ZONE_PED_INFO, SetZonePedInfo },
	{ COMMAND_SET_TIME_SCALE, SetTimeScale },
	{ COMMAND_IS_CAR_IN_AIR, IsCarInAir },
	{ COMMAND_SET_FIXED_CAMERA_POSITION, SetFixedCameraPosition },
	{ COMMAND_POINT_CAMERA_AT_POINT, PointCameraAtPoint },
	{ COMMAND_ADD_BLIP_FOR_CAR_OLD, AddBlipForCarOld },
	{ COMMAND_ADD_BLIP_FOR_CHAR_OLD, AddBlipForCharOld },
	{ COMMAND_ADD_BLIP_FOR_OBJECT_OLD, AddBlipForObjectOld },
	{ COMMAND_REMOVE_BLIP, RemoveBlip },
	{ COMMAND_CHANGE_BLIP_COLOUR, ChangeBlipColour },
	{ COMMAND_DIM_BLIP, DimBlip },
	{ COMMAND_ADD_BLIP_FOR_COORD_OLD, AddBlipForCoordOld },
	{ COMMAND_CHANGE_BLIP_SCALE, ChangeBlipScale },
	{ COMMAND_SET_FADING_COLOUR, SetFadingColour },
	{ COMMAND_DO_FADE, DoFade },
	{ COMMAND_GET_FADING_STATUS, GetFadingStatus },
	{ COMMAND_ADD_HOSPITAL_RESTART, AddHospitalRestart },
	{ COMMAND_ADD_POLICE_RESTART, AddPoliceRestart },
	{ COMMAND_OVERRIDE_NEXT_RESTART, OverrideNextRestart },
	{ COMMAND_DRAW_SHADOW, DrawShadow },
	{ COMMAND_GET_PLAYER_HEADING, GetPlayerHeading },
	{ COMMAND_SET_PLAYER_HEADING, SetPlayerHeading },
	{ COMMAND_GET_CHAR_HEADING, GetCharHeading },
	{ COMMAND_SET_CHAR_HEADING, SetCharHeading },
	{ COMMAND_GET_CAR_HEADING, GetCarHeading },
	{ COMMAND_SET_CAR_HEADING, SetCarHeading },
	{ COMMAND_GET_OBJECT_HEADING, GetObjectHeading },
	{ COMMAND_SET_OBJECT_HEADING, SetObjectHeading },
	{ COMMAND_IS_PLAYER_TOUCHING_OBJECT, IsPlayerTouchingObject },
	{ COMMAND_IS_CHAR_TOUCHING_OBJECT, IsCharTouchingObject },
	{ COMMAND_SET_PLAYER_AMMO, SetPlayerAmmo },
	{ COMMAND_SET_CHAR_AMMO, SetCharAmmo },
	/* Not implemented.
	case COMMAND_SET_CAR_AMMO:
	case COMMAND_LOAD_CAMERA_SPLINE:
	case COMMAND_MOVE_CAMERA_ALONG_SPLINE:
	case COMMAND_GET_CAMERA_POSITION_ALONG_SPLINE:
	*/
	{ COMMAND_DECLARE_MISSION_FLAG, DeclareMissionFlag },
	{ COMMAND_DECLARE_MISSION_FLAG_FOR_CONTACT, DeclareMissionFlagForContact },
	{ COMMAND_DECLARE_BASE_BRIEF_ID_FOR_CONTACT, DeclareBaseBriefIdForContact },
	{ COMMAND_IS_PLAYER_HEALTH_GREATER, IsPlayerHealthGreater },
	{ COMMAND_IS_CHAR_HEALTH_GREATER, IsCharHealthGreater },
	{ COMMAND_IS_CAR_HEALTH_GREATER, IsCarHealthGreater },
	{ COMMAND_ADD_BLIP_FOR_CAR, AddBlipForCar },
	{ COMMAND_ADD_BLIP_FOR_CHAR, AddBlipForChar },
	{ COMMAND_ADD_BLIP_FOR_OBJECT, AddBlipForObject },
	{ COMMAND_ADD_BLIP_FOR_CONTACT_POINT, AddBlipForContactPoint },
	{ COMMAND_ADD_BLIP_FOR_COORD, AddBlipForCoord },
	{ COMMAND_CHANGE_BLIP_DISPLAY, ChangeBlipDisplay },
	{ COMMAND_ADD_ONE_OFF_SOUND, AddOneOffSound },
	{ COMMAND_ADD_CONTINUOUS_SOUND, AddContinuousSound },
	{ COMMAND_REMOVE_SOUND, RemoveSound },
	{ COMMAND_IS_CAR_STUCK_ON_ROOF, IsCarStuckOnRoof },
};

static int8
RunCommand(CRunningScript *script, int32 command)
{
	for (const CommandHandler &handler : Handlers) {
		if (handler.command == command)
			return handler.run(script, command);
	}
	script_assert(0);
	return -1;
}

int8 CRunningScript::ProcessCommands300To399(int32 command)
{
	return RunCommand(this, command);
}
