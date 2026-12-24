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

bool8
cMusicManager::PlayerInCar()
{
	if(!FindPlayerVehicle())
		return FALSE;

	int32 State = FindPlayerPed()->m_nPedState;

	if(IsLeavingCar(State))
		return FALSE;

	if (!FindPlayerVehicle())
		return TRUE;

	if (FindPlayerVehicle()->GetStatus() == STATUS_WRECKED)
		return FALSE;

	switch (FindPlayerVehicle()->GetModelIndex()) {
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_MRWHOOP:
	case MI_PREDATOR:
	case MI_TRAIN:
	case MI_SPEEDER:
	case MI_REEFER:
	case MI_GHOST: return FALSE;
	default: return TRUE;
	}
}

static void
CountStationsForward(const int curRadio, int8 &pRetune, int8 gStreamedSound)
{
	int8 gRetuneCounter;

	gRetuneCounter = gNumRetunePresses;
	pRetune = curRadio;

	if(gStreamedSound == STREAMED_SOUND_WATER_AMBIENT)
		pRetune = STREAMED_SOUND_CITY_AMBIENT; // which is RADIO_OFF

	while(gRetuneCounter) {
		if(pRetune == RADIO_OFF) {
			pRetune = HEAD_RADIO;
		} else if(pRetune < USERTRACK) {
			pRetune = pRetune + 1;
		}
		if(pRetune == USERTRACK) pRetune = RADIO_OFF;

		--gRetuneCounter;
	}
}

static void
SetStationNameStyle()
{
	CFont::SetJustifyOff();
	CFont::SetBackgroundOff();
	CFont::SetScale(SCREEN_SCALE_X(0.8f), SCREEN_SCALE_Y(1.35f));
	CFont::SetPropOn();
	CFont::SetFontStyle(FONT_HEADING);
	CFont::SetCentreOn();
	// Reminder: Game doesn't have "scaling" at all, it just stretches, and it's team's decision here to not let centered text occupy all the screen.
	//				Disable ASPECT_RATIO_SCALE and it'll go back to default behaviour; stretching.
	CFont::SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH));
	CFont::SetColor(CRGBA(0, 0, 0, 255));
}

static bool
CanShowStationName(cMusicManager *manager)
{
	return !CTimer::GetIsPaused() && !TheCamera.m_WideScreenOn && manager->PlayerInCar();
}

static bool
IsSwitchingToMp3Player(cMusicManager *manager)
{
	return manager->m_nNextTrack == STREAMED_SOUND_RADIO_MP3_PLAYER && manager->m_nPlayingTrack != STREAMED_SOUND_RADIO_MP3_PLAYER;
}

static bool
HasJustEnteredCar(cMusicManager *manager)
{
	return manager->m_bPlayerInCar && !manager->m_bPreviousPlayerInCar;
}

static void
SetStationNameColour()
{
	if(gNumRetunePresses)
		CFont::SetColor(CRGBA(102, 133, 143, 255));
	else
		CFont::SetColor(CRGBA(147, 196, 211, 255));
}

static bool
IsNewStation(cMusicManager *manager, wchar *string, wchar *pCurrentStation)
{
	return pCurrentStation != string ||
			IsSwitchingToMp3Player(manager);
}

void
cMusicManager::DisplayRadioStationName()
{
	int8 pRetune;
	int8 gStreamedSound;
	int8 gRetuneCounter;
	static wchar *pCurrentStation = nil;
	static uint8 cDisplay = 0;

	if(CanShowStationName(this) &&
	   !CReplay::IsPlayingBack()) {
		if(HasJustEnteredCar(this))
			pCurrentStation = nil;

#ifdef FIX_BUGS
		const int curRadio = GetCarTuning();
#else
		const int curRadio = m_nNextTrack;
#endif

#ifdef RADIO_SCROLL_TO_PREV_STATION
		if(gNumRetunePresses < 0) {
			gStreamedSound = curRadio;

			gRetuneCounter = gNumRetunePresses;
			pRetune = gStreamedSound;

			while(gRetuneCounter < 0) {
				if(pRetune == HEAD_RADIO) {
					pRetune = RADIO_OFF;
				} else if(pRetune == RADIO_OFF || pRetune == NUM_RADIOS) {
					pRetune =  SampleManager.IsMP3RadioChannelAvailable() ? USERTRACK : USERTRACK - 1;
				} else
					pRetune--;

				++gRetuneCounter;
			}
		} else
#endif
		if(SampleManager.IsMP3RadioChannelAvailable()) {
			gStreamedSound = curRadio;

			if(gStreamedSound == STREAMED_SOUND_CITY_AMBIENT ||
			   gStreamedSound == STREAMED_SOUND_WATER_AMBIENT) { // which means OFF
				gStreamedSound = NUM_RADIOS;
			} else if(gStreamedSound > STREAMED_SOUND_RADIO_MP3_PLAYER)
				return;

			pRetune = gNumRetunePresses + gStreamedSound;

#ifdef FIX_BUGS
			while(pRetune > NUM_RADIOS)
				pRetune -= (NUM_RADIOS + 1);
#endif
			if(pRetune == NUM_RADIOS) {
				pRetune = RADIO_OFF;
			}
#ifndef FIX_BUGS
			else if(pRetune > NUM_RADIOS) {
				pRetune = pRetune - (NUM_RADIOS + 1);
			}
#endif
		} else {
			gStreamedSound = curRadio;
			pRetune = gNumRetunePresses + gStreamedSound;

			if(pRetune >= USERTRACK) {
				CountStationsForward(curRadio, pRetune, gStreamedSound);
			}
		}

		wchar *string;

		switch(pRetune) {
		case HEAD_RADIO: string = TheText.Get("FEA_FM0"); break;
		case DOUBLE_CLEF: string = TheText.Get("FEA_FM1"); break;
		case JAH_RADIO: string = TheText.Get("FEA_FM2"); break;
		case RISE_FM: string = TheText.Get("FEA_FM3"); break;
		case LIPS_106: string = TheText.Get("FEA_FM4"); break;
		case GAME_FM: string = TheText.Get("FEA_FM5"); break;
		case MSX_FM: string = TheText.Get("FEA_FM6"); break;
		case FLASHBACK: string = TheText.Get("FEA_FM7"); break;
		case CHATTERBOX: string = TheText.Get("FEA_FM8"); break;
		case USERTRACK:
			if (!SampleManager.IsMP3RadioChannelAvailable())
				return;
			string = TheText.Get("FEA_FM9"); break;
#ifdef RADIO_OFF_TEXT
		case RADIO_OFF: {
			extern wchar WideErrorString[];

			string = TheText.Get("FEA_FMN");
			if(string == WideErrorString) {
				pCurrentStation = nil;
				return;
			}
			break;
		}
#endif
		default: return;
		};

		if(IsNewStation(this, string, pCurrentStation)) {
			pCurrentStation = string;
			cDisplay = 60;
		} else {
			if(cDisplay == 0) return;
#ifdef FIX_BUGS
			cDisplay -= CTimer::GetLogicalFramesPassed();
#else
			cDisplay--;
#endif
		}

		SetStationNameStyle();
#ifdef FIX_BUGS
		CFont::PrintString(SCREEN_WIDTH / 2 + SCREEN_SCALE_X(2.0f), SCREEN_SCALE_Y(22.0f) + SCREEN_SCALE_Y(2.0f), pCurrentStation);
#else
		CFont::PrintString(SCREEN_WIDTH / 2 + 2.0f, SCREEN_SCALE_Y(22.0f) + 2.0f, pCurrentStation);
#endif

		SetStationNameColour();

		CFont::PrintString(SCREEN_WIDTH / 2, SCREEN_SCALE_Y(22.0f), pCurrentStation);
		CFont::DrawFonts();
	}
}

uint8
cMusicManager::GetRadioInCar(void)
{
	if (!m_bIsInitialised) return HEAD_RADIO;
	if (PlayerInCar()) {
		CVehicle *veh = FindPlayerVehicle();
		if (veh != nil){
			if (UsesPoliceRadio(veh)) {
				if (m_nRadioInCar == NO_TRACK || (CReplay::IsPlayingBack() && !AudioManager.m_bIsPaused))
					return POLICE_RADIO;
				return m_nRadioInCar;
			} else return veh->m_nRadioStation;
		}
	}

	if (m_nRadioInCar == NO_TRACK || (CReplay::IsPlayingBack() && !AudioManager.m_bIsPaused))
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

uint8
cMusicManager::GetCarTuning()
{
	CVehicle *veh = FindPlayerVehicle();
	if (veh == nil) return RADIO_OFF;
	if (UsesPoliceRadio(veh)) return POLICE_RADIO;
	if (IsUserTrackMissing(veh))
		veh->m_nRadioStation = AudioManager.m_anRandomTable[2] % USERTRACK;
	return veh->m_nRadioStation;
}

static void
RetuneForward(CVehicle *veh)
{
	while (gNumRetunePresses) {
		if (veh->m_nRadioStation == RADIO_OFF)
			veh->m_nRadioStation = HEAD_RADIO;
		else if (veh->m_nRadioStation < USERTRACK)
			++veh->m_nRadioStation;

		if (veh->m_nRadioStation == USERTRACK)
			veh->m_nRadioStation = RADIO_OFF;
		--gNumRetunePresses;
	}
}

uint8
cMusicManager::GetNextCarTuning()
{
	CVehicle *veh = FindPlayerVehicle();
	if (veh == nil) return RADIO_OFF;
	if (UsesPoliceRadio(veh)) return POLICE_RADIO;
	if (gNumRetunePresses != 0) {
#ifdef RADIO_SCROLL_TO_PREV_STATION
		if (gNumRetunePresses < 0) {
			while (gNumRetunePresses < 0) {
				if(veh->m_nRadioStation == HEAD_RADIO) {
					veh->m_nRadioStation = RADIO_OFF;
				} else if(veh->m_nRadioStation == RADIO_OFF || veh->m_nRadioStation == NUM_RADIOS) {
					veh->m_nRadioStation = SampleManager.IsMP3RadioChannelAvailable() ? USERTRACK : USERTRACK - 1;
				} else
					veh->m_nRadioStation--;

				++gNumRetunePresses;
			}
		} else
#endif
		if (SampleManager.IsMP3RadioChannelAvailable()) {
			if (veh->m_nRadioStation == RADIO_OFF)
				veh->m_nRadioStation = NUM_RADIOS;
			veh->m_nRadioStation += gNumRetunePresses;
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
		} else if (gNumRetunePresses + veh->m_nRadioStation >= USERTRACK) {
			RetuneForward(veh);
		} else
			veh->m_nRadioStation += gNumRetunePresses;
		gNumRetunePresses = 0;
	}
	return veh->m_nRadioStation;
}

static void
StopPlayingTrack(cMusicManager *manager)
{
	if (manager->m_nPlayingTrack < TOTAL_STREAMED_SOUNDS) {
		manager->m_aTracks[manager->m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
		manager->m_aTracks[manager->m_nPlayingTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
		SampleManager.SetStreamedVolumeAndPan(0, 63, FALSE);
		SampleManager.StopStreamedFile();
	}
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
		SampleManager.SetStreamedVolumeAndPan(AudioManager.ShouldDuckMissionAudio() ? 25 : 100, 63, FALSE);
	}
	return TRUE;
}
