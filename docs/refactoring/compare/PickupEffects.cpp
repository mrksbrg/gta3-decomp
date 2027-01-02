// The old and the new DoMineEffects, DoMoneyEffects and DoCollectableEffects side by side: near and far pickups at many moments; each shadow, ring and turn with all its numbers, and their order, compared
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int16_t int16; typedef uint8 bool8;
std::vector<uint32>*lg; void L(uint32 v){if(lg->size()>100000)exit(3);lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
#include <cmath>
#define PI 3.14159265358979323846f
#define DEGTORAD(x) ((x) * PI / 180.0f)
#define PICKUP_PHASE(e) PickupPhase(e)
struct CVector{float x,y,z;}; float Sin(float x){return sinf(x);}
float Distance(const CVector&a,const CVector&b){float x=a.x-b.x,y=a.y-b.y,z=a.z-b.z;return sqrtf(x*x+y*y+z*z);}
struct CMatrix{void SetRotateZOnly(float a){L(3);F(a);}}; struct CEntity{CVector pos;CMatrix m;const CVector&GetPosition(){return pos;}CMatrix&GetMatrix(){return m;}};
uint32 now,phase;struct CTimer{static uint32 GetTimeInMilliseconds(){return now;}}; uintptr_t PickupPhase(CEntity*e){return phase;} typedef uintptr_t uintptr;
struct CCamera{CVector p;const CVector&GetPosition(){return p;}}TheCamera;
enum{SHADOWTYPE_ADDITIVE=2};int tex;int*gpShadowExplosionTex=&tex;CEntity*ent;
struct CShadows{
static void StoreStaticShadow(uintptr id,uint8 type,int*t,const CVector*p,float a,float b,float c,float d,int16 i,uint8 r,uint8 g,uint8 bl,float z,float s,float dd,bool t2,float u){L(1);L(id==(uintptr)ent);L(type);L(t==&tex);L(p==&ent->pos);F(a);F(b);F(c);F(d);L(i);L(r);L(g);L(bl);F(z);F(s);F(dd);L(t2);F(u);}};
struct CCoronas{enum{TYPE_STAR,TYPE_RING=5,FLARE_NONE=10,REFLECTION_OFF=20,LOSCHECK_OFF=30,STREAK_OFF=40};static void RegisterCorona(uintptr id,uint8 r,uint8 g,uint8 b,uint8 a,const CVector&p,float s,float d,uint8 t,uint8 f,uint8 re,uint8 lo,uint8 st,float an){L(2);L(id==(uintptr)ent);L(r);L(g);L(b);L(a);L(&p==&ent->pos);F(s);F(d);L(t);L(f);L(re);L(lo);L(st);F(an);}};
namespace Old {
struct CPickups{static void DoMineEffects(CEntity*);static void DoMoneyEffects(CEntity*);static void DoCollectableEffects(CEntity*);};
void
CPickups::DoMineEffects(CEntity *entity)
{
	const CVector &pos = entity->GetPosition();
	float dist = Distance(pos, TheCamera.GetPosition());
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		float s = Sin((float)((CTimer::GetTimeInMilliseconds() + PICKUP_PHASE(entity)) & 0x1FF) * DEGTORAD(360.0f / 0x200));

		int32 red = (MAXDIST - dist) * (0.5f * s + 0.5f) / MAXDIST * 64.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, red, 0, 0, 4.0f, 1.0f, 40.0f,
		                            false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, red, 0, 0, 255, pos, 0.6f, 60.0f, CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	entity->GetMatrix().SetRotateZOnly((float)(CTimer::GetTimeInMilliseconds() & 0x3FF) * DEGTORAD(360.0f / 0x400));
}

void
CPickups::DoMoneyEffects(CEntity *entity)
{
	const CVector &pos = entity->GetPosition();
	float dist = Distance(pos, TheCamera.GetPosition());
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		float s = Sin((float)((CTimer::GetTimeInMilliseconds() + PICKUP_PHASE(entity)) & 0x3FF) * DEGTORAD(360.0f / 0x400));

		int32 green = (MAXDIST - dist) * (0.2f * s + 0.3f) / MAXDIST * 64.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, 0, green, 0, 4.0f, 1.0f,
		                            40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, 0, green, 0, 255, pos, 0.4f, 40.0f, CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	entity->GetMatrix().SetRotateZOnly((float)(CTimer::GetTimeInMilliseconds() & 0x7FF) * DEGTORAD(360.0f / 0x800));
}

void
CPickups::DoCollectableEffects(CEntity *entity)
{
	const CVector &pos = entity->GetPosition();
	float dist = Distance(pos, TheCamera.GetPosition());
	const float MAXDIST = 14.0f;

	if (dist < MAXDIST) {
		float s = Sin((float)((CTimer::GetTimeInMilliseconds() + PICKUP_PHASE(entity)) & 0x7FF) * DEGTORAD(360.0f / 0x800));

		int32 color = (MAXDIST - dist) * (0.5f * s + 0.5f) / MAXDIST * 255.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, color, color, color, 4.0f,
		                            1.0f, 40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, color, color, color, 255, pos, 0.6f, 40.0f, CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	entity->GetMatrix().SetRotateZOnly((float)(CTimer::GetTimeInMilliseconds() & 0xFFF) * DEGTORAD(360.0f / 0x1000));
}
}
// END OF OLD
namespace New {
struct CPickups{static void DoMineEffects(CEntity*);static void DoMoneyEffects(CEntity*);static void DoCollectableEffects(CEntity*);};
// How a pickup glows: the light it throws on the ground, pulsing, and the ring around it
struct tGlowOfPickup
{
	float maxDist;
	uint32 pulseTime;
	float pulse;
	float middle;
	float brightness;
	int32 red, green, blue;
	float ringSize;
	float ringDist;
};

static void
AddGlowOfPickup(CEntity *entity, const tGlowOfPickup &glow)
{
	const CVector &pos = entity->GetPosition();
	float dist = Distance(pos, TheCamera.GetPosition());

	if (dist < glow.maxDist) {
		float s = Sin((float)((CTimer::GetTimeInMilliseconds() + PICKUP_PHASE(entity)) & (glow.pulseTime - 1)) * DEGTORAD(360.0f / glow.pulseTime));

		int32 color = (glow.maxDist - dist) * (glow.pulse * s + glow.middle) / glow.maxDist * glow.brightness;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0,
		                            glow.red * color, glow.green * color, glow.blue * color, 4.0f, 1.0f, 40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, glow.red * color, glow.green * color, glow.blue * color, 255, pos, glow.ringSize, glow.ringDist,
		                         CCoronas::TYPE_RING, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}
}

static void
TurnPickup(CEntity *entity, uint32 turnTime)
{
	entity->GetMatrix().SetRotateZOnly((float)(CTimer::GetTimeInMilliseconds() & (turnTime - 1)) * DEGTORAD(360.0f / turnTime));
}

void
CPickups::DoMineEffects(CEntity *entity)
{
	AddGlowOfPickup(entity, { 20.0f, 0x200, 0.5f, 0.5f, 64.0f, 1, 0, 0, 0.6f, 60.0f });
	TurnPickup(entity, 0x400);
}

void
CPickups::DoMoneyEffects(CEntity *entity)
{
	AddGlowOfPickup(entity, { 20.0f, 0x400, 0.2f, 0.3f, 64.0f, 0, 1, 0, 0.4f, 40.0f });
	TurnPickup(entity, 0x800);
}

void
CPickups::DoCollectableEffects(CEntity *entity)
{
	AddGlowOfPickup(entity, { 14.0f, 0x800, 0.5f, 0.5f, 255.0f, 1, 1, 1, 0.6f, 40.0f });
	TurnPickup(entity, 0x1000);
}
}
// END OF NEW

template<class P>void all(CEntity&e){L(91);P::DoMineEffects(&e);L(92);P::DoMoneyEffects(&e);L(93);P::DoCollectableEffects(&e);}
int main(){std::vector<uint32>a,b;const int n=400000;for(int k=1;k<=n;k++){CEntity e;ent=&e;CVector c={(float)R(4000)-2000,(float)R(4000)-2000,(float)R(100)};TheCamera.p=c;float far_=k%8==0?60.0f:k%8==1?0.0f:12.5f;e.pos.x=c.x+far_*((int)R(2001)-1000)/1000.0f;e.pos.y=c.y+far_*((int)R(2001)-1000)/1000.0f;e.pos.z=c.z+far_*((int)R(2001)-1000)/4000.0f;
if(k%16==2){e.pos=c;e.pos.x+=14.0f;}if(k%16==3){e.pos=c;e.pos.x+=20.0f;}now=k<5000?k:R(9000000);phase=R(5)?R(1u<<24):0;
a.clear();lg=&a;all<Old::CPickups>(e);b.clear();lg=&b;all<New::CPickups>(e);if(a!=b){printf("differs: pickup %d\n",k);return 1;}}printf("same: %d pickups\n",n);}
