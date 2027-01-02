// The old and the new GetCopTalkSfx, GetSwatTalkSfx and GetFBITalkSfx side by side: every sound, long rows with the last phrase kept between them
// drawn: src/audio/AudioLogicPedTalk.cpp a8da82ee6 f45989392
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
enum { NO_SAMPLE = 3033, SFX_COP_VOICE_1_ARREST_1 = 459, SFX_COP_VOICE_1_CHASE_1 = 465, SFX_COP_VOICE_2_ARREST_1 = 472, SFX_FBI_VOICE_1_CHASE_1 = 548, SFX_FBI_VOICE_2_CHASE_1 = 554, SFX_SWAT_VOICE_1_CHASE_1 = 524, SFX_SWAT_VOICE_2_CHASE_1 = 530, SOUND_PED_ARREST_COP = 106, SOUND_PED_ARREST_FBI = 104, SOUND_PED_ARREST_SWAT = 105, SOUND_PED_PURSUIT_COP = 121, SOUND_PED_PURSUIT_FBI = 119, SOUND_PED_PURSUIT_SWAT = 120, };
enum PedState{PED_IDLE,PED_DIE,PED_DEAD,PED_ARRESTED};struct Ped{PedState m_nPedState;}ped;Ped*FindPlayerPed(){L(1);return&ped;}
namespace Old {
struct tPoliceVoices;struct cAudioManager{struct{int32 m_nEntityIndex;}m_sQueueSample;uint32 GetGenericMaleTalkSfx(uint16 s){L(2);L(s);return s*3;}void GetPhrase(uint32&p,uint32&q,uint32 s,uint32 n){L(3);L(q);L(s);L(n);uint32 r=s+(q*7+m_sQueueSample.m_nEntityIndex/60)%n;if(r==q)r=s+(r+1-s)%n;p=q=r;}uint32 GetCopTalkSfx(uint16);uint32 GetSwatTalkSfx(uint16);uint32 GetFBITalkSfx(uint16);uint32 GetPoliceTalkSfx(uint16,const tPoliceVoices&,uint32&);};
static bool
IsArrestedOrDead(PedState pedState)
{
	return pedState == PED_ARRESTED || pedState == PED_DEAD || pedState == PED_DIE;
}

static bool
IsPlayerArrestedOrDead(void)
{
	return IsArrestedOrDead(FindPlayerPed()->m_nPedState);
}

uint32
cAudioManager::GetCopTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound) {
	case SOUND_PED_ARREST_COP:
		GetPhrase(sfx, lastSfx, SFX_COP_VOICE_1_ARREST_1, 6);
		break;
	case SOUND_PED_PURSUIT_COP:
		if (IsPlayerArrestedOrDead())
			return NO_SAMPLE;
		GetPhrase(sfx, lastSfx, SFX_COP_VOICE_1_CHASE_1, 7);
		break;
	default:
		return GetGenericMaleTalkSfx(sound);
	}

	return (SFX_COP_VOICE_2_ARREST_1 - SFX_COP_VOICE_1_ARREST_1) * (m_sQueueSample.m_nEntityIndex % 5) + sfx;
}

uint32
cAudioManager::GetSwatTalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound) {
	case SOUND_PED_ARREST_SWAT:
		GetPhrase(sfx, lastSfx, SFX_SWAT_VOICE_1_CHASE_1, 6);
		break;
	case SOUND_PED_PURSUIT_SWAT:
		if (IsPlayerArrestedOrDead())
			return NO_SAMPLE;
		GetPhrase(sfx, lastSfx, SFX_SWAT_VOICE_1_CHASE_1, 6);
		break;
	default:
		return GetGenericMaleTalkSfx(sound);
	}

	return (SFX_SWAT_VOICE_2_CHASE_1 - SFX_SWAT_VOICE_1_CHASE_1) * (m_sQueueSample.m_nEntityIndex % 4) + sfx;
}

uint32
cAudioManager::GetFBITalkSfx(uint16 sound)
{
	uint32 sfx;
	static uint32 lastSfx = NO_SAMPLE;

	switch (sound) {
	case SOUND_PED_ARREST_FBI:
		GetPhrase(sfx, lastSfx, SFX_FBI_VOICE_1_CHASE_1, 6);
		break;
	case SOUND_PED_PURSUIT_FBI:
		if (IsPlayerArrestedOrDead())
			return NO_SAMPLE;
		GetPhrase(sfx, lastSfx, SFX_FBI_VOICE_1_CHASE_1, 6);
		break;
	default:
		return GetGenericMaleTalkSfx(sound);
	}

	return (SFX_FBI_VOICE_2_CHASE_1 - SFX_FBI_VOICE_1_CHASE_1) * (m_sQueueSample.m_nEntityIndex % 3) + sfx;
}
}
namespace New {
struct tPoliceVoices;struct cAudioManager{struct{int32 m_nEntityIndex;}m_sQueueSample;uint32 GetGenericMaleTalkSfx(uint16 s){L(2);L(s);return s*3;}void GetPhrase(uint32&p,uint32&q,uint32 s,uint32 n){L(3);L(q);L(s);L(n);uint32 r=s+(q*7+m_sQueueSample.m_nEntityIndex/60)%n;if(r==q)r=s+(r+1-s)%n;p=q=r;}uint32 GetCopTalkSfx(uint16);uint32 GetSwatTalkSfx(uint16);uint32 GetFBITalkSfx(uint16);uint32 GetPoliceTalkSfx(uint16,const tPoliceVoices&,uint32&);};
// NEW CODE: above stand the stand-ins, below the words of the draft
static bool
IsArrestedOrDead(PedState pedState)
{
	return pedState == PED_ARRESTED || pedState == PED_DEAD || pedState == PED_DIE;
}

static bool
IsPlayerArrestedOrDead(void)
{
	return IsArrestedOrDead(FindPlayerPed()->m_nPedState);
}

struct tPoliceSamples
{
	uint32 sample;
	uint32 numSamples;
};

// What the police of one kind say
struct tPoliceVoices
{
	uint16 arrestSound;
	tPoliceSamples arrest;
	uint16 pursuitSound;
	tPoliceSamples pursuit;
	int32 samplesPerVoice;
	int32 numVoices;
};

static uint32
GetPoliceTalkSfx(cAudioManager *audio, uint16 sound, const tPoliceVoices &voices, uint32 &lastSfx)
{
	uint32 sfx;

	if (sound == voices.arrestSound) {
		audio->GetPhrase(sfx, lastSfx, voices.arrest.sample, voices.arrest.numSamples);
	} else if (sound == voices.pursuitSound) {
		if (IsPlayerArrestedOrDead())
			return NO_SAMPLE;
		audio->GetPhrase(sfx, lastSfx, voices.pursuit.sample, voices.pursuit.numSamples);
	} else {
		return audio->GetGenericMaleTalkSfx(sound);
	}

	return voices.samplesPerVoice * (audio->m_sQueueSample.m_nEntityIndex % voices.numVoices) + sfx;
}

uint32
cAudioManager::GetCopTalkSfx(uint16 sound)
{
	static const tPoliceVoices voices = { SOUND_PED_ARREST_COP, { SFX_COP_VOICE_1_ARREST_1, 6 }, SOUND_PED_PURSUIT_COP, { SFX_COP_VOICE_1_CHASE_1, 7 }, SFX_COP_VOICE_2_ARREST_1 - SFX_COP_VOICE_1_ARREST_1, 5 };
	static uint32 lastSfx = NO_SAMPLE;

	return GetPoliceTalkSfx(this, sound, voices, lastSfx);
}

uint32
cAudioManager::GetSwatTalkSfx(uint16 sound)
{
	static const tPoliceVoices voices = { SOUND_PED_ARREST_SWAT, { SFX_SWAT_VOICE_1_CHASE_1, 6 }, SOUND_PED_PURSUIT_SWAT, { SFX_SWAT_VOICE_1_CHASE_1, 6 }, SFX_SWAT_VOICE_2_CHASE_1 - SFX_SWAT_VOICE_1_CHASE_1, 4 };
	static uint32 lastSfx = NO_SAMPLE;

	return GetPoliceTalkSfx(this, sound, voices, lastSfx);
}

uint32
cAudioManager::GetFBITalkSfx(uint16 sound)
{
	static const tPoliceVoices voices = { SOUND_PED_ARREST_FBI, { SFX_FBI_VOICE_1_CHASE_1, 6 }, SOUND_PED_PURSUIT_FBI, { SFX_FBI_VOICE_1_CHASE_1, 6 }, SFX_FBI_VOICE_2_CHASE_1 - SFX_FBI_VOICE_1_CHASE_1, 3 };
	static uint32 lastSfx = NO_SAMPLE;

	return GetPoliceTalkSfx(this, sound, voices, lastSfx);
}
}
// END OF NEW
template<class M>void run(int who,int e,uint16 s,std::vector<uint32>&l){lg=&l;l.clear();M m;m.m_sQueueSample.m_nEntityIndex=e;L(who==0?m.GetCopTalkSfx(s):who==1?m.GetSwatTalkSfx(s):m.GetFBITalkSfx(s));}
int main(){const int n=2000000;std::vector<uint32>a,b;static const uint16 p[]={SOUND_PED_ARREST_COP,SOUND_PED_PURSUIT_COP,SOUND_PED_ARREST_SWAT,SOUND_PED_PURSUIT_SWAT,SOUND_PED_ARREST_FBI,SOUND_PED_PURSUIT_FBI};for(int k=0;k<n;k++){int w=R(3),e=R(5000);uint16 s=k<3*65536?k/3:R(5)?p[R(6)]:R(300);if(k<3*65536)w=k%3;ped.m_nPedState=(PedState)(R(3)?0:R(4));run<Old::cAudioManager>(w,e,s,a);run<New::cAudioManager>(w,e,s,b);if(a!=b){printf("differs at try %d: kind %d, sound %d\n",k,w,s);return 1;}}printf("same: %d sounds\n",n);}
