// The old and the new cAudioManager::ProcessFrontEnd side by side, one queue of sounds after the other; what is queued is written down with everything it gets
// settings: GTA_PS2
// drawn: src/audio/AudioLogicFrontEnd.cpp 93c58257c 3b0d2fe18
#include <cstdio>
#include <cstdint>
#include <vector>
typedef uint8_t uint8; typedef uint8_t bool8; typedef uint32_t uint32; typedef int32_t int32; typedef int16_t int16;
#define nil NULL
#define TRUE 1
#define FALSE 0
enum{SOUND_41,SOUND_4B,SOUND_CLOCK_TICK,SOUND_EVIDENCE_PICKUP,SOUND_FRONTEND_AUDIO_TEST,SOUND_FRONTEND_FAIL,SOUND_FRONTEND_MENU_BACK,SOUND_FRONTEND_MENU_NAVIGATION,SOUND_FRONTEND_MENU_NEW_PAGE,SOUND_FRONTEND_MENU_SETTING_CHANGE,SOUND_FRONTEND_MENU_STARTING,SOUND_FRONTEND_MONO,SOUND_FRONTEND_RADIO_CHANGE,SOUND_FRONTEND_RADIO_TURN_OFF,SOUND_FRONTEND_STEREO,SOUND_GARAGE_BAD_VEHICLE,SOUND_GARAGE_BOMB1_SET,SOUND_GARAGE_BOMB2_SET,SOUND_GARAGE_BOMB3_SET,SOUND_GARAGE_BOMB_ALREADY_SET,SOUND_GARAGE_NO_MONEY,SOUND_GARAGE_OPENING,SOUND_GARAGE_VEHICLE_ACCEPTED,SOUND_GARAGE_VEHICLE_DECLINED,SOUND_HUD,SOUND_PAGER,SOUND_PART_MISSION_COMPLETE,SOUND_PICKUP_ADRENALINE,SOUND_PICKUP_ARMOUR,SOUND_PICKUP_BONUS,SOUND_PICKUP_ERROR,SOUND_PICKUP_FLOAT_PACKAGE,SOUND_PICKUP_HEALTH,SOUND_PICKUP_HIDDEN_PACKAGE,SOUND_PICKUP_MONEY,SOUND_PICKUP_PACMAN_PACKAGE,SOUND_PICKUP_PACMAN_PILL,SOUND_PICKUP_WEAPON,SOUND_PICKUP_WEAPON_BOUGHT,SOUND_RACE_START_1,SOUND_RACE_START_2,SOUND_RACE_START_3,SOUND_RACE_START_GO,SOUND_UNLOAD_GOLD,SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM,SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM,SOUND_NOT_KNOWN}; enum{SFX_ERROR_FIRE_RIFLE,SFX_ERROR_FIRE_ROCKET_LAUNCHER,SFX_ERROR_LEFT,SFX_HIGHLIGHT_LEFT,SFX_INFO,SFX_MONO,SFX_PAGER,SFX_PAGE_CHANGE_AND_BACK_LEFT,SFX_PART_MISSION_COMPLETE,SFX_PICKUP_1_LEFT,SFX_PICKUP_2_LEFT,SFX_PICKUP_3_LEFT,SFX_PICKUP_ERROR_LEFT,SFX_RADIO_CLICK,SFX_SELECT_LEFT,SFX_START_BUTTON_LEFT,SFX_STEREO_LEFT,SFX_SUB_MENU_BACK_LEFT,SFX_TIMER_BEEP,SFX_NOISE_BURST_1};
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);}
struct cPedParams{bool8 m_bDistanceCalculated;};
struct AudioData{struct{uint32 m_AudioEvents;int16 m_awAudioEvent[4];}m_asAudioEntities[3];struct{int32 m_nEntityIndex;uint32 m_nSampleIndex;}m_sQueueSample;uint32 m_anRandomTable[5];uint32 m_FrameCounter;};
namespace Old {
struct cAudioManager:AudioData{void ProcessFrontEnd();void SetupPedComments(cPedParams&p,int s){L(1);L(p.m_bDistanceCalculated);L(s);}void QueueFrontEndSample(uint32 i,bool8 stereo,bool8 bank,uint8&iSound){L(2);L(i);L(stereo);L(bank);L(iSound);L(m_sQueueSample.m_nSampleIndex);iSound=(iSound+1)%8;m_anRandomTable[0]++;}};
static bool8
StartWaitIfOver(uint32 frame, uint32 &nextFrame)
{
	if (frame <= nextFrame)
		return FALSE;
	nextFrame = frame + 5;
	return TRUE;
}

static bool8
MustMissionSoundWait(bool8 processedPickup, bool8 processedMission, uint32 frame, uint32 &nextFrame)
{
	return !processedPickup && processedMission && !StartWaitIfOver(frame, nextFrame);
}

static bool8
MustPickupSoundWait(bool8 processedPickup, uint32 frameCounter, uint32 &nextFrame)
{
	return processedPickup && !StartWaitIfOver(frameCounter, nextFrame);
}

struct tFrontEndSound
{
	int16 sound;
	uint32 sampleIndex;
	bool8 stereo;
	bool8 frontendBank;
	bool8 pickup;
	bool8 mission;
};

static const tFrontEndSound aFrontEndSounds[] = {
	{ SOUND_FRONTEND_RADIO_TURN_OFF, SFX_RADIO_CLICK, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_RADIO_CHANGE, SFX_RADIO_CLICK, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_HUD, SFX_INFO, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_STARTING, SFX_START_BUTTON_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_NEW_PAGE, SFX_PAGE_CHANGE_AND_BACK_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_NAVIGATION, SFX_HIGHLIGHT_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_SETTING_CHANGE, SFX_SELECT_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_BACK, SFX_SUB_MENU_BACK_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_STEREO, SFX_STEREO_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MONO, SFX_MONO, FALSE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_FAIL, SFX_ERROR_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_RACE_START_GO, SFX_PART_MISSION_COMPLETE, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_PART_MISSION_COMPLETE, SFX_PART_MISSION_COMPLETE, FALSE, FALSE, FALSE, TRUE },
	{ SOUND_RACE_START_3, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_RACE_START_2, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_RACE_START_1, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_CLOCK_TICK, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, SFX_ERROR_FIRE_RIFLE, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, SFX_ERROR_FIRE_ROCKET_LAUNCHER, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_PICKUP_WEAPON_BOUGHT, SFX_PICKUP_1_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_WEAPON, SFX_PICKUP_1_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_BONUS, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_MONEY, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_HIDDEN_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_PACMAN_PILL, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_PACMAN_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_FLOAT_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ERROR, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_NO_MONEY, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_BAD_VEHICLE, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_BOMB_ALREADY_SET, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_OPENING, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB1_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB2_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB3_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_41, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_VEHICLE_DECLINED, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_VEHICLE_ACCEPTED, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_HEALTH, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_4B, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ADRENALINE, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ARMOUR, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_EVIDENCE_PICKUP, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_UNLOAD_GOLD, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
};

static const tFrontEndSound*
FindFrontEndSound(int16 sound)
{
	for (const tFrontEndSound &row : aFrontEndSounds)
		if (row.sound == sound)
			return &row;
	return nil;
}

static bool8
ChooseSoundOutsideTable(cAudioManager *audio, int16 sound, bool8 &frontendBank)
{
	switch (sound) {
	case SOUND_FRONTEND_AUDIO_TEST:
		audio->m_sQueueSample.m_nSampleIndex = audio->m_anRandomTable[0] % 3 + SFX_NOISE_BURST_1;
		frontendBank = TRUE;
		break;
	case SOUND_PAGER:
#ifdef GTA_PS2
	{
		cPedParams pedParams;
		pedParams.m_bDistanceCalculated = TRUE;
		audio->SetupPedComments(pedParams, SOUND_PAGER);
		return FALSE;
	}
#else
		audio->m_sQueueSample.m_nSampleIndex = SFX_PAGER;
		break;
#endif
	default:
		return FALSE;
	}
	return TRUE;
}

void
cAudioManager::ProcessFrontEnd()
{
	bool8 stereo;
	bool8 processedPickup;
	bool8 processedMission;
	bool8 frontendBank;
	int16 sound;

	static uint8 iSound = 0;
	static uint32 cPickupNextFrame = 0;
	static uint32 cPartMisComNextFrame = 0;

	for (uint32 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		processedPickup = FALSE;
		stereo = FALSE;
		processedMission = FALSE;
		frontendBank = FALSE;
		sound = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i];
		const tFrontEndSound *row = FindFrontEndSound(sound);
		if (row != nil) {
			m_sQueueSample.m_nSampleIndex = row->sampleIndex;
			stereo = row->stereo;
			frontendBank = row->frontendBank;
			processedPickup = row->pickup;
			processedMission = row->mission;
		} else if (!ChooseSoundOutsideTable(this, sound, frontendBank))
			continue;

		if (MustPickupSoundWait(processedPickup, m_FrameCounter, cPickupNextFrame))
			continue;
		if (MustMissionSoundWait(processedPickup, processedMission, m_FrameCounter, cPartMisComNextFrame))
			continue;

		QueueFrontEndSample(i, stereo, frontendBank, iSound);
	}
}
}
namespace New {
struct cAudioManager:AudioData{void ProcessFrontEnd();void SetupPedComments(cPedParams&p,int s){L(1);L(p.m_bDistanceCalculated);L(s);}void QueueFrontEndSample(uint32 i,bool8 stereo,bool8 bank,uint8&iSound){L(2);L(i);L(stereo);L(bank);L(iSound);L(m_sQueueSample.m_nSampleIndex);iSound=(iSound+1)%8;m_anRandomTable[0]++;}};
// NEW CODE: above stand the stand-ins, below the words of the draft
static bool8
StartWaitIfOver(uint32 frame, uint32 &nextFrame)
{
	if (frame <= nextFrame)
		return FALSE;
	nextFrame = frame + 5;
	return TRUE;
}

static bool8
MustMissionSoundWait(bool8 processedPickup, bool8 processedMission, uint32 frame, uint32 &nextFrame)
{
	return !processedPickup && processedMission && !StartWaitIfOver(frame, nextFrame);
}

static bool8
MustPickupSoundWait(bool8 processedPickup, uint32 frameCounter, uint32 &nextFrame)
{
	return processedPickup && !StartWaitIfOver(frameCounter, nextFrame);
}

struct tFrontEndSound
{
	int16 sound;
	uint32 sampleIndex;
	bool8 stereo;
	bool8 frontendBank;
	bool8 pickup;
	bool8 mission;
};

static const tFrontEndSound aFrontEndSounds[] = {
	{ SOUND_FRONTEND_RADIO_TURN_OFF, SFX_RADIO_CLICK, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_RADIO_CHANGE, SFX_RADIO_CLICK, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_HUD, SFX_INFO, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_STARTING, SFX_START_BUTTON_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_NEW_PAGE, SFX_PAGE_CHANGE_AND_BACK_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_NAVIGATION, SFX_HIGHLIGHT_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_SETTING_CHANGE, SFX_SELECT_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MENU_BACK, SFX_SUB_MENU_BACK_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_STEREO, SFX_STEREO_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_MONO, SFX_MONO, FALSE, TRUE, FALSE, FALSE },
	{ SOUND_FRONTEND_FAIL, SFX_ERROR_LEFT, TRUE, TRUE, FALSE, FALSE },
	{ SOUND_RACE_START_GO, SFX_PART_MISSION_COMPLETE, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_PART_MISSION_COMPLETE, SFX_PART_MISSION_COMPLETE, FALSE, FALSE, FALSE, TRUE },
	{ SOUND_RACE_START_3, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_RACE_START_2, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_RACE_START_1, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_CLOCK_TICK, SFX_TIMER_BEEP, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, SFX_ERROR_FIRE_RIFLE, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, SFX_ERROR_FIRE_ROCKET_LAUNCHER, FALSE, FALSE, FALSE, FALSE },
	{ SOUND_PICKUP_WEAPON_BOUGHT, SFX_PICKUP_1_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_WEAPON, SFX_PICKUP_1_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_BONUS, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_MONEY, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_HIDDEN_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_PACMAN_PILL, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_PACMAN_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_FLOAT_PACKAGE, SFX_PICKUP_3_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ERROR, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_NO_MONEY, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_BAD_VEHICLE, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_BOMB_ALREADY_SET, SFX_PICKUP_ERROR_LEFT, TRUE, FALSE, FALSE, FALSE },
	{ SOUND_GARAGE_OPENING, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB1_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB2_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_BOMB3_SET, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_41, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_VEHICLE_DECLINED, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_GARAGE_VEHICLE_ACCEPTED, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_HEALTH, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_4B, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ADRENALINE, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_PICKUP_ARMOUR, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_EVIDENCE_PICKUP, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
	{ SOUND_UNLOAD_GOLD, SFX_PICKUP_2_LEFT, TRUE, FALSE, TRUE, FALSE },
};

static const tFrontEndSound*
FindFrontEndSound(int16 sound)
{
	for (const tFrontEndSound &row : aFrontEndSounds)
		if (row.sound == sound)
			return &row;
	return nil;
}

static bool8
ChooseSoundOutsideTable(cAudioManager *audio, int16 sound, bool8 &frontendBank)
{
	switch (sound) {
	case SOUND_FRONTEND_AUDIO_TEST:
		audio->m_sQueueSample.m_nSampleIndex = audio->m_anRandomTable[0] % 3 + SFX_NOISE_BURST_1;
		frontendBank = TRUE;
		break;
	case SOUND_PAGER:
#ifdef GTA_PS2
	{
		cPedParams pedParams;
		pedParams.m_bDistanceCalculated = TRUE;
		audio->SetupPedComments(pedParams, SOUND_PAGER);
		return FALSE;
	}
#else
		audio->m_sQueueSample.m_nSampleIndex = SFX_PAGER;
		break;
#endif
	default:
		return FALSE;
	}
	return TRUE;
}

// The frames in which the next pickup and the next mission sound may start
struct tNextFrames
{
	uint32 pickup;
	uint32 mission;
};

static bool
MustSoundWait(bool8 processedPickup, bool8 processedMission, uint32 frame, tNextFrames &nextFrames)
{
	return MustPickupSoundWait(processedPickup, frame, nextFrames.pickup) ||
		MustMissionSoundWait(processedPickup, processedMission, frame, nextFrames.mission);
}

void
cAudioManager::ProcessFrontEnd()
{
	bool8 stereo;
	bool8 processedPickup;
	bool8 processedMission;
	bool8 frontendBank;
	int16 sound;

	static uint8 iSound = 0;
	static tNextFrames nextFrames = { 0, 0 };

	for (uint32 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		processedPickup = FALSE;
		stereo = FALSE;
		processedMission = FALSE;
		frontendBank = FALSE;
		sound = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i];
		const tFrontEndSound *row = FindFrontEndSound(sound);
		if (row != nil) {
			m_sQueueSample.m_nSampleIndex = row->sampleIndex;
			stereo = row->stereo;
			frontendBank = row->frontendBank;
			processedPickup = row->pickup;
			processedMission = row->mission;
		} else if (!ChooseSoundOutsideTable(this, sound, frontendBank))
			continue;

		if (MustSoundWait(processedPickup, processedMission, m_FrameCounter, nextFrames))
			continue;

		QueueFrontEndSample(i, stereo, frontendBank, iSound);
	}
}
}
// END OF NEW
int main(){const int n=1000000;std::vector<uint32>a,b;Old::cAudioManager o;New::cAudioManager w;uint32 frame=0;
 for(int k=0;k<n;k++){AudioData d;frame=R(5000)?frame+R(4):R(2000000);d.m_FrameCounter=frame;for(auto&e:d.m_asAudioEntities){e.m_AudioEvents=R(5);for(auto&s:e.m_awAudioEvent)s=R(SOUND_NOT_KNOWN+2);if(R(8)==0){int a=R(4);e.m_awAudioEvent[a]=SOUND_PART_MISSION_COMPLETE;}}d.m_sQueueSample={(int32)R(3),R(900)};for(auto&t:d.m_anRandomTable)t=R(1000);
  if(k==0){d.m_FrameCounter=1;d.m_sQueueSample.m_nEntityIndex=0;d.m_asAudioEntities[0]={2,{SOUND_PICKUP_BONUS,SOUND_PART_MISSION_COMPLETE}};}static_cast<AudioData&>(o)=d;static_cast<AudioData&>(w)=d;a.clear();b.clear();lg=&a;o.ProcessFrontEnd();L(o.m_sQueueSample.m_nSampleIndex);lg=&b;w.ProcessFrontEnd();L(w.m_sQueueSample.m_nSampleIndex);if(a!=b){printf("differs at queue %d\n",k);return 1;}}
 printf("same: %d queues\n",n);}
