#include "common.h"
#include <time.h>
#include "soundlist.h"
#include "MusicManager.h"
#include "AudioManager.h"
#include "ControllerConfig.h"
#include "Camera.h"
#include "Font.h"
#include "Hud.h"
#include "ModelIndices.h"
#include "Replay.h"
#include "Pad.h"
#include "Text.h"
#include "Timer.h"
#include "World.h"
#include "sampman.h"
#include "ValueTable.h"

#ifdef GTA_PS2
#include <libcdvd.h>
#endif

extern int32 gNumRetunePresses;
extern int32 gRetuneCounter;

static bool
IsLeavingCar(int32 State)
{
	return State == PED_DRAG_FROM_CAR || State == PED_EXIT_CAR || State == PED_ARRESTED;
}

static bool
IsPlayerOutsideCar()
{
	if(!FindPlayerVehicle())
		return true;

	int32 State = FindPlayerPed()->m_nPedState;

	return IsLeavingCar(State);
}

static const ValueRow<int32, bool8> VehiclesWithoutRadio[] = {
	{ MI_FIRETRUCK, FALSE },
	{ MI_AMBULAN, FALSE },
	{ MI_MRWHOOP, FALSE },
	{ MI_PREDATOR, FALSE },
	{ MI_TRAIN, FALSE },
	{ MI_SPEEDER, FALSE },
	{ MI_REEFER, FALSE },
	{ MI_GHOST, FALSE },
};

static bool8
HasPlayerVehicleRadio()
{
	if (FindPlayerVehicle()->GetStatus() == STATUS_WRECKED)
		return FALSE;

	return FindValue<int32, bool8>(VehiclesWithoutRadio, FindPlayerVehicle()->GetModelIndex(), TRUE);
}

bool8
cMusicManager::PlayerInCar()
{
	if(IsPlayerOutsideCar())
		return FALSE;

	if (!FindPlayerVehicle())
		return TRUE;

	return HasPlayerVehicleRadio();
}

static bool
IsRadioSilent(cMusicManager *music)
{
	return music->m_nRadioInCar == NO_TRACK || (CReplay::IsPlayingBack() && !AudioManager.m_bIsPaused);
}

static uint8
GetStationOfPoliceCar(cMusicManager *music)
{
	if (IsRadioSilent(music))
		return POLICE_RADIO;
	return music->m_nRadioInCar;
}

uint8
cMusicManager::GetRadioInCar(void)
{
	if (!m_bIsInitialised) return HEAD_RADIO;
	if (PlayerInCar()) {
		CVehicle *veh = FindPlayerVehicle();
		if (veh != nil){
			if (UsesPoliceRadio(veh))
				return GetStationOfPoliceCar(this);
			else return veh->m_nRadioStation;
		}
	}

	if (IsRadioSilent(this))
		return RADIO_OFF;
	return m_nRadioInCar;
}

void
cMusicManager::SetRadioInCar(uint32 station)
{
	if (m_bIsInitialised) {
		if (!PlayerInCar()) {
			m_nRadioInCar = station;
			return;
		}
		CVehicle *veh = FindPlayerVehicle();
		if (veh == nil) return;
		if (UsesPoliceRadio(veh))
			m_nRadioInCar = station;
		else
			veh->m_nRadioStation = station;
	}
}

static bool
CanScriptSetStation(cMusicManager *manager, uint8 station)
{
	return manager->m_bIsInitialised && station < RADIO_OFF;
}

void
cMusicManager::SetRadioChannelByScript(uint8 station, int32 pos)
{
	if (CanScriptSetStation(this, station)) {
		m_bRadioSetByScript = TRUE;
		m_nRadioStationScript = station;
		m_nRadioPosition = pos == -1 ? -1 : pos % m_aTracks[station].m_nLength;
	}
}


bool8
cMusicManager::UsesPoliceRadio(CVehicle *veh)
{
	switch (veh->GetModelIndex())
	{
	case MI_FBICAR:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_PREDATOR:
	case MI_RHINO:
	case MI_BARRACKS:
		return TRUE;
	}
	return FALSE;
}

static bool
IsUserTrackMissing(CVehicle *veh)
{
	return veh->m_nRadioStation == USERTRACK && !SampleManager.IsMP3RadioChannelAvailable();
}

static void
ReplaceMissingUserTrack(CVehicle *veh)
{
	if (IsUserTrackMissing(veh))
		veh->m_nRadioStation = AudioManager.m_anRandomTable[2] % USERTRACK;
}

uint8
cMusicManager::GetCarTuning()
{
	CVehicle *veh = FindPlayerVehicle();
	if (veh == nil) return RADIO_OFF;
	if (UsesPoliceRadio(veh)) return POLICE_RADIO;
	ReplaceMissingUserTrack(veh);
	return veh->m_nRadioStation;
}

static void
TuneToNextStation(CVehicle *veh)
{
	if (veh->m_nRadioStation == RADIO_OFF)
		veh->m_nRadioStation = HEAD_RADIO;
	else if (veh->m_nRadioStation < USERTRACK)
		++veh->m_nRadioStation;

	if (veh->m_nRadioStation == USERTRACK)
		veh->m_nRadioStation = RADIO_OFF;
}

static void
RetuneForward(CVehicle *veh)
{
	while (gNumRetunePresses) {
		TuneToNextStation(veh);
		--gNumRetunePresses;
	}
}

static void
RetuneCar(CVehicle *veh)
{
	if (veh->m_nRadioStation == RADIO_OFF)
		veh->m_nRadioStation = NUM_RADIOS;
	veh->m_nRadioStation += gNumRetunePresses;
}

#ifdef RADIO_SCROLL_TO_PREV_STATION
static void
TuneToPreviousStation(CVehicle *veh)
{
	if(veh->m_nRadioStation == HEAD_RADIO) {
		veh->m_nRadioStation = RADIO_OFF;
	} else if(veh->m_nRadioStation == RADIO_OFF || veh->m_nRadioStation == NUM_RADIOS) {
		veh->m_nRadioStation = SampleManager.IsMP3RadioChannelAvailable() ? USERTRACK : USERTRACK - 1;
	} else
		veh->m_nRadioStation--;
}

static void
RetuneBack(CVehicle *veh)
{
	while (gNumRetunePresses < 0) {
		TuneToPreviousStation(veh);

		++gNumRetunePresses;
	}
}
#endif

static void
RetuneCarWithMP3s(CVehicle *veh)
{
	RetuneCar(veh);
#ifdef FIX_BUGS
	while (veh->m_nRadioStation > NUM_RADIOS)
		veh->m_nRadioStation -= (NUM_RADIOS + 1);
#endif
	if (veh->m_nRadioStation == NUM_RADIOS)
		veh->m_nRadioStation = RADIO_OFF;
#ifndef FIX_BUGS
	else if (veh->m_nRadioStation > NUM_RADIOS)
		veh->m_nRadioStation -= (NUM_RADIOS + 1);
#endif
}

static void
RetuneByPresses(CVehicle *veh)
{
#ifdef RADIO_SCROLL_TO_PREV_STATION
	if (gNumRetunePresses < 0) {
		RetuneBack(veh);
	} else
#endif
	if (SampleManager.IsMP3RadioChannelAvailable()) {
		RetuneCarWithMP3s(veh);
	} else if (gNumRetunePresses + veh->m_nRadioStation >= USERTRACK) {
		RetuneForward(veh);
	} else
		veh->m_nRadioStation += gNumRetunePresses;
	gNumRetunePresses = 0;
}

uint8
cMusicManager::GetNextCarTuning()
{
	CVehicle *veh = FindPlayerVehicle();
	if (veh == nil) return RADIO_OFF;
	if (UsesPoliceRadio(veh)) return POLICE_RADIO;
	if (gNumRetunePresses != 0) {
		RetuneByPresses(veh);
	}
	return veh->m_nRadioStation;
}

static void
KeepPositionOfPlayingTrack(cMusicManager *manager)
{
	manager->m_aTracks[manager->m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
	manager->m_aTracks[manager->m_nPlayingTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
}

static void
StopPlayingTrack(cMusicManager *manager)
{
	if (manager->m_nPlayingTrack < TOTAL_STREAMED_SOUNDS) {
		KeepPositionOfPlayingTrack(manager);
		SampleManager.SetStreamedVolumeAndPan(0, 63, FALSE);
		SampleManager.StopStreamedFile();
	}
}

static void
SetVolumeOfNewTrack()
{
	SampleManager.SetStreamedVolumeAndPan(AudioManager.ShouldDuckMissionAudio() ? 25 : 100, 63, FALSE);
}

bool8
cMusicManager::ChangeRadioChannel()
{
	if (m_nNextTrack != m_nPlayingTrack) {
		StopPlayingTrack(this);
		if (SampleManager.IsStreamPlaying())
			return FALSE;
		if (!SampleManager.StartStreamedFile(m_nNextTrack, GetTrackStartPos(m_nNextTrack)))
			return FALSE;
		SetVolumeOfNewTrack();
	}
	return TRUE;
}
