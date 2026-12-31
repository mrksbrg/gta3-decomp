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
MoveToNextStation(int8 &pRetune)
{
	if(pRetune == RADIO_OFF) {
		pRetune = HEAD_RADIO;
	} else if(pRetune < USERTRACK) {
		pRetune = pRetune + 1;
	}
	if(pRetune == USERTRACK) pRetune = RADIO_OFF;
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
		MoveToNextStation(pRetune);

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

static void
FindRetunedStation(int8 curRadio, int8 &pRetune, int8 &gStreamedSound)
{
	gStreamedSound = curRadio;
	pRetune = gNumRetunePresses + gStreamedSound;

	if(pRetune >= USERTRACK) {
		CountStationsForward(curRadio, pRetune, gStreamedSound);
	}
}

#ifdef RADIO_SCROLL_TO_PREV_STATION
static void
MoveToPreviousStation(int8 &pRetune)
{
	if(pRetune == HEAD_RADIO) {
		pRetune = RADIO_OFF;
	} else if(pRetune == RADIO_OFF || pRetune == NUM_RADIOS) {
		pRetune =  SampleManager.IsMP3RadioChannelAvailable() ? USERTRACK : USERTRACK - 1;
	} else
		pRetune--;
}

static void
CountStationsBack(int8 &pRetune, int8 gStreamedSound)
{
	int8 gRetuneCounter;

	gRetuneCounter = gNumRetunePresses;
	pRetune = gStreamedSound;

	while(gRetuneCounter < 0) {
		MoveToPreviousStation(pRetune);

		++gRetuneCounter;
	}
}
#endif

static bool
FindStationWithMP3s(int8 &gStreamedSound, const int curRadio, int8 &pRetune)
{
	gStreamedSound = curRadio;

	if(gStreamedSound == STREAMED_SOUND_CITY_AMBIENT ||
	   gStreamedSound == STREAMED_SOUND_WATER_AMBIENT) { // which means OFF
		gStreamedSound = NUM_RADIOS;
	} else if(gStreamedSound > STREAMED_SOUND_RADIO_MP3_PLAYER)
		return true;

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
	return false;
}

static bool
ShouldDrawStationName(cMusicManager *manager)
{
	return CanShowStationName(manager) &&
	     !CReplay::IsPlayingBack();
}

static void
StartShowingStation(wchar *string, wchar *&pCurrentStation, uint8 &cDisplay)
{
	pCurrentStation = string;
	cDisplay = 60;
}

static void
ForgetStationOfLastCar(cMusicManager *manager, wchar *&pCurrentStation)
{
	if(HasJustEnteredCar(manager))
		pCurrentStation = nil;
}

static bool
UpdateShownStation(cMusicManager *manager, wchar *string, wchar *&pCurrentStation, uint8 &cDisplay)
{
	if(IsNewStation(manager, string, pCurrentStation)) {
		StartShowingStation(string, pCurrentStation, cDisplay);
	} else {
		if(cDisplay == 0) return false;
#ifdef FIX_BUGS
		cDisplay -= CTimer::GetLogicalFramesPassed();
#else
		cDisplay--;
#endif
	}
	return true;
}

static bool
FindStationToShow(const int curRadio, int8 &pRetune, int8 &gStreamedSound)
{
#ifdef RADIO_SCROLL_TO_PREV_STATION
	if(gNumRetunePresses < 0) {
		gStreamedSound = curRadio;

		CountStationsBack(pRetune, gStreamedSound);
	} else
#endif
	if(SampleManager.IsMP3RadioChannelAvailable()) {
		if(FindStationWithMP3s(gStreamedSound, curRadio, pRetune))
			return false;
	} else {
		FindRetunedStation(curRadio, pRetune, gStreamedSound);
	}

	return true;
}

struct tStationName
{
	int8 station;
	const char *name;
};

static const tStationName aStationNames[] = {
	{ HEAD_RADIO, "FEA_FM0" },
	{ DOUBLE_CLEF, "FEA_FM1" },
	{ JAH_RADIO, "FEA_FM2" },
	{ RISE_FM, "FEA_FM3" },
	{ LIPS_106, "FEA_FM4" },
	{ GAME_FM, "FEA_FM5" },
	{ MSX_FM, "FEA_FM6" },
	{ FLASHBACK, "FEA_FM7" },
	{ CHATTERBOX, "FEA_FM8" },
};

static bool
FindNameInTable(int8 pRetune, wchar *&string)
{
	for(const tStationName &row : aStationNames)
		if(row.station == pRetune) {
			string = TheText.Get(row.name);
			return true;
		}
	return false;
}

static bool
FindStationName(int8 pRetune, wchar *&string, wchar *&pCurrentStation)
{
	if(FindNameInTable(pRetune, string))
		return true;

	switch(pRetune) {
	case USERTRACK:
		if (!SampleManager.IsMP3RadioChannelAvailable())
			return false;
		string = TheText.Get("FEA_FM9"); break;
#ifdef RADIO_OFF_TEXT
	case RADIO_OFF: {
		extern wchar WideErrorString[];

		string = TheText.Get("FEA_FMN");
		if(string == WideErrorString) {
			pCurrentStation = nil;
			return false;
		}
		break;
	}
#endif
	default: return false;
	};
	return true;
}

void
cMusicManager::DisplayRadioStationName()
{
	int8 pRetune;
	int8 gStreamedSound;
	static wchar *pCurrentStation = nil;
	static uint8 cDisplay = 0;

	if(!ShouldDrawStationName(this))
		return;

	ForgetStationOfLastCar(this, pCurrentStation);

#ifdef FIX_BUGS
	const int curRadio = GetCarTuning();
#else
	const int curRadio = m_nNextTrack;
#endif

	if(!FindStationToShow(curRadio, pRetune, gStreamedSound))
		return;

	wchar *string;

	if(!FindStationName(pRetune, string, pCurrentStation))
		return;

	if(!UpdateShownStation(this, string, pCurrentStation, cDisplay))
		return;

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
