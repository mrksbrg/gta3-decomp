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

extern bool8 bHasStarted;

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

static bool
UpdateFrontEndTrack(cMusicManager *manager)
{
	if (manager->m_bFrontendTrackFinished) {
		StopFrontEndTrackWhenDone(manager);
	} else if (bHasStarted) {
		RestartFrontEndTrack(manager);
	} else {
		SampleManager.SetStreamedVolumeAndPan(0, 63, FALSE);
		if (!SampleManager.StartStreamedFile(manager->m_nNextTrack, manager->m_nNextTrack < NUM_RADIOS ? manager->GetTrackStartPos(manager->m_nNextTrack) : 0))
			return false;
		SampleManager.SetStreamedVolumeAndPan(100, 63, FALSE);
		NoteFrontEndTrackStarted(manager);
	}
	return true;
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
		if (!UpdateFrontEndTrack(this))
			return;
	}
	SetFrontEndVolume();
}
