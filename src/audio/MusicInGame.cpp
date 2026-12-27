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
#include "MusicInGameHelpers.h"

extern int32 gNumRetunePresses;
extern int32 gRetuneCounter;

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
