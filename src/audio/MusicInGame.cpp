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

static void
FindPanOfCameraTarget(uint8 volume, uint8 &pan)
{
	if (volume > 0) {
		CVector panVec;
		AudioManager.TranslateEntity(&TheCamera.pTargetEntity->GetPosition(), &panVec);
		pan = AudioManager.ComputePan(55.0f, &panVec);
	} else {
		pan = 0;
	}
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
		FindPanOfCameraTarget(volume, pan);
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

#ifdef GTA_PC
static bool
IsSwitchingToMP3Player(cMusicManager *manager)
{
	return SampleManager.IsMP3RadioChannelAvailable()
		&& manager->m_nNextTrack != STREAMED_SOUND_RADIO_MP3_PLAYER
		&& ControlsManager.GetIsKeyboardKeyJustDown(rsF9);
}
#endif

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

static void
ChangeStationOnRequest()
{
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

static void
CountDownRetuning(cMusicManager *manager)
{
#ifdef RADIO_SCROLL_TO_PREV_STATION
	if (gRetuneCounter != 0) {
		if (gRetuneCounter > 1) gRetuneCounter--;
		else if (gRetuneCounter == 1) gRetuneCounter = -1;
		else if (gRetuneCounter == -1) {
			manager->m_bSetNextStation = TRUE;
			gRetuneCounter = 0;
		}
	}
#else
	if (gNumRetunePresses) {
		if (gRetuneCounter != 0) gRetuneCounter--;
		else manager->m_bSetNextStation = TRUE;
	}
#endif
}

static void
SetRadioVolume(int8 &nFramesSinceCutsceneEnded)
{
	uint8 volume;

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
}

#ifdef GTA_PC
static void
SwitchToMP3Player(cMusicManager *manager)
{
	manager->m_nPlayingTrack = manager->m_nNextTrack;
	manager->m_nNextTrack = STREAMED_SOUND_RADIO_MP3_PLAYER;
	if (FindPlayerVehicle() != nil)
		FindPlayerVehicle()->m_nRadioStation = STREAMED_SOUND_RADIO_MP3_PLAYER;
	AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, SOUND_FRONTEND_RADIO_CHANGE, 1.0f);
	gRetuneCounter = 0;
	gNumRetunePresses = 0;
	manager->m_bSetNextStation = FALSE;
}
#endif

void
cMusicManager::ServiceGameMode()
{
	bool8 bRadioOff = FALSE;
	static int8 nFramesSinceCutsceneEnded = -1;

	m_bPreviousPlayerInCar = m_bPlayerInCar;
	m_bPlayerInCar = PlayerInCar();
	m_nPlayingTrack = m_nNextTrack;
	if (m_bPlayerInCar) {
		if (CanUseRadio(this)) {

				ChangeStationOnRequest();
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
			SwitchToMP3Player(this);
		}
#endif
		// Because when you switch radio back and forth, gNumRetunePresses will be 0 but gRetuneCounter won't.
		CountDownRetuning(this);
		CrackleWhileRetuning();
		SetNextStation(this, bRadioOff);
		if (m_nNextTrack < RADIO_OFF) {
			ServiceTrackOrChangeChannel(this);
			SetRadioVolume(nFramesSinceCutsceneEnded);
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
