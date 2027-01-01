#include "common.h"

#include "main.h"
#include "Camera.h"
#include "Sprite.h"
#include "Timer.h"
#include "World.h"
#include "Weather.h"
#include "Coronas.h"
#include "CoronaRender.h"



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
			{ true, true, false, false, false, true, false });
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

struct FlareView
{
	float spritew;
	float spriteh;
	int screenw;
	int screenh;
	int totalFade;
	float recipz;
};

static void
RenderFlares(CRegisteredCorona *corona, const CVector &spriteCoors, const FlareView &view)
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
			{
				(spriteCoors.x - (view.screenw/2)) * flare->position + (view.screenw/2),
				(spriteCoors.y - (view.screenh/2)) * flare->position + (view.screenh/2), spriteCoors.z,
				4.0f*flare->size * view.spritew/view.spriteh, 4.0f*flare->size
			},
			{
				(uint8)((flare->red * corona->red)>>8), (uint8)((flare->green * corona->green)>>8),
				(uint8)((flare->blue * corona->blue)>>8), (int16)((view.totalFade * flare->alpha)>>8),
				255
			},
			view.recipz);
	}
}

static bool
IsInvisible(CRegisteredCorona *corona)
{
	return corona->id == 0 ||
	   corona->fadeAlpha == 0 && corona->alpha == 0;
}

void
RenderStreak(CRegisteredCorona *corona)
{
	int j;

	for(j = 0; j < 5; j++){
		if(!corona->hasValue[j] || !corona->hasValue[j+1])
			continue;

		RenderStreakSegment(corona, j);
	}
}

struct CoronaOnScreen
{
	float spritew;
	float spriteh;
	int totalFade;
	float recipz;
};

static void
RenderCoronaItself(CRegisteredCorona *corona, CVector &spriteCoors, const CoronaOnScreen &screen)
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

			CSprite::RenderOneXLUSprite(
				{
					spriteCoors.x, spriteCoors.y, spriteCoors.z, screen.spritew * corona->size * wscale,
					screen.spriteh * corona->size * fogscale * hscale
				},
				{
					(uint8)(corona->red / fogscale), (uint8)(corona->green / fogscale),
					(uint8)(corona->blue / fogscale), (int16)screen.totalFade, 255
				},
				screen.recipz);
		}else{
			CSprite::RenderOneXLUSprite_Rotate_Aspect(
				{
					spriteCoors.x, spriteCoors.y, spriteCoors.z, screen.spritew * corona->size * fogscale,
					screen.spriteh * corona->size * fogscale
				},
				{
					(uint8)(corona->red / fogscale), (uint8)(corona->green / fogscale),
					(uint8)(corona->blue / fogscale), (int16)screen.totalFade, 255
				},
				screen.recipz, 20.0f * screen.recipz);
		}
	}
}

static bool
IsCoronaInRange(CRegisteredCorona *corona, const CVector &spriteCoors)
{
	return corona->fadeAlpha && spriteCoors.z < corona->drawDist;
}

static void
NoteOffScreen(CRegisteredCorona *corona)
{
	corona->offScreen = true;
	corona->sightClear = false;
}

void
RenderCorona(CRegisteredCorona *corona, int screenw, int screenh)
{
	ShiftStreak(corona);

	if(IsInvisible(corona))
		return;

	CVector spriteCoors;
	float spritew, spriteh;
	if(!CSprite::CalcScreenCoors(corona->coors, &spriteCoors, { &spritew, &spriteh }, true)){
		NoteOffScreen(corona);
		return;
	}

	corona->offScreen = false;

	if(IsOutsideScreen(spriteCoors, screenw, screenh)){
		NoteOffScreen(corona);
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

	RenderCoronaItself(corona, spriteCoors, { spritew, spriteh, totalFade, recipz });

	// render flares
	if(corona->flareType != CCoronas::FLARE_NONE){
		RenderFlares(corona, spriteCoors, { spritew, spriteh, screenw, screenh, totalFade, recipz });
	}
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

	if(!CWorld::ProcessVerticalLine(corona->coors, -1000.0f, { &point, &entity, true, false, false, false, true, false }, nil))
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

void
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
	if(!CSprite::CalcScreenCoors(coors, &spriteCoors, { &spritew, &spriteh }, true))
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
		{
#ifdef FIX_BUGS
		spriteCoors.x, spriteCoors.y, spriteCoors.z,
#else
		spriteCoors.x, spriteCoors.y, RwIm2DGetNearScreenZ(),
#endif
		spritew * corona->size * 0.75f,
		spriteh * corona->size * 2.0f },
		{ (uint8)((intensity * corona->red)>>8),
		(uint8)((intensity * corona->green)>>8),
		(uint8)((intensity * corona->blue)>>8),
		255, 255 },
		recipz);
}
