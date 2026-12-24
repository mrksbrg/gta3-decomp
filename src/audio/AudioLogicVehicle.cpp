#include "common.h"

#include "AudioManager.h"
#include "audio_enums.h"

#include "Automobile.h"
#include "Boat.h"
#include "DMAudio.h"
#include "Entity.h"
#include "HandlingMgr.h"
#include "ModelIndices.h"
#include "MusicManager.h"
#include "Pad.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Replay.h"
#include "Transmission.h"
#include "Vehicle.h"
#include "Weather.h"
#include "sampman.h"

#ifndef GTA_PS2
#define CHANNEL_PLAYER_VEHICLE_ENGINE m_nActiveSamples
#endif

enum eVehicleModel {
	LANDSTAL,
	IDAHO,
	STINGER,
	LINERUN,
	PEREN,
	SENTINEL,
	PATRIOT,
	FIRETRUK,
	TRASH,
	STRETCH,
	MANANA,
	INFERNUS,
	BLISTA,
	PONY,
	MULE,
	CHEETAH,
	AMBULAN,
	FBICAR,
	MOONBEAM,
	ESPERANT,
	TAXI,
	KURUMA,
	BOBCAT,
	MRWHOOP,
	BFINJECT,
	CORPSE,
	POLICE,
	ENFORCER,
	SECURICA,
	BANSHEE,
	PREDATOR,
	BUS,
	RHINO,
	BARRACKS,
	TRAIN,
	CHOPPER,
	DODO,
	COACH,
	CABBIE,
	STALLION,
	RUMPO,
	RCBANDIT,
	BELLYUP,
	MRWONGS,
	MAFIA,
	YARDIE,
	YAKUZA,
	DIABLOS,
	COLUMB,
	HOODS,
	AIRTRAIN,
	DEADDODO,
	SPEEDER,
	REEFER,
	PANLANT,
	FLATBED,
	YANKEE,
	ESCAPE,
	BORGNINE,
	TOYZ,
	GHOST,
	CAR151,
	CAR152,
	CAR153,
	CAR154,
	CAR155,
	CAR156,
	CAR157,
	CAR158,
	CAR159,
	MAX_CARS
};

enum
{
	OLD_DOOR = 0,
	NEW_DOOR,
	TRUCK_DOOR,
	BUS_DOOR,
};


struct tVehicleSampleData {
	eSfxSample m_nAccelerationSampleIndex;
	uint8 m_nBank;
	eSfxSample m_nHornSample;
	int32 m_nHornFrequency;
	uint8 m_nSirenOrAlarmSample;
	int32 m_nSirenOrAlarmFrequency;
	uint8 m_bDoorType;
};

Const static tVehicleSampleData aVehicleSettings[MAX_CARS] = {
    {SFX_CAR_REV_2, SFX_BANK_PATHFINDER, SFX_CAR_HORN_JEEP, 26513, SFX_CAR_ALARM_1, 9935, NEW_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_56CHEV, 11487, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_8, SFX_BANK_COBRA, SFX_CAR_HORN_PORSCHE, 11025, SFX_CAR_ALARM_1, 10928, NEW_DOOR},
    {SFX_CAR_REV_6, SFX_BANK_TRUCK, SFX_CAR_HORN_TRUCK, 29711, SFX_CAR_ALARM_1, 9935, TRUCK_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_56CHEV, 12893, SFX_CAR_ALARM_1, 8941, OLD_DOOR},
    {SFX_CAR_REV_5, SFX_BANK_MERC, SFX_CAR_HORN_BMW328, 10706, SFX_CAR_ALARM_1, 11922, NEW_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_TRUCK, 29711, SFX_CAR_ALARM_1, 7948, TRUCK_DOOR},
    {SFX_CAR_REV_6, SFX_BANK_TRUCK, SFX_CAR_HORN_TRUCK, 29711, SFX_POLICE_SIREN_SLOW, 11556, TRUCK_DOOR},
    {SFX_CAR_REV_6, SFX_BANK_TRUCK, SFX_CAR_HORN_TRUCK, 31478, SFX_CAR_ALARM_1, 8941, TRUCK_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_BMW328, 9538, SFX_CAR_ALARM_1, 12220, NEW_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_56CHEV, 10842, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_3, SFX_BANK_PORSCHE, SFX_CAR_HORN_BMW328, 12017, SFX_CAR_ALARM_1, 9935, NEW_DOOR},
    {SFX_CAR_REV_2, SFX_BANK_PATHFINDER, SFX_CAR_HORN_JEEP, 22295, SFX_CAR_ALARM_1, 12200, NEW_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_BUS2, 18000, SFX_CAR_ALARM_1, 13400, NEW_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_BUS, 18286, SFX_CAR_ALARM_1, 9935, TRUCK_DOOR},
    {SFX_CAR_REV_3, SFX_BANK_PORSCHE, SFX_CAR_HORN_PORSCHE, 11025, SFX_CAR_ALARM_1, 13600, NEW_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_JEEP, 22295, SFX_AMBULANCE_SIREN_SLOW, 8795, TRUCK_DOOR},
    {SFX_CAR_REV_5, SFX_BANK_MERC, SFX_CAR_HORN_PORSCHE, 9271, SFX_POLICE_SIREN_SLOW, 16168, NEW_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_56CHEV, 12170, SFX_CAR_ALARM_1, 8000, NEW_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_BUS2, 12345, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_2, SFX_BANK_PATHFINDER, SFX_CAR_HORN_BMW328, 10796, SFX_CAR_ALARM_1, 8543, NEW_DOOR},
    {SFX_CAR_REV_5, SFX_BANK_MERC, SFX_CAR_HORN_PORSCHE, 9271, SFX_CAR_ALARM_1, 9935, NEW_DOOR},
    {SFX_CAR_REV_2, SFX_BANK_PATHFINDER, SFX_CAR_HORN_PICKUP, 10924, SFX_CAR_ALARM_1, 9935, NEW_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_PICKUP, 11025, SFX_ICE_CREAM_TUNE, 11025, OLD_DOOR},
    {SFX_CAR_REV_7, SFX_BANK_HOTROD, SFX_CAR_HORN_JEEP, 26513, SFX_CAR_ALARM_1, 9935, NEW_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 26513, SFX_CAR_ALARM_1, 10000, OLD_DOOR},
    {SFX_CAR_REV_5, SFX_BANK_MERC, SFX_CAR_HORN_BMW328, 10706, SFX_POLICE_SIREN_SLOW, 13596, NEW_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_BUS, 17260, SFX_POLICE_SIREN_SLOW, 13000, TRUCK_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_PICKUP, 8670, SFX_CAR_ALARM_1, 9935, TRUCK_DOOR},
    {SFX_CAR_REV_8, SFX_BANK_COBRA, SFX_CAR_HORN_PORSCHE, 10400, SFX_CAR_ALARM_1, 10123, NEW_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 26513, SFX_POLICE_SIREN_SLOW, 13596, OLD_DOOR},
    {SFX_CAR_REV_6, SFX_BANK_TRUCK, SFX_CAR_HORN_BUS2, 11652, SFX_CAR_ALARM_1, 10554, BUS_DOOR},
    {SFX_CAR_REV_6, SFX_BANK_TRUCK, SFX_CAR_HORN_TRUCK, 29711, SFX_CAR_ALARM_1, 8000, TRUCK_DOOR},
    {SFX_CAR_REV_6, SFX_BANK_TRUCK, SFX_CAR_HORN_TRUCK, 28043, SFX_CAR_ALARM_1, 9935, TRUCK_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_0, SFX_CAR_HORN_TRUCK, 29711, SFX_CAR_ALARM_1, 9935, BUS_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_0, SFX_CAR_HORN_JEEP, 26513, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CESNA_IDLE, SFX_BANK_0, SFX_CAR_HORN_JEEP, 26513, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_6, SFX_BANK_TRUCK, SFX_CAR_HORN_BUS, 16291, SFX_CAR_ALARM_1, 7500, BUS_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_56CHEV, 10842, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_56CHEV, 10233, SFX_CAR_ALARM_1, 8935, OLD_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_PICKUP, 8670, SFX_CAR_ALARM_1, 8935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_0, SFX_CAR_HORN_PICKUP, 2000, SFX_CAR_ALARM_1, 17000, OLD_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_5, SFX_BANK_MERC, SFX_CAR_HORN_BMW328, 9003, SFX_CAR_ALARM_1, 9935, NEW_DOOR},
    {SFX_CAR_REV_2, SFX_BANK_PATHFINDER, SFX_CAR_HORN_PORSCHE, 12375, SFX_CAR_ALARM_1, 9935, NEW_DOOR},
    {SFX_CAR_REV_5, SFX_BANK_MERC, SFX_CAR_HORN_BUS2, 15554, SFX_CAR_ALARM_1, 9935, NEW_DOOR},
    {SFX_CAR_REV_7, SFX_BANK_HOTROD, SFX_CAR_HORN_BUS2, 13857, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_7, SFX_BANK_HOTROD, SFX_CAR_HORN_PICKUP, 10924, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, TRUCK_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_0, SFX_CAR_HORN_JEEP, 20143, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_0, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9000, OLD_DOOR},
    {SFX_CAR_REV_6, SFX_BANK_TRUCK, SFX_CAR_HORN_TRUCK, 28043, SFX_CAR_ALARM_1, 9935, TRUCK_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_BUS, 18286, SFX_CAR_ALARM_1, 9935, TRUCK_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_56CHEV, 10842, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_4, SFX_BANK_SPIDER, SFX_CAR_HORN_BUS2, 18000, SFX_CAR_ALARM_1, 13400, NEW_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR},
    {SFX_CAR_REV_1, SFX_BANK_PACARD, SFX_CAR_HORN_JEEP, 21043, SFX_CAR_ALARM_1, 9935, OLD_DOOR}};


enum
{
	VEHICLE_ENGINE_MAX_DIST = 50,
	VEHICLE_ENGINE_BASE_VOLUME = 80,
	VEHICLE_ENGINE_FULL_VOLUME = 120,

	CESNA_IDLE_MAX_DIST = 200,
	CESNA_REV_MAX_DIST = 90,
	CESNA_VOLUME = 80,

	PLAYER_VEHICLE_ENGINE_VOLUME = 85,

	VEHICLE_HORN_MAX_DIST = 40,
	VEHICLE_HORN_VOLUME = 80,

	VEHICLE_SIREN_MAX_DIST = 110,
	VEHICLE_SIREN_VOLUME = 80,

	CAR_BOMB_TICK_MAX_DIST = 40,
	CAR_BOMB_TICK_VOLUME = 60,

	VEHICLE_ONE_SHOT_DOOR_MAX_DIST = 50,
	VEHICLE_ONE_SHOT_DOOR_OPEN_VOLUME = 122,
	VEHICLE_ONE_SHOT_DOOR_CLOSE_VOLUME = 117,

	VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST = 30,
	VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_VOLUME = 60,

	VEHICLE_ONE_SHOT_CAR_JUMP_MAX_DIST = 35,
	VEHICLE_ONE_SHOT_CAR_JUMP_VOLUME = 80,

	VEHICLE_ONE_SHOT_CAR_ENGINE_START_MAX_DIST = 40,
	VEHICLE_ONE_SHOT_CAR_ENGINE_START_VOLUME = 60,

	VEHICLE_ONE_SHOT_CAR_LIGHT_BREAK_VOLUME = 30,

	VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST = 35,
	VEHICLE_ONE_SHOT_CAR_HYDRAULIC_VOLUME = 55,

	VEHICLE_ONE_SHOT_CAR_SPLASH_MAX_DIST = 40,
	VEHICLE_ONE_SHOT_CAR_SPLASH_VOLUME = 55,

	VEHICLE_ONE_SHOT_BOAT_SLOWDOWN_MAX_DIST = 50,

	VEHICLE_ONE_SHOT_TRAIN_DOOR_MAX_DIST = 35,
	VEHICLE_ONE_SHOT_TRAIN_DOOR_VOLUME = 70,

	VEHICLE_ONE_SHOT_CAR_TANK_TURRET_MAX_DIST = 40,
	VEHICLE_ONE_SHOT_CAR_TANK_TURRET_VOLUME = 90,

	VEHICLE_ONE_SHOT_CAR_BOMB_TICK_MAX_DIST = 30,
	VEHICLE_ONE_SHOT_CAR_BOMB_TICK_VOLUME = CAR_BOMB_TICK_VOLUME,

	VEHICLE_ONE_SHOT_PLANE_ON_GROUND_MAX_DIST = 180,
	VEHICLE_ONE_SHOT_PLANE_ON_GROUND_VOLUME = 75,

	VEHICLE_ONE_SHOT_WEAPON_SHOT_FIRED_MAX_DIST = 120,
	VEHICLE_ONE_SHOT_WEAPON_SHOT_FIRED_VOLUME = 65,

	VEHICLE_ONE_SHOT_WEAPON_HIT_VEHICLE_MAX_DIST = 40,
	VEHICLE_ONE_SHOT_WEAPON_HIT_VEHICLE_VOLUME = 90,

	VEHICLE_ONE_SHOT_BOMB_ARMED_MAX_DIST = 50,
	VEHICLE_ONE_SHOT_BOMB_ARMED_VOLUME = 50,

	VEHICLE_ONE_SHOT_WATER_FALL_MAX_DIST = 40,
	VEHICLE_ONE_SHOT_WATER_FALL_VOLUME = 90,

	VEHICLE_ONE_SHOT_SPLATTER_MAX_DIST = 40,
	VEHICLE_ONE_SHOT_SPLATTER_VOLUME = 55,

	VEHICLE_ONE_SHOT_CAR_PED_COLLISION_MAX_DIST = 40,

	BOAT_ENGINE_MAX_DIST = 50,
	BOAT_ENGINE_REEFER_IDLE_VOLUME = 50,
	BOAT_ENGINE_REEFER_ACCEL_MIN_VOLUME = 15,
	BOAT_ENGINE_REEFER_ACCEL_VOLUME_MULT = 100,

	BOAT_ENGINE_LOW_ACCEL_VOLUME = 45,
	BOAT_ENGINE_HIGH_ACCEL_MIN_VOLUME = 15,
	BOAT_ENGINE_HIGH_ACCEL_VOLUME_MULT = 105,
};

static void
LeaveFrontEndMusicAfterPause(cAudioManager *audio)
{
	if (audio->m_bWasPaused) {
		MusicManager.StopFrontEndTrack();
		MusicManager.ChangeMusicMode(MUSICMODE_GAME);
	}
}

static bool
IsOnFootOutsideCar(CPlayerPed *playerPed)
{
	return !playerPed->EnteringCar() && !playerPed->bInVehicle;
}

void
cAudioManager::ProcessSpecial()
{
	if (m_bIsPaused) {
		if (!m_bWasPaused) {
			MusicManager.ChangeMusicMode(MUSICMODE_FRONTEND);
#ifdef GTA_PS2
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_FRONT_END_MENU) == LOADING_STATUS_NOT_LOADED)
				SampleManager.LoadSampleBank(SFX_BANK_FRONT_END_MENU);
#else
			SampleManager.SetEffectsFadeVolume(MAX_VOLUME);
			SampleManager.SetMusicFadeVolume(MAX_VOLUME);
#endif
		}
#ifdef GTA_PS2
		else {
			int8 isBankLoaded = SampleManager.IsSampleBankLoaded(SFX_BANK_FRONT_END_MENU);
			if (isBankLoaded != -1 && isBankLoaded == LOADING_STATUS_NOT_LOADED) // what a useless -1 check
				SampleManager.LoadSampleBank(SFX_BANK_FRONT_END_MENU);
		}
#endif
	} else {
		LeaveFrontEndMusicAfterPause(this);
		CPlayerPed *playerPed = FindPlayerPed();
		if (playerPed) {
			if(IsOnFootOutsideCar(playerPed))
				SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
#ifdef GTA_PS2
			else {
				int8 isBankLoaded = SampleManager.IsSampleBankLoaded(aVehicleSettings[playerPed->m_pMyVehicle->GetModelIndex() - MI_FIRST_VEHICLE].m_nBank);
				if (isBankLoaded != -1 && isBankLoaded == LOADING_STATUS_NOT_LOADED) { // again, useless -1 check
					if (playerPed->m_pMyVehicle->GetType() == ENTITY_TYPE_VEHICLE // no shit, what else could it be?
						&& playerPed->m_pMyVehicle->IsCar())
						SampleManager.LoadSampleBank(aVehicleSettings[playerPed->m_pMyVehicle->GetModelIndex() - MI_FIRST_VEHICLE].m_nBank);
				}
			}
#endif
		}
	}
}

bool8 bPlayerJustEnteredCar;

Const static bool8 HornPattern[8][44] = {
    {FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE,
     FALSE, TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  FALSE, FALSE, FALSE, FALSE},
    {FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  TRUE,
     TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE},
    {FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE,
     FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  TRUE,  TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, FALSE},
    {FALSE, FALSE, TRUE, TRUE, TRUE, TRUE,  TRUE,  FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE,
     TRUE,  TRUE,  TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE, FALSE},
    {FALSE, FALSE, TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  TRUE,  FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
     FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE},
    {FALSE, FALSE, TRUE,  TRUE,  TRUE,  FALSE, FALSE, FALSE, TRUE,  TRUE,  TRUE,  FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE,
     FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE},
    {FALSE, FALSE, TRUE, TRUE, TRUE,  TRUE,  FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE, FALSE, FALSE, TRUE, TRUE, TRUE, FALSE, FALSE, TRUE,  TRUE,
     TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, TRUE,  TRUE, TRUE, TRUE, TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE,  TRUE,  FALSE, FALSE},
    {FALSE, FALSE, TRUE,  TRUE,  TRUE, TRUE, FALSE, FALSE, TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, TRUE, TRUE,  TRUE,  TRUE,  TRUE,  TRUE,
     FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE,  TRUE,  TRUE, TRUE, TRUE, TRUE, TRUE, TRUE,  TRUE,  TRUE,  TRUE, FALSE, FALSE, FALSE, FALSE, FALSE},
};

static void
ProcessWetRoadAndSkidding(cAudioManager *audio, cVehicleParams &params)
{
	if (CWeather::WetRoads > 0.0f)
		audio->ProcessWetRoadNoise(params);
	audio->ProcessVehicleSkidding(params);
}

static void
ProcessFullSizeCar(cAudioManager *audio, cVehicleParams &params)
{
	if (!audio->ProcessVehicleRoadNoise(params))
		return;
	if (params.m_nIndex == DODO) {
		ProcessWetRoadAndSkidding(audio, params);
	} else {
		audio->ProcessReverseGear(params);
		ProcessWetRoadAndSkidding(audio, params);
		audio->ProcessVehicleHorn(params);
		audio->ProcessVehicleSirenOrAlarm(params);
		if (audio->UsesReverseWarning(params.m_nIndex))
			audio->ProcessVehicleReverseWarning(params);
		if (audio->HasAirBrakes(params.m_nIndex))
			audio->ProcessAirBrakes(params);
	}
	audio->ProcessCarBombTick(params);
	audio->ProcessVehicleEngine(params);
	audio->ProcessEngineDamage(params);
	audio->ProcessVehicleDoors(params);
}

static float
FindForwardSpeed(CVehicle *veh)
{
	if (veh->GetStatus() == STATUS_SIMPLE)
		return veh->AutoPilot.m_fMaxTrafficSpeed * 0.02f;
	return DotProduct(veh->m_vecMoveSpeed, veh->GetForward());
}

static void
ProcessCar(cAudioManager *audio, cVehicleParams &params)
{
	audio->UpdateGasPedalAudio((CAutomobile *)params.m_pVehicle);
	if (params.m_nIndex == RCBANDIT)
		audio->ProcessModelCarEngine(params);
	else
		ProcessFullSizeCar(audio, params);
	audio->ProcessVehicleOneShots(params);
	((CAutomobile *)params.m_pVehicle)->m_fVelocityChangeForAudio = params.m_fVelocityChange;
}

void
cAudioManager::ProcessVehicle(CVehicle *veh)
{
	cVehicleParams params;

	m_sQueueSample.m_vecPos = veh->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_pVehicle = veh;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pTransmission = veh->pHandling != nil ? &veh->pHandling->Transmission : nil;
	params.m_nIndex = veh->GetModelIndex() - MI_FIRST_VEHICLE;
	params.m_fVelocityChange = FindForwardSpeed(veh);
	switch (params.m_pVehicle->m_vehType) {
	case VEHICLE_TYPE_CAR:
		ProcessCar(this, params);
		break;
	case VEHICLE_TYPE_BOAT:
		ProcessBoatEngine(params);
		ProcessBoatMovingOverWater(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_TRAIN:
		ProcessTrainNoise(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_HELI:
		ProcessHelicopter(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_PLANE:
		ProcessPlane(params);
		ProcessVehicleOneShots(params);
		break;
	default:
		break;
	}
	ProcessRainOnVehicle(params);
}

static float
FindFourWheelDriveTraction(CAutomobile *automobile)
{
	float traction = 0.0f;
	for (uint8 i = 0; i < ARRAY_SIZE(automobile->m_aWheelState); i++) {
		if (automobile->m_aWheelState[i] == WHEEL_STATE_SPINNING)
			traction += 0.05f;
	}
	return traction;
}

static float
FindFrontWheelDriveTraction(CAutomobile *automobile)
{
	float traction = 0.0f;

	if (automobile->m_aWheelState[CARWHEEL_FRONT_LEFT] == WHEEL_STATE_SPINNING)
		traction += 0.1f;
	if (automobile->m_aWheelState[CARWHEEL_FRONT_RIGHT] == WHEEL_STATE_SPINNING)
		traction += 0.1f;

	return traction;
}

static float
FindSpinningWheelTraction(CAutomobile *automobile, cTransmission *transmission)
{
	float traction = 0.0f;

	switch (transmission->nDriveType) {
	case '4':
		traction = FindFourWheelDriveTraction(automobile);
		break;
	case 'F':
		traction = FindFrontWheelDriveTraction(automobile);
		break;
	case 'R':
		if (automobile->m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SPINNING)
			traction += 0.1f;
		if (automobile->m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SPINNING)
			traction += 0.1f;
		break;
	default:
		break;
	}

	return traction;
}

static float
FindTraction(cVehicleParams &params, CAutomobile *automobile, cTransmission *transmission)
{
	float traction = 0.0f;

	if (automobile->bIsHandbrakeOn) {
		if (params.m_fVelocityChange == 0.0f)
			traction = 0.9f;
	} else if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE) {
		traction = 0.0f;
	} else {
		traction = FindSpinningWheelTraction(automobile, transmission);
	}

	return traction;
}

static bool
IsPullingAway(cVehicleParams &params, CAutomobile *automobile, cTransmission *transmission, float traction)
{
	return traction == 0.0f && automobile->GetStatus() != STATUS_SIMPLE &&
	       params.m_fVelocityChange < transmission->Gears[1].fShiftUpVelocity;
}

static float
FindEngineModificator(cVehicleParams &params, CAutomobile *automobile, cTransmission *transmission, uint8 currentGear, float traction)
{
	float relativeGearChange;
	float modificator;

	if (transmission->fMaxVelocity > 0.0f) {
		if (currentGear > 0) {
			relativeGearChange =
				Min(1.0f, (params.m_fVelocityChange - transmission->Gears[currentGear].fShiftDownVelocity) / transmission->fMaxVelocity * 2.5f);
			if (IsPullingAway(params, automobile, transmission, traction)) {
				traction = 0.7f;
			}
			modificator = traction * automobile->m_fGasPedalAudio * 0.95f + (1.0f - traction) * relativeGearChange;
		} else
			modificator =
				Min(1.0f, 1.0f - Abs((params.m_fVelocityChange - transmission->Gears[0].fShiftDownVelocity) / transmission->fMaxReverseVelocity));
	}
	else
		modificator = 0.0f;

	return modificator;
}

static uint32
SetVehicleEngineSample(cAudioManager *audio, cVehicleParams &params, CAutomobile *automobile, float modificator, uint32 freq)
{
	if (automobile->GetStatus() == STATUS_SIMPLE) {
		if (modificator < 0.02f) {
			audio->m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nBank - CAR_SFX_BANKS_OFFSET + SFX_CAR_IDLE_1;
			freq = modificator * 10000 + 22050;
			audio->m_sQueueSample.m_nCounter = 52;
		} else {
			audio->m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nAccelerationSampleIndex;
			audio->m_sQueueSample.m_nCounter = 2;
		}
	} else {
		if (automobile->m_fGasPedal < 0.05f) {
			audio->m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nBank - CAR_SFX_BANKS_OFFSET + SFX_CAR_IDLE_1;
			freq = modificator * 10000 + 22050;
			audio->m_sQueueSample.m_nCounter = 52;
		} else {
			audio->m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nAccelerationSampleIndex;
			audio->m_sQueueSample.m_nCounter = 2;
		}
	}

	return freq;
}

static float
UpdateGasPedalAudioInAir(CAutomobile *automobile)
{
	if (automobile->m_nDriveWheelsOnGround > 0)
		automobile->m_fGasPedalAudio *= 0.4f;

	return automobile->m_fGasPedalAudio;
}

static uint8
FindVehicleEngineVolume(float modificator)
{
	uint8 Vol;

	if (modificator < 0.75f)
		Vol = modificator / 0.75f * (VEHICLE_ENGINE_FULL_VOLUME-VEHICLE_ENGINE_BASE_VOLUME) + VEHICLE_ENGINE_BASE_VOLUME;
	else
		Vol = VEHICLE_ENGINE_FULL_VOLUME;

	return Vol;
}

static uint8
FindOtherVehicleEngineVolume(cVehicleParams &params, CAutomobile *automobile, float &modificator, uint32 &freq)
{
	cTransmission *transmission;
	uint8 currentGear;
	uint8 Vol;
	float traction = 0.0f;

	transmission = params.m_pTransmission;
	if (transmission != nil) {
		currentGear = params.m_pVehicle->m_nCurrentGear;
		if (automobile->m_nWheelsOnGround > 0) {
			traction = FindTraction(params, automobile, transmission);
			modificator = FindEngineModificator(params, automobile, transmission, currentGear, traction);
		} else {
			modificator = UpdateGasPedalAudioInAir(automobile);
		}
		if (currentGear == 0 && automobile->m_nWheelsOnGround > 0)
			freq = 13000 * modificator + 14000;
		else
			freq = 1200 * currentGear + 18000 * modificator + 14000;
		Vol = FindVehicleEngineVolume(modificator);
	} else {
		modificator = 0.0f;
		Vol = VEHICLE_ENGINE_BASE_VOLUME;
	}

	return Vol;
}

static bool8
IsTruckEngineSample(uint32 sampleIndex)
{
	return sampleIndex == SFX_CAR_IDLE_6 || sampleIndex == SFX_CAR_REV_6;
}

static bool8
IsWreckOfPlayer(CVehicle *veh)
{
	return FindPlayerVehicle() == veh && veh->GetStatus() == STATUS_WRECKED;
}

bool8
cAudioManager::ProcessVehicleEngine(cVehicleParams& params)
{
	CAutomobile *automobile;
#ifdef FIX_BUGS
	uint32 freq = 0; // uninitialized variable
#else
	uint32 freq;
#endif
	uint8 Vol;
	float modificator;

	if (!(params.m_fDistance < SQR(VEHICLE_ENGINE_MAX_DIST)))
		return FALSE;

	if (IsWreckOfPlayer(params.m_pVehicle)) {
		SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
		return TRUE;
	}
	if (!params.m_pVehicle->bEngineOn)
		return TRUE;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	automobile = (CAutomobile *)params.m_pVehicle;
	if (params.m_nIndex == DODO)
		ProcessCesna(params);
	else if (FindPlayerVehicle() == automobile)
		ProcessPlayersVehicleEngine(params, automobile);
	else {
		Vol = FindOtherVehicleEngineVolume(params, automobile, modificator, freq);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, VEHICLE_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			freq = SetVehicleEngineSample(this, params, automobile, modificator, freq);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = freq + 100 * m_sQueueSample.m_nEntityIndex % 1000;
			if (IsTruckEngineSample(m_sQueueSample.m_nSampleIndex))
				m_sQueueSample.m_nFrequency >>= 1;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(Vol);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 6.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ENGINE_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 8;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
	return TRUE;
}

void
cAudioManager::UpdateGasPedalAudio(CAutomobile *automobile)
{
	float gasPedal = Abs(automobile->m_fGasPedal);
	float gasPedalAudio = automobile->m_fGasPedalAudio;

	if (gasPedalAudio < gasPedal)
		automobile->m_fGasPedalAudio = Min(gasPedalAudio + 0.09f, gasPedal);
	else
		automobile->m_fGasPedalAudio = Max(gasPedalAudio - 0.07f, gasPedal);
}

void
cAudioManager::PlayerJustGotInCar()
{
	if (m_bIsInitialised)
		bPlayerJustEnteredCar = TRUE;
}

void
cAudioManager::PlayerJustLeftCar(void)
{
	// UNUSED: This is a perfectly empty function.
}

void
cAudioManager::AddPlayerCarSample(uint8 Vol, uint32 freq, uint32 sample, uint8 bank, uint8 counter, bool8 bLooping)
{
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, VEHICLE_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = counter;
		m_sQueueSample.m_nSampleIndex = sample;
#ifdef GTA_PS2
		m_sQueueSample.m_nBankIndex = bank;
#else
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
#endif // GTA_PS2
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_nFrequency = freq;
		if (bLooping) {
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_nFramesToPlay = 8;
		} else
			m_sQueueSample.m_nLoopCount = 1;
		SET_EMITTING_VOLUME(Vol);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 6.0f;
		m_sQueueSample.m_MaxDistance = VEHICLE_ENGINE_MAX_DIST;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
}

static void
PlayPlayersCesna(cAudioManager *audio)
{
	static uint8 nAccel = 0;

	if (Pads[0].GetAccelerate() > 0) {
		if (nAccel < 60)
			nAccel++;
	} else
		if (nAccel > 0)
			nAccel--;
	audio->AddPlayerCarSample(PLAYER_VEHICLE_ENGINE_VOLUME * (60 - nAccel) / 60 + 20, 8500 * nAccel / 60 + 17000, SFX_CESNA_IDLE, SFX_BANK_0, 52, TRUE);
	audio->AddPlayerCarSample(PLAYER_VEHICLE_ENGINE_VOLUME * nAccel / 60 + 20, 8500 * nAccel / 60 + 17000, SFX_CESNA_REV, SFX_BANK_0, 2, TRUE);
}

void
cAudioManager::ProcessCesna(cVehicleParams& params)
{
#ifdef THIS_IS_STUPID
	((CAutomobile *)params.m_pVehicle)->Damage.GetEngineStatus();
#endif

	if (FindPlayerVehicle() == params.m_pVehicle) {
		if (params.m_nIndex == DODO) {
			PlayPlayersCesna(this);
		}
		return;
	}
	if (params.m_nIndex == DODO) {
		AddPlayerCarSample(PLAYER_VEHICLE_ENGINE_VOLUME + 20, 17000, SFX_CESNA_IDLE, SFX_BANK_0, 52, TRUE);
		return;
	}
	if (!(params.m_fDistance < SQR(CESNA_IDLE_MAX_DIST)))
		return;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	m_sQueueSample.m_nVolume = ComputeVolume(CESNA_VOLUME, CESNA_IDLE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nCounter = 52;
		m_sQueueSample.m_nSampleIndex = SFX_CESNA_IDLE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_nFrequency = 12500;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_nFramesToPlay = 8;
		SET_EMITTING_VOLUME(CESNA_VOLUME);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 8.0f;
		m_sQueueSample.m_MaxDistance = CESNA_IDLE_MAX_DIST;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
	if (!(params.m_fDistance < SQR(CESNA_REV_MAX_DIST)))
		return;

	m_sQueueSample.m_nVolume = ComputeVolume(CESNA_VOLUME, CESNA_REV_MAX_DIST, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return;

	m_sQueueSample.m_nCounter = 2;
	m_sQueueSample.m_nSampleIndex = SFX_CESNA_REV;
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 0;
	m_sQueueSample.m_nFrequency = 25000;
	m_sQueueSample.m_nLoopCount = 0;
	m_sQueueSample.m_nFramesToPlay = 4;
	SET_EMITTING_VOLUME(CESNA_VOLUME);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	m_sQueueSample.m_fSpeedMultiplier = 8.0f;
	m_sQueueSample.m_MaxDistance = CESNA_REV_MAX_DIST;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
}

static bool
IsOnlyRevving(cVehicleParams &params, CAutomobile *automobile, int16 accelerateState, uint8 currentGear, bool8 lostTraction)
{
	return accelerateState < 150 || automobile->m_nWheelsOnGround == 0 || automobile->bIsHandbrakeOn || lostTraction ||
	       currentGear < 2 && params.m_fVelocityChange - automobile->m_fVelocityChangeForAudio < 0.01f;
}

static bool
HasNoGrip(CAutomobile *automobile, bool8 lostTraction)
{
	return automobile->m_nWheelsOnGround == 0 || automobile->bIsHandbrakeOn || lostTraction;
}

static bool
HasLostFrontAndRearGrip(CAutomobile *automobile)
{
	return (automobile->m_aWheelState[CARWHEEL_FRONT_LEFT] != WHEEL_STATE_NORMAL || automobile->m_aWheelState[CARWHEEL_FRONT_RIGHT] != WHEEL_STATE_NORMAL) &&
	       (automobile->m_aWheelState[CARWHEEL_REAR_LEFT] != WHEEL_STATE_NORMAL || automobile->m_aWheelState[CARWHEEL_REAR_RIGHT] != WHEEL_STATE_NORMAL);
}

static uint8
CountSlippingWheels(CAutomobile *automobile)
{
	uint8 wheelInUseCounter = 0;
	for (uint8 i = 0; i < ARRAY_SIZE(automobile->m_aWheelState); i++) {
		if (automobile->m_aWheelState[i] != WHEEL_STATE_NORMAL)
			wheelInUseCounter++;
	}
	return wheelInUseCounter;
}

static bool
HasLostRearGrip(CAutomobile *automobile)
{
	return (automobile->m_aWheelState[CARWHEEL_REAR_LEFT] != WHEEL_STATE_NORMAL) || (automobile->m_aWheelState[CARWHEEL_REAR_RIGHT] != WHEEL_STATE_NORMAL);
}

static bool8
HasLostTraction(CAutomobile *automobile, cTransmission *transmission)
{
	bool8 lostTraction = FALSE;

	switch (transmission->nDriveType)
	{
	case '4':
		if (CountSlippingWheels(automobile) > 2)
			lostTraction = TRUE;
		break;
	case 'F':
		if (HasLostFrontAndRearGrip(automobile))
			lostTraction = TRUE;
		break;
	case 'R':
		if (HasLostRearGrip(automobile))
			lostTraction = TRUE;
		break;
	default:
		break;
	}

	return lostTraction;
}

static bool
HasJustLostGrip(CAutomobile *automobile, bool8 lostTraction, bool8 bLostTractionLastFrame, bool8 bHandbrakeOnLastFrame)
{
	return automobile->m_nWheelsOnGround == 0 && automobile->m_nDriveWheelsOnGround > 0 ||
	       (automobile->bIsHandbrakeOn && !bHandbrakeOnLastFrame || lostTraction && !bLostTractionLastFrame) && automobile->m_nWheelsOnGround > 0;
}

static bool
IsLosingLoad(cVehicleParams &params, CAutomobile *automobile, bool8 lostTraction)
{
	return automobile->m_nWheelsOnGround == 0 || automobile->bIsHandbrakeOn || lostTraction ||
	       params.m_fVelocityChange < 0.01f && automobile->m_fGasPedalAudio > 0.2f;
}

static bool
MustStopCruising(cVehicleParams &params, CAutomobile *automobile, int16 accelerateState, uint8 currentGear, bool8 lostTraction)
{
	return accelerateState < 150 || automobile->m_nWheelsOnGround == 0 || automobile->bIsHandbrakeOn || lostTraction ||
		currentGear < params.m_pTransmission->nNumberOfGears - 1;
}

static int
FindSlopeFreqModifier(cVehicleParams &params, bool8 slowingDown)
{
	float time;
	int freqModifier;

	if (params.m_fVelocityChange != 0.0f) {
		time = params.m_pVehicle->m_vecMoveSpeed.z / params.m_fVelocityChange;
		if (time > 0.0f)
			freqModifier = -(Min(0.2f, time) * 3000 * 5);
		else
			freqModifier = -(Max(-0.2f, time) * 3000 * 5);
		if (slowingDown)
			freqModifier = -freqModifier;
	} else
		freqModifier = 0;

	return freqModifier;
}

static void
UpdateCruising(cVehicleParams &params, CAutomobile *automobile, int16 accelerateState, uint32 &nCruising)
{
	if (accelerateState < 220 || params.m_fVelocityChange + 0.001f < automobile->m_fVelocityChangeForAudio) {
		if (nCruising > 3)
			nCruising--;
	} else
		if (nCruising < 800)
			nCruising++;
}

static float
FindSlowingGasPedalAudio(cVehicleParams &params, CAutomobile *automobile, bool8 lostTraction)
{
	float gasPedalAudio;

	if (HasNoGrip(automobile, lostTraction))
		gasPedalAudio = automobile->m_fGasPedalAudio;
	else
		gasPedalAudio = Min(1.0f, params.m_fVelocityChange / params.m_pTransmission->fMaxReverseVelocity);

	gasPedalAudio = Max(0.0f, gasPedalAudio);

	return gasPedalAudio;
}

static int32
LowerFreqForTruck(int32 freq, uint8 engineSoundType)
{
	if (engineSoundType == SFX_BANK_TRUCK)
		freq >>= 1;
	return freq;
}

static int
FindRevvingFreqWithoutGrip(CAutomobile *automobile, bool8 justLostGrip, uint8 &vol)
{
	if (justLostGrip)
		automobile->m_fGasPedalAudio *= 0.6f;
	vol = (25 * automobile->m_fGasPedalAudio) + 60;
	return (15000 * automobile->m_fGasPedalAudio) + 14000;
}

static void
PlayFingerOffAccel(cAudioManager *audio, float gasPedalAudio, uint32 soundOffset, uint8 engineSoundType)
{
	int32 freq;

	if (gasPedalAudio > 0.05f) {
		freq = (5000 * (gasPedalAudio - 0.05f) / 0.95f) + 19000;
		freq = LowerFreqForTruck(freq, engineSoundType);
		audio->AddPlayerCarSample((25 * (gasPedalAudio - 0.05f) / 0.95f) + 40, freq, (soundOffset + SFX_CAR_FINGER_OFF_ACCEL_1), engineSoundType, 63,
		                   FALSE);
	}
}

static int16
FindAccelerateState(CAutomobile *automobile)
{
#ifdef FIX_BUGS // fix acceleration sound on exiting the vehicle
	if (CReplay::IsPlayingBack() || FindPlayerPed()->GetPedState() == PED_EXIT_CAR)
#else
	if (CReplay::IsPlayingBack())
#endif
		return 255 * Clamp(automobile->m_fGasPedal, 0.0f, 1.0f);
	return Pads[0].GetAccelerate();
}

void
cAudioManager::ProcessPlayersVehicleEngine(cVehicleParams& params, CAutomobile *automobile)
{
	static int32 GearFreqAdj[] = {6000, 6000, 3400, 1200, 0, -1000};

	cTransmission *transmission;
	float relativeVelocityChange;
	float accelerationMultipler;
	int baseFreq;
	uint8 vol;
	int32 freq;

	int freqModifier;
	uint32 soundOffset;
	uint8 engineSoundType;
	int16 accelerateState;
	bool8 channelUsed;
	uint8 currentGear;
	float gasPedalAudio;
	CVector pos;
	bool8 justLostGrip;
	bool8 slowingDown;

	static int16 LastAccel = 0;
	static int16 LastBrake = 0;
	static uint8 CurrentPretendGear = 1;
	static bool8 bLostTractionLastFrame = FALSE;
	static bool8 bHandbrakeOnLastFrame = FALSE;
	static uint32 nCruising = 0;
	static bool8 bAccelSampleStopped = TRUE;

	bool8 lostTraction = FALSE;
	bool8 processedAccelSampleStopped = FALSE;
	if (bPlayerJustEnteredCar) {
		bAccelSampleStopped = TRUE;
		bPlayerJustEnteredCar = FALSE;
		nCruising = 0;
		LastAccel = 0;
		bLostTractionLastFrame = FALSE;
		LastBrake = 0;
		bHandbrakeOnLastFrame = FALSE;
		CurrentPretendGear = 1;
	}
	accelerateState = FindAccelerateState(automobile);

	slowingDown = params.m_fVelocityChange < -0.001f;
	channelUsed = SampleManager.GetChannelUsedFlag(CHANNEL_PLAYER_VEHICLE_ENGINE);
	transmission = params.m_pTransmission;
	relativeVelocityChange = 2.0f * params.m_fVelocityChange / transmission->fMaxVelocity;

	accelerationMultipler = Clamp(relativeVelocityChange, 0.0f, 1.0f);
	gasPedalAudio = accelerationMultipler;
	currentGear = params.m_pVehicle->m_nCurrentGear;

	lostTraction = HasLostTraction(automobile, transmission);

	freqModifier = FindSlopeFreqModifier(params, slowingDown);

	engineSoundType = aVehicleSettings[params.m_nIndex].m_nBank;
	soundOffset = 3 * (engineSoundType - CAR_SFX_BANKS_OFFSET);
	if (accelerateState > 0) {
		if (nCruising > 0) {
PlayCruising:
			bAccelSampleStopped = TRUE;
			if (MustStopCruising(params, automobile, accelerateState, currentGear, lostTraction)) {
				nCruising = 0;
			} else {
				UpdateCruising(params, automobile, accelerateState, nCruising);
				freq = 27 * nCruising + freqModifier + 22050;
				freq = LowerFreqForTruck(freq, engineSoundType);
				AddPlayerCarSample(PLAYER_VEHICLE_ENGINE_VOLUME, freq, (soundOffset + SFX_CAR_AFTER_ACCEL_1), engineSoundType, 64, TRUE);
			}
		} else {
			if (IsOnlyRevving(params, automobile, accelerateState, currentGear, lostTraction)) { // here could be used abs
				justLostGrip = HasJustLostGrip(automobile, lostTraction, bLostTractionLastFrame, bHandbrakeOnLastFrame);
				if (HasNoGrip(automobile, lostTraction)) {
					freqModifier = 0;
					baseFreq = FindRevvingFreqWithoutGrip(automobile, justLostGrip, vol);
				} else {
					baseFreq = (8000 * accelerationMultipler) + 16000;
					vol = (25 * accelerationMultipler) + 60;
					automobile->m_fGasPedalAudio = accelerationMultipler;
				}
				freq = freqModifier + baseFreq;
				freq = LowerFreqForTruck(freq, engineSoundType);
				if (channelUsed) {
					SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
					bAccelSampleStopped = TRUE;
				}
				AddPlayerCarSample(vol, freq, (engineSoundType - CAR_SFX_BANKS_OFFSET + SFX_CAR_REV_1), SFX_BANK_0, 2, TRUE);
			} else {
				TranslateEntity(&m_sQueueSample.m_vecPos, &pos);
#ifndef EXTERNAL_3D_SOUND
				m_sQueueSample.m_nPan = ComputePan(m_sQueueSample.m_fDistance, &pos);
#endif
				if (bAccelSampleStopped) {
					if (CurrentPretendGear != 1 || currentGear != 2)
						CurrentPretendGear = Max(1, currentGear - 1);
					processedAccelSampleStopped = TRUE;
					bAccelSampleStopped = FALSE;
				}

				if (!channelUsed) {
					if (!processedAccelSampleStopped) {
						if (CurrentPretendGear < params.m_pTransmission->nNumberOfGears - 1)
							CurrentPretendGear++;
						else {
							nCruising = 1;
							goto PlayCruising;
						}
					}

#ifdef GTA_PS2
					SampleManager.InitialiseChannel(CHANNEL_PLAYER_VEHICLE_ENGINE, soundOffset + SFX_CAR_ACCEL_1, SFX_BANK_0);
#else
					if (!SampleManager.InitialiseChannel(CHANNEL_PLAYER_VEHICLE_ENGINE, soundOffset + SFX_CAR_ACCEL_1, SFX_BANK_0))
						return;
#endif
					SampleManager.SetChannelLoopCount(CHANNEL_PLAYER_VEHICLE_ENGINE, 1);
#ifndef GTA_PS2
					SampleManager.SetChannelLoopPoints(CHANNEL_PLAYER_VEHICLE_ENGINE, 0, -1);
#endif
				}

#ifdef EXTERNAL_3D_SOUND
				SampleManager.SetChannelEmittingVolume(CHANNEL_PLAYER_VEHICLE_ENGINE, PLAYER_VEHICLE_ENGINE_VOLUME);
				SampleManager.SetChannel3DPosition(CHANNEL_PLAYER_VEHICLE_ENGINE, pos.x, pos.y, pos.z);
				SampleManager.SetChannel3DDistances(CHANNEL_PLAYER_VEHICLE_ENGINE, VEHICLE_ENGINE_MAX_DIST, VEHICLE_ENGINE_MAX_DIST / 4.0f);
#else
				
				SampleManager.SetChannelVolume(CHANNEL_PLAYER_VEHICLE_ENGINE, ComputeVolume(PLAYER_VEHICLE_ENGINE_VOLUME, VEHICLE_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance));
				SampleManager.SetChannelPan(CHANNEL_PLAYER_VEHICLE_ENGINE, m_sQueueSample.m_nPan);
#endif
				freq = GearFreqAdj[CurrentPretendGear] + freqModifier + 22050;
				freq = LowerFreqForTruck(freq, engineSoundType);
#ifdef USE_TIME_SCALE_FOR_AUDIO
				SampleManager.SetChannelFrequency(CHANNEL_PLAYER_VEHICLE_ENGINE, freq * CTimer::GetTimeScale());
#else
				SampleManager.SetChannelFrequency(CHANNEL_PLAYER_VEHICLE_ENGINE, freq);
#endif
				if (!channelUsed) {
#if GTA_VERSION >= GTA3_PC_10
					SampleManager.SetChannelReverbFlag(CHANNEL_PLAYER_VEHICLE_ENGINE, m_bDynamicAcousticModelingStatus != FALSE);
#else
					SampleManager.SetChannelReverbFlag(CHANNEL_PLAYER_VEHICLE_ENGINE, TRUE);
#endif
					SampleManager.StartChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
				}
			}
		}
	} else {
		if (slowingDown) {
			if (channelUsed) {
				SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
				bAccelSampleStopped = TRUE;
			}
			gasPedalAudio = FindSlowingGasPedalAudio(params, automobile, lostTraction);
			automobile->m_fGasPedalAudio = gasPedalAudio;
		} else if (LastAccel > 0) {
			if (channelUsed) {
				SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
				bAccelSampleStopped = TRUE;
			}
			nCruising = 0;
			if (IsLosingLoad(params, automobile, lostTraction)) {
				automobile->m_fGasPedalAudio *= 0.6f;
				gasPedalAudio = automobile->m_fGasPedalAudio;
			}
			PlayFingerOffAccel(this, gasPedalAudio, soundOffset, engineSoundType);
		}
		freq = (10000 * gasPedalAudio) + 22050;
		freq = LowerFreqForTruck(freq, engineSoundType);
		AddPlayerCarSample(110 - (40 * gasPedalAudio), freq, (engineSoundType - CAR_SFX_BANKS_OFFSET + SFX_CAR_IDLE_1), SFX_BANK_0, 52, TRUE);

		CurrentPretendGear = Max(1, currentGear);
	}
	LastAccel = accelerateState;

	bHandbrakeOnLastFrame = !!automobile->bIsHandbrakeOn;
	bLostTractionLastFrame = lostTraction;
}

static bool8
AdvanceHornPattern(cAudioManager *audio, CVehicle *veh)
{
	veh->m_nCarHornTimer = Min(44, veh->m_nCarHornTimer);
	if (veh->m_nCarHornTimer == 44)
		veh->m_nCarHornPattern = (audio->m_FrameCounter + audio->m_sQueueSample.m_nEntityIndex) & 7;
	return HornPattern[veh->m_nCarHornPattern][44 - veh->m_nCarHornTimer];
}

static bool8
IsSirenUsedAsHorn(cAudioManager *audio, cVehicleParams &params)
{
	return params.m_pVehicle->m_bSirenOrAlarm && audio->UsesSirenSwitching(params.m_nIndex);
}

bool8
cAudioManager::ProcessVehicleHorn(cVehicleParams& params)
{
	if (!(params.m_fDistance < SQR(VEHICLE_HORN_MAX_DIST)))
		return FALSE;

	if (IsSirenUsedAsHorn(this, params) || params.m_pVehicle->GetModelIndex() == MI_MRWHOOP)
		return TRUE;

	if (params.m_pVehicle->m_nCarHornTimer > 0) {
		if (params.m_pVehicle->GetStatus() != STATUS_PLAYER) {
			if (!AdvanceHornPattern(this, params.m_pVehicle))
				return TRUE;
		}

		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(VEHICLE_HORN_VOLUME, VEHICLE_HORN_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 4;
			m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nHornSample;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nHornFrequency;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(VEHICLE_HORN_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 5.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_HORN_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
	}
	return TRUE;
}

bool8
cAudioManager::UsesSiren(uint32 model)
{
	switch (model) {
	case FIRETRUK:
	case AMBULAN:
	case FBICAR:
	case POLICE:
	case ENFORCER:
	case PREDATOR:
		return TRUE;
	default:
		return FALSE;
	}
}

bool8
cAudioManager::UsesSirenSwitching(uint32 model)
{
	switch (model) {
	case AMBULAN:
	case POLICE:
	case ENFORCER:
	case PREDATOR:
		return TRUE;
	default:
		return FALSE;
	}
}

static void
SetFastSirenSample(cAudioManager *audio, cVehicleParams &params)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_SIREN_FAST;
	if (params.m_nIndex == FBICAR)
		audio->m_sQueueSample.m_nFrequency = 16113;
	else
		audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SIREN_FAST);
	audio->m_sQueueSample.m_nCounter = 60;
}

static bool8
IsSirenFast(cAudioManager *audio, cVehicleParams &params)
{
	return audio->UsesSiren(params.m_nIndex) && params.m_pVehicle->m_nCarHornTimer > 0 && params.m_nIndex != FIRETRUK;
}

bool8
cAudioManager::ProcessVehicleSirenOrAlarm(cVehicleParams& params)
{
	if (!(params.m_fDistance < SQR(VEHICLE_SIREN_MAX_DIST)))
		return FALSE;

	CVehicle *veh = params.m_pVehicle;
	if (!(veh->m_bSirenOrAlarm || veh->IsAlarmOn()))
		return TRUE;

	CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	m_sQueueSample.m_nVolume = ComputeVolume(VEHICLE_SIREN_VOLUME, VEHICLE_SIREN_MAX_DIST, m_sQueueSample.m_fDistance);
	if (!(m_sQueueSample.m_nVolume > 0))
		return TRUE;

	m_sQueueSample.m_nCounter = 5;
	if (UsesSiren(params.m_nIndex) && params.m_pVehicle->GetStatus() == STATUS_ABANDONED)
		return TRUE;

	if (IsSirenFast(this, params)) {
		SetFastSirenSample(this, params);
	} else {
		m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nSirenOrAlarmSample;
		m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nSirenOrAlarmFrequency;
	}
	m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 1;
	m_sQueueSample.m_nLoopCount = 0;
	SET_EMITTING_VOLUME(VEHICLE_SIREN_VOLUME);
	SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
	m_sQueueSample.m_fSpeedMultiplier = 7.0f;
	m_sQueueSample.m_MaxDistance = VEHICLE_SIREN_MAX_DIST;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_nFramesToPlay = 5;
	m_sQueueSample.m_bReverb = TRUE;
	SET_SOUND_REFLECTION(FALSE);
	AddSampleToRequestedQueue();
	return TRUE;
}

bool8
cAudioManager::UsesReverseWarning(uint32 model)
{
	return model == LINERUN || model == FIRETRUK || model == TRASH || model == BUS || model == COACH;
}

bool8
cAudioManager::HasAirBrakes(uint32 model)
{
	return model == LINERUN || model == FIRETRUK || model == TRASH || model == BUS || model == COACH;
}

bool8
cAudioManager::ProcessCarBombTick(cVehicleParams& params)
{
	CAutomobile *automobile;

	if (params.m_fDistance < SQR(CAR_BOMB_TICK_MAX_DIST)) {
		automobile = (CAutomobile *)params.m_pVehicle;
		if (automobile->bEngineOn && automobile->m_bombType == CARBOMB_TIMEDACTIVE) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(CAR_BOMB_TICK_VOLUME, CAR_BOMB_TICK_MAX_DIST, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 35;
				m_sQueueSample.m_nSampleIndex = SFX_COUNTDOWN;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COUNTDOWN);
				m_sQueueSample.m_nLoopCount = 0;
				SET_EMITTING_VOLUME(CAR_BOMB_TICK_VOLUME);
				SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = CAR_BOMB_TICK_MAX_DIST;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bReverb = TRUE;
				SET_SOUND_REFLECTION(FALSE);
				AddSampleToRequestedQueue();
			}
		}
		return TRUE;
	}
	return FALSE;
}

static uint32
FindDoorOpenSample(uint8 doorType)
{
	switch (doorType) {
	case OLD_DOOR:
		return SFX_OLD_CAR_DOOR_OPEN;
	case NEW_DOOR:
	default:
		return SFX_NEW_CAR_DOOR_OPEN;
	case TRUCK_DOOR:
		return SFX_TRUCK_DOOR_OPEN;
	case BUS_DOOR:
		return SFX_AIR_BRAKES;
	}
}

static uint32
FindDoorCloseSample(uint8 doorType)
{
	switch (doorType) {
	case OLD_DOOR:
		return SFX_OLD_CAR_DOOR_CLOSE;
	case NEW_DOOR:
	default:
		return SFX_NEW_CAR_DOOR_CLOSE;
	case TRUCK_DOOR:
		return SFX_TRUCK_DOOR_CLOSE;
	case BUS_DOOR:
		return SFX_AIR_BRAKES;
	}
}

static void
SetupPedCommentsAboutVehicle(cAudioManager *audio, cVehicleParams &params, uint16 sound)
{
	cPedParams pedParams;
	pedParams.m_bDistanceCalculated = params.m_bDistanceCalculated;
	pedParams.m_fDistance = params.m_fDistance;
	audio->SetupPedComments(pedParams, sound);
}

static void
SetDoorFrequencyAndRange(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(audio->m_sQueueSample.m_nSampleIndex);
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 5);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_DOOR_MAX_DIST;
}

static uint8
TakeCounterAndAdvance(uint8 &counter, uint8 first, uint8 last)
{
	uint8 taken = counter++;
	if (counter > last)
		counter = first;
	return taken;
}

static uint32
FindHydraulicFrequency(int16 event)
{
	if (event == SOUND_CAR_HYDRAULIC_1)
		return 15600;
	return 13118;
}

static void
SetLooping(tSound &sample, bool8 bLoop)
{
	if (bLoop) {
		sample.m_nLoopCount = 0;
		sample.m_bStatic = FALSE;
	} else {
		sample.m_nLoopCount = 1;
		sample.m_bStatic = TRUE;
	}
}

static void
SetBombTickSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_BOMB_BEEP;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 80;
	audio->m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BOMB_BEEP);
	audio->m_sQueueSample.m_nPriority = 3;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_BOMB_TICK_MAX_DIST;
}

static void
SetBrokenLightSample(cAudioManager *audio)
{
	audio->m_sQueueSample.m_nSampleIndex = SFX_GLASS_SHARD_1;
	audio->m_sQueueSample.m_nBankIndex = SFX_BANK_0;
	audio->m_sQueueSample.m_nCounter = 37;
	audio->m_sQueueSample.m_nFrequency = 9 * SampleManager.GetSampleBaseFrequency(SFX_GLASS_SHARD_1) / 10;
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 3);
	audio->m_sQueueSample.m_nPriority = 5;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST;
}

static float
SetHydraulicsSample(cAudioManager *audio)
{
	float maxDist;
	audio->m_sQueueSample.m_nFrequency += audio->RandomDisplacement(audio->m_sQueueSample.m_nFrequency >> 3);
	audio->m_sQueueSample.m_nPriority = 5;
	audio->m_sQueueSample.m_fSpeedMultiplier = 0.0f;
	audio->m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST;
	maxDist = SQR(VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST);
	return maxDist;
}

void
cAudioManager::ProcessVehicleOneShots(cVehicleParams& params)
{
	int16 event;
	uint8 Vol;
	float eventRelVol;
	float eventVol;
	bool8 bLoop;
	float maxDist;

	static uint8 WaveIndex = 41;
	static uint8 GunIndex = 53;

	for (uint16 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		bLoop = FALSE;
		SET_SOUND_REFLECTION(FALSE);
		event = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i];
		switch (event) {
		case SOUND_CAR_WINDSHIELD_CRACK:
			maxDist = SQR(VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST);
			m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 68;
			Vol = m_anRandomTable[1] % 30 + VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_VOLUME;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST;
			break;
		case SOUND_CAR_DOOR_OPEN_BONNET:
		case SOUND_CAR_DOOR_OPEN_BUMPER:
		case SOUND_CAR_DOOR_OPEN_FRONT_LEFT:
		case SOUND_CAR_DOOR_OPEN_FRONT_RIGHT:
		case SOUND_CAR_DOOR_OPEN_BACK_LEFT:
		case SOUND_CAR_DOOR_OPEN_BACK_RIGHT:
			maxDist = SQR(VEHICLE_ONE_SHOT_DOOR_MAX_DIST);
			Vol = m_anRandomTable[1] % (MAX_VOLUME - VEHICLE_ONE_SHOT_DOOR_CLOSE_VOLUME) + VEHICLE_ONE_SHOT_DOOR_CLOSE_VOLUME;
			m_sQueueSample.m_nSampleIndex = FindDoorOpenSample(aVehicleSettings[params.m_nIndex].m_bDoorType);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
#ifdef THIS_IS_STUPID
			m_sQueueSample.m_nCounter = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] + 10;
#else
			m_sQueueSample.m_nCounter = event + 10;
#endif
			SetDoorFrequencyAndRange(this);
			SET_SOUND_REFLECTION(TRUE);
			break;
		case SOUND_CAR_DOOR_CLOSE_BONNET:
		case SOUND_CAR_DOOR_CLOSE_BUMPER:
		case SOUND_CAR_DOOR_CLOSE_FRONT_LEFT:
		case SOUND_CAR_DOOR_CLOSE_FRONT_RIGHT:
		case SOUND_CAR_DOOR_CLOSE_BACK_LEFT:
		case SOUND_CAR_DOOR_CLOSE_BACK_RIGHT:
			maxDist = SQR(VEHICLE_ONE_SHOT_DOOR_MAX_DIST);
			Vol = m_anRandomTable[2] % (MAX_VOLUME - VEHICLE_ONE_SHOT_DOOR_OPEN_VOLUME) + VEHICLE_ONE_SHOT_DOOR_OPEN_VOLUME;
			m_sQueueSample.m_nSampleIndex = FindDoorCloseSample(aVehicleSettings[params.m_nIndex].m_bDoorType);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
#ifdef THIS_IS_STUPID
			m_sQueueSample.m_nCounter = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] + 22;
#else
			m_sQueueSample.m_nCounter = event + 22;
#endif
			SetDoorFrequencyAndRange(this);
			SET_SOUND_REFLECTION(TRUE);
			break;
		case SOUND_CAR_ENGINE_START: 
			Vol = VEHICLE_ONE_SHOT_CAR_ENGINE_START_VOLUME;
			maxDist = SQR(VEHICLE_ONE_SHOT_CAR_ENGINE_START_MAX_DIST);
			m_sQueueSample.m_nSampleIndex = SFX_CAR_STARTER;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 33;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_STARTER);
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_ENGINE_START_MAX_DIST;
			SET_SOUND_REFLECTION(TRUE);
			break;
		case SOUND_WEAPON_HIT_VEHICLE:
			m_sQueueSample.m_nSampleIndex = m_anRandomTable[m_sQueueSample.m_nEntityIndex % ARRAY_SIZE(m_anRandomTable)] % 6 + SFX_BULLET_CAR_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 34;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_WEAPON_HIT_VEHICLE_MAX_DIST;
			maxDist = SQR(VEHICLE_ONE_SHOT_WEAPON_HIT_VEHICLE_MAX_DIST);
			Vol = m_anRandomTable[3] % 20 + VEHICLE_ONE_SHOT_WEAPON_HIT_VEHICLE_VOLUME;
			break;
		case SOUND_BOMB_TIMED_ACTIVATED:
		case SOUND_55:
		case SOUND_BOMB_ONIGNITION_ACTIVATED:
		case SOUND_BOMB_TICK:
			m_sQueueSample.m_nSampleIndex = SFX_ARM_BOMB;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 36;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ARM_BOMB);
			m_sQueueSample.m_nPriority = 0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_BOMB_ARMED_MAX_DIST;
			SET_SOUND_REFLECTION(TRUE);
			Vol = VEHICLE_ONE_SHOT_BOMB_ARMED_VOLUME;
			maxDist = SQR(VEHICLE_ONE_SHOT_BOMB_ARMED_MAX_DIST);
			break;
		case SOUND_CAR_LIGHT_BREAK:
			SetBrokenLightSample(this);
			maxDist = SQR(VEHICLE_ONE_SHOT_WINDSHIELD_CRACK_MAX_DIST);
			Vol = m_anRandomTable[4] % 10 + VEHICLE_ONE_SHOT_CAR_LIGHT_BREAK_VOLUME;
			break;
		case SOUND_PLANE_ON_GROUND: 
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_LAND_WHEELS;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 81;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_LAND_WHEELS);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_PLANE_ON_GROUND_MAX_DIST;
			maxDist = SQR(VEHICLE_ONE_SHOT_PLANE_ON_GROUND_MAX_DIST);
			Vol = m_anRandomTable[4] % 25 + VEHICLE_ONE_SHOT_PLANE_ON_GROUND_VOLUME;
			break;
		case SOUND_CAR_JERK: 
			m_sQueueSample.m_nSampleIndex = SFX_SHAG_SUSPENSION;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 87;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHAG_SUSPENSION);
			maxDist = SetHydraulicsSample(this);
			Vol = m_anRandomTable[1] % 15 + VEHICLE_ONE_SHOT_CAR_HYDRAULIC_VOLUME;
			break;
		case SOUND_CAR_HYDRAULIC_1:
		case SOUND_CAR_HYDRAULIC_2:
			m_sQueueSample.m_nFrequency = FindHydraulicFrequency(event);
			m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_FAST_MOVE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 51;
			maxDist = SetHydraulicsSample(this);
			Vol = m_anRandomTable[0] % 15 + VEHICLE_ONE_SHOT_CAR_HYDRAULIC_VOLUME;
			break;
		case SOUND_CAR_HYDRAULIC_3:
			m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_SLOW_MOVE_LOOP;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 86;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SUSPENSION_SLOW_MOVE_LOOP);
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST;
			m_sQueueSample.m_nFramesToPlay = 7;
			bLoop = TRUE;
			maxDist = SQR(VEHICLE_ONE_SHOT_CAR_HYDRAULIC_MAX_DIST);
			Vol = m_anRandomTable[0] % 15 + VEHICLE_ONE_SHOT_CAR_HYDRAULIC_VOLUME;
			break;
		case SOUND_WATER_FALL:
			m_sQueueSample.m_nSampleIndex = SFX_SPLASH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 15;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 16000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_WATER_FALL_MAX_DIST;
			maxDist = SQR(VEHICLE_ONE_SHOT_WATER_FALL_MAX_DIST);
			SET_SOUND_REFLECTION(TRUE);
			Vol = m_anRandomTable[4] % 20 + VEHICLE_ONE_SHOT_WATER_FALL_VOLUME;
			break;
		case SOUND_CAR_BOMB_TICK:
			SetBombTickSample(this);
			maxDist = SQR(VEHICLE_ONE_SHOT_CAR_BOMB_TICK_MAX_DIST);
			SET_SOUND_REFLECTION(TRUE);
			Vol = VEHICLE_ONE_SHOT_CAR_BOMB_TICK_VOLUME;
			break;
		case SOUND_CAR_SPLASH:
			eventVol = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if (eventVol <= 300)
				continue;
			if (eventVol > 1200)
				m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] = 1200;
			eventRelVol = (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] - 300) / (1200 - 300);
			m_sQueueSample.m_nSampleIndex = (m_anRandomTable[0] % 2) + SFX_BOAT_SPLASH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = TakeCounterAndAdvance(WaveIndex, 41, 46);
			m_sQueueSample.m_nFrequency = (7000 * eventRelVol) + 6000;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_SPLASH_MAX_DIST;
			Vol = (VEHICLE_ONE_SHOT_CAR_SPLASH_VOLUME * eventRelVol);
			maxDist = SQR(VEHICLE_ONE_SHOT_CAR_SPLASH_MAX_DIST);
			break;
		case SOUND_BOAT_SLOWDOWN:
			m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_THUMB_OFF;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 47;
			m_sQueueSample.m_nFrequency = RandomDisplacement(600) + SampleManager.GetSampleBaseFrequency(SFX_POLICE_BOAT_THUMB_OFF);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_BOAT_SLOWDOWN_MAX_DIST;
			Vol = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			maxDist = SQR(VEHICLE_ONE_SHOT_BOAT_SLOWDOWN_MAX_DIST);
			break;
		case SOUND_CAR_JUMP:
		{
			static uint8 iWheelIndex = 82;
			Vol = Max(VEHICLE_ONE_SHOT_CAR_JUMP_VOLUME, 2 * (100 * m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]));
			maxDist = SQR(VEHICLE_ONE_SHOT_CAR_JUMP_MAX_DIST);
			m_sQueueSample.m_nSampleIndex = SFX_TYRE_BUMP;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = TakeCounterAndAdvance(iWheelIndex, 82, 85);
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BUMP);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			if (params.m_nIndex == RCBANDIT) {
				m_sQueueSample.m_nFrequency <<= 1;
				Vol >>= 1;
			}
			m_sQueueSample.m_nPriority = 6;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_JUMP_MAX_DIST;
			break;
		}
		case SOUND_WEAPON_SHOT_FIRED:
			Vol = m_anRandomTable[2];
			maxDist = SQR(VEHICLE_ONE_SHOT_WEAPON_SHOT_FIRED_MAX_DIST);
			m_sQueueSample.m_nSampleIndex = SFX_UZI_LEFT;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = TakeCounterAndAdvance(GunIndex, 53, 58);
			Vol = Vol % 15 + VEHICLE_ONE_SHOT_WEAPON_SHOT_FIRED_VOLUME;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_UZI_LEFT);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_WEAPON_SHOT_FIRED_MAX_DIST;
			break;
		case SOUND_TRAIN_DOOR_CLOSE:
		case SOUND_TRAIN_DOOR_OPEN:
			m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 59;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 11025;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 5.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_TRAIN_DOOR_MAX_DIST;
			maxDist = SQR(VEHICLE_ONE_SHOT_TRAIN_DOOR_MAX_DIST);
			Vol = m_anRandomTable[1] % 20 + VEHICLE_ONE_SHOT_TRAIN_DOOR_VOLUME;
			break;
		case SOUND_SPLATTER:
		{
			static uint8 CrunchOffset = 0;
			m_sQueueSample.m_nSampleIndex = CrunchOffset + SFX_PED_CRUNCH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 48;
			m_sQueueSample.m_nFrequency = RandomDisplacement(600) + SampleManager.GetSampleBaseFrequency(SFX_PED_CRUNCH_1);
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_SPLATTER_MAX_DIST;
			CrunchOffset++;
			maxDist = SQR(VEHICLE_ONE_SHOT_SPLATTER_MAX_DIST);
			Vol = m_anRandomTable[4] % 20 + VEHICLE_ONE_SHOT_SPLATTER_VOLUME;
			CrunchOffset %= 2;
			SET_SOUND_REFLECTION(TRUE);
			break;
		}
		case SOUND_CAR_PED_COLLISION:
			eventVol = Min(20.0f, m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]);
			Vol = (eventVol / 20 * MAX_VOLUME);
			if (Vol == 0)
				continue;

			m_sQueueSample.m_nSampleIndex = (m_anRandomTable[2] % 4) + SFX_FIGHT_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 50;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex) >> 1;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_PED_COLLISION_MAX_DIST;
			maxDist = SQR(VEHICLE_ONE_SHOT_CAR_PED_COLLISION_MAX_DIST);
			break;
		case SOUND_PED_HELI_PLAYER_FOUND:
			SetupPedCommentsAboutVehicle(this, params, SOUND_PED_HELI_PLAYER_FOUND);
			continue;
		case SOUND_PED_BODYCAST_HIT:
			SetupPedCommentsAboutVehicle(this, params, SOUND_PED_BODYCAST_HIT);
			continue;
		case SOUND_CAR_TANK_TURRET_ROTATE:
			eventVol = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if (eventVol > 96.0f / 2500.0f)
				eventVol = 96.0f / 2500.0f;
			m_sQueueSample.m_nSampleIndex = SFX_TANK_TURRET;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 79;
			m_sQueueSample.m_nFrequency = (3000 * eventVol / (96.0f / 2500.0f)) + 9000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_MaxDistance = VEHICLE_ONE_SHOT_CAR_TANK_TURRET_MAX_DIST;
			Vol = (37 * eventVol / (96.0f / 2500.0f)) + VEHICLE_ONE_SHOT_CAR_TANK_TURRET_VOLUME;
			maxDist = SQR(VEHICLE_ONE_SHOT_CAR_TANK_TURRET_MAX_DIST);
			bLoop = TRUE;
			break;
		default:
			continue;
		}
		if (!(params.m_fDistance < maxDist))
			continue;

		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(Vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (!(m_sQueueSample.m_nVolume > 0))
			continue;

		SetLooping(m_sQueueSample, bLoop);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		SET_EMITTING_VOLUME(Vol);
		m_sQueueSample.m_bReverb = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		AddSampleToRequestedQueue();
	}
}

static uint8
SetReeferEngineFreqFromGas(CBoat *boat, cAudioManager *audio)
{
	float gasPedal;
	uint8 Vol;
	gasPedal = Abs(boat->m_fGasPedal);
	if (gasPedal > 0.0f) {
		Vol = (BOAT_ENGINE_REEFER_ACCEL_VOLUME_MULT * gasPedal) + BOAT_ENGINE_REEFER_ACCEL_MIN_VOLUME;
		audio->m_sQueueSample.m_nFrequency = (3000 * gasPedal) + 6000;
		if (!boat->bPropellerInWater)
			audio->m_sQueueSample.m_nFrequency = 11 * audio->m_sQueueSample.m_nFrequency / 10;
	} else {
		audio->m_sQueueSample.m_nFrequency = 6000;
		Vol = BOAT_ENGINE_REEFER_ACCEL_MIN_VOLUME;
	}
	return Vol;
}

static uint8
SetReeferEngineFreq(cAudioManager *audio, cVehicleParams &params, CBoat *boat)
{
	float padRelativeAccerate;
	float padAccelerate;
	uint8 Vol;

	if (FindPlayerVehicle() == params.m_pVehicle) {
		padAccelerate = Max(Pads[0].GetAccelerate(), Pads[0].GetBrake());
		padRelativeAccerate = padAccelerate / 255.0f;
		Vol = (BOAT_ENGINE_REEFER_ACCEL_VOLUME_MULT * padRelativeAccerate) + BOAT_ENGINE_REEFER_ACCEL_MIN_VOLUME;
		audio->m_sQueueSample.m_nFrequency = (3000 * padRelativeAccerate) + 6000;
		if (!boat->bPropellerInWater)
			audio->m_sQueueSample.m_nFrequency = 11 * audio->m_sQueueSample.m_nFrequency / 10;
	} else {
		Vol = SetReeferEngineFreqFromGas(boat, audio);
	}

	return Vol;
}

static void
SetBoatAccelSample(CBoat *boat, cAudioManager *audio)
{
	if (!boat->m_bIsAnchored)
		audio->m_sQueueSample.m_nFrequency = 11 * audio->m_sQueueSample.m_nFrequency / 10;
	audio->m_sQueueSample.m_nCounter = 40;
	audio->m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_ACCEL;
}

static uint8
SetOtherBoatEngineSample(cAudioManager *audio, CBoat *boat)
{
	float gasPedal;
	uint8 Vol;

	gasPedal = Abs(boat->m_fGasPedal);
	if (gasPedal > 0.0f) {
		Vol = (BOAT_ENGINE_HIGH_ACCEL_VOLUME_MULT * gasPedal) + BOAT_ENGINE_HIGH_ACCEL_MIN_VOLUME;
		audio->m_sQueueSample.m_nFrequency = (4000 * gasPedal) + 8000;
		SetBoatAccelSample(boat, audio);
	} else {
		audio->m_sQueueSample.m_nFrequency = 11025;
		Vol = BOAT_ENGINE_LOW_ACCEL_VOLUME;
		audio->m_sQueueSample.m_nCounter = 39;
		audio->m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_IDLE;
	}

	return Vol;
}

static uint8
SetPlayersBoatEngineSample(cAudioManager *audio, CBoat *boat)
{
	float padAccelerate;
	uint8 Vol;
	float oneShotVol;

	static uint16 LastAccel = 0;
	static uint8 LastVol = 0;

	padAccelerate = Max(Pads[0].GetAccelerate(), Pads[0].GetBrake());
	if (padAccelerate <= 20) {
		Vol = BOAT_ENGINE_LOW_ACCEL_VOLUME - BOAT_ENGINE_LOW_ACCEL_VOLUME * padAccelerate / 40;
		audio->m_sQueueSample.m_nFrequency = 100 * padAccelerate + 11025;
		audio->m_sQueueSample.m_nCounter = 39;
		audio->m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_IDLE;
		if (LastAccel > 20) {
			oneShotVol = LastVol;
			audio->PlayOneShot(audio->m_sQueueSample.m_nEntityIndex, SOUND_BOAT_SLOWDOWN, oneShotVol);
		}
	} else {
		Vol = BOAT_ENGINE_HIGH_ACCEL_VOLUME_MULT * padAccelerate / 255 + BOAT_ENGINE_HIGH_ACCEL_MIN_VOLUME;
		audio->m_sQueueSample.m_nFrequency = 4000 * padAccelerate / 255 + 8000;
		SetBoatAccelSample(boat, audio);
	}
	LastVol = Vol;
	LastAccel = padAccelerate;

	return Vol;
}

static uint8
SetFastBoatEngineSample(cAudioManager *audio, cVehicleParams &params, CBoat *boat)
{
	if (FindPlayerVehicle() == params.m_pVehicle)
		return SetPlayersBoatEngineSample(audio, boat);
	return SetOtherBoatEngineSample(audio, boat);
}

bool8
cAudioManager::ProcessBoatEngine(cVehicleParams& params)
{
	CBoat *boat;
	uint8 Vol;

	if (!(params.m_fDistance < SQR(BOAT_ENGINE_MAX_DIST)))
		return FALSE;

	boat = (CBoat *)params.m_pVehicle;
	if (params.m_nIndex == REEFER) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(BOAT_ENGINE_REEFER_IDLE_VOLUME, BOAT_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 39;
			m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE;
			m_sQueueSample.m_nFrequency = 10386;
			m_sQueueSample.m_nFrequency += (m_sQueueSample.m_nEntityIndex << 16) % 1000;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nLoopCount = 0;
			SET_EMITTING_VOLUME(BOAT_ENGINE_REEFER_IDLE_VOLUME);
			SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = BOAT_ENGINE_MAX_DIST;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 7;
			m_sQueueSample.m_bReverb = TRUE;
			SET_SOUND_REFLECTION(FALSE);
			AddSampleToRequestedQueue();
		}
		Vol = SetReeferEngineFreq(this, params, boat);
		m_sQueueSample.m_nCounter = 40;
		m_sQueueSample.m_nSampleIndex = SFX_POLICE_BOAT_ACCEL;
	} else {
		Vol = SetFastBoatEngineSample(this, params, boat);
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
	}
	m_sQueueSample.m_nVolume = ComputeVolume(Vol, BOAT_ENGINE_MAX_DIST, m_sQueueSample.m_fDistance);
	if (m_sQueueSample.m_nVolume > 0) {
		m_sQueueSample.m_nFrequency += (m_sQueueSample.m_nEntityIndex << 16) % 1000;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nLoopCount = 0;
		SET_EMITTING_VOLUME(Vol);
		SET_LOOP_OFFSETS(m_sQueueSample.m_nSampleIndex)
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_MaxDistance = BOAT_ENGINE_MAX_DIST;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nFramesToPlay = 7;
		m_sQueueSample.m_bReverb = TRUE;
		SET_SOUND_REFLECTION(FALSE);
		AddSampleToRequestedQueue();
	}
	return TRUE;
}

void
cAudioManager::ProcessPlane(cVehicleParams& params)
{
	switch (params.m_nIndex) {
	case AIRTRAIN:
		ProcessJumbo(params);
		break;
	case DEADDODO:
		ProcessCesna(params);
		break;
	default:
		debug("Plane Model Id is %d\n, ", params.m_pVehicle->GetModelIndex());
		break;
	}
}
