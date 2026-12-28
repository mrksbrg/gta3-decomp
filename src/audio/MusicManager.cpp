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

#ifndef GTA_PS2
static void
ReplaceZeros(tm *pTm)
{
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
}
#endif

#ifndef GTA_PS2
static int
ChoosePositionFromCalendar(void)
{
	int pos;

	time_t timevalue = time(0);
	if (timevalue == -1) {
		pos = AudioManager.m_anRandomTable[0];
	} else {
		tm *pTm = localtime(&timevalue);
		ReplaceZeros(pTm);
		pos = pTm->tm_yday
			* pTm->tm_wday
			* pTm->tm_year
			* pTm->tm_mon
			* pTm->tm_mday
			* pTm->tm_hour * pTm->tm_hour
			* pTm->tm_min * pTm->tm_min
			* pTm->tm_sec * pTm->tm_sec * pTm->tm_sec * pTm->tm_sec;
	}

	return pos;
}
#endif

static int
ChoosePositionFromClock()
{
	int pos;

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
	pos = ChoosePositionFromCalendar();
#endif

	return pos;
}

bool8
cMusicManager::Initialise()
{
	int pos;

	if (!IsInitialised()) {
		pos = ChoosePositionFromClock();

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

static bool
ChooseMusicMode(cMusicManager *musicManager, uint8 mode, uint8 &mode2)
{
	switch (mode)
	{
	case MUSICMODE_FRONTEND:
		mode2 = MUSICMODE_FRONTEND;
#ifdef PAUSE_RADIO_IN_FRONTEND
		// rewind those streams we weren't listening right now
		for (uint32 i = STREAMED_SOUND_RADIO_HEAD; i < STREAMED_SOUND_CUTSCENE_LUIGI1_LG; i++) {
			musicManager->m_aTracks[i].m_nPosition = musicManager->GetTrackStartPos(i);
			musicManager->m_aTracks[i].m_nLastPosCheckTimer = CTimer::GetTimeInMillisecondsPauseMode();
		}
#endif
		break;
	case MUSICMODE_GAME: mode2 = MUSICMODE_GAME; break;
	case MUSICMODE_CUTSCENE: mode2 = MUSICMODE_CUTSCENE; break;
	case MUSICMODE_DISABLE: mode2 = MUSICMODE_DISABLED; break;
	default: return true;
	}
	return false;
}

static void
SwitchToMusicMode(cMusicManager *musicManager, uint8 mode, uint8 mode2)
{
	switch (mode)
	{
	case MUSICMODE_FRONTEND:
	case MUSICMODE_GAME:
	case MUSICMODE_CUTSCENE:
	case MUSICMODE_DISABLED:
		StopCurrentTrack(musicManager);
		musicManager->m_nNextTrack = NO_TRACK;
		musicManager->m_nPlayingTrack = NO_TRACK;
		musicManager->m_bFrontendTrackFinished = FALSE;
		musicManager->m_bPlayInFrontend = FALSE;
		musicManager->m_bSetNextStation = FALSE;
		musicManager->m_bPreviousPlayerInCar = FALSE;
		musicManager->m_bPlayerInCar = FALSE;
		musicManager->m_bAnnouncementInProgress = FALSE;
		musicManager->m_nTimer = musicManager->m_nLastTrackServiceTime = CTimer::GetTimeInMillisecondsPauseMode();
		musicManager->m_bDoTrackService = FALSE;
		musicManager->m_bIgnoreTimeDelay = TRUE;
		musicManager->m_bVerifyAmbienceTrackStartedToPlay = FALSE;
		musicManager->m_nMusicMode = mode2;
		break;
	default: return;
	}
}

void
cMusicManager::ChangeMusicMode(uint8 mode)
{
	if (!IsInitialised()) return;

	uint8 mode2;
	if (ChooseMusicMode(this, mode, mode2))
		return;

	if (!IsModeChange(mode, mode2, m_nMusicMode))
		return;

	SwitchToMusicMode(this, mode, mode2);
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
