// The old and the new AddBrightLight side by side: lights of every type by chance; every vertex and every index compared
// drawn: src/renderer/SpecialFXLights.cpp a8da82ee6 7fab79b54
// missed: SpecialFXLights.cpp:337 `0` -> `1` { 0, 0, 0 }, // BRIGHTLIGHT_INVALID, every caller hands in a type above BRIGHTLIGHT_INVALID
// missed: SpecialFXLights.cpp:337 `0` -> `1` { 0, 0, 0 }, // BRIGHTLIGHT_INVALID, every caller hands in a type above BRIGHTLIGHT_INVALID
// missed: SpecialFXLights.cpp:337 `0` -> `1` { 0, 0, 0 }, // BRIGHTLIGHT_INVALID, every caller hands in a type above BRIGHTLIGHT_INVALID
// missed: FindBrightLightAlpha: ` <= ` for ` < ` in `if(brightLights[i].m_camDist < BRIGHTLIGHTS_FADE_DIST)`, at 45 both lines give 255
// missed: FindBrightLightAlpha: ` <= ` for ` < ` in `if(brightLights[i].m_camDist < CARLIGHTS_FADE_DIST)`, at 15 both lines give 31
// missed: FindBrightLightAlpha: ` <= ` for ` < ` in `else if(brightLights[i].m_camDist < CARLIGHTS_MAX_DIST)`, at 30 the line gives 255, as does the one above for every light nearer than 45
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
#include <initializer_list>
#include <cstdlib>
#include <cstdarg>
#define Abs(a) ((a) < 0 ? -(a) : (a))
struct CVector{float x,y,z;CVector(){}CVector(float a,float b,float c):x(a),y(b),z(c){}};void V(const CVector&v){F(v.x);F(v.y);F(v.z);}
CVector operator*(const CVector&a,float f){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator*(float f,const CVector&a){return CVector(a.x*f,a.y*f,a.z*f);}CVector operator/(const CVector&a,float f){return CVector(a.x/f,a.y/f,a.z/f);}CVector operator+(const CVector&a,const CVector&b){return CVector(a.x+b.x,a.y+b.y,a.z+b.z);}CVector operator-(const CVector&a,const CVector&b){return CVector(a.x-b.x,a.y-b.y,a.z-b.z);}float DotProduct(const CVector&a,const CVector&b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float rf(){return((int)R(20001)-10000)*.001f;}CVector rv(){float a=rf(),b=rf(),c=rf();return CVector(a,b,c);}
typedef uint16_t RwImVertexIndex;uint32 rs;struct CGeneral{static int GetRandomNumber(){rs=rs*69069+1;L(7);return rs>>16;}};struct{CVector r,u;CVector&GetRight(){return r;}CVector&GetUp(){return u;}}TheCamera;
struct CBrightLight{CVector m_pos,m_up,m_side,m_front;float m_camDist;uint8 m_type,m_red,m_green,m_blue;};
enum{BRIGHTLIGHT_INVALID,BRIGHTLIGHT_TRAFFIC_GREEN,BRIGHTLIGHT_TRAFFIC_YELLOW,BRIGHTLIGHT_TRAFFIC_RED,BRIGHTLIGHT_FRONT_LONG,BRIGHTLIGHT_FRONT_SMALL,BRIGHTLIGHT_FRONT_BIG,BRIGHTLIGHT_FRONT_TALL,BRIGHTLIGHT_REAR_LONG,BRIGHTLIGHT_REAR_SMALL,BRIGHTLIGHT_REAR_BIG,BRIGHTLIGHT_REAR_TALL,BRIGHTLIGHT_SIREN};
int TempBufferVerticesStored,TempBufferIndicesStored;RwImVertexIndex TempBufferRenderIndexList[200];int TempBufferRenderVertices[100];
void RwIm3DVertexSetRGBA(int*p,uint8 r,uint8 g,uint8 b,uint8 a){L(p-TempBufferRenderVertices);L(r);L(g);L(b);L(a);}void RwIm3DVertexSetPos(int*p,float x,float y,float z){L(p-TempBufferRenderVertices);F(x);F(y);F(z);}
namespace Old {


#define BRIGHTLIGHTS_MAX_DIST (60.0f)	// invisible beyond this
#define BRIGHTLIGHTS_FADE_DIST (45.0f)	// strongest between these two
#define CARLIGHTS_MAX_DIST (30.0f)
#define CARLIGHTS_FADE_DIST (15.0f)	// 31 for close lights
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

}
namespace New {
// NEW CODE: above stand the stand-ins, below the words of the draft


#define BRIGHTLIGHTS_MAX_DIST (60.0f)	// invisible beyond this
#define BRIGHTLIGHTS_FADE_DIST (45.0f)	// strongest between these two
#define CARLIGHTS_MAX_DIST (30.0f)
#define CARLIGHTS_FADE_DIST (15.0f)	// 31 for close lights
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

}
// END OF NEW
int main(){const int n=600000;std::vector<uint32>a,b;for(int i=0;i<n;i++){CBrightLight l[2];for(CBrightLight&q:l){q.m_pos=rv();q.m_up=rv();q.m_side=rv();q.m_front=rv();q.m_camDist=R(60000)*.001f;q.m_type=1+R(12);q.m_red=R(256);q.m_green=R(256);q.m_blue=R(256);}TheCamera.r=rv();TheCamera.u=rv();uint32 r0=sd;int v0=R(50),i0=R(100),w=R(2);
 for(int k=0;k<2;k++){lg=k?&b:&a;lg->clear();rs=r0;TempBufferVerticesStored=v0;TempBufferIndicesStored=i0;memset(TempBufferRenderIndexList,0,sizeof TempBufferRenderIndexList);k?New::AddBrightLight(w,l):Old::AddBrightLight(w,l);L(TempBufferVerticesStored);L(TempBufferIndicesStored);for(auto q:TempBufferRenderIndexList)L(q);}
 if(a!=b){printf("differs at light %d, type %d\n",i,l[w].m_type);return 1;}}printf("same: %d lights\n",n);}
