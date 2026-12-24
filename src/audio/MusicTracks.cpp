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
extern bool8 bHasStarted;

static bool
IsMusicEnabled(cMusicManager *manager)
{
	return manager->IsInitialised() && !manager->m_bDisabled;
}

static bool
IsFrontEndTrackActive(cMusicManager *manager)
{
	return IsMusicEnabled(manager) && manager->m_nMusicMode == MUSICMODE_FRONTEND && manager->m_nNextTrack != NO_TRACK;
}

void
cMusicManager::StopFrontEndTrack()
{
	if (IsFrontEndTrackActive(this)) {
		m_aTracks[m_nNextTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
		m_aTracks[m_nNextTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
		SampleManager.StopStreamedFile();
		m_nPlayingTrack = NO_TRACK;
		m_nNextTrack = NO_TRACK;
	}
}

static bool
CanPlayAnnouncement(cMusicManager *manager)
{
	return IsMusicEnabled(manager) && !manager->m_bAnnouncementInProgress;
}

void
cMusicManager::PlayAnnouncement(uint8 announcement)
{
	if (CanPlayAnnouncement(this))
		m_nAnnouncement = announcement;
}

static bool
CanPlayFrontEndTrack(cMusicManager *manager, uint32 track)
{
	return IsMusicEnabled(manager) && track < TOTAL_STREAMED_SOUNDS;
}

static void
CancelAnnouncement(cMusicManager *manager)
{
	if (manager->m_bAnnouncementInProgress) {
		manager->m_nAnnouncement = NO_TRACK;
		manager->m_bAnnouncementInProgress = FALSE;
	}
	manager->m_aTracks[manager->m_nNextTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
	manager->m_aTracks[manager->m_nNextTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
}

static void
RememberFrontEndTrack(cMusicManager *manager)
{
	if (manager->m_nNextTrack != NO_TRACK) {
		manager->m_aTracks[manager->m_nNextTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
		manager->m_aTracks[manager->m_nNextTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
	}
}

void
cMusicManager::PlayFrontEndTrack(uint8 track, bool8 bPlayInFrontend)
{
	if (CanPlayFrontEndTrack(this, track)) {
		if (m_nMusicMode == MUSICMODE_GAME) {
			if (m_nNextTrack != NO_TRACK) {
				CancelAnnouncement(this);
			}
			SampleManager.StopStreamedFile();
		} else if (m_nMusicMode == MUSICMODE_FRONTEND) {
			RememberFrontEndTrack(this);
			SampleManager.StopStreamedFile();
		}

		m_nPlayingTrack = m_nNextTrack;
		m_nNextTrack = track;
		m_bPlayInFrontend = bPlayInFrontend;
		m_bFrontendTrackFinished = FALSE;
		m_bDoTrackService = TRUE;
		bHasStarted = FALSE;
		if (m_nNextTrack < NUM_RADIOS) {
			gRetuneCounter = 0;
			gNumRetunePresses = 0;
		}
	}
}

static bool
CanPreloadCutSceneTrack(cMusicManager *manager, uint8 track)
{
	return IsMusicEnabled(manager) && track < TOTAL_STREAMED_SOUNDS && manager->m_nMusicMode == MUSICMODE_CUTSCENE;
}

void
cMusicManager::PreloadCutSceneMusic(uint8 track)
{
	if (CanPreloadCutSceneTrack(this, track)) {
		AudioManager.ResetPoliceRadio();
		while (SampleManager.IsStreamPlaying())
			SampleManager.StopStreamedFile();
		SampleManager.PreloadStreamedFile(track);
		SampleManager.SetStreamedVolumeAndPan(MAX_VOLUME, 63, TRUE);
		m_nNextTrack = track;
	}
}

static bool
IsInCutsceneMode(cMusicManager *manager)
{
	return IsMusicEnabled(manager) && manager->m_nMusicMode == MUSICMODE_CUTSCENE;
}

void
cMusicManager::PlayPreloadedCutSceneMusic(void)
{
	if (IsInCutsceneMode(this))
		SampleManager.StartPreloadedStreamedFile();
}

void
cMusicManager::StopCutSceneMusic(void)
{
	if (IsInCutsceneMode(this)) {
		SampleManager.StopStreamedFile();
		m_nNextTrack = NO_TRACK;
	}
}

uint32
cMusicManager::GetTrackStartPos(uint8 track)
{
	uint32 pos = m_aTracks[track].m_nPosition;
	if (CTimer::GetTimeInMillisecondsPauseMode() > m_aTracks[track].m_nLastPosCheckTimer)
		pos += Min(CTimer::GetTimeInMillisecondsPauseMode() - m_aTracks[track].m_nLastPosCheckTimer, 90000);
	else
		m_aTracks[track].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();

	if (pos > m_aTracks[track].m_nLength)
		pos %= m_aTracks[track].m_nLength;
	return pos;
}

static void
StartAmbience(cMusicManager *manager)
{
	uint8 volume;
	uint32 pos = manager->GetTrackStartPos(manager->m_nNextTrack);
	SampleManager.SetStreamedVolumeAndPan(0, 63, TRUE);
	if (SampleManager.StartStreamedFile(manager->m_nNextTrack, pos)) {
		manager->ComputeAmbienceVol(TRUE, volume);
		SampleManager.SetStreamedVolumeAndPan(volume, 63, TRUE);
		manager->m_bVerifyAmbienceTrackStartedToPlay = TRUE;
	} else
		manager->m_nNextTrack = NO_TRACK;
}

static void
StopPlayingTrack(cMusicManager *manager)
{
	if (manager->m_nPlayingTrack < TOTAL_STREAMED_SOUNDS) {
		manager->m_aTracks[manager->m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
		manager->m_aTracks[manager->m_nPlayingTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
		SampleManager.StopStreamedFile();
	}
}

static void
KeepAmbiencePlaying(cMusicManager *manager)
{
	uint8 volume;

	manager->ComputeAmbienceVol(FALSE, volume);
	SampleManager.SetStreamedVolumeAndPan(volume, 63, TRUE);
	if (manager->m_bVerifyAmbienceTrackStartedToPlay) {
		if (SampleManager.IsStreamPlaying())
			manager->m_bVerifyAmbienceTrackStartedToPlay = FALSE;
	} else manager->ServiceTrack();
}

void
cMusicManager::ServiceAmbience()
{

	if (m_bAnnouncementInProgress) {
		m_nAnnouncement = NO_TRACK;
		m_bAnnouncementInProgress = FALSE;
	}
	if (m_nNextTrack < RADIO_OFF) {
		if (SampleManager.IsStreamPlaying()) {
			m_aTracks[m_nNextTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
			m_aTracks[m_nNextTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
			SampleManager.StopStreamedFile();
			m_nNextTrack = NO_TRACK;
			return;
		}
		m_nNextTrack = RADIO_OFF;
	}
	if (CWorld::Players[CWorld::PlayerInFocus].m_WBState != WBSTATE_PLAYING && !SampleManager.IsStreamPlaying()) {
		m_nNextTrack = NO_TRACK;
		return;
	}

	m_nPlayingTrack = m_nNextTrack;
	m_nNextTrack = TheCamera.DistanceToWater <= 45.0f ? STREAMED_SOUND_WATER_AMBIENT : STREAMED_SOUND_CITY_AMBIENT;

	if (m_nNextTrack == m_nPlayingTrack) {
		KeepAmbiencePlaying(this);
	} else {
		StopPlayingTrack(this);
		StartAmbience(this);
	}
}

void
cMusicManager::ComputeAmbienceVol(bool8 reset, uint8 &outVolume)
{
	static float fVol = 0.0f;

	if (reset)
		fVol = 0.0f;
	else if (fVol < 60.0f)
		fVol += 1.0f;

	if (TheCamera.DistanceToWater > 70.0f)
		outVolume = fVol;
	else if (TheCamera.DistanceToWater > 45.0f)
		outVolume = (TheCamera.DistanceToWater - 45.0f) / 25.0f * fVol;
	else if (TheCamera.DistanceToWater > 20.0f)
		outVolume = (45.0f - TheCamera.DistanceToWater) / 25.0f * fVol;
	else
		outVolume = fVol;
}

void
cMusicManager::ServiceTrack()
{
	if (m_bDoTrackService) {
		if (!SampleManager.IsStreamPlaying())
			SampleManager.StartStreamedFile(m_nNextTrack, 0);
	}
}

static void
FinishAnnouncement(cMusicManager *manager)
{
	if (!SampleManager.IsStreamPlaying()) {
		manager->m_nAnnouncement = NO_TRACK;
		manager->m_bAnnouncementInProgress = FALSE;
	}
}

bool8
cMusicManager::ServiceAnnouncement()
{
	static int8 cCheck = 0;
	if (m_bAnnouncementInProgress) {
		FinishAnnouncement(this);
		return TRUE;
	}

	if (++cCheck >= 30) {
		cCheck = 0;
		int pos = SampleManager.GetStreamedFilePosition();
		if (SampleManager.IsStreamPlaying()) {
			if (m_nNextTrack != NO_TRACK) {
				m_aTracks[m_nNextTrack].m_nPosition = pos;
				m_aTracks[m_nNextTrack].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
				SampleManager.StopStreamedFile();
			}
		}

		SampleManager.SetStreamedVolumeAndPan(0, 63, FALSE);
		if (SampleManager.StartStreamedFile(m_nAnnouncement, 0)) {
			SampleManager.SetStreamedVolumeAndPan(AudioManager.ShouldDuckMissionAudio() ? 25 : 100, 63, FALSE);
			m_bAnnouncementInProgress = TRUE;
			m_nPlayingTrack = m_nNextTrack;
			m_nNextTrack = m_nAnnouncement;
			return TRUE;
		}

		if (cCheck != 0) cCheck--;
		else cCheck = 30;
		return FALSE;
	}

	return FALSE;
}
