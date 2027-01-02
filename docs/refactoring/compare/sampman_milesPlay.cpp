// The old and the new functions of cSampleManager for one channel side by side: every channel, open and closed, in every state; each call of the sound library and each answer compared
// settings: EXTERNAL_3D_SOUND
// not compared under: AUDIO_MSS, without it the file holds none of these functions
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
typedef uint32_t uint32; typedef int32_t int32; typedef uint8_t uint8; typedef uint8 bool8;
#define TRUE 1
#define FALSE 0
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);}
enum{CHANNELS=20,GENERIC=12};
#ifdef EXTERNAL_3D_SOUND
enum{CHANNEL_POLICE_RADIO=GENERIC+1,MAXCHANNELS=GENERIC+1,MAX2DCHANNELS=1,FIRST=0,LAST=CHANNEL_POLICE_RADIO};
#else
enum{CHANNEL_POLICE_RADIO=GENERIC,MAXCHANNELS=0,MAX2DCHANNELS=CHANNELS,FIRST=0,LAST=CHANNELS-1};
#endif
enum{SMP_DONE=2,SMP_PLAYING=4,SMP_STOPPED=8};struct S2{uint32 id;};struct S3{uint32 id;};typedef S2*HSAMPLE;typedef S3*H3DSAMPLE;uint32 state;
S2 all2[CHANNELS+2];S3 all3[CHANNELS+2];HSAMPLE around2[CHANNELS+4];H3DSAMPLE around3[CHANNELS+4];
#define opened_2dsamples around2
#define opened_samples around3
#define A(name,k,T) void name(T s){L(k);L(s->id);} void name(T s,uint32 a){L(k);L(s->id);L(a);} void name(T s,uint32 a,int32 b){L(k);L(s->id);L(a);L(b);}
A(AIL_set_sample_playback_rate,1,HSAMPLE) A(AIL_set_sample_loop_block,2,HSAMPLE) A(AIL_set_sample_loop_count,3,HSAMPLE) A(AIL_start_sample,4,HSAMPLE) A(AIL_end_sample,5,HSAMPLE)
A(AIL_set_3D_sample_playback_rate,11,H3DSAMPLE) A(AIL_set_3D_sample_loop_block,12,H3DSAMPLE) A(AIL_set_3D_sample_loop_count,13,H3DSAMPLE) A(AIL_start_3D_sample,14,H3DSAMPLE) A(AIL_end_3D_sample,15,H3DSAMPLE)
uint32 AIL_sample_status(HSAMPLE s){L(6);L(s->id);return state;} uint32 AIL_3D_sample_status(H3DSAMPLE s){L(16);L(s->id);return state;}
namespace Old {
struct cSampleManager{void SetChannelFrequency(uint32,uint32);void SetChannelLoopPoints(uint32,uint32,int32);void SetChannelLoopCount(uint32,uint32);bool8 GetChannelUsedFlag(uint32);void StartChannel(uint32);void StopChannel(uint32);};
#ifdef EXTERNAL_3D_SOUND
static bool8
IsPoliceRadioChannel(uint32 nChannel)
{
	return nChannel == CHANNEL_POLICE_RADIO;
}

static void
SetSampleFrequency3D(uint32 nChannel, uint32 nFreq)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_playback_rate(opened_samples[nChannel], nFreq);
}

static void
SetSampleLoop3D(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_loop_block(opened_samples[nChannel], nLoopStart, nLoopEnd);
}

static void
SetSampleLoopCount3D(uint32 nChannel, uint32 nLoopCount)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_loop_count(opened_samples[nChannel], nLoopCount);
}

static bool8
IsSamplePlaying3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
		return AIL_3D_sample_status(opened_samples[nChannel]) == SMP_PLAYING;
	else
		return FALSE;
}

static void
StartSample3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
		AIL_start_3D_sample(opened_samples[nChannel]);
}
#endif

void
cSampleManager::SetChannelFrequency(uint32 nChannel, uint32 nFreq)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);

	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_set_sample_playback_rate(opened_2dsamples[nChannel - MAXCHANNELS], nFreq);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		SetSampleFrequency3D(nChannel, nFreq);
	}
#endif
}

void
cSampleManager::SetChannelLoopPoints(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_set_sample_loop_block(opened_2dsamples[nChannel - MAXCHANNELS], nLoopStart, nLoopEnd);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		SetSampleLoop3D(nChannel, nLoopStart, nLoopEnd);
	}
#endif
}

void
cSampleManager::SetChannelLoopCount(uint32 nChannel, uint32 nLoopCount)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_set_sample_loop_count(opened_2dsamples[nChannel - MAXCHANNELS], nLoopCount);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		SetSampleLoopCount3D(nChannel, nLoopCount);
	}
#endif
}

bool8
cSampleManager::GetChannelUsedFlag(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			return AIL_sample_status(opened_2dsamples[nChannel - MAXCHANNELS]) == SMP_PLAYING;
		else
			return FALSE;
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		return IsSamplePlaying3D(nChannel);
	}
#endif
	
}

void
cSampleManager::StartChannel(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);

	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_start_sample(opened_2dsamples[nChannel - MAXCHANNELS]);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		StartSample3D(nChannel);
	}
#endif
}

#ifdef EXTERNAL_3D_SOUND
static void
StopSample3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
	{
		if ( AIL_3D_sample_status(opened_samples[nChannel]) == SMP_PLAYING )
			AIL_end_3D_sample(opened_samples[nChannel]);
	}
}
#endif

void
cSampleManager::StopChannel(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	bool8 b2d = IsPoliceRadioChannel(nChannel);
	
	if ( b2d )
	{
#endif
		if ( opened_2dsamples[nChannel - MAXCHANNELS] )
			AIL_end_sample(opened_2dsamples[nChannel - MAXCHANNELS]);
#ifdef EXTERNAL_3D_SOUND
	}
	else
	{
		StopSample3D(nChannel);
	}
#endif
}

}
// END OF OLD
namespace New {
struct cSampleManager{void SetChannelFrequency(uint32,uint32);void SetChannelLoopPoints(uint32,uint32,int32);void SetChannelLoopCount(uint32,uint32);bool8 GetChannelUsedFlag(uint32);void StartChannel(uint32);void StopChannel(uint32);};
#ifdef EXTERNAL_3D_SOUND
static bool8
IsPoliceRadioChannel(uint32 nChannel)
{
	return nChannel == CHANNEL_POLICE_RADIO;
}

static void
SetSampleFrequency3D(uint32 nChannel, uint32 nFreq)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_playback_rate(opened_samples[nChannel], nFreq);
}

static void
SetSampleLoop3D(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_loop_block(opened_samples[nChannel], nLoopStart, nLoopEnd);
}

static void
SetSampleLoopCount3D(uint32 nChannel, uint32 nLoopCount)
{
	if ( opened_samples[nChannel] )
		AIL_set_3D_sample_loop_count(opened_samples[nChannel], nLoopCount);
}

static bool8
IsSamplePlaying3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
		return AIL_3D_sample_status(opened_samples[nChannel]) == SMP_PLAYING;
	else
		return FALSE;
}

static void
StartSample3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
		AIL_start_3D_sample(opened_samples[nChannel]);
}
#endif

static void
SetSampleFrequency2D(uint32 nChannel, uint32 nFreq)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_set_sample_playback_rate(opened_2dsamples[nChannel - MAXCHANNELS], nFreq);
}

void
cSampleManager::SetChannelFrequency(uint32 nChannel, uint32 nFreq)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return SetSampleFrequency3D(nChannel, nFreq);
#endif
	SetSampleFrequency2D(nChannel, nFreq);
}

static void
SetSampleLoop2D(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_set_sample_loop_block(opened_2dsamples[nChannel - MAXCHANNELS], nLoopStart, nLoopEnd);
}

void
cSampleManager::SetChannelLoopPoints(uint32 nChannel, uint32 nLoopStart, int32 nLoopEnd)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return SetSampleLoop3D(nChannel, nLoopStart, nLoopEnd);
#endif
	SetSampleLoop2D(nChannel, nLoopStart, nLoopEnd);
}

static void
SetSampleLoopCount2D(uint32 nChannel, uint32 nLoopCount)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_set_sample_loop_count(opened_2dsamples[nChannel - MAXCHANNELS], nLoopCount);
}

void
cSampleManager::SetChannelLoopCount(uint32 nChannel, uint32 nLoopCount)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return SetSampleLoopCount3D(nChannel, nLoopCount);
#endif
	SetSampleLoopCount2D(nChannel, nLoopCount);
}

static bool8
IsSamplePlaying2D(uint32 nChannel)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		return AIL_sample_status(opened_2dsamples[nChannel - MAXCHANNELS]) == SMP_PLAYING;
	else
		return FALSE;
}

bool8
cSampleManager::GetChannelUsedFlag(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return IsSamplePlaying3D(nChannel);
#endif
	return IsSamplePlaying2D(nChannel);
}

static void
StartSample2D(uint32 nChannel)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_start_sample(opened_2dsamples[nChannel - MAXCHANNELS]);
}

void
cSampleManager::StartChannel(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return StartSample3D(nChannel);
#endif
	StartSample2D(nChannel);
}

#ifdef EXTERNAL_3D_SOUND
static void
StopSample3D(uint32 nChannel)
{
	if ( opened_samples[nChannel] )
	{
		if ( AIL_3D_sample_status(opened_samples[nChannel]) == SMP_PLAYING )
			AIL_end_3D_sample(opened_samples[nChannel]);
	}
}
#endif

static void
StopSample2D(uint32 nChannel)
{
	if ( opened_2dsamples[nChannel - MAXCHANNELS] )
		AIL_end_sample(opened_2dsamples[nChannel - MAXCHANNELS]);
}

void
cSampleManager::StopChannel(uint32 nChannel)
{
#ifdef EXTERNAL_3D_SOUND
	if ( !IsPoliceRadioChannel(nChannel) )
		return StopSample3D(nChannel);
#endif
	StopSample2D(nChannel);
}

}
// END OF NEW

template<class M>void run(int what,uint32 ch,uint32 x,int32 y){M m;switch(what){case 0:m.SetChannelFrequency(ch,x);break;case 1:m.SetChannelLoopPoints(ch,x,y);break;case 2:m.SetChannelLoopCount(ch,x);break;case 3:L(m.GetChannelUsedFlag(ch));break;case 4:m.StartChannel(ch);break;case 5:m.StopChannel(ch);}}
int main(){std::vector<uint32>a,b;int n=0;for(int i=0;i<CHANNELS+2;i++){all2[i].id=100+i;all3[i].id=200+i;}
for(int open=0;open<4;open++)for(int what=0;what<6;what++)for(uint32 ch=FIRST;ch<=LAST;ch++)for(uint32 st:{0u,2u,4u,8u,16u})for(uint32 x:{0u,1u,22050u,0xffffffffu})for(int32 y:{-1,0,7}){state=st;
for(int i=0;i<CHANNELS+2;i++){around2[i]=open&1?&all2[i]:nullptr;around3[i]=open&2?&all3[i]:nullptr;}
a.clear();lg=&a;run<Old::cSampleManager>(what,ch,x,y);b.clear();lg=&b;run<New::cSampleManager>(what,ch,x,y);n++;if(a!=b){printf("differs: function %d, channel %u, open %d, state %u\n",what,ch,open,st);return 1;}}printf("same: %d calls\n",n);}
