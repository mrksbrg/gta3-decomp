// The old and the new PlayBackThisFrameInterpolation side by side: rows of packets by chance, and every call and every place in the buffer compared. Try it with and without FIX_REPLAY_BUGS
// settings: FIX_REPLAY_BUGS
// not compared under: GTA_REPLAY, without it the file holds none of these functions
// drawn: src/control/ReplayInterpolation.cpp a8da82ee6 349b4f30d
// missed: ReplayInterpolation.cpp:166 `assert(false);` -> `nothing` assert(false);, the loop ends before it hands on this packet
// missed: ReplayInterpolation.cpp:166 `false` -> `true` assert(false);, the loop ends before it hands on this packet
// missed: ReplayInterpolation.cpp:208 `break;` -> `nothing` break;, what follows does nothing for this packet
// missed: ReplayInterpolation.cpp:212 `break;` -> `nothing` break;, what follows does nothing for this packet
// missed: ReplayInterpolation.cpp:168 `break;` -> `nothing` break;, what follows does nothing for this packet
// missed: ReplayInterpolation.cpp:182 `break;` -> `nothing` break;, what follows does nothing for this packet
// missed: ReplayInterpolation.cpp:167 `++` -> `--` packet.buffer->m_nOffset++;, the loop ends before it hands on this packet
// missed: CReplay::PlayBackPacket: `;` for `break;` in `break;`, what follows does nothing for this packet
// missed: CReplay::PlayBackSurroundings: `true` for `false` in `assert(false);`, the loop ends before it hands on this packet
// missed: CReplay::PlayBackSurroundings: `;` for `break;` in `break;`, what follows does nothing for this packet
// missed: CReplay::PlayBackSurroundings: `--` for `++` in `packet.buffer->m_nOffset++;`, the loop ends before it hands on this packet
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
#define assert(x) L((x)?1:2)
enum{REPLAYPACKET_END,REPLAYPACKET_VEHICLE,REPLAYPACKET_PED_HEADER,REPLAYPACKET_PED_UPDATE,REPLAYPACKET_GENERAL,REPLAYPACKET_CLOCK,REPLAYPACKET_WEATHER,REPLAYPACKET_ENDOFFRAME,REPLAYPACKET_TIMER,REPLAYPACKET_BULLET_TRACES};
struct CAddressInReplayBuffer{uint32 m_nOffset;uint8*m_pBase;uint8 m_bSlot;};
#define PK(n,s) struct n{uint8 type,d[s];};
PK(tVehicleUpdatePacket,11) PK(tPedUpdatePacket,7) PK(tGeneralPacket,15) PK(tClockPacket,3) PK(tWeatherPacket,4) PK(tTimerPacket,8) PK(tBulletTracePacket,19)
struct W{int w;}PlayerWanted;struct Pl{W*m_pWanted;}pl;Pl*FindPlayerPed(){L(3);return&pl;}struct CBulletTraces{static void Init(){L(4);}};uint8 buf[2][1024];void RemoveRemainingEntities(int v,int p){L(5);L(v);L(p);}void ProcessReplayCamera(){L(6);}
void P(const void*p){size_t i=(const uint8*)p-&buf[0][0];L(i);L(*(const uint8*)p);}
struct PacketToPlay{uint8*ptr;uint32 offset;CAddressInReplayBuffer*buffer;float interpolation,split;uint32*pTimer;};struct FirstPoolIndices{int ped,vehicle;};
namespace Old {
struct CReplay{typedef CAddressInReplayBuffer B;static bool PlayBackThisFrameInterpolation(B*,float,uint32*);static void PlayBackPacket(uint8,const PacketToPlay&,FirstPoolIndices&);static void PlayBackSurroundings(uint8,const PacketToPlay&);
 static void PlayBackVehicle(tVehicleUpdatePacket*p,float f,B*b,int&m){L(10);P(p);F(f);L(b->m_nOffset);L(m);m+=p->d[0]%5;}static void PlayBackPedHeader(uint8*p,uint32 o,B*b){L(11);P(p);L(o);b->m_nOffset+=5;}static void PlayBackPed(tPedUpdatePacket*p,float f,B*b,int&m){L(12);P(p);F(f);L(m);m=p->d[0]%9;b->m_nOffset+=sizeof *p;}
 static void PlayBackCamera(tGeneralPacket*p,float f,float s){L(13);P(p);F(f);F(s);}static void PlayBackClock(tClockPacket*p,B*b){L(14);P(p);b->m_nOffset+=sizeof *p;}static void PlayBackWeather(tWeatherPacket*p,B*b){L(15);P(p);b->m_nOffset+=sizeof *p;}static void PlayBackTimer(tTimerPacket*p,B*b,uint32*t){L(16);P(p);if(t)*t=p->d[0];b->m_nOffset+=sizeof *p;}static void PlayBackBulletTrace(tBulletTracePacket*p,B*b){L(17);P(p);b->m_nOffset+=sizeof *p;}
 static bool PlayBackEndOfBuffer(B*b){L(18);L(b->m_nOffset);b->m_nOffset=0;if(b->m_bSlot==1)return true;b->m_bSlot=1;b->m_pBase=buf[1];return false;}};
bool CReplay::PlayBackThisFrameInterpolation(CAddressInReplayBuffer *buffer, float interpolation, uint32 *pTimer){
	/* Mistake. Not even sure what this is even doing here...
	 * PlayerWanted is a backup to restore at the end of replay.
	 * Setting current wanted pointer to it makes it useless.
	 * Causes picking up bribes in replays reducing wanted level bug.
	 * Obviously fact of picking them up is a bug on its own,
	 * but it doesn't cancel this one.
	 */
#ifndef FIX_REPLAY_BUGS
	FindPlayerPed()->m_pWanted = &PlayerWanted;
#endif

	CBulletTraces::Init();
	float split = 1.0f - interpolation;
	int ped_min_index = 0; /* Optimization due to peds and vehicles placed in buffer sequentially. */
	int vehicle_min_index = 0; /* So next ped can't have pool index less than current. */
	for(;;){
		uint8* ptr = buffer->m_pBase;
		uint32 offset = buffer->m_nOffset;
		uint8 type = ptr[offset];
		if (type == REPLAYPACKET_ENDOFFRAME)
			break;
		switch (type) {
		case REPLAYPACKET_END:
		{
			if (PlayBackEndOfBuffer(buffer))
				return true;
			ped_min_index = 0;
			vehicle_min_index = 0;
			break;
		}
		case REPLAYPACKET_VEHICLE:
		{
			tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&ptr[offset];
			PlayBackVehicle(vp, interpolation, buffer, vehicle_min_index);
			buffer->m_nOffset += sizeof(tVehicleUpdatePacket);
			break;
		}
		case REPLAYPACKET_PED_HEADER:
			PlayBackPedHeader(ptr, offset, buffer);
			break;
		case REPLAYPACKET_PED_UPDATE:
		{
			tPedUpdatePacket* pu = (tPedUpdatePacket*)&ptr[offset];
			PlayBackPed(pu, interpolation, buffer, ped_min_index);
			break;
		}
		case REPLAYPACKET_GENERAL:
		{
			tGeneralPacket* pg = (tGeneralPacket*)&ptr[offset];
			PlayBackCamera(pg, interpolation, split);
			buffer->m_nOffset += sizeof(tGeneralPacket);
			break;
		}
		case REPLAYPACKET_CLOCK:
		{
			tClockPacket* pc = (tClockPacket*)&ptr[offset];
			PlayBackClock(pc, buffer);
			break;
		}
		case REPLAYPACKET_WEATHER:
		{
			tWeatherPacket* pw = (tWeatherPacket*)&ptr[offset];
			PlayBackWeather(pw, buffer);
			break;
		}
		case REPLAYPACKET_ENDOFFRAME:
		{
			/* Not supposed to be here. */
			assert(false);
			buffer->m_nOffset++;
			break;
		}
		case REPLAYPACKET_TIMER:
		{
			tTimerPacket* pt = (tTimerPacket*)&ptr[offset];
			PlayBackTimer(pt, buffer, pTimer);
			break;
		}
		case REPLAYPACKET_BULLET_TRACES:
		{
			tBulletTracePacket* pb = (tBulletTracePacket*)&ptr[offset];
			PlayBackBulletTrace(pb, buffer);
		}
		default:
			break;
		}
	}
	buffer->m_nOffset += 4;
	RemoveRemainingEntities(vehicle_min_index, ped_min_index);
	ProcessReplayCamera();
	return false;
}
}
namespace New {
struct CReplay{typedef CAddressInReplayBuffer B;static bool PlayBackThisFrameInterpolation(B*,float,uint32*);static void PlayBackPacket(uint8,const PacketToPlay&,FirstPoolIndices&);static void PlayBackSurroundings(uint8,const PacketToPlay&);
 static void PlayBackVehicle(tVehicleUpdatePacket*p,float f,B*b,int&m){L(10);P(p);F(f);L(b->m_nOffset);L(m);m+=p->d[0]%5;}static void PlayBackPedHeader(uint8*p,uint32 o,B*b){L(11);P(p);L(o);b->m_nOffset+=5;}static void PlayBackPed(tPedUpdatePacket*p,float f,B*b,int&m){L(12);P(p);F(f);L(m);m=p->d[0]%9;b->m_nOffset+=sizeof *p;}
 static void PlayBackCamera(tGeneralPacket*p,float f,float s){L(13);P(p);F(f);F(s);}static void PlayBackClock(tClockPacket*p,B*b){L(14);P(p);b->m_nOffset+=sizeof *p;}static void PlayBackWeather(tWeatherPacket*p,B*b){L(15);P(p);b->m_nOffset+=sizeof *p;}static void PlayBackTimer(tTimerPacket*p,B*b,uint32*t){L(16);P(p);if(t)*t=p->d[0];b->m_nOffset+=sizeof *p;}static void PlayBackBulletTrace(tBulletTracePacket*p,B*b){L(17);P(p);b->m_nOffset+=sizeof *p;}
 static bool PlayBackEndOfBuffer(B*b){L(18);L(b->m_nOffset);b->m_nOffset=0;if(b->m_bSlot==1)return true;b->m_bSlot=1;b->m_pBase=buf[1];return false;}};
// NEW CODE: above stand the stand-ins, below the words of the draft
void CReplay::PlayBackSurroundings(uint8 type, const PacketToPlay &packet)
{
	switch (type) {
	case REPLAYPACKET_GENERAL:
	{
		tGeneralPacket* pg = (tGeneralPacket*)&packet.ptr[packet.offset];
		PlayBackCamera(pg, packet.interpolation, packet.split);
		packet.buffer->m_nOffset += sizeof(tGeneralPacket);
		break;
	}
	case REPLAYPACKET_CLOCK:
	{
		tClockPacket* pc = (tClockPacket*)&packet.ptr[packet.offset];
		PlayBackClock(pc, packet.buffer);
		break;
	}
	case REPLAYPACKET_WEATHER:
	{
		tWeatherPacket* pw = (tWeatherPacket*)&packet.ptr[packet.offset];
		PlayBackWeather(pw, packet.buffer);
		break;
	}
	case REPLAYPACKET_ENDOFFRAME:
	{
		/* Not supposed to be here. */
		assert(false);
		packet.buffer->m_nOffset++;
		break;
	}
	case REPLAYPACKET_TIMER:
	{
		tTimerPacket* pt = (tTimerPacket*)&packet.ptr[packet.offset];
		PlayBackTimer(pt, packet.buffer, packet.pTimer);
		break;
	}
	case REPLAYPACKET_BULLET_TRACES:
	{
		tBulletTracePacket* pb = (tBulletTracePacket*)&packet.ptr[packet.offset];
		PlayBackBulletTrace(pb, packet.buffer);
	}
	default:
		break;
	}
}

void CReplay::PlayBackPacket(uint8 type, const PacketToPlay &packet, FirstPoolIndices &first)
{
	switch (type) {
	case REPLAYPACKET_END:
		// the buffer starts again
		first.ped = 0;
		first.vehicle = 0;
		break;
	case REPLAYPACKET_VEHICLE:
	{
		tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&packet.ptr[packet.offset];
		PlayBackVehicle(vp, packet.interpolation, packet.buffer, first.vehicle);
		packet.buffer->m_nOffset += sizeof(tVehicleUpdatePacket);
		break;
	}
	case REPLAYPACKET_PED_HEADER:
		PlayBackPedHeader(packet.ptr, packet.offset, packet.buffer);
		break;
	case REPLAYPACKET_PED_UPDATE:
	{
		tPedUpdatePacket* pu = (tPedUpdatePacket*)&packet.ptr[packet.offset];
		PlayBackPed(pu, packet.interpolation, packet.buffer, first.ped);
		break;
	}
	default:
		PlayBackSurroundings(type, packet);
		break;
	}
}

bool CReplay::PlayBackThisFrameInterpolation(CAddressInReplayBuffer *buffer, float interpolation, uint32 *pTimer){
	/* Mistake. Not even sure what this is even doing here...
	 * PlayerWanted is a backup to restore at the end of replay.
	 * Setting current wanted pointer to it makes it useless.
	 * Causes picking up bribes in replays reducing wanted level bug.
	 * Obviously fact of picking them up is a bug on its own,
	 * but it doesn't cancel this one.
	 */
#ifndef FIX_REPLAY_BUGS
	FindPlayerPed()->m_pWanted = &PlayerWanted;
#endif

	CBulletTraces::Init();
	float split = 1.0f - interpolation;
	/* Optimization due to peds and vehicles placed in buffer sequentially. */
	FirstPoolIndices first = { 0, 0 }; /* So next ped can't have pool index less than current. */
	for(;;){
		uint8* ptr = buffer->m_pBase;
		uint32 offset = buffer->m_nOffset;
		uint8 type = ptr[offset];
		if (type == REPLAYPACKET_ENDOFFRAME)
			break;
		if (type == REPLAYPACKET_END && PlayBackEndOfBuffer(buffer))
			return true;
		PlayBackPacket(type, { ptr, offset, buffer, interpolation, split, pTimer }, first);
	}
	buffer->m_nOffset += 4;
	RemoveRemainingEntities(first.vehicle, first.ped);
	ProcessReplayCamera();
	return false;
}
}
// END OF NEW
uint32 fill(uint8*b){static const int sz[]={1,12,5,8,16,4,5,4,9,20};uint32 i=0;int n=R(30);for(int k=0;k<n;k++){int t=R(12)==0?0:R(4)?1+R(6):8+R(2);b[i]=t;for(int j=1;j<sz[t];j++)b[i+j]=R(256);i+=sz[t];if(t==0)return i;}b[i]=R(3)?7:0;for(int j=1;j<9;j++)b[i+j]=R(256);return i;}
int main(){const int n=1000000;int ends=0;std::vector<uint32>a,b;for(int k=0;k<n;k++){fill(buf[0]);fill(buf[1]);float f=R(1001)*0.001f;int st=R(8)==0;bool t=R(5);for(int i=0;i<2;i++){std::vector<uint32>&l=i?b:a;l.clear();lg=&l;CAddressInReplayBuffer q={0,buf[st],(uint8)st};uint32 tm=77;pl.m_pWanted=nil;bool r=i?New::CReplay::PlayBackThisFrameInterpolation(&q,f,t?&tm:nil):Old::CReplay::PlayBackThisFrameInterpolation(&q,f,t?&tm:nil);L(r);L(q.m_nOffset);L(q.m_bSlot);L(tm);L(pl.m_pWanted==&PlayerWanted);ends+=r;}if(a!=b){printf("differs at frame %d\n",k);return 1;}}printf("same: %d frames, %d ended the replay\n",n,ends/2);}
