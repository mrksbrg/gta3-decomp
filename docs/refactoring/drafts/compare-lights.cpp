// The old and the new functions side by side: same input, and everything they do compared in order
#include <cstdio>
#include <cstdint>
#include <vector>
#include <cstring>
typedef uint8_t uint8; typedef int8_t int8; typedef int32_t int32; typedef uint32_t uint32; typedef uint16_t RwImVertexIndex;
typedef uintptr_t uintptr;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
std::vector<uint32> *lg; void logi(uint32 v){lg->push_back(v);} void lgf(float f){uint32 v;memcpy(&v,&f,4);logi(v);}
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}};
CVector operator*(const CVector&a,float f){return CVector(a.x*f,a.y*f,a.z*f);} CVector operator*(float f,const CVector&a){return CVector(a.x*f,a.y*f,a.z*f);}
CVector operator/(const CVector&a,float f){return CVector(a.x/f,a.y/f,a.z/f);} CVector operator+(const CVector&a,const CVector&b){return CVector(a.x+b.x,a.y+b.y,a.z+b.z);}
void logv(const CVector&v){lgf(v.x);lgf(v.y);lgf(v.z);}
uint32 seed=1; uint32 rnd(){seed=seed*1103515245+12345;return seed>>8;} float rf(){return (rnd()%20001)/1000.0f-10.0f;} CVector rv(){float a=rf(),b=rf(),c=rf();return CVector(a,b,c);}
uint32 rs; struct CGeneral{static int GetRandomNumber(){rs=rs*69069+1;logi(7);return rs>>16;}};
struct{CVector r,u;CVector&GetRight(){return r;}CVector&GetUp(){return u;}}TheCamera;
struct CBrightLight{CVector m_pos,m_up,m_side,m_front;float m_camDist;uint8 m_type,m_red,m_green,m_blue;};
enum{BRIGHTLIGHT_INVALID,BRIGHTLIGHT_TRAFFIC_GREEN,BRIGHTLIGHT_TRAFFIC_YELLOW,BRIGHTLIGHT_TRAFFIC_RED,BRIGHTLIGHT_FRONT_LONG,BRIGHTLIGHT_FRONT_SMALL,BRIGHTLIGHT_FRONT_BIG,BRIGHTLIGHT_FRONT_TALL,BRIGHTLIGHT_REAR_LONG,BRIGHTLIGHT_REAR_SMALL,BRIGHTLIGHT_REAR_BIG,BRIGHTLIGHT_REAR_TALL,BRIGHTLIGHT_SIREN};
int TempBufferVerticesStored,TempBufferIndicesStored; RwImVertexIndex TempBufferRenderIndexList[200]; int TempBufferRenderVertices[100];
#define TEMPBUFFERINDEXSIZE 1024
#define TEMPBUFFERVERTSIZE 256
void RwIm3DVertexSetRGBA(int*p,uint8 r,uint8 g,uint8 b,uint8 a){logi(p-TempBufferRenderVertices);logi(r);logi(g);logi(b);logi(a);} void RwIm3DVertexSetPos(int*p,float x,float y,float z){logi(p-TempBufferRenderVertices);lgf(x);lgf(y);lgf(z);}
#define RwRenderStateSet(a,b)
uint32 now; struct CTimer{static uint32 GetTimeInMilliseconds(){return now;}};
struct Mat{CVector a,b,c,p;CVector operator*(const CVector&v)const{return a*v.x+b*v.y+c*v.z+p;}};
struct CAutomobile{int m;Mat t;int GetModelIndex(){return m;}Mat&GetMatrix(){return t;}CVector GetPosition(){return t.p;}CVector GetUp(){return t.c;}};
enum{MI_FIRETRUCK=97,MI_AMBULAN=106,MI_POLICE=116,MI_ENFORCER=117};
struct CCoronas{enum{TYPE_STAR,FLARE_NONE=0,FLARE_HEADLIGHTS=2,REFLECTION_OFF=0,LOSCHECK_OFF=0,STREAK_OFF=0};
static void RegisterCorona(uint32 id,uint8 r,uint8 g,uint8 b,uint8 a,const CVector&p,float s,float d,uint8 t,int8 f,uint8 x,uint8 y,uint8 z,float w){logi(1);logi(id);logi(r);logi(g);logi(b);logi(a);logv(p);lgf(s);lgf(d);logi(t);logi(f);logi(x);logi(y);logi(z);lgf(w);}
static void UpdateCoronaCoors(uint32 id,const CVector&p,float d,float w){logi(2);logi(id);logv(p);lgf(d);lgf(w);}};
#define BRIGHTLIGHTS_MAX_DIST (60.0f)	// invisible beyond this
#define BRIGHTLIGHTS_FADE_DIST (45.0f)	// strongest between these two
#define CARLIGHTS_MAX_DIST (30.0f)
#define CARLIGHTS_FADE_DIST (15.0f)	// 31 for close lights
namespace Old {
static float TrafficLightsSide[6] = { -0.09f, 0.09f, 0.162f, 0.09f, -0.09f, -0.162f };
static float TrafficLightsUp[6] = { 0.162f, 0.162f, 0.0f, -0.162f, -0.162f, 0.0f };
static float LongCarHeadLightsSide[8] = { -0.2f, 0.2f, -0.2f, 0.2f, -0.2f, 0.2f, -0.2f, 0.2f };
static float LongCarHeadLightsFront[8] = { 0.1f, 0.1f, -0.1f, -0.1f, 0.1f, 0.1f, -0.1f, -0.1f };
static float LongCarHeadLightsUp[8] = { 0.1f, 0.1f, 0.1f, 0.1f, -0.1f, -0.1f, -0.1f, -0.1f };
static float SmallCarHeadLightsSide[8] = { -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f };
static float SmallCarHeadLightsFront[8] = { 0.08f, 0.08f, -0.08f, -0.08f, 0.08f, 0.08f, -0.08f, -0.08f };
static float SmallCarHeadLightsUp[8] = { 0.08f, 0.08f, 0.08f, 0.08f, -0.08f, -0.08f, -0.08f, -0.08f };
static float BigCarHeadLightsSide[8] = { -0.15f, 0.15f, -0.15f, 0.15f, -0.15f, 0.15f, -0.15f, 0.15f };
static float BigCarHeadLightsFront[8] = { 0.15f, 0.15f, -0.15f, -0.15f, 0.15f, 0.15f, -0.15f, -0.15f };
static float BigCarHeadLightsUp[8] = { 0.15f, 0.15f, 0.15f, 0.15f, -0.15f, -0.15f, -0.15f, -0.15f };
static float TallCarHeadLightsSide[8] = { -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f };
static float TallCarHeadLightsFront[8] = { 0.08f, 0.08f, -0.08f, -0.08f, 0.08f, 0.08f, -0.08f, -0.08f };
static float TallCarHeadLightsUp[8] = { 0.2f, 0.2f, 0.2f, 0.2f, -0.2f, -0.2f, -0.2f, -0.2f };
static float SirenLightsSide[6] = { -0.04f, 0.04f, 0.06f, 0.04f, -0.04f, -0.06f };
static float SirenLightsUp[6] = { 0.06f, 0.06f, 0.0f, -0.06f, -0.06f, 0.0f };
static RwImVertexIndex TrafficLightIndices[4*3] = { 0, 1, 5,  1, 2, 3,  1, 3, 4,  1, 4, 5 };

static RwImVertexIndex CubeIndices[12*3] = {
	0, 2, 1,  1, 2, 3,  3, 5, 1,  3, 7, 5,
	2, 7, 3,  2, 6, 7,  4, 0, 1,  4, 1, 5,
	6, 0, 4,  6, 2, 0,  6, 5, 7,  6, 4, 5
};

static void
AddCubeIndices(void)
{
	int j;

	for(j = 0; j < 12*3; j++)
		TempBufferRenderIndexList[TempBufferIndicesStored+j] = CubeIndices[j] + TempBufferVerticesStored;
	TempBufferVerticesStored += 8;
	TempBufferIndicesStored += 12*3;
}

static void
AddHexagonIndices(void)
{
	int j;

	for(j = 0; j < 4*3; j++)
		TempBufferRenderIndexList[TempBufferIndicesStored+j] = TrafficLightIndices[j] + TempBufferVerticesStored;
	TempBufferVerticesStored += 6;
	TempBufferIndicesStored += 4*3;
}

static bool
IsCarLight(const CBrightLight &light)
{
	return light.m_type >= BRIGHTLIGHT_FRONT_LONG && light.m_type <= BRIGHTLIGHT_REAR_TALL;
}

static int
FindBrightLightAlpha(int i, CBrightLight *brightLights)
{
	int a;
	if(brightLights[i].m_camDist < BRIGHTLIGHTS_FADE_DIST)
		a = 255;
	else
		a = 255*(1.0f - (brightLights[i].m_camDist-BRIGHTLIGHTS_FADE_DIST)/(BRIGHTLIGHTS_MAX_DIST-BRIGHTLIGHTS_FADE_DIST));
	// fade car lights down to 31 as they come near
	if(IsCarLight(brightLights[i])){
		if(brightLights[i].m_camDist < CARLIGHTS_FADE_DIST)
			a = 31;
		else if(brightLights[i].m_camDist < CARLIGHTS_MAX_DIST)
			a = 31 + (255-31)*((brightLights[i].m_camDist-CARLIGHTS_FADE_DIST)/(CARLIGHTS_MAX_DIST-CARLIGHTS_FADE_DIST));
	}
	return a;
}

static void
SetBrightLightRenderStates(void)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
}

static bool
AreBuffersFullForLight(void)
{
	return TempBufferIndicesStored > TEMPBUFFERINDEXSIZE-40 || TempBufferVerticesStored > TEMPBUFFERVERTSIZE-40;
}

static void
FindBrightLightColour(const CBrightLight &light, int &r, int &g, int &b)
{
	float flicker = (CGeneral::GetRandomNumber()&0xFF) * 0.2f;
	switch(light.m_type){
	case BRIGHTLIGHT_TRAFFIC_GREEN:
		r = flicker; g = 255; b = flicker;
		break;
	case BRIGHTLIGHT_TRAFFIC_YELLOW:
		r = 255; g = 128; b = flicker;
		break;
	case BRIGHTLIGHT_TRAFFIC_RED:
		r = 255; g = flicker; b = flicker;
		break;

	case BRIGHTLIGHT_FRONT_LONG:
	case BRIGHTLIGHT_FRONT_SMALL:
	case BRIGHTLIGHT_FRONT_BIG:
	case BRIGHTLIGHT_FRONT_TALL:
		r = 255; g = 255; b = 255;
		break;

	case BRIGHTLIGHT_REAR_LONG:
	case BRIGHTLIGHT_REAR_SMALL:
	case BRIGHTLIGHT_REAR_BIG:
	case BRIGHTLIGHT_REAR_TALL:
		r = 255; g = flicker; b = flicker;
		break;

	case BRIGHTLIGHT_SIREN:
		r = light.m_red;
		g = light.m_green;
		b = light.m_blue;
		break;
	}
}

static void
AddBrightLight(int i, CBrightLight *brightLights)
{
	int j;
	CVector pos;

	int r, g, b, a;
	FindBrightLightColour(brightLights[i], r, g, b);

	a = FindBrightLightAlpha(i, brightLights);

	switch(brightLights[i].m_type){
	case BRIGHTLIGHT_TRAFFIC_GREEN:
	case BRIGHTLIGHT_TRAFFIC_YELLOW:
	case BRIGHTLIGHT_TRAFFIC_RED:
		for(j = 0; j < 6; j++){
			pos = TrafficLightsSide[j]*brightLights[i].m_side +
				TrafficLightsUp[j]*brightLights[i].m_up +
				brightLights[i].m_pos;
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored+j], r, g, b, a);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored+j], pos.x, pos.y, pos.z);
		}
		AddHexagonIndices();
		break;

	case BRIGHTLIGHT_FRONT_LONG:
	case BRIGHTLIGHT_REAR_LONG:
		for(j = 0; j < 8; j++){
			pos = LongCarHeadLightsSide[j]*brightLights[i].m_side +
				LongCarHeadLightsUp[j]*brightLights[i].m_up +
				LongCarHeadLightsFront[j]*brightLights[i].m_front +
				brightLights[i].m_pos;
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored+j], r, g, b, a);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored+j], pos.x, pos.y, pos.z);
		}
		AddCubeIndices();
		break;

	case BRIGHTLIGHT_FRONT_SMALL:
	case BRIGHTLIGHT_REAR_SMALL:
		for(j = 0; j < 8; j++){
			pos = SmallCarHeadLightsSide[j]*brightLights[i].m_side +
				SmallCarHeadLightsUp[j]*brightLights[i].m_up +
				SmallCarHeadLightsFront[j]*brightLights[i].m_front +
				brightLights[i].m_pos;
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored+j], r, g, b, a);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored+j], pos.x, pos.y, pos.z);
		}
		AddCubeIndices();
		break;

	case BRIGHTLIGHT_FRONT_BIG:
	case BRIGHTLIGHT_REAR_BIG:
		for (j = 0; j < 8; j++) {
		pos = BigCarHeadLightsSide[j] * brightLights[i].m_side +
			BigCarHeadLightsUp[j] * brightLights[i].m_up +
			BigCarHeadLightsFront[j] * brightLights[i].m_front +
			brightLights[i].m_pos;
		RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored + j], r, g, b, a);
		RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored + j], pos.x, pos.y, pos.z);
	}
	AddCubeIndices();
	break;

	case BRIGHTLIGHT_FRONT_TALL:
	case BRIGHTLIGHT_REAR_TALL:
		for(j = 0; j < 8; j++){
			pos = TallCarHeadLightsSide[j]*brightLights[i].m_side +
				TallCarHeadLightsUp[j]*brightLights[i].m_up +
				TallCarHeadLightsFront[j]*brightLights[i].m_front +
				brightLights[i].m_pos;
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored+j], r, g, b, a);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored+j], pos.x, pos.y, pos.z);
		}
		AddCubeIndices();
		break;

	case BRIGHTLIGHT_SIREN:
		for(j = 0; j < 6; j++){
			pos = SirenLightsSide[j] * TheCamera.GetRight() +
				SirenLightsUp[j] * TheCamera.GetUp() +
				brightLights[i].m_pos;
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored+j], r, g, b, a);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored+j], pos.x, pos.y, pos.z);
		}
		AddHexagonIndices();
		break;

	}
}

struct tSirenLight
{
	uint8 r;
	uint8 g;
	uint8 b;
};

static void ShineWithSiren(CAutomobile*car,CVector&pos,const tSirenLight&l){ logi(l.r);logi(l.g);logi(l.b);logv(pos); }

static void
ShowSiren(CAutomobile *car)
{
	int i;
	CVector pos1, pos2;
	uint8 r1, g1, b1;
	uint8 r2, g2, b2;
	uint8 r, g, b;

	switch(car->GetModelIndex()){
	case MI_FIRETRUCK:
		pos1 = CVector(1.1f,  1.7f, 2.0f);
		pos2 = CVector(-1.1f, 1.7f, 2.0f);
		r1 = 255; g1 = 0; b1 = 0;
		r2 = 255; g2 = 255; b2 = 0;
		break;
	case MI_AMBULAN:
		pos1 = CVector(1.1f,  0.9f, 1.6f);
		pos2 = CVector(-1.1f, 0.9f, 1.6f);
		r1 = 255; g1 = 0; b1 = 0;
		r2 = 255; g2 = 255; b2 = 255;
		break;
	case MI_POLICE:
		pos1 = CVector(0.7f,  -0.4f, 1.0f);
		pos2 = CVector(-0.7f, -0.4f, 1.0f);
		r1 = 255; g1 = 0; b1 = 0;
		r2 = 0; g2 = 0; b2 = 255;
		break;
	case MI_ENFORCER:
		pos1 = CVector(1.1f,  0.8f, 1.2f);
		pos2 = CVector(-1.1f, 0.8f, 1.2f);
		r1 = 255; g1 = 0; b1 = 0;
		r2 = 0; g2 = 0; b2 = 255;
		break;
	}

	uint32 t = CTimer::GetTimeInMilliseconds() & 0x3FF; // 1023
	if(t < 512){
		r = r1/6;
		g = g1/6;
		b = b1/6;
	}else{
		r = r2/6;
		g = g2/6;
		b = b2/6;
	}

	t = CTimer::GetTimeInMilliseconds() & 0x1FF; // 511
	if(t < 100){
		float f = t/100.0f;
		r *= f;
		g *= f;
		b *= f;
	}else if(t > (512-100)){
		float f = (512-t)/100.0f;
		r *= f;
		g *= f;
		b *= f;
	}

	CVector pos = car->GetPosition();
	ShineWithSiren(car, pos, { r, g, b });

	pos1 = car->GetMatrix() * pos1;
	pos2 = car->GetMatrix() * pos2;

	for(i = 0; i < 4; i++){
		uint8 sirenTimer = ((CTimer::GetTimeInMilliseconds() + (i<<6))>>8) & 3;
		pos = (pos1*i + pos2*(3.0f-i))/3.0f;

		switch(sirenTimer){
		case 0:
			CCoronas::RegisterCorona((uintptr)car + 21 + i,
				r1, g1, b1, 255,
				pos, 0.4f, 50.0f,
				CCoronas::TYPE_STAR,
				i == 1 ? CCoronas::FLARE_HEADLIGHTS : CCoronas::FLARE_NONE,
				CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
			break;
		case 2:
			CCoronas::RegisterCorona((uintptr)car + 21 + i,
				r2, g2, b2, 255,
				pos, 0.4f, 50.0f,
				CCoronas::TYPE_STAR,
				CCoronas::FLARE_NONE,
				CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
			break;
		default:
			CCoronas::UpdateCoronaCoors((uintptr)car + 21 + i, pos, 50.0f, 0.0f);
			break;
		}
	}
}
}
namespace New {
static float TrafficLightsSide[6] = { -0.09f, 0.09f, 0.162f, 0.09f, -0.09f, -0.162f };
static float TrafficLightsUp[6] = { 0.162f, 0.162f, 0.0f, -0.162f, -0.162f, 0.0f };
static float LongCarHeadLightsSide[8] = { -0.2f, 0.2f, -0.2f, 0.2f, -0.2f, 0.2f, -0.2f, 0.2f };
static float LongCarHeadLightsFront[8] = { 0.1f, 0.1f, -0.1f, -0.1f, 0.1f, 0.1f, -0.1f, -0.1f };
static float LongCarHeadLightsUp[8] = { 0.1f, 0.1f, 0.1f, 0.1f, -0.1f, -0.1f, -0.1f, -0.1f };
static float SmallCarHeadLightsSide[8] = { -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f };
static float SmallCarHeadLightsFront[8] = { 0.08f, 0.08f, -0.08f, -0.08f, 0.08f, 0.08f, -0.08f, -0.08f };
static float SmallCarHeadLightsUp[8] = { 0.08f, 0.08f, 0.08f, 0.08f, -0.08f, -0.08f, -0.08f, -0.08f };
static float BigCarHeadLightsSide[8] = { -0.15f, 0.15f, -0.15f, 0.15f, -0.15f, 0.15f, -0.15f, 0.15f };
static float BigCarHeadLightsFront[8] = { 0.15f, 0.15f, -0.15f, -0.15f, 0.15f, 0.15f, -0.15f, -0.15f };
static float BigCarHeadLightsUp[8] = { 0.15f, 0.15f, 0.15f, 0.15f, -0.15f, -0.15f, -0.15f, -0.15f };
static float TallCarHeadLightsSide[8] = { -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f };
static float TallCarHeadLightsFront[8] = { 0.08f, 0.08f, -0.08f, -0.08f, 0.08f, 0.08f, -0.08f, -0.08f };
static float TallCarHeadLightsUp[8] = { 0.2f, 0.2f, 0.2f, 0.2f, -0.2f, -0.2f, -0.2f, -0.2f };
static float SirenLightsSide[6] = { -0.04f, 0.04f, 0.06f, 0.04f, -0.04f, -0.06f };
static float SirenLightsUp[6] = { 0.06f, 0.06f, 0.0f, -0.06f, -0.06f, 0.0f };
static RwImVertexIndex TrafficLightIndices[4*3] = { 0, 1, 5,  1, 2, 3,  1, 3, 4,  1, 4, 5 };

static RwImVertexIndex CubeIndices[12*3] = {
	0, 2, 1,  1, 2, 3,  3, 5, 1,  3, 7, 5,
	2, 7, 3,  2, 6, 7,  4, 0, 1,  4, 1, 5,
	6, 0, 4,  6, 2, 0,  6, 5, 7,  6, 4, 5
};

static void
AddCubeIndices(void)
{
	int j;

	for(j = 0; j < 12*3; j++)
		TempBufferRenderIndexList[TempBufferIndicesStored+j] = CubeIndices[j] + TempBufferVerticesStored;
	TempBufferVerticesStored += 8;
	TempBufferIndicesStored += 12*3;
}

static void
AddHexagonIndices(void)
{
	int j;

	for(j = 0; j < 4*3; j++)
		TempBufferRenderIndexList[TempBufferIndicesStored+j] = TrafficLightIndices[j] + TempBufferVerticesStored;
	TempBufferVerticesStored += 6;
	TempBufferIndicesStored += 4*3;
}

static bool
IsCarLight(const CBrightLight &light)
{
	return light.m_type >= BRIGHTLIGHT_FRONT_LONG && light.m_type <= BRIGHTLIGHT_REAR_TALL;
}

static int
FindBrightLightAlpha(int i, CBrightLight *brightLights)
{
	int a;
	if(brightLights[i].m_camDist < BRIGHTLIGHTS_FADE_DIST)
		a = 255;
	else
		a = 255*(1.0f - (brightLights[i].m_camDist-BRIGHTLIGHTS_FADE_DIST)/(BRIGHTLIGHTS_MAX_DIST-BRIGHTLIGHTS_FADE_DIST));
	// fade car lights down to 31 as they come near
	if(IsCarLight(brightLights[i])){
		if(brightLights[i].m_camDist < CARLIGHTS_FADE_DIST)
			a = 31;
		else if(brightLights[i].m_camDist < CARLIGHTS_MAX_DIST)
			a = 31 + (255-31)*((brightLights[i].m_camDist-CARLIGHTS_FADE_DIST)/(CARLIGHTS_MAX_DIST-CARLIGHTS_FADE_DIST));
	}
	return a;
}

static void
SetBrightLightRenderStates(void)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
}

static bool
AreBuffersFullForLight(void)
{
	return TempBufferIndicesStored > TEMPBUFFERINDEXSIZE-40 || TempBufferVerticesStored > TEMPBUFFERVERTSIZE-40;
}

// A part of a colour that is a little different each time
#define FLICKER (-1)

struct ColourOfLight
{
	int r;
	int g;
	int b;
};

// By type
static const ColourOfLight aBrightLightColours[] = {
	{ 0, 0, 0 },	// BRIGHTLIGHT_INVALID
	{ FLICKER, 255, FLICKER },	// BRIGHTLIGHT_TRAFFIC_GREEN
	{ 255, 128, FLICKER },	// BRIGHTLIGHT_TRAFFIC_YELLOW
	{ 255, FLICKER, FLICKER },	// BRIGHTLIGHT_TRAFFIC_RED
	{ 255, 255, 255 },	// BRIGHTLIGHT_FRONT_LONG
	{ 255, 255, 255 },	// BRIGHTLIGHT_FRONT_SMALL
	{ 255, 255, 255 },	// BRIGHTLIGHT_FRONT_BIG
	{ 255, 255, 255 },	// BRIGHTLIGHT_FRONT_TALL
	{ 255, FLICKER, FLICKER },	// BRIGHTLIGHT_REAR_LONG
	{ 255, FLICKER, FLICKER },	// BRIGHTLIGHT_REAR_SMALL
	{ 255, FLICKER, FLICKER },	// BRIGHTLIGHT_REAR_BIG
	{ 255, FLICKER, FLICKER },	// BRIGHTLIGHT_REAR_TALL
};

// The corners of a light; without a front it is flat
struct ShapeOfLight
{
	const float *side;
	const float *up;
	const float *front;
};

// By type
static const ShapeOfLight aBrightLightShapes[] = {
	{ nil, nil, nil },	// BRIGHTLIGHT_INVALID
	{ TrafficLightsSide, TrafficLightsUp, nil },	// BRIGHTLIGHT_TRAFFIC_GREEN
	{ TrafficLightsSide, TrafficLightsUp, nil },	// BRIGHTLIGHT_TRAFFIC_YELLOW
	{ TrafficLightsSide, TrafficLightsUp, nil },	// BRIGHTLIGHT_TRAFFIC_RED
	{ LongCarHeadLightsSide, LongCarHeadLightsUp, LongCarHeadLightsFront },	// BRIGHTLIGHT_FRONT_LONG
	{ SmallCarHeadLightsSide, SmallCarHeadLightsUp, SmallCarHeadLightsFront },	// BRIGHTLIGHT_FRONT_SMALL
	{ BigCarHeadLightsSide, BigCarHeadLightsUp, BigCarHeadLightsFront },	// BRIGHTLIGHT_FRONT_BIG
	{ TallCarHeadLightsSide, TallCarHeadLightsUp, TallCarHeadLightsFront },	// BRIGHTLIGHT_FRONT_TALL
	{ LongCarHeadLightsSide, LongCarHeadLightsUp, LongCarHeadLightsFront },	// BRIGHTLIGHT_REAR_LONG
	{ SmallCarHeadLightsSide, SmallCarHeadLightsUp, SmallCarHeadLightsFront },	// BRIGHTLIGHT_REAR_SMALL
	{ BigCarHeadLightsSide, BigCarHeadLightsUp, BigCarHeadLightsFront },	// BRIGHTLIGHT_REAR_BIG
	{ TallCarHeadLightsSide, TallCarHeadLightsUp, TallCarHeadLightsFront },	// BRIGHTLIGHT_REAR_TALL
	{ SirenLightsSide, SirenLightsUp, nil },	// BRIGHTLIGHT_SIREN
};

static int
FindPartOfColour(int part, float flicker)
{
	return part == FLICKER ? (int)flicker : part;
}

static ColourOfLight
FindBrightLightColour(const CBrightLight &light)
{
	float flicker = (CGeneral::GetRandomNumber()&0xFF) * 0.2f;
	if(light.m_type == BRIGHTLIGHT_SIREN){
		ColourOfLight own = { light.m_red, light.m_green, light.m_blue };
		return own;
	}
	const ColourOfLight &row = aBrightLightColours[light.m_type];
	ColourOfLight colour = { FindPartOfColour(row.r, flicker), FindPartOfColour(row.g, flicker), FindPartOfColour(row.b, flicker) };
	return colour;
}

static void
StoreCornerOfLight(int j, const CVector &pos, const ColourOfLight &colour, int alpha)
{
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored+j], colour.r, colour.g, colour.b, alpha);
	RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored+j], pos.x, pos.y, pos.z);
}

static void
AddFlatLight(const CBrightLight &light, const ColourOfLight &colour, int alpha)
{
	const ShapeOfLight &shape = aBrightLightShapes[light.m_type];
	bool facesCamera = light.m_type == BRIGHTLIGHT_SIREN;
	CVector side = facesCamera ? TheCamera.GetRight() : light.m_side;
	CVector up = facesCamera ? TheCamera.GetUp() : light.m_up;
	for(int j = 0; j < 6; j++)
		StoreCornerOfLight(j, shape.side[j]*side + shape.up[j]*up + light.m_pos, colour, alpha);
	AddHexagonIndices();
}

static void
AddLightWithDepth(const CBrightLight &light, const ColourOfLight &colour, int alpha)
{
	const ShapeOfLight &shape = aBrightLightShapes[light.m_type];
	for(int j = 0; j < 8; j++)
		StoreCornerOfLight(j, shape.side[j]*light.m_side +
			shape.up[j]*light.m_up +
			shape.front[j]*light.m_front +
			light.m_pos, colour, alpha);
	AddCubeIndices();
}

static void
AddBrightLight(int i, CBrightLight *brightLights)
{
	ColourOfLight colour = FindBrightLightColour(brightLights[i]);
	int alpha = FindBrightLightAlpha(i, brightLights);

	if(IsCarLight(brightLights[i]))
		AddLightWithDepth(brightLights[i], colour, alpha);
	else
		AddFlatLight(brightLights[i], colour, alpha);
}

struct tSirenLight
{
	uint8 r;
	uint8 g;
	uint8 b;
};

static void ShineWithSiren(CAutomobile*car,CVector&pos,const tSirenLight&l){ logi(l.r);logi(l.g);logi(l.b);logv(pos); }

// The two ends of the siren of a car and their colours
struct tSirenOfModel
{
	int32 modelIndex;
	float x;
	float y;
	float z;
	tSirenLight light1;
	tSirenLight light2;
};

static const tSirenOfModel aSirens[] = {
	{ MI_FIRETRUCK, 1.1f, 1.7f, 2.0f, { 255, 0, 0 }, { 255, 255, 0 } },
	{ MI_AMBULAN, 1.1f, 0.9f, 1.6f, { 255, 0, 0 }, { 255, 255, 255 } },
	{ MI_POLICE, 0.7f, -0.4f, 1.0f, { 255, 0, 0 }, { 0, 0, 255 } },
	{ MI_ENFORCER, 1.1f, 0.8f, 1.2f, { 255, 0, 0 }, { 0, 0, 255 } },
};

static const tSirenOfModel &
FindSirenOfModel(int32 modelIndex)
{
	uint32 i = 0;
	while(i < ARRAY_SIZE(aSirens)-1 && aSirens[i].modelIndex != modelIndex)
		i++;
	return aSirens[i];
}

static void
DimSirenLight(tSirenLight &light, float f)
{
	light.r *= f;
	light.g *= f;
	light.b *= f;
}

static tSirenLight
FindSirenLightNow(const tSirenOfModel &siren)
{
	uint32 t = CTimer::GetTimeInMilliseconds() & 0x3FF; // 1023
	tSirenLight light = t < 512 ? siren.light1 : siren.light2;
	light.r /= 6;
	light.g /= 6;
	light.b /= 6;

	t = CTimer::GetTimeInMilliseconds() & 0x1FF; // 511
	if(t < 100)
		DimSirenLight(light, t/100.0f);
	else if(t > (512-100))
		DimSirenLight(light, (512-t)/100.0f);
	return light;
}

static void
RegisterSirenCorona(uint32 id, const CVector &pos, const tSirenLight &light, int8 flareType)
{
	CCoronas::RegisterCorona(id,
		light.r, light.g, light.b, 255,
		pos, 0.4f, 50.0f,
		CCoronas::TYPE_STAR,
		flareType,
		CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
}

static void
ShowSirenCorona(CAutomobile *car, int i, const CVector &pos, const tSirenOfModel &siren)
{
	uint8 sirenTimer = ((CTimer::GetTimeInMilliseconds() + (i<<6))>>8) & 3;

	switch(sirenTimer){
	case 0:
		RegisterSirenCorona((uintptr)car + 21 + i, pos, siren.light1, i == 1 ? CCoronas::FLARE_HEADLIGHTS : CCoronas::FLARE_NONE);
		break;
	case 2:
		RegisterSirenCorona((uintptr)car + 21 + i, pos, siren.light2, CCoronas::FLARE_NONE);
		break;
	default:
		CCoronas::UpdateCoronaCoors((uintptr)car + 21 + i, pos, 50.0f, 0.0f);
		break;
	}
}

static void
ShowSiren(CAutomobile *car)
{
	const tSirenOfModel &siren = FindSirenOfModel(car->GetModelIndex());

	CVector pos = car->GetPosition();
	ShineWithSiren(car, pos, FindSirenLightNow(siren));

	CVector pos1 = car->GetMatrix() * CVector(siren.x, siren.y, siren.z);
	CVector pos2 = car->GetMatrix() * CVector(-siren.x, siren.y, siren.z);

	for(int i = 0; i < 4; i++)
		ShowSirenCorona(car, i, (pos1*i + pos2*(3.0f-i))/3.0f, siren);
}
}
int main(){std::vector<uint32>a,b;long n=0;
for(int i=0;i<600000;i++){CBrightLight l;l.m_pos=rv();l.m_up=rv();l.m_side=rv();l.m_front=rv();l.m_camDist=(rnd()%60000)/1000.0f;l.m_type=1+i%12;l.m_red=rnd();l.m_green=rnd();l.m_blue=rnd();TheCamera.r=rv();TheCamera.u=rv();uint32 r0=rnd();int v0=rnd()%50,i0=rnd()%100;
 a.clear();b.clear();for(int k=0;k<2;k++){lg=k?&b:&a;rs=r0;TempBufferVerticesStored=v0;TempBufferIndicesStored=i0;memset(TempBufferRenderIndexList,0,sizeof TempBufferRenderIndexList);k?New::AddBrightLight(0,&l):Old::AddBrightLight(0,&l);logi(TempBufferVerticesStored);logi(TempBufferIndicesStored);for(auto q:TempBufferRenderIndexList)logi(q);}
 if(a!=b){printf("light differs %d type %d\n",i,l.m_type);return 1;}n++;}
long m=0;int md[]={97,106,116,117};CAutomobile car;
for(int c=0;c<4;c++)for(now=0;now<65536*2;now++){if(now%64==0)car.t={rv(),rv(),rv(),rv()};car.m=md[c];a.clear();b.clear();lg=&a;Old::ShowSiren(&car);lg=&b;New::ShowSiren(&car);if(a!=b){printf("siren differs %u model %d\n",now,c);return 1;}m++;}
printf("same: %ld lights, %ld sirens\n",n,m);}
