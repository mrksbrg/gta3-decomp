#include "common.h"

#include "main.h"
#include "General.h"
#include "Entity.h"
#include "TxdStore.h"
#include "Camera.h"
#include "Sprite.h"
#include "Timer.h"
#include "World.h"
#include "Weather.h"
#include "Collision.h"
#include "Timecycle.h"
#include "Coronas.h"
#include "PointLights.h"
#include "Shadows.h"
#include "Clock.h"
#include "Bridge.h"

struct FlareDef
{
	float position;
	float size;
	int16 red;
	int16 green;
	int16 blue;
	int16 alpha;
	int16 texture;
};

FlareDef SunFlareDef[] = {
	{ -0.5f, 15.0f, 50, 50, 0, 200, 1 },
	{ -1.0f, 10.0f, 50, 20, 0, 200, 2 },
	{ -1.5f, 15.0f, 50, 0, 0, 200, 3 },
	{ -2.5f, 25.0f, 50, 0, 0, 200, 1 },
	{ 0.5f, 12.5f, 40, 40, 25, 200, 1 },
	{ 0.05f, 20.0f, 30, 22, 9, 200, 2 },
	{ 1.3f, 7.5f, 50, 30, 9, 200, 3 },
	{ 0.0f, 0.0f, 255, 255, 255, 255, 0 }
};

FlareDef HeadLightsFlareDef[] = {
	{ -0.5f, 15.5, 70, 70, 70, 200, 1 },
	{ -1.0f, 10.0, 70, 70, 70, 200, 2 },
	{ -1.5f, 5.5f, 50, 50, 50, 200, 3 },
	{ 0.5f, 12.0f, 50, 50, 50, 200, 1 },
	{ 0.05f, 20.0f, 40, 40, 40, 200, 2 },
	{ 1.3f, 8.0f, 60, 60, 60, 200, 3 },
	{ -2.0f, 12.0f, 50, 50, 50, 200, 1 },
	{ -2.3f, 15.0f, 40, 40, 40, 200, 2 },
	{ -3.0f, 16.0f, 40, 40, 40, 200, 3 },
	{ 0.0f, 0.0f, 255, 255, 255, 255, 0 }
};


RwTexture *gpCoronaTexture[9] = { nil, nil, nil, nil, nil, nil, nil, nil, nil };

float CCoronas::LightsMult = 1.0f;
float CCoronas::SunScreenX;
float CCoronas::SunScreenY;
bool CCoronas::bSmallMoon;
bool CCoronas::SunBlockedByClouds;
int CCoronas::bChangeBrightnessImmediately;

CRegisteredCorona CCoronas::aCoronas[NUMCORONAS];

const char aCoronaSpriteNames[][32] = {
	"coronastar",
	"corona",
	"coronamoon",
	"coronareflect",
	"coronaheadlightline",
	"coronahex",
	"coronacircle",
	"coronaringa",
	"streek"
};

void
CCoronas::Init(void)
{
	int i;

	CTxdStore::PushCurrentTxd();
	CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("particle"));

	for(i = 0; i < 9; i++)
		if(gpCoronaTexture[i] == nil)
			gpCoronaTexture[i] = RwTextureRead(aCoronaSpriteNames[i], nil);

	CTxdStore::PopCurrentTxd();

	for(i = 0; i < NUMCORONAS; i++)
		aCoronas[i].id = 0;
}

void
CCoronas::Shutdown(void)
{
	int i;
	for(i = 0; i < 9; i++)
		if(gpCoronaTexture[i]){
			RwTextureDestroy(gpCoronaTexture[i]);
			gpCoronaTexture[i] = nil;
		}
}

void
CCoronas::Update(void)
{
	int i;
	static int LastCamLook = 0;

	LightsMult = Min(LightsMult + 0.03f * CTimer::GetTimeStep(), 1.0f);

	int CamLook = 0;
	if(TheCamera.Cams[TheCamera.ActiveCam].LookingLeft) CamLook |= 1;
	if(TheCamera.Cams[TheCamera.ActiveCam].LookingRight) CamLook |= 2;
	if(TheCamera.Cams[TheCamera.ActiveCam].LookingBehind) CamLook |= 4;
	// BUG?
	if(TheCamera.GetLookDirection() == LOOKING_BEHIND) CamLook |= 8;

	if(LastCamLook != CamLook)
		bChangeBrightnessImmediately = 3;
	else
		bChangeBrightnessImmediately = Max(bChangeBrightnessImmediately-1, 0);
	LastCamLook = CamLook;

	for(i = 0; i < NUMCORONAS; i++)
		if(aCoronas[i].id != 0)
			aCoronas[i].Update();
}

// returns NUMCORONAS if there is none
int
CCoronas::FindCorona(uint32 id)
{
	int i;

	for(i = 0; i < NUMCORONAS; i++)
		if(aCoronas[i].id == id)
			break;

	return i;
}

static void
ClearCorona(CRegisteredCorona *corona)
{
	corona->fadeAlpha = 0;
	corona->offScreen = true;
	corona->firstUpdate = true;
	corona->renderReflection = false;
	corona->lastLOScheck = 0;
	corona->sightClear = false;
	corona->hasValue[0] = false;
	corona->hasValue[1] = false;
	corona->hasValue[2] = false;
	corona->hasValue[3] = false;
	corona->hasValue[4] = false;
	corona->hasValue[5] = false;
}

void
CCoronas::RegisterCorona(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha,
	const CVector &coors, float size, float drawDist, RwTexture *tex,
	int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle)
{
	int i;

	if(sq(drawDist) < (TheCamera.GetPosition() - coors).MagnitudeSqr2D())
		return;

	i = FindCorona(id);

	if(i == NUMCORONAS){
		// add a new one

		// find empty slot
		i = FindCorona(0);
		if(i == NUMCORONAS)
			return;		// no space

		ClearCorona(&aCoronas[i]);

	}else{
		// use existing one

		if(aCoronas[i].fadeAlpha == 0 && alpha == 0){
			// unregister
			aCoronas[i].id = 0;
			return;
		}
	}

	aCoronas[i].id = id;
	aCoronas[i].red = red;
	aCoronas[i].green = green;
	aCoronas[i].blue = blue;
	aCoronas[i].alpha = alpha;
	aCoronas[i].coors = coors;
	aCoronas[i].size = size;
	aCoronas[i].someAngle = someAngle;
	aCoronas[i].registeredThisFrame = true;
	aCoronas[i].drawDist = drawDist;
	aCoronas[i].texture = tex;
	aCoronas[i].flareType = flareType;
	aCoronas[i].reflection = reflection;
	aCoronas[i].LOScheck = LOScheck;
	aCoronas[i].drawStreak = drawStreak;
}

void
CCoronas::RegisterCorona(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha,
		const CVector &coors, float size, float drawDist, uint8 type,
		int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle)
{
	RegisterCorona(id, red, green, blue, alpha, coors, size, drawDist,
		gpCoronaTexture[type], flareType, reflection, LOScheck, drawStreak, someAngle);
}

void
CCoronas::UpdateCoronaCoors(uint32 id, const CVector &coors, float drawDist, float someAngle)
{
	int i;

	if(sq(drawDist) < (TheCamera.GetPosition() - coors).MagnitudeSqr2D())
		return;

	i = FindCorona(id);

	if(i == NUMCORONAS)
		return;

	if(aCoronas[i].fadeAlpha == 0)
		aCoronas[i].id = 0;	// faded out, remove
	else{
		aCoronas[i].coors = coors;
		aCoronas[i].someAngle = someAngle;
	}
}

static RwIm2DVertex vertexbufferX[2];

static void
ShiftStreak(CRegisteredCorona *corona)
{
	int j;

	for(j = 5; j > 0; j--){
		corona->prevX[j] = corona->prevX[j-1];
		corona->prevY[j] = corona->prevY[j-1];
		corona->prevRed[j] = corona->prevRed[j-1];
		corona->prevGreen[j] = corona->prevGreen[j-1];
		corona->prevBlue[j] = corona->prevBlue[j-1];
		corona->hasValue[j] = corona->hasValue[j-1];
	}
	corona->hasValue[0] = false;
}

static void
RenderStreakSegment(CRegisteredCorona *corona, int j)
{
	int alpha1 = (float)(6 - j) / 6 * 128;
	int alpha2 = (float)(6 - (j+1)) / 6 * 128;

	RwIm2DVertexSetScreenX(&vertexbufferX[0], corona->prevX[j]);
	RwIm2DVertexSetScreenY(&vertexbufferX[0], corona->prevY[j]);
	RwIm2DVertexSetIntRGBA(&vertexbufferX[0], corona->prevRed[j] * alpha1 / 256, corona->prevGreen[j] * alpha1 / 256, corona->prevBlue[j] * alpha1 / 256, 255);
	RwIm2DVertexSetScreenX(&vertexbufferX[1], corona->prevX[j+1]);
	RwIm2DVertexSetScreenY(&vertexbufferX[1], corona->prevY[j+1]);
	RwIm2DVertexSetIntRGBA(&vertexbufferX[1], corona->prevRed[j+1] * alpha2 / 256, corona->prevGreen[j+1] * alpha2 / 256, corona->prevBlue[j+1] * alpha2 / 256, 255);

#ifdef FIX_BUGS
	RwIm2DVertexSetScreenZ(&vertexbufferX[0], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&vertexbufferX[0], RwCameraGetNearClipPlane(Scene.camera));
	RwIm2DVertexSetRecipCameraZ(&vertexbufferX[0], 1.0f/RwCameraGetNearClipPlane(Scene.camera));
	RwIm2DVertexSetScreenZ(&vertexbufferX[1], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&vertexbufferX[1], RwCameraGetNearClipPlane(Scene.camera));
	RwIm2DVertexSetRecipCameraZ(&vertexbufferX[1], 1.0f/RwCameraGetNearClipPlane(Scene.camera));
#endif

	RwIm2DRenderLine(vertexbufferX, 2, 0, 1);
}

static bool
IsOutsideScreen(const CVector &spriteCoors, int screenw, int screenh)
{
	return spriteCoors.x < 0.0f || spriteCoors.y < 0.0f ||
	   spriteCoors.x > screenw || spriteCoors.y > screenh;
}

static void
UpdateSightAndStreak(CRegisteredCorona *corona, const CVector &spriteCoors)
{
	if(CTimer::GetTimeInMilliseconds() > corona->lastLOScheck + 2000){
		corona->lastLOScheck = CTimer::GetTimeInMilliseconds();
		corona->sightClear = CWorld::GetIsLineOfSightClear(
			corona->coors, TheCamera.Cams[TheCamera.ActiveCam].Source,
			true, true, false, false, false, true, false);
	}

	// add new streak point
	if(corona->sightClear){
		corona->prevX[0] = spriteCoors.x;
		corona->prevY[0] = spriteCoors.y;
		corona->prevRed[0] = corona->red;
		corona->prevGreen[0] = corona->green;
		corona->prevBlue[0] = corona->blue;
		corona->hasValue[0] = true;
	}

	// if distance too big, break streak
	if(corona->hasValue[1]){
		if(Abs(corona->prevX[0] - corona->prevX[1]) > 50.0f ||
		   Abs(corona->prevY[0] - corona->prevY[1]) > 50.0f)
			corona->hasValue[0] = false;
	}
}

static void
RenderFlares(CRegisteredCorona *corona, const CVector &spriteCoors, float spritew, float spriteh, int screenw, int screenh, int totalFade, float recipz)
{
	FlareDef *flare;

	switch(corona->flareType){
	case CCoronas::FLARE_SUN: flare = SunFlareDef; break;
	case CCoronas::FLARE_HEADLIGHTS: flare = HeadLightsFlareDef; break;
	default: assert(0);
	}

	for(; flare->texture; flare++){
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpCoronaTexture[flare->texture + 4]));
		CSprite::RenderOneXLUSprite(
			(spriteCoors.x - (screenw/2)) * flare->position + (screenw/2),
			(spriteCoors.y - (screenh/2)) * flare->position + (screenh/2),
			spriteCoors.z,
			4.0f*flare->size * spritew/spriteh,
			4.0f*flare->size,
			(flare->red * corona->red)>>8,
			(flare->green * corona->green)>>8,
			(flare->blue * corona->blue)>>8,
			(totalFade * flare->alpha)>>8,
			recipz, 255);
	}
}

static bool
IsInvisible(CRegisteredCorona *corona)
{
	return corona->id == 0 ||
	   corona->fadeAlpha == 0 && corona->alpha == 0;
}

static void
RenderStreak(CRegisteredCorona *corona)
{
	int j;

	for(j = 0; j < 5; j++){
		if(!corona->hasValue[j] || !corona->hasValue[j+1])
			continue;

		RenderStreakSegment(corona, j);
	}
}

static void
RenderCoronaItself(CRegisteredCorona *corona, CVector &spriteCoors, float spritew, float spriteh, int totalFade, float recipz)
{
	// render corona itself
	if(corona->texture){
		float fogscale = CWeather::Foggyness*Min(spriteCoors.z, 40.0f)/40.0f + 1.0f;
		if(corona->id == CCoronas::SUN_CORE)
			spriteCoors.z = 0.95f * RwCameraGetFarClipPlane(Scene.camera);
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(corona->texture));
		spriteCoors.z -= 1.5f;

		if(corona->texture == gpCoronaTexture[8]){
			// what's this?
			float f = 1.0f - corona->someAngle*2.0f/PI;
			float wscale = 6.0f*sq(sq(sq(f))) + 0.5f;
			float hscale = 0.35f - (wscale - 0.5f) * 0.06f;
			hscale = Max(hscale, 0.15f);

			CSprite::RenderOneXLUSprite(spriteCoors.x, spriteCoors.y, spriteCoors.z,
				spritew * corona->size * wscale,
				spriteh * corona->size * fogscale * hscale,
				corona->red / fogscale,
				corona->green / fogscale,
				corona->blue / fogscale,
				totalFade,
				recipz,
				255);
		}else{
			CSprite::RenderOneXLUSprite_Rotate_Aspect(
				spriteCoors.x, spriteCoors.y, spriteCoors.z,
				spritew * corona->size * fogscale,
				spriteh * corona->size * fogscale,
				corona->red / fogscale,
				corona->green / fogscale,
				corona->blue / fogscale,
				totalFade,
				recipz,
				20.0f * recipz,
				255);
		}
	}
}

static bool
IsCoronaInRange(CRegisteredCorona *corona, const CVector &spriteCoors)
{
	return corona->fadeAlpha && spriteCoors.z < corona->drawDist;
}

static void
RenderCorona(CRegisteredCorona *corona, int screenw, int screenh)
{
	ShiftStreak(corona);

	if(IsInvisible(corona))
		return;

	CVector spriteCoors;
	float spritew, spriteh;
	if(!CSprite::CalcScreenCoors(corona->coors, &spriteCoors, &spritew, &spriteh, true)){
		corona->offScreen = true;
		corona->sightClear = false;
		return;
	}

	corona->offScreen = false;

	if(IsOutsideScreen(spriteCoors, screenw, screenh)){
		corona->offScreen = true;
		corona->sightClear = false;
	}else{
		UpdateSightAndStreak(corona, spriteCoors);
	}


	if(!(IsCoronaInRange(corona, spriteCoors)))
		return;

	float recipz = 1.0f/spriteCoors.z;
	float fadeDistance = corona->drawDist / 2.0f;
	float distanceFade = spriteCoors.z < fadeDistance ? 1.0f : 1.0f - (spriteCoors.z - fadeDistance)/fadeDistance;
	int totalFade = corona->fadeAlpha * distanceFade;

	if(corona->LOScheck)
		RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	else
		RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);

	RenderCoronaItself(corona, spriteCoors, spritew, spriteh, totalFade, recipz);

	// render flares
	if(corona->flareType != CCoronas::FLARE_NONE){
		RenderFlares(corona, spriteCoors, spritew, spriteh, screenw, screenh, totalFade, recipz);
	}
}

void
CCoronas::Render(void)
{
	int i;
	int screenw, screenh;

	PUSH_RENDERGROUP("CCoronas::Render");

	screenw = RwRasterGetWidth(RwCameraGetRaster(Scene.camera));
	screenh = RwRasterGetHeight(RwCameraGetRaster(Scene.camera));

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);

	for(i = 0; i < NUMCORONAS; i++){
		RenderCorona(&aCoronas[i], screenw, screenh);
	}

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);

	// streaks
	for(i = 0; i < NUMCORONAS; i++){
		if(aCoronas[i].id == 0 || !aCoronas[i].drawStreak)
			continue;

		RenderStreak(&aCoronas[i]);
	}

	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);

	POP_RENDERGROUP();
}

static bool
HasNoReflection(CRegisteredCorona *corona)
{
	return corona->id == 0 ||
	   corona->fadeAlpha == 0 && corona->alpha == 0 ||
	   corona->reflection == 0;
}

static bool
FindHeightAboveRoad(CRegisteredCorona *corona)
{
	CColPoint point;
	CEntity *entity;

	if(!CWorld::ProcessVerticalLine(corona->coors, -1000.0f, point, entity, true, false, false, false, true, false, nil))
		return false;
	corona->heightAboveRoad = corona->coors.z - point.point.z;
	return true;
}

static void
UpdateHeightAboveRoad(CRegisteredCorona *corona, int i)
{
	// check if we want a reflection on this corona
	if(corona->renderReflection){
		if(((CTimer::GetFrameCounter() + i) & 0xF) == 0)
			FindHeightAboveRoad(corona);
	}else if(FindHeightAboveRoad(corona))
		corona->renderReflection = true;
}

static void
RenderReflection(CRegisteredCorona *corona, int i)
{
	if(HasNoReflection(corona))
		return;

	UpdateHeightAboveRoad(corona, i);

	// Don't draw if reflection is too high
	if(!(corona->renderReflection && corona->heightAboveRoad < 20.0f))
		return;

	// don't draw if camera is below road
	if(corona->coors.z - corona->heightAboveRoad > TheCamera.GetPosition().z)
		return;

	CVector coors = corona->coors;
	coors.z -= 2.0f*corona->heightAboveRoad;

	CVector spriteCoors;
	float spritew, spriteh;
	if(!CSprite::CalcScreenCoors(coors, &spriteCoors, &spritew, &spriteh, true))
		return;

	float drawDist = 0.75f * corona->drawDist;
	drawDist = Min(drawDist, 55.0f);
	if(!(spriteCoors.z < drawDist))
		return;

	float fadeDistance = drawDist / 2.0f;
	float distanceFade = spriteCoors.z < fadeDistance ? 1.0f : 1.0f - (spriteCoors.z - fadeDistance)/fadeDistance;
	distanceFade = Clamp(distanceFade, 0.0f, 1.0f);
	float recipz = 1.0f/RwCameraGetNearClipPlane(Scene.camera);
	float heightFade = (20.0f - corona->heightAboveRoad)/20.0f;
	int intensity = distanceFade*heightFade * 230.0 * CWeather::WetRoads;

	CSprite::RenderBufferedOneXLUSprite(
#ifdef FIX_BUGS
		spriteCoors.x, spriteCoors.y, spriteCoors.z,
#else
		spriteCoors.x, spriteCoors.y, RwIm2DGetNearScreenZ(),
#endif
		spritew * corona->size * 0.75f,
		spriteh * corona->size * 2.0f,
		(intensity * corona->red)>>8,
		(intensity * corona->green)>>8,
		(intensity * corona->blue)>>8,
		255,
		recipz,
		255);
}

void
CCoronas::RenderReflections(void)
{
	int i;

	if(!(CWeather::WetRoads > 0.0f)){
		for(i = 0; i < NUMCORONAS; i++)
			aCoronas[i].renderReflection = false;
		return;
	}

	PUSH_RENDERGROUP("CCoronas::RenderReflections");

#ifdef FIX_BUGS
	CSprite::InitSpriteBuffer();
#endif

	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpCoronaTexture[3]));

	for(i = 0; i < NUMCORONAS; i++){
		RenderReflection(&aCoronas[i], i);
	}
	CSprite::FlushSpriteBuffer();

	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);

	POP_RENDERGROUP();
}

void 
CCoronas::DoSunAndMoon(void)
{
	// yeah, moon is done somewhere else....

	CVector sunCoors = CTimeCycle::GetSunDirection();
	sunCoors *= 150.0f;
	sunCoors += TheCamera.GetPosition();

	if(CTimeCycle::GetSunDirection().z > -0.2f){
		float size = ((CGeneral::GetRandomNumber()&0xFF) * 0.005f + 10.0f) * CTimeCycle::GetSunSize();
		RegisterCorona(SUN_CORE,
			CTimeCycle::GetSunCoreRed(), CTimeCycle::GetSunCoreGreen(), CTimeCycle::GetSunCoreBlue(),
			255, sunCoors, size,
			999999.88f, TYPE_STAR, FLARE_NONE, REFLECTION_OFF, LOSCHECK_OFF, STREAK_OFF, 0.0f);

		if(CTimeCycle::GetSunDirection().z > 0.0f)
			RegisterCorona(SUN_CORONA,
				CTimeCycle::GetSunCoronaRed(), CTimeCycle::GetSunCoronaGreen(), CTimeCycle::GetSunCoronaBlue(),
				255, sunCoors, 25.0f * CTimeCycle::GetSunSize(),
				999999.88f, TYPE_STAR, FLARE_SUN, REFLECTION_OFF, LOSCHECK_ON, STREAK_OFF, 0.0f);
	}

	CVector spriteCoors;
	float spritew, spriteh;
	if(CSprite::CalcScreenCoors(sunCoors, &spriteCoors, &spritew, &spriteh, true)){
		SunScreenX = spriteCoors.x;
		SunScreenY = spriteCoors.y;
	}else{
		SunScreenX = 1000000.0f;
		SunScreenY = 1000000.0f;
	}
}

static bool
IsCoronaBlocked(CRegisteredCorona *corona)
{
	return corona->LOScheck &&
	   (CCoronas::SunBlockedByClouds && corona->id == CCoronas::SUN_CORONA ||
	    !CWorld::GetIsLineOfSightClear(corona->coors, TheCamera.GetPosition(), true, false, false, false, false, false));
}

static void
FadeVisibleCorona(CRegisteredCorona *corona)
{
	if(corona->alpha > corona->fadeAlpha){
		// fade in
		corona->fadeAlpha = Min(corona->fadeAlpha + 15.0f*CTimer::GetTimeStep(), corona->alpha);
		if(CCoronas::bChangeBrightnessImmediately)
			corona->fadeAlpha = corona->alpha;
	}else if(corona->alpha < corona->fadeAlpha){
		// too visible, decrease corona->alpha but not below corona->alpha
		corona->fadeAlpha = Max(corona->fadeAlpha - 15.0f*CTimer::GetTimeStep(), corona->alpha);
	}
}

void
CRegisteredCorona::Update(void)
{
	if(!registeredThisFrame)
		alpha = 0;

	if(IsCoronaBlocked(this)){
		// Corona is blocked, fade out
		fadeAlpha = Max(fadeAlpha - 15.0f*CTimer::GetTimeStep(), 0.0f);
	}else if(offScreen){
		// Same when off screen
		fadeAlpha = Max(fadeAlpha - 15.0f*CTimer::GetTimeStep(), 0.0f);
	}else{
		// Visible
		FadeVisibleCorona(this);

		// darken scene when the sun is visible
		if(id == CCoronas::SUN_CORONA)
			CCoronas::LightsMult = Max(CCoronas::LightsMult - CTimer::GetTimeStep()*0.06f, 0.6f);
	}

	// remove if invisible
	if(fadeAlpha == 0 && !firstUpdate)
		id = 0;
	firstUpdate = false;
	registeredThisFrame = false;
}

static bool
AreLightsBroken(CEntity *entity)
{
	return entity->bRenderDamaged || !entity->bIsVisible || entity->GetUp().z < 0.96f;
}

static bool
IsBlack(C2dEffect *effect)
{
	return effect->col.r == 0 && effect->col.g == 0 && effect->col.b == 0;
}

static bool
IsBridgeFlash2On(void)
{
	return CBridge::ShouldLightsBeFlashing() && (CTimer::GetTimeInMilliseconds() & 0x1FF) < 60;
}

static void
UpdateFlicker(uint32 seed, bool &lightOn, bool &lightFlickering)
{
	if((CTimer::GetTimeInMilliseconds() ^ seed) & 0x60)
		lightOn = true;
	else
		lightFlickering = true;
	if((CTimer::GetTimeInMilliseconds()>>11 ^ seed) & 3)
		lightOn = true;
}

static bool
IsNight(void)
{
	return CClock::GetHours() > 18 || CClock::GetHours() < 7;
}

static void
AddLightPoint(C2dEffect *effect, const CVector &pos, bool lightOn)
{
	if(effect->light.flags & LIGHTFLAG_FOG_ALWAYS){
		CPointLights::AddLight(CPointLights::LIGHT_FOGONLY_ALWAYS,
			pos, CVector(0.0f, 0.0f, 0.0f),
			effect->light.range,
			effect->col.r/255.0f, effect->col.g/255.0f, effect->col.b/255.0f,
			CPointLights::FOG_ALWAYS, true);
	}else if(effect->light.flags & LIGHTFLAG_FOG_NORMAL && lightOn && effect->light.range == 0.0f){
		CPointLights::AddLight(CPointLights::LIGHT_FOGONLY,
			pos, CVector(0.0f, 0.0f, 0.0f),
			effect->light.range,
			effect->col.r/255.0f, effect->col.g/255.0f, effect->col.b/255.0f,
			CPointLights::FOG_NORMAL, true);
	}else if(lightOn && effect->light.range != 0.0f){
		if(IsBlack(effect)){
			CPointLights::AddLight(CPointLights::LIGHT_POINT,
				pos, CVector(0.0f, 0.0f, 0.0f),
				effect->light.range,
				0.0f, 0.0f, 0.0f,
				CPointLights::FOG_NONE, true);
		}else{
			CPointLights::AddLight(CPointLights::LIGHT_POINT,
				pos, CVector(0.0f, 0.0f, 0.0f),
				effect->light.range,
				effect->col.r*CTimeCycle::GetSpriteBrightness()/255.0f,
				effect->col.g*CTimeCycle::GetSpriteBrightness()/255.0f,
				effect->col.b*CTimeCycle::GetSpriteBrightness()/255.0f,
				// half-useless because LIGHTFLAG_FOG_ALWAYS can't be on
				(effect->light.flags & LIGHTFLAG_FOG) >> 1,
				true);
		}
	}
}

static void
FlashLight(uint32 flashTimer, uint32 period, bool &lightOn)
{
	if((CTimer::GetTimeInMilliseconds() + flashTimer) & period)
		lightOn = true;
}

static void
FlickerAtRandom(uint16 seed, bool &lightOn, bool &lightFlickering)
{
	if(seed > 16)
		lightOn = true;
	else{
		UpdateFlicker(seed*8, lightOn, lightFlickering);
	}
}

// One light of an entity: is it on at the moment, or between on and off?
struct LightState
{
	CEntity *entity;
	int i;
	bool lightOn;
	bool lightFlickering;
};

static void
RegisterLightCorona(C2dEffect *effect, const CVector &pos, const LightState &state)
{
	if(state.lightOn)
		CCoronas::RegisterCorona((uintptr)state.entity + state.i,
			effect->col.r, effect->col.g, effect->col.b, 255,
			pos, effect->light.size, effect->light.dist,
			effect->light.corona, effect->light.flareType, effect->light.roadReflection,
			effect->light.flags&LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f);
	else if(state.lightFlickering)
		CCoronas::RegisterCorona((uintptr)state.entity + state.i,
			0, 0, 0, 255,
			pos, effect->light.size, effect->light.dist,
			effect->light.corona, effect->light.flareType, effect->light.roadReflection,
			effect->light.flags&LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f);
}

static void
StoreLightShadow(C2dEffect *effect, CVector &pos, const LightState &state)
{
	if(effect->light.shadowSize != 0.0f){
		if(state.lightOn){
			CShadows::StoreStaticShadow((uintptr)state.entity + state.i, SHADOWTYPE_ADDITIVE,
				effect->light.shadow, &pos,
				effect->light.shadowSize, 0.0f,
				0.0f, -effect->light.shadowSize,
				128,
				effect->col.r*CTimeCycle::GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
				effect->col.g*CTimeCycle::GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
				effect->col.b*CTimeCycle::GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
				15.0f, 1.0f, 40.0f, false, 0.0f);
		}else if(state.lightFlickering){
			CShadows::StoreStaticShadow((uintptr)state.entity + state.i, SHADOWTYPE_ADDITIVE,
				effect->light.shadow, &pos,
				effect->light.shadowSize, 0.0f,
				0.0f, -effect->light.shadowSize,
				0, 0.0f, 0.0f, 0.0f,
				15.0f, 1.0f, 40.0f, false, 0.0f);
		}
	}
}

void
CEntity::ProcessLightsForEntity(void)
{
	int i, n;
	C2dEffect *effect;
	CVector pos;
	bool lightOn, lightFlickering;
	uint32 flashTimer1, flashTimer2, flashTimer3;

	if(AreLightsBroken(this))
		return;

	flashTimer1 = 0;
	flashTimer2 = 0;
	flashTimer3 = 0;

	n = CModelInfo::GetModelInfo(GetModelIndex())->GetNum2dEffects();
	for(i = 0; i < n; i++, flashTimer1 += 0x80, flashTimer2 += 0x100, flashTimer3 += 0x200){
		effect = CModelInfo::GetModelInfo(GetModelIndex())->Get2dEffect(i);

		if(effect->type != EFFECT_LIGHT)
			continue;

		pos = GetMatrix() * effect->pos;

		lightOn = false;
		lightFlickering = false;
		switch(effect->light.lightType){
		case LIGHT_ON:
			lightOn = true;
			break;
		case LIGHT_ON_NIGHT:
			if(IsNight())
				lightOn = true;
			break;
		case LIGHT_FLICKER:
			UpdateFlicker(m_randomSeed, lightOn, lightFlickering);
			break;
		case LIGHT_FLICKER_NIGHT:
			if(IsNight() || CWeather::WetRoads > 0.5f){
				UpdateFlicker(m_randomSeed, lightOn, lightFlickering);
			}
			break;
		case LIGHT_FLASH1:
			FlashLight(flashTimer1, 0x200, lightOn);
			break;
		case LIGHT_FLASH1_NIGHT:
			if(IsNight())
				FlashLight(flashTimer1, 0x200, lightOn);
			break;
		case LIGHT_FLASH2:
			FlashLight(flashTimer2, 0x400, lightOn);
			break;
		case LIGHT_FLASH2_NIGHT:
			if(IsNight())
				FlashLight(flashTimer2, 0x400, lightOn);
			break;
		case LIGHT_FLASH3:
			FlashLight(flashTimer3, 0x800, lightOn);
			break;
		case LIGHT_FLASH3_NIGHT:
			if(IsNight())
				FlashLight(flashTimer3, 0x800, lightOn);
			break;
		case LIGHT_RANDOM_FLICKER:
			FlickerAtRandom(m_randomSeed, lightOn, lightFlickering);
			break;
		case LIGHT_RANDOM_FLICKER_NIGHT:
			if(IsNight()){
				FlickerAtRandom(m_randomSeed, lightOn, lightFlickering);
			}
			break;
		case LIGHT_BRIDGE_FLASH1:
			if(CBridge::ShouldLightsBeFlashing() && CTimer::GetTimeInMilliseconds() & 0x200)
				lightOn = true;
			break;
		case LIGHT_BRIDGE_FLASH2:
			if(IsBridgeFlash2On())
				lightOn = true;
			break;
		}

		// Corona
		RegisterLightCorona(effect, pos, { this, i, lightOn, lightFlickering });

		// Pointlight
		AddLightPoint(effect, pos, lightOn);

		// Light shadow
		StoreLightShadow(effect, pos, { this, i, lightOn, lightFlickering });

	}
}
