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

#if !defined FIX_BUGS && (defined RADIO_SCROLL_TO_PREV_STATION || defined RADIO_OFF_TEXT)
static_assert(false, "RADIO_SCROLL_TO_PREV_STATION and RADIO_OFF_TEXT won't work correctly without FIX_BUGS");
#endif

cMusicManager MusicManager;
int32 gNumRetunePresses;
int32 gRetuneCounter;
bool8 bHasStarted;

cMusicManager::cMusicManager()
{
	m_bIsInitialised = FALSE;
	m_bDisabled = FALSE;
	m_nMusicMode = MUSICMODE_DISABLED;
	m_nNextTrack = NO_TRACK;
	m_nPlayingTrack = NO_TRACK;
	m_bFrontendTrackFinished = FALSE;
	m_bPlayInFrontend = FALSE;
	m_bSetNextStation = FALSE;
	m_nAnnouncement = NO_TRACK;
	m_bPreviousPlayerInCar = FALSE;
	m_bPlayerInCar = FALSE;
	m_bAnnouncementInProgress = FALSE;
	m_bVerifyAmbienceTrackStartedToPlay = FALSE;
	bHasStarted = FALSE;
}

static void
InitialiseTracks(cMusicManager *manager, int pos)
{
	for (int i = 0; i < TOTAL_STREAMED_SOUNDS; i++) {
		manager->m_aTracks[i].m_nLength = SampleManager.GetStreamedFileLength(i);
		manager->m_aTracks[i].m_nPosition = pos * AudioManager.m_anRandomTable[i % 5] % manager->m_aTracks[i].m_nLength;
		manager->m_aTracks[i].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
	}
}

bool8
cMusicManager::Initialise()
{
	int pos;

	if (!IsInitialised()) {
#ifdef GTA_PS2
		sceCdCLOCK rtc;
		if(sceCdReadClock(&rtc) == 1){
			if(rtc.second == 0)
				rtc.second = AudioManager.m_anRandomTable[0];
			if(rtc.minute == 0)
				rtc.minute = AudioManager.m_anRandomTable[1];
			if(rtc.hour == 0)
				rtc.hour = AudioManager.m_anRandomTable[2];
			if(rtc.day == 0)
				rtc.day = AudioManager.m_anRandomTable[3];
			if(rtc.month == 0)
				rtc.month = AudioManager.m_anRandomTable[4];
			if(rtc.year == 0)
				rtc.year = AudioManager.m_anRandomTable[0];
			pos = rtc.year * rtc.month * rtc.day * rtc.hour *
				rtc.minute * rtc.minute *
				rtc.second * rtc.second;
		}else
			pos = AudioManager.m_anRandomTable[0];
#else
		time_t timevalue = time(0);
		if (timevalue == -1) {
			pos = AudioManager.m_anRandomTable[0];
		} else {
			tm *pTm = localtime(&timevalue);
			if (pTm->tm_sec == 0)
				pTm->tm_sec = AudioManager.m_anRandomTable[0];
			if (pTm->tm_min == 0)
				pTm->tm_min = AudioManager.m_anRandomTable[1];
			if (pTm->tm_hour == 0)
				pTm->tm_hour = AudioManager.m_anRandomTable[2];
			if (pTm->tm_mday == 0)
				pTm->tm_mday = AudioManager.m_anRandomTable[3];
			if (pTm->tm_mon == 0)
				pTm->tm_mon = AudioManager.m_anRandomTable[4];
			if (pTm->tm_year == 0)
				pTm->tm_year = AudioManager.m_anRandomTable[3];
			if (pTm->tm_wday == 0)
				pTm->tm_wday = AudioManager.m_anRandomTable[2];
			pos = pTm->tm_yday
				* pTm->tm_wday
				* pTm->tm_year
				* pTm->tm_mon
				* pTm->tm_mday
				* pTm->tm_hour * pTm->tm_hour
				* pTm->tm_min * pTm->tm_min
				* pTm->tm_sec * pTm->tm_sec * pTm->tm_sec * pTm->tm_sec;
		}
#endif

		InitialiseTracks(this, pos);

		m_bResetTimers = FALSE;
		m_nResetTime = 0;
		m_nTimer = m_nLastTrackServiceTime = CTimer::GetTimeInMillisecondsPauseMode();
		m_bDoTrackService = FALSE;
		m_bIgnoreTimeDelay = FALSE;
		m_bRadioSetByScript = FALSE;
		m_nRadioStationScript = HEAD_RADIO;
		m_nRadioPosition = -1;
		m_nRadioInCar = NO_TRACK;
		gNumRetunePresses = 0;
		gRetuneCounter = 0;
		m_bIsInitialised = TRUE;
	}
	return m_bIsInitialised;
}

static void
ForgetStreamedTrack(cMusicManager *manager)
{
	if (SampleManager.IsStreamPlaying()) {
		SampleManager.StopStreamedFile();
		manager->m_nNextTrack = NO_TRACK;
		manager->m_nPlayingTrack = NO_TRACK;
	}
}

void
cMusicManager::Terminate()
{
	if (!IsInitialised()) return;

	ForgetStreamedTrack(this);
	m_bIsInitialised = FALSE;
}

static bool
IsModeChange(uint8 mode, uint8 mode2, uint8 musicMode)
{
	return mode2 != musicMode || mode == MUSICMODE_FRONTEND && mode2 == MUSICMODE_FRONTEND;
}

static void
RememberTrackPosition(cMusicManager *manager)
{
	if (manager->m_nNextTrack < TOTAL_STREAMED_SOUNDS) {
		manager->m_aTracks[manager->m_nNextTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
		manager->m_aTracks[manager->m_nNextTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
	}
}

static void
StopCurrentTrack(cMusicManager *manager)
{
	if (SampleManager.IsStreamPlaying()) {
		RememberTrackPosition(manager);
		SampleManager.StopStreamedFile();
	}
}

void
cMusicManager::ChangeMusicMode(uint8 mode)
{
	if (!IsInitialised()) return;

	uint8 mode2;
	switch (mode)
	{
	case MUSICMODE_FRONTEND:
		mode2 = MUSICMODE_FRONTEND;
#ifdef PAUSE_RADIO_IN_FRONTEND
		// rewind those streams we weren't listening right now
		for (uint32 i = STREAMED_SOUND_RADIO_HEAD; i < STREAMED_SOUND_CUTSCENE_LUIGI1_LG; i++) {
			m_aTracks[i].m_nPosition = GetTrackStartPos(i);
			m_aTracks[i].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
		}
#endif
		break;
	case MUSICMODE_GAME: mode2 = MUSICMODE_GAME; break;
	case MUSICMODE_CUTSCENE: mode2 = MUSICMODE_CUTSCENE; break;
	case MUSICMODE_DISABLE: mode2 = MUSICMODE_DISABLED; break;
	default: return;
	}

	if (IsModeChange(mode, mode2, m_nMusicMode)) {
		switch (mode)
		{
		case MUSICMODE_FRONTEND:
		case MUSICMODE_GAME:
		case MUSICMODE_CUTSCENE:
		case MUSICMODE_DISABLED:
			StopCurrentTrack(this);
			m_nNextTrack = NO_TRACK;
			m_nPlayingTrack = NO_TRACK;
			m_bFrontendTrackFinished = FALSE;
			m_bPlayInFrontend = FALSE;
			m_bSetNextStation = FALSE;
			m_bPreviousPlayerInCar = FALSE;
			m_bPlayerInCar = FALSE;
			m_bAnnouncementInProgress = FALSE;
			m_nTimer = m_nLastTrackServiceTime = CTimer::GetTimeInMillisecondsPauseMode();
			m_bDoTrackService = FALSE;
			m_bIgnoreTimeDelay = TRUE;
			m_bVerifyAmbienceTrackStartedToPlay = FALSE;
			m_nMusicMode = mode2;
			break;
		default: return;
		}
	}
}


void
cMusicManager::ResetMusicAfterReload()
{
	m_bRadioSetByScript = FALSE;
	m_nRadioStationScript = 0;
	m_nRadioPosition = -1;
	m_nAnnouncement = NO_TRACK;
	m_bAnnouncementInProgress = FALSE;
	m_bSetNextStation = FALSE;
	gRetuneCounter = 0;
	gNumRetunePresses = 0;
}


void
cMusicManager::ResetTimers(uint32 time)
{
	m_bResetTimers = TRUE;
	m_nResetTime = time;
}

static bool
IsTimeForTrackService(cMusicManager *manager)
{
	return manager->m_nTimer > (manager->m_nLastTrackServiceTime + 2000) || manager->m_bIgnoreTimeDelay;
}

static void
DecideOnTrackService(cMusicManager *manager)
{
	if (IsTimeForTrackService(manager)) {
		manager->m_bIgnoreTimeDelay = FALSE;
		manager->m_bDoTrackService = TRUE;
		manager->m_nLastTrackServiceTime = manager->m_nTimer;
	} else manager->m_bDoTrackService = FALSE;
}

static void
ResetTrackServiceTime(cMusicManager *manager)
{
	if (manager->m_bResetTimers) {
		manager->m_bResetTimers = FALSE;
		manager->m_nLastTrackServiceTime = manager->m_nResetTime;
	}
}

static bool
IsOutOfUse(cMusicManager *manager)
{
	return !manager->m_bIsInitialised || manager->m_bDisabled;
}

static bool
HasToStopStream(cMusicManager *manager)
{
	return manager->m_nNextTrack == NO_TRACK && SampleManager.IsStreamPlaying();
}

void
cMusicManager::Service()
{
	ResetTrackServiceTime(this);

	if (IsOutOfUse(this)) return;

	if (m_nMusicMode == MUSICMODE_CUTSCENE) {
		SampleManager.SetStreamedVolumeAndPan(MAX_VOLUME, 63, TRUE);
		return;
	}

	m_nTimer = CTimer::GetTimeInMillisecondsPauseMode();
	DecideOnTrackService(this);

	if (HasToStopStream(this))
		SampleManager.StopStreamedFile();
	else switch (m_nMusicMode) {
		case MUSICMODE_FRONTEND: ServiceFrontEndMode(); break;
		case MUSICMODE_GAME: ServiceGameMode(); break;
		}
}

static void
ReturnToGameMusic(cMusicManager *manager)
{
	switch (manager->m_nNextTrack)
	{
	case STREAMED_SOUND_MISSION_COMPLETED:
		if (!AudioManager.m_bIsPaused)
			manager->ChangeMusicMode(MUSICMODE_GAME);
		break;
	case STREAMED_SOUND_GAME_COMPLETED:
		manager->ChangeMusicMode(MUSICMODE_GAME);
		break;
	default:
		break;
	}
}

static void
StopFrontEndTrackWhenDone(cMusicManager *manager)
{
	if (!SampleManager.IsStreamPlaying()) {
		ReturnToGameMusic(manager);
		manager->m_nNextTrack = NO_TRACK;
		manager->m_nPlayingTrack = NO_TRACK;
	}
}

static void
SetFrontEndVolume()
{
	if (SampleManager.IsStreamPlaying())
		SampleManager.SetStreamedVolumeAndPan((CPad::GetPad(0)->bDisplayNoControllerMessage || CPad::GetPad(0)->bObsoleteControllerMessage) ? 0 : 100, 63, FALSE);
}

static void
NoteFrontEndTrackStarted(cMusicManager *manager)
{
	if (manager->m_bPlayInFrontend) bHasStarted = TRUE;
	else manager->m_bFrontendTrackFinished = TRUE;
}

static void
RestartFrontEndTrack(cMusicManager *manager)
{
	if (!SampleManager.IsStreamPlaying())
		SampleManager.StartStreamedFile(manager->m_nNextTrack, 0);
}

void
cMusicManager::ServiceFrontEndMode()
{
#ifdef PAUSE_RADIO_IN_FRONTEND
	// pause radio
	for (uint32 i = STREAMED_SOUND_RADIO_HEAD; i < STREAMED_SOUND_CUTSCENE_LUIGI1_LG; i++)
		m_aTracks[i].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
#endif

	if (m_nNextTrack < TOTAL_STREAMED_SOUNDS) {
		if (m_bFrontendTrackFinished) {
			StopFrontEndTrackWhenDone(this);
		} else if (bHasStarted) {
			RestartFrontEndTrack(this);
		} else {
			SampleManager.SetStreamedVolumeAndPan(0, 63, FALSE);
			if (!SampleManager.StartStreamedFile(m_nNextTrack, m_nNextTrack < NUM_RADIOS ? GetTrackStartPos(m_nNextTrack) : 0))
				return;
			SampleManager.SetStreamedVolumeAndPan(100, 63, FALSE);
			NoteFrontEndTrackStarted(this);
		}
	}
	SetFrontEndVolume();
}

static void
SetSlowMotionVolume()
{
	uint8 volume;
	float DistToTargetSq = (TheCamera.pTargetEntity->GetPosition() - TheCamera.GetPosition()).MagnitudeSqr();
	if (DistToTargetSq >= SQR(55.0f)) {
		SampleManager.SetStreamedVolumeAndPan(0, 63, FALSE);
	} else if (DistToTargetSq >= SQR(10.0f)) {
		volume = ((45.0f - (Sqrt(DistToTargetSq) - 10.0f)) / 45.0f * 100.0f);
		uint8 pan;
		if (AudioManager.ShouldDuckMissionAudio())
			volume /= 4;
		if (volume > 0) {
			CVector panVec;
			AudioManager.TranslateEntity(&TheCamera.pTargetEntity->GetPosition(), &panVec);
			pan = AudioManager.ComputePan(55.0f, &panVec);
		} else {
			pan = 0;
		}
		if (gRetuneCounter)
			volume /= 4;
		SampleManager.SetStreamedVolumeAndPan(volume, pan, FALSE);
	} else if (AudioManager.ShouldDuckMissionAudio()) {
		SampleManager.SetStreamedVolumeAndPan(25, 63, FALSE);
	} else if (gRetuneCounter) {
		SampleManager.SetStreamedVolumeAndPan(25, 63, FALSE);
	} else {
		SampleManager.SetStreamedVolumeAndPan(100, 63, FALSE);
	}
}

static bool
IsSwitchingToMP3Player(cMusicManager *manager)
{
	return SampleManager.IsMP3RadioChannelAvailable()
		&& manager->m_nNextTrack != STREAMED_SOUND_RADIO_MP3_PLAYER
		&& ControlsManager.GetIsKeyboardKeyJustDown(rsF9);
}

static bool
CanUseRadio(cMusicManager *manager)
{
	return FindPlayerPed() != nil
		&& !FindPlayerPed()->DyingOrDead()
		&& !CReplay::IsPlayingBack()
		&& FindPlayerVehicle() != nil
		&& !manager->UsesPoliceRadio(FindPlayerVehicle());
}

static void
SetNextStation(cMusicManager *manager, bool8 &bRadioOff)
{
	if (manager->m_bSetNextStation) {
		manager->m_bSetNextStation = FALSE;
		manager->m_nPlayingTrack = manager->m_nNextTrack;
		manager->m_nNextTrack = manager->GetNextCarTuning();
		if (manager->m_nNextTrack == STREAMED_SOUND_CITY_AMBIENT || manager->m_nNextTrack == STREAMED_SOUND_WATER_AMBIENT)
			bRadioOff = TRUE;

		if (manager->m_nPlayingTrack == STREAMED_SOUND_CITY_AMBIENT || manager->m_nPlayingTrack == STREAMED_SOUND_WATER_AMBIENT)
			AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, SOUND_FRONTEND_RADIO_CHANGE, 0.0f);
	}
}

static void
SwitchOffRadioOfCar()
{
	if (FindPlayerVehicle() != nil)
		FindPlayerVehicle()->m_nRadioStation = RADIO_OFF;
}

static void
TurnRadioOff(cMusicManager *manager, bool8 bRadioOff)
{
	if (bRadioOff) {
		manager->m_nNextTrack = manager->m_nPlayingTrack;
		SwitchOffRadioOfCar();
		AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, SOUND_FRONTEND_RADIO_TURN_OFF, 0.0f);
	}
}

static void
GoToPositionOfScript(cMusicManager *manager)
{
	if (manager->m_nRadioPosition != -1) {
		manager->m_aTracks[manager->m_nNextTrack].m_nPosition = manager->m_nRadioPosition;
		manager->m_aTracks[manager->m_nNextTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
	}
}

static void
RestartStation(cMusicManager *manager)
{
	if (FindPlayerVehicle()->m_nRadioStation == manager->m_nNextTrack) {
		manager->m_nPlayingTrack = NO_TRACK;
		SampleManager.SetStreamedVolumeAndPan(0, 63, FALSE);
		SampleManager.StopStreamedFile();
	}
}

static void
ChooseFirstStation(cMusicManager *manager)
{
	if (manager->UsesPoliceRadio(FindPlayerVehicle())) {
		manager->m_nNextTrack = STREAMED_SOUND_RADIO_POLICE;
	} else {
		manager->m_nNextTrack = manager->m_nRadioStationScript;
		RestartStation(manager);
		GoToPositionOfScript(manager);
	}
}

static void
KeepStationOfScript(cMusicManager *manager)
{
	if (manager->m_bRadioSetByScript) {
		manager->m_bRadioSetByScript = FALSE;
		FindPlayerVehicle()->m_nRadioStation = manager->m_nNextTrack;
	}
}

static void
StartRadioInCar(cMusicManager *manager)
{
	if (manager->ChangeRadioChannel()) {
		KeepStationOfScript(manager);
	} else {
		manager->m_bPlayerInCar = FALSE;
		manager->m_nNextTrack = NO_TRACK;
	}
}

static bool
IsAnnouncementServiced(cMusicManager *manager)
{
	return manager->m_nAnnouncement < TOTAL_STREAMED_SOUNDS
		&& (manager->m_nNextTrack < RADIO_OFF || manager->m_bAnnouncementInProgress)
		&& manager->ServiceAnnouncement();
}

static void
ServiceTrackOrChangeChannel(cMusicManager *manager)
{
	if (manager->ChangeRadioChannel()) {
		manager->ServiceTrack();
	} else {
		manager->m_bPlayerInCar = FALSE;
		if (FindPlayerVehicle())
			FindPlayerVehicle()->m_nRadioStation = manager->m_nNextTrack;
		manager->m_nNextTrack = NO_TRACK;
	}
}

static void
RememberRadioOfCar(cMusicManager *manager)
{
	if (manager->m_bPreviousPlayerInCar) {
		if (manager->m_nNextTrack != STREAMED_SOUND_RADIO_POLICE)
			manager->m_nRadioInCar = manager->m_nNextTrack;
	}
}

static void
ChooseStationOnEntry(cMusicManager *manager)
{
	if (manager->m_bRadioSetByScript) {
		ChooseFirstStation(manager);
	} else {
		manager->m_nNextTrack = manager->GetCarTuning();
	}
}

static void
LowerVolumeWhileRetuning(uint8 &volume)
{
	if (gRetuneCounter != 0)
		volume /= 4;
}

static void
FollowCameraTarget()
{
	if (TheCamera.pTargetEntity != nil) {
		SetSlowMotionVolume();
	}
}

static void
CrackleWhileRetuning()
{
	if (gRetuneCounter)
		AudioManager.DoPoliceRadioCrackle();
}

static void
FadeInAfterCutscene(int8 &nFramesSinceCutsceneEnded, uint8 &volume)
{
	if (nFramesSinceCutsceneEnded == -1) {
		volume = 100;
	} else if (nFramesSinceCutsceneEnded < 20) {
		nFramesSinceCutsceneEnded++;
		volume = 25;
	} else if (nFramesSinceCutsceneEnded < 40) {
		volume = 3 * (nFramesSinceCutsceneEnded - 20) + 25;
		nFramesSinceCutsceneEnded++;
	} else {
		nFramesSinceCutsceneEnded = -1;
		volume = 100;
	}
}

static void
RetuneRadio()
{
	gRetuneCounter = 30;
	gNumRetunePresses++;
	AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, SOUND_FRONTEND_RADIO_CHANGE, 1.0f);
}

void
cMusicManager::ServiceGameMode()
{
	bool8 bRadioOff = FALSE;
	static int8 nFramesSinceCutsceneEnded = -1;
	uint8 volume;

	m_bPreviousPlayerInCar = m_bPlayerInCar;
	m_bPlayerInCar = PlayerInCar();
	m_nPlayingTrack = m_nNextTrack;
	if (m_bPlayerInCar) {
		if (CanUseRadio(this)) {

				if (CPad::GetPad(0)->ChangeStationJustDown()) {
					RetuneRadio();
					// This needs loop, and this is not the right place. Now done elsewhere.
#ifndef FIX_BUGS
					if (SampleManager.IsMP3RadioChannelAvailable()) {
						if (gNumRetunePresses > RADIO_OFF)
							gNumRetunePresses -= RADIO_OFF;
					}
#endif
				}
#ifdef RADIO_SCROLL_TO_PREV_STATION
				else if(!CPad::GetPad(0)->ArePlayerControlsDisabled() && (CPad::GetPad(0)->GetMouseWheelDownJustDown() || CPad::GetPad(0)->GetMouseWheelUpJustDown())) {
					int scrollNext = ControlsManager.GetControllerKeyAssociatedWithAction(VEHICLE_CHANGE_RADIO_STATION, MOUSE);
					int scrollPrev = scrollNext == rsMOUSEWHEELUPBUTTON ? rsMOUSEWHEELDOWNBUTTON : scrollNext == rsMOUSEWHEELDOWNBUTTON ? rsMOUSEWHEELUPBUTTON : -1;

					if (scrollPrev != -1 && !ControlsManager.IsAnyVehicleActionAssignedToMouseKey(scrollPrev)) {
						gRetuneCounter = 30;
						gNumRetunePresses--;
						AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, SOUND_FRONTEND_RADIO_CHANGE, 1.0f);
					}
				}
#endif
		}
	} else {
		nFramesSinceCutsceneEnded = -1;
	}

	if (AudioManager.m_bWasPaused)
		m_bPreviousPlayerInCar = FALSE;
	if (!m_bPlayerInCar) {
		RememberRadioOfCar(this);
		ServiceAmbience();
		return;
	}

	if (m_bPreviousPlayerInCar) {
		if (IsAnnouncementServiced(this))
		{
			if (m_bAnnouncementInProgress) {
				m_bSetNextStation = FALSE;
				return;
			}
			m_nPlayingTrack = m_nNextTrack;
			m_nNextTrack = GetCarTuning();
		}
#ifdef GTA_PC
		if (IsSwitchingToMP3Player(this))
		{
			m_nPlayingTrack = m_nNextTrack;
			m_nNextTrack = STREAMED_SOUND_RADIO_MP3_PLAYER;
			if (FindPlayerVehicle() != nil)
				FindPlayerVehicle()->m_nRadioStation = STREAMED_SOUND_RADIO_MP3_PLAYER;
			AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, SOUND_FRONTEND_RADIO_CHANGE, 1.0f);
			gRetuneCounter = 0;
			gNumRetunePresses = 0;
			m_bSetNextStation = FALSE;
		}
#endif
		// Because when you switch radio back and forth, gNumRetunePresses will be 0 but gRetuneCounter won't.
#ifdef RADIO_SCROLL_TO_PREV_STATION
		if (gRetuneCounter != 0) {
			if (gRetuneCounter > 1) gRetuneCounter--;
			else if (gRetuneCounter == 1) gRetuneCounter = -1;
			else if (gRetuneCounter == -1) {
				m_bSetNextStation = TRUE;
				gRetuneCounter = 0;
			}
		}
#else
		if (gNumRetunePresses) {
			if (gRetuneCounter != 0) gRetuneCounter--;
			else m_bSetNextStation = TRUE;
		}
#endif
		CrackleWhileRetuning();
		SetNextStation(this, bRadioOff);
		if (m_nNextTrack < RADIO_OFF) {
			ServiceTrackOrChangeChannel(this);
			if (CTimer::GetIsSlowMotionActive()) {
				FollowCameraTarget();
			} else if (AudioManager.ShouldDuckMissionAudio()) {
				SampleManager.SetStreamedVolumeAndPan(25, 63, FALSE);
				nFramesSinceCutsceneEnded = 0;
			} else {
				FadeInAfterCutscene(nFramesSinceCutsceneEnded, volume);
				LowerVolumeWhileRetuning(volume);
				SampleManager.SetStreamedVolumeAndPan(volume, 63, FALSE);
			}
			return;
		}
		TurnRadioOff(this, bRadioOff);
		ServiceAmbience();
		return;
	}
	ChooseStationOnEntry(this);
	if (m_nNextTrack >= RADIO_OFF) {
		ServiceAmbience();
		return;
	}
	StartRadioInCar(this);
}
