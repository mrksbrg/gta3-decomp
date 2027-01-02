// The old and the new cAudioManager::ProcessPornCinema side by side: every sound of the scripts, at every distance
// settings: FIX_BUGS, GTA_PS2
// drawn: src/audio/AudioLogicScriptPlaces.cpp e36a0118a 93c58257c
// missed: AudioLogicScriptPlaces.cpp:125 `<` -> `<=` for (uint32 i = 0; i < ARRAY_SIZE(aPornCinemas); i++) {, it looks one row too far, and nothing that stands there matches
// missed: FindPornCinema: ` <= ` for ` < ` in `for (uint32 i = 0; i < ARRAY_SIZE(aPornCinemas); i++) {`, it looks one row too far, and nothing that stands there matches
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32;
#define nil NULL
#define TRUE 1
#define FALSE 0
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define SQR(x) ((x) * (x))
#define Sqrt sqrtf
enum{SCRIPT_SOUND_FIRST=10,SCRIPT_SOUND_PORN_CINEMA_1_S,SCRIPT_SOUND_PORN_CINEMA_1_L,SCRIPT_SOUND_PORN_CINEMA_2_S,SCRIPT_SOUND_PORN_CINEMA_2_L,SCRIPT_SOUND_PORN_CINEMA_3_S,SCRIPT_SOUND_PORN_CINEMA_3_L,SCRIPT_SOUND_MISTY_SEX_S,SCRIPT_SOUND_MISTY_SEX_L};
enum{PORN_CINEMA_SHORT_MAX_DIST=20,PORN_CINEMA_LONG_MAX_DIST=80}; enum{SFX_BANK_BUILDING_PORN_1=40,SFX_BANK_BUILDING_PORN_2,SFX_BANK_BUILDING_PORN_3};
enum eSfxSample{SFX_PORN_1_LOOP=100,SFX_PORN_1_GROAN_1,SFX_PORN_1_GROAN_2,SFX_PORN_2_LOOP,SFX_PORN_2_GROAN_1,SFX_PORN_2_GROAN_2,SFX_PORN_3_LOOP,SFX_PORN_3_GROAN_1,SFX_PORN_3_GROAN_2};
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
struct AudioData{struct{uint32 m_nSampleIndex,m_nBankIndex;float m_MaxDistance,m_fDistance,m_vecPos;}m_sQueueSample;bool loads;void log(){L(m_sQueueSample.m_nSampleIndex);L(m_sQueueSample.m_nBankIndex);F(m_sQueueSample.m_MaxDistance);F(m_sQueueSample.m_fDistance);}};
namespace Old {
struct cAudioManager:AudioData{void ProcessPornCinema(uint8);float GetDistanceSquared(float p){L(1);log();return p;}bool LoadBankIfNecessary(uint32 b){L(2);L(b);log();return loads;}void QueuePornCinemaSamples(uint8 s,eSfxSample g){L(3);L(s);L(g);log();}};
void
cAudioManager::ProcessPornCinema(uint8 sound)
{
	eSfxSample sample;
	float distSquared;
	float maxDistSquared;

	switch (sound) {
	case SCRIPT_SOUND_PORN_CINEMA_1_S:
	case SCRIPT_SOUND_MISTY_SEX_S:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_1_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_1;
		maxDistSquared = SQR(PORN_CINEMA_SHORT_MAX_DIST);
		sample = SFX_PORN_1_GROAN_1;
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_1_L:
	case SCRIPT_SOUND_MISTY_SEX_L:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_1_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_1;
		maxDistSquared = SQR(PORN_CINEMA_LONG_MAX_DIST);
		sample = SFX_PORN_1_GROAN_1;
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_LONG_MAX_DIST;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_2_S:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_2_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_2;
		maxDistSquared = SQR(PORN_CINEMA_SHORT_MAX_DIST);
		sample = SFX_PORN_2_GROAN_1;
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_SHORT_MAX_DIST;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_2_L:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_2_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_2;
		maxDistSquared = SQR(PORN_CINEMA_LONG_MAX_DIST);
		sample = SFX_PORN_2_GROAN_1;
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_LONG_MAX_DIST;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_3_S:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_3_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_3;
		maxDistSquared = SQR(PORN_CINEMA_SHORT_MAX_DIST);
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_SHORT_MAX_DIST;
		sample = SFX_PORN_3_GROAN_1;
		break;
	case SCRIPT_SOUND_PORN_CINEMA_3_L:
		m_sQueueSample.m_nSampleIndex = SFX_PORN_3_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_PORN_3;
		maxDistSquared = SQR(PORN_CINEMA_LONG_MAX_DIST);
		m_sQueueSample.m_MaxDistance = PORN_CINEMA_LONG_MAX_DIST;
		sample = SFX_PORN_3_GROAN_1;
		break;
	default:
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(m_sQueueSample.m_nBankIndex))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	QueuePornCinemaSamples(sound, sample);
}

}
namespace New {
struct cAudioManager:AudioData{void ProcessPornCinema(uint8);float GetDistanceSquared(float p){L(1);log();return p;}bool LoadBankIfNecessary(uint32 b){L(2);L(b);log();return loads;}void QueuePornCinemaSamples(uint8 s,eSfxSample g){L(3);L(s);L(g);log();}};
// NEW CODE: above stand the stand-ins, below the words of the draft
// A cinema or a flat: what is heard there and how far
struct tPornCinema
{
	uint8 sound;
	uint32 loop;
	uint8 bank;
	eSfxSample groan;
	float maxDistance;
};

static const tPornCinema aPornCinemas[] = {
	{ SCRIPT_SOUND_PORN_CINEMA_1_S, SFX_PORN_1_LOOP, SFX_BANK_BUILDING_PORN_1, SFX_PORN_1_GROAN_1, PORN_CINEMA_SHORT_MAX_DIST },
	{ SCRIPT_SOUND_MISTY_SEX_S, SFX_PORN_1_LOOP, SFX_BANK_BUILDING_PORN_1, SFX_PORN_1_GROAN_1, PORN_CINEMA_SHORT_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_1_L, SFX_PORN_1_LOOP, SFX_BANK_BUILDING_PORN_1, SFX_PORN_1_GROAN_1, PORN_CINEMA_LONG_MAX_DIST },
	{ SCRIPT_SOUND_MISTY_SEX_L, SFX_PORN_1_LOOP, SFX_BANK_BUILDING_PORN_1, SFX_PORN_1_GROAN_1, PORN_CINEMA_LONG_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_2_S, SFX_PORN_2_LOOP, SFX_BANK_BUILDING_PORN_2, SFX_PORN_2_GROAN_1, PORN_CINEMA_SHORT_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_2_L, SFX_PORN_2_LOOP, SFX_BANK_BUILDING_PORN_2, SFX_PORN_2_GROAN_1, PORN_CINEMA_LONG_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_3_S, SFX_PORN_3_LOOP, SFX_BANK_BUILDING_PORN_3, SFX_PORN_3_GROAN_1, PORN_CINEMA_SHORT_MAX_DIST },
	{ SCRIPT_SOUND_PORN_CINEMA_3_L, SFX_PORN_3_LOOP, SFX_BANK_BUILDING_PORN_3, SFX_PORN_3_GROAN_1, PORN_CINEMA_LONG_MAX_DIST },
};

static const tPornCinema *
FindPornCinema(uint8 sound)
{
	for (uint32 i = 0; i < ARRAY_SIZE(aPornCinemas); i++) {
		if (aPornCinemas[i].sound == sound)
			return &aPornCinemas[i];
	}
	return nil;
}

void
cAudioManager::ProcessPornCinema(uint8 sound)
{
	eSfxSample sample;
	float distSquared;
	float maxDistSquared;

	const tPornCinema *cinema = FindPornCinema(sound);
	if (cinema == nil)
		return;
	m_sQueueSample.m_nSampleIndex = cinema->loop;
	m_sQueueSample.m_nBankIndex = cinema->bank;
	maxDistSquared = SQR(cinema->maxDistance);
	sample = cinema->groan;
	m_sQueueSample.m_MaxDistance = cinema->maxDistance;
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (!(distSquared < maxDistSquared))
		return;

#ifdef GTA_PS2
	if (!LoadBankIfNecessary(m_sQueueSample.m_nBankIndex))
		return;
#endif
	m_sQueueSample.m_fDistance = Sqrt(distSquared);
	QueuePornCinemaSamples(sound, sample);
}

}
// END OF NEW
// not compared: a sound outside the eight, without FIX_BUGS (the old function then compares with a distance that was never set)
int main(){const int n=1000000;std::vector<uint32>a,b;Old::cAudioManager o;New::cAudioManager w;
 for(int k=0;k<n;k++){
#ifdef FIX_BUGS
  uint8 s=R(30);
#else
  uint8 s=SCRIPT_SOUND_PORN_CINEMA_1_S+R(8);
#endif
  AudioData d={{R(9),R(9),(float)R(9),(float)R(9),R(5)==0?400.f:R(5)==0?6400.f:R(90000)*.1f},R(2)!=0};static_cast<AudioData&>(o)=d;static_cast<AudioData&>(w)=d;
  a.clear();b.clear();lg=&a;o.ProcessPornCinema(s);o.log();lg=&b;w.ProcessPornCinema(s);w.log();if(a!=b){printf("differs at sound %d, number %d\n",k,s);return 1;}}
 printf("same: %d sounds\n",n);}
