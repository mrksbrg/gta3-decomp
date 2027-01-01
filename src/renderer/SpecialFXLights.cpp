#include "common.h"

#include "SpecialFX.h"
#include "RenderBuffer.h"
#include "Shadows.h"
#include "General.h"
#include "Camera.h"
#include "Shadows.h"
#include "main.h"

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

void
CBrightLights::Init(void)
{
	NumBrightLights = 0;
}

void
CBrightLights::RegisterOne(const CLightToRegister &light, uint8 red, uint8 green, uint8 blue)
{
	if(NumBrightLights >= NUMBRIGHTLIGHTS)
		return;

	aBrightLights[NumBrightLights].m_camDist = (light.pos - TheCamera.GetPosition()).Magnitude();
	if(aBrightLights[NumBrightLights].m_camDist > BRIGHTLIGHTS_MAX_DIST)
		return;

	aBrightLights[NumBrightLights].m_pos = light.pos;
	aBrightLights[NumBrightLights].m_up = light.up;
	aBrightLights[NumBrightLights].m_side = light.side;
	aBrightLights[NumBrightLights].m_front = light.front;
	aBrightLights[NumBrightLights].m_type = light.type;
	aBrightLights[NumBrightLights].m_red = red;
	aBrightLights[NumBrightLights].m_green = green;
	aBrightLights[NumBrightLights].m_blue = blue;

	NumBrightLights++;
}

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

void
CBrightLights::Render(void)
{
	int i;

	if(NumBrightLights == 0)
		return;

	SetBrightLightRenderStates();

	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;

	for(i = 0; i < NumBrightLights; i++){
		if(AreBuffersFullForLight())
			RenderOutGeometryBuffer();

		AddBrightLight(i, aBrightLights);
	}

	RenderOutGeometryBuffer();
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	NumBrightLights = 0;
}

static void
RenderAndClearTempBuffer(void)
{
	if(TempBufferIndicesStored != 0){
		LittleTest();
		if(RwIm3DTransform(TempBufferRenderVertices, TempBufferVerticesStored, nil, rwIM3D_VERTEXUV)){
			RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			RwIm3DEnd();
		}
		TempBufferVerticesStored = 0;
		TempBufferIndicesStored = 0;
	}
}

void
CBrightLights::RenderOutGeometryBuffer(void)
{
	RenderAndClearTempBuffer();
}

void
CShinyTexts::Init(void)
{
	NumShinyTexts = 0;
}

void
CShinyTexts::RegisterOne(const CShinyTextCorners &corners, const CShinyTextUVs &uvs, const CShinyTextLook &look, float maxDist)
{
	if(NumShinyTexts >= NUMSHINYTEXTS)
		return;

	aShinyTexts[NumShinyTexts].m_camDist = (corners.p0 - TheCamera.GetPosition()).Magnitude();
	if(aShinyTexts[NumShinyTexts].m_camDist > maxDist)
		return;
	aShinyTexts[NumShinyTexts].m_verts[0] = corners.p0;
	aShinyTexts[NumShinyTexts].m_verts[1] = corners.p1;
	aShinyTexts[NumShinyTexts].m_verts[2] = corners.p2;
	aShinyTexts[NumShinyTexts].m_verts[3] = corners.p3;
	aShinyTexts[NumShinyTexts].m_texCoords[0].x = uvs.u0;
	aShinyTexts[NumShinyTexts].m_texCoords[0].y = uvs.v0;
	aShinyTexts[NumShinyTexts].m_texCoords[1].x = uvs.u1;
	aShinyTexts[NumShinyTexts].m_texCoords[1].y = uvs.v1;
	aShinyTexts[NumShinyTexts].m_texCoords[2].x = uvs.u2;
	aShinyTexts[NumShinyTexts].m_texCoords[2].y = uvs.v2;
	aShinyTexts[NumShinyTexts].m_texCoords[3].x = uvs.u3;
	aShinyTexts[NumShinyTexts].m_texCoords[3].y = uvs.v3;
	aShinyTexts[NumShinyTexts].m_type = look.type;
	aShinyTexts[NumShinyTexts].m_red = look.red;
	aShinyTexts[NumShinyTexts].m_green = look.green;
	aShinyTexts[NumShinyTexts].m_blue = look.blue;
	// Fade out at half the max dist
	float halfDist = maxDist*0.5f;
	if(aShinyTexts[NumShinyTexts].m_camDist > halfDist){
		float f = 1.0f - (aShinyTexts[NumShinyTexts].m_camDist - halfDist)/halfDist;
		aShinyTexts[NumShinyTexts].m_red *= f;
		aShinyTexts[NumShinyTexts].m_green *= f;
		aShinyTexts[NumShinyTexts].m_blue *= f;
	}

	NumShinyTexts++;
}

static void
AddQuadIndices(void)
{
	int ix = TempBufferIndicesStored;
	TempBufferRenderIndexList[ix+0] = 0 + TempBufferVerticesStored;
	TempBufferRenderIndexList[ix+1] = 1 + TempBufferVerticesStored;
	TempBufferRenderIndexList[ix+2] = 2 + TempBufferVerticesStored;
	TempBufferRenderIndexList[ix+3] = 2 + TempBufferVerticesStored;
	TempBufferRenderIndexList[ix+4] = 1 + TempBufferVerticesStored;
	TempBufferRenderIndexList[ix+5] = 3 + TempBufferVerticesStored;
	TempBufferVerticesStored += 4;
	TempBufferIndicesStored += 6;
}

static void
SetShinyTextRenderStates(void)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
}

static void
RestoreRenderStates(void)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
}

static bool
AreBuffersFullForText(void)
{
	return TempBufferIndicesStored > TEMPBUFFERINDEXSIZE-64 || TempBufferVerticesStored > TEMPBUFFERVERTSIZE-62;
}

static void
AddShinyTextQuad(const CShinyText &text, uint8 r, uint8 g, uint8 b)
{
	int v;

	v = TempBufferVerticesStored;
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[v+0], r, g, b, 255);
	RwIm3DVertexSetPos(&TempBufferRenderVertices[v+0], text.m_verts[0].x, text.m_verts[0].y, text.m_verts[0].z);
	RwIm3DVertexSetU(&TempBufferRenderVertices[v+0], text.m_texCoords[0].x);
	RwIm3DVertexSetV(&TempBufferRenderVertices[v+0], text.m_texCoords[0].y);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[v+1], r, g, b, 255);
	RwIm3DVertexSetPos(&TempBufferRenderVertices[v+1], text.m_verts[1].x, text.m_verts[1].y, text.m_verts[1].z);
	RwIm3DVertexSetU(&TempBufferRenderVertices[v+1], text.m_texCoords[1].x);
	RwIm3DVertexSetV(&TempBufferRenderVertices[v+1], text.m_texCoords[1].y);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[v+2], r, g, b, 255);
	RwIm3DVertexSetPos(&TempBufferRenderVertices[v+2], text.m_verts[2].x, text.m_verts[2].y, text.m_verts[2].z);
	RwIm3DVertexSetU(&TempBufferRenderVertices[v+2], text.m_texCoords[2].x);
	RwIm3DVertexSetV(&TempBufferRenderVertices[v+2], text.m_texCoords[2].y);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[v+3], r, g, b, 255);
	RwIm3DVertexSetPos(&TempBufferRenderVertices[v+3], text.m_verts[3].x, text.m_verts[3].y, text.m_verts[3].z);
	RwIm3DVertexSetU(&TempBufferRenderVertices[v+3], text.m_texCoords[3].x);
	RwIm3DVertexSetV(&TempBufferRenderVertices[v+3], text.m_texCoords[3].y);
	AddQuadIndices();
}

static void
SwitchToWalkDontTexture(RwTexture *&lastTex)
{
	if(lastTex != gpWalkDontTex){
		CShinyTexts::RenderOutGeometryBuffer();
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpWalkDontTex));
		lastTex = gpWalkDontTex;
	}
}

static void
SwitchToNoTexture(RwTexture *&lastTex)
{
	if(lastTex != nil){
		CShinyTexts::RenderOutGeometryBuffer();
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
		lastTex = nil;
	}
}

void
CShinyTexts::Render(void)
{
	int i;
	RwTexture *lastTex = nil;

	if(NumShinyTexts == 0)
		return;

	SetShinyTextRenderStates();

	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;

	for(i = 0; i < NumShinyTexts; i++){
		if(AreBuffersFullForText())
			RenderOutGeometryBuffer();

		uint8 r = aShinyTexts[i].m_red;
		uint8 g = aShinyTexts[i].m_green;
		uint8 b = aShinyTexts[i].m_blue;

		switch(aShinyTexts[i].m_type){
		case SHINYTEXT_WALK:
			SwitchToWalkDontTexture(lastTex);
	quad:
			AddShinyTextQuad(aShinyTexts[i], r, g, b);
			break;

		case SHINYTEXT_FLAT:
			SwitchToNoTexture(lastTex);
			goto quad;
		}
	}

	RenderOutGeometryBuffer();
	NumShinyTexts = 0;

	RestoreRenderStates();
}

void
CShinyTexts::RenderOutGeometryBuffer(void)
{
	RenderAndClearTempBuffer();
}
