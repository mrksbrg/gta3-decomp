#include "common.h"

#include "main.h"
#include "Lights.h"
#include "Camera.h"
#include "Weather.h"
#include "World.h"
#include "Collision.h"
#include "Sprite.h"
#include "Timer.h"
#include "PointLights.h"

int16 CPointLights::NumLights;
CRegisteredPointLight CPointLights::aLights[NUMPOINTLIGHTS];

void
CPointLights::InitPerFrame(void)
{
	NumLights = 0;
}

#define MAX_DIST 22.0f

void
CPointLights::AddLight(uint8 type, CVector coors, CVector dir, float radius, float red, float green, float blue, uint8 fogType, bool castExtraShadows)
{
	CVector dist;
	float distance;

	// The check is done in some weird way in the game
	// we're doing it a bit better here
	if(NumLights >= NUMPOINTLIGHTS)
		return;

	dist = coors - TheCamera.GetPosition();
	if(Abs(dist.x) < MAX_DIST && Abs(dist.y) < MAX_DIST){
		distance = dist.Magnitude();
		if(distance < MAX_DIST){
			aLights[NumLights].type = type;
			aLights[NumLights].fogType = fogType;
			aLights[NumLights].coors = coors;
			aLights[NumLights].dir = dir;
			aLights[NumLights].radius = radius;
			aLights[NumLights].castExtraShadows = castExtraShadows;
			if(distance < MAX_DIST*0.75f){
				aLights[NumLights].red = red;
				aLights[NumLights].green = green;
				aLights[NumLights].blue = blue;
			}else{
				float fade = 1.0f - (distance/MAX_DIST - 0.75f)*4.0f;
				aLights[NumLights].red = red * fade;
				aLights[NumLights].green = green * fade;
				aLights[NumLights].blue = blue * fade;
			}
			NumLights++;
		}
	}
}

static void
FadeIntensityWithDistance(float distNorm, float &intensity)
{
	if(distNorm < 0.5f)
		intensity = 1.0f;
	else
		intensity = 1.0f - (distNorm - 0.5f)/(1.0f - 0.5f);
}

static bool
IsFogOnlyLight(int i)
{
	return CPointLights::aLights[i].type == CPointLights::LIGHT_FOGONLY || CPointLights::aLights[i].type == CPointLights::LIGHT_FOGONLY_ALWAYS;
}

static void
FadeIntensityOutsideBeam(int i, const CVector &dir, float &intensity)
{
	if(CPointLights::aLights[i].type == CPointLights::LIGHT_DIRECTIONAL){
		float dot = -DotProduct(dir, CPointLights::aLights[i].dir);
		intensity *= Max((dot-0.5f)*2.0f, 0.0f);
	}
}

static void
AddLightToWorld(int i, const CVector &dir, float intensity)
{
	if(intensity > 0.0f)
		AddAnExtraDirectionalLight(Scene.world,
			{ dir.x, dir.y, dir.z,
			CPointLights::aLights[i].red*intensity, CPointLights::aLights[i].green*intensity, CPointLights::aLights[i].blue*intensity });
}

static bool
IsWithinBoxOfLight(const CVector &dist, float radius)
{
	return Abs(dist.x) < radius &&
	   Abs(dist.y) < radius &&
	   Abs(dist.z) < radius;
}

static void
LightObject(int i, Const CVector *objCoors, float &ret)
{
	CVector dist;
	float radius, distance;

	if(IsFogOnlyLight(i))
		return;

	// same weird distance calculation. simplified here
	dist = CPointLights::aLights[i].coors - *objCoors;
	radius = CPointLights::aLights[i].radius;
	if(!IsWithinBoxOfLight(dist, radius))
		return;

	distance = dist.Magnitude();
	if(!(distance < radius))
		return;

	float distNorm = distance/radius;
	if(CPointLights::aLights[i].type == CPointLights::LIGHT_DARKEN){
		// darken the object the closer it is
		ret *= distNorm;
		return;
	}

	float intensity;
	// distance fade
	FadeIntensityWithDistance(distNorm, intensity);

	if(!(distance != 0.0f))
		return;

	CVector dir = dist / distance;

	FadeIntensityOutsideBeam(i, dir, intensity);

	AddLightToWorld(i, dir, intensity);
}

float
CPointLights::GenerateLightsAffectingObject(Const CVector *objCoors)
{
	int i;
	float ret;

	ret = 1.0f;
	for(i = 0; i < NumLights; i++){
		LightObject(i, objCoors, ret);
	}

	return ret;
}

extern RwRaster *gpPointlightRaster;

void
CPointLights::RemoveLightsAffectingObject(void)
{
	RemoveExtraDirectionalLights(Scene.world);
}

// for directional fog
#define FOG_AREA_LENGTH 12.0f
#define FOG_AREA_WIDTH 5.0f
// for pointlight fog
#define FOG_AREA_RADIUS 9.0f

float FogSizes[8] = { 1.3f, 2.0f, 1.7f, 2.0f, 1.4f, 2.1f, 1.5f, 2.3f };

static bool
IsInFogBeam(float dot, float linedistsq)
{
	return dot > 0.0f && dot < FOG_AREA_LENGTH && linedistsq < sq(FOG_AREA_WIDTH);
}

static void
RenderFogInBeam(const CRegisteredPointLight &light, float fogginess, int16 xi, int16 yi)
{
	CColPoint point;
	CEntity *entity;
	CVector spriteCoors;
	float spritew, spriteh;

	// Some kind of pseudo random number?
	int r = (xi ^ yi)>>2 & 0xF;
	if((r & 1) == 0)
		return;

	// Check if fog effect is close enough to directional line in x and y
	float dx = xi - light.coors.x;
	float dy = yi - light.coors.y;
	float dot = dx*light.dir.x + dy*light.dir.y;
	float distsq = sq(dx) + sq(dy);
	float linedistsq = distsq - sq(dot);
	if(!IsInFogBeam(dot, linedistsq))
		return;
	CVector fogcoors(xi, yi, light.coors.z + 10.0f);
	if(!CWorld::ProcessVerticalLine(fogcoors, fogcoors.z - 20.0f,
			{ &point, &entity, true, false, false, false, true, false }, nil))
		return;
	// Now same check again in xyz
	fogcoors.z = point.point.z + 1.3f;
	// actually we don't have to recalculate x and y, but the game does it that way
	dx = xi - light.coors.x;
	dy = yi - light.coors.y;
	float dz = fogcoors.z - light.coors.z;
	dot = dx*light.dir.x + dy*light.dir.y + dz*light.dir.z;
	distsq = sq(dx) + sq(dy) + sq(dz);
	linedistsq = distsq - sq(dot);
	if(!IsInFogBeam(dot, linedistsq))
		return;
	float intensity = 158.0f * fogginess;
	// more intensity the smaller the angle
	intensity *= dot/Sqrt(distsq);
	// more intensity the closer to light source
	intensity *= 1.0f - sq(dot/FOG_AREA_LENGTH);
	// more intensity the closer to line
	intensity *= 1.0f - sq(Sqrt(linedistsq) / FOG_AREA_WIDTH);

	if(CSprite::CalcScreenCoors(fogcoors, &spriteCoors, { &spritew, &spriteh }, true)){
		float rotation = (CTimer::GetTimeInMilliseconds()&0x1FFF) * 2*3.14f / 0x2000;
		float size = FogSizes[r>>1];
		CSprite::RenderOneXLUSprite_Rotate_Aspect({ spriteCoors.x, spriteCoors.y, spriteCoors.z, spritew * size, spriteh * size },
			{
				(uint8)(light.red * intensity), (uint8)(light.green * intensity),
				(uint8)(light.blue * intensity), (int16)intensity, 255
			},
			1/spriteCoors.z, rotation);
	}
}

static float
FadeFogWithDistance(float camdist)
{
	float intensity;
	// distance fade
	if(camdist < MAX_DIST/2)
		intensity = 1.0f;
	else
		intensity = 1.0f - (camdist - MAX_DIST/2) / (MAX_DIST/2);
	return intensity;
}

static void
RenderFogNearLight(const CRegisteredPointLight &light, float fogginess, int16 xi, int16 yi, float groundZ)
{
	CVector spriteCoors;
	float spritew, spriteh;

	// Some kind of pseudo random number?
	int r = (xi ^ yi)>>1 & 0xF;
	if((r & 1) == 0)
		return;

	float dx = xi - light.coors.x;
	float dy = yi - light.coors.y;
	float lightdist = Sqrt(sq(dx) + sq(dy));
	if(!(lightdist < FOG_AREA_RADIUS))
		return;
	dx = xi - TheCamera.GetPosition().x;
	dy = yi - TheCamera.GetPosition().y;
	float camdist = Sqrt(sq(dx) + sq(dy));
	if(!(camdist < MAX_DIST))
		return;
	float intensity = FadeFogWithDistance(camdist);
	intensity *= 132.0f * fogginess;
	// more intensity the closer to light source
	intensity *= 1.0f - sq(lightdist / FOG_AREA_RADIUS);

	CVector fogcoors(xi, yi, groundZ + 1.6f);
	if(CSprite::CalcScreenCoors(fogcoors, &spriteCoors, { &spritew, &spriteh }, true)){
		float rotation = (CTimer::GetTimeInMilliseconds()&0x3FFF) * 2*3.14f / 0x4000;
		float size = FogSizes[r>>1];
		CSprite::RenderOneXLUSprite_Rotate_Aspect({ spriteCoors.x, spriteCoors.y, spriteCoors.z, spritew * size, spriteh * size },
			{
				(uint8)(light.red * intensity), (uint8)(light.green * intensity),
				(uint8)(light.blue * intensity), (int16)intensity, 255
			},
			1/spriteCoors.z, rotation);
	}
}

static void
RenderDirectionalFog(const CRegisteredPointLight &light, float fogginess)
{
	float xmin, ymin;
	float xmax, ymax;
	int16 xi, yi;

	// TODO: test this. haven't found directional fog so far

	float coors2X = light.coors.x + FOG_AREA_LENGTH*light.dir.x;
	float coors2Y = light.coors.y + FOG_AREA_LENGTH*light.dir.y;

	if(coors2X < light.coors.x){
		xmin = coors2X;
		xmax = light.coors.x;
	}else{
		xmax = coors2X;
		xmin = light.coors.x;
	}
	if(coors2Y < light.coors.y){
		ymin = coors2Y;
		ymax = light.coors.y;
	}else{
		ymax = coors2Y;
		ymin = light.coors.y;
	}

	xmin -= 5.0f;
	ymin -= 5.0f;
	xmax += 5.0f;
	ymax += 5.0f;

	for(xi = (int16)xmin - (int16)xmin % 4; xi <= (int16)xmax + 4; xi += 4){
		for(yi = (int16)ymin - (int16)ymin % 4; yi <= (int16)ymax + 4; yi += 4){
			RenderFogInBeam(light, fogginess, xi, yi);
		}
	}
}

static void
RenderPointFog(const CRegisteredPointLight &light, float fogginess)
{
	CColPoint point;
	CEntity *entity;
	float xmin, ymin;
	float xmax, ymax;
	int16 xi, yi;

	if(CWorld::ProcessVerticalLine(light.coors, light.coors.z - 20.0f,
			{ &point, &entity, true, false, false, false, true, false }, nil)){

		xmin = light.coors.x - FOG_AREA_RADIUS;
		ymin = light.coors.y - FOG_AREA_RADIUS;
		xmax = light.coors.x + FOG_AREA_RADIUS;
		ymax = light.coors.y + FOG_AREA_RADIUS;

		for(xi = (int16)xmin - (int16)xmin % 2; xi <= (int16)xmax + 2; xi += 2){
			for(yi = (int16)ymin - (int16)ymin % 2; yi <= (int16)ymax + 2; yi += 2){
				RenderFogNearLight(light, fogginess, xi, yi, point.point.z);
			}
		}
	}
}

static bool
HasPointFog(const CRegisteredPointLight &light)
{
	return light.type == CPointLights::LIGHT_POINT || light.type == CPointLights::LIGHT_FOGONLY || light.type == CPointLights::LIGHT_FOGONLY_ALWAYS;
}

static bool
MakesFog(const CRegisteredPointLight &light)
{
	return light.fogType == CPointLights::FOG_NORMAL || light.fogType == CPointLights::FOG_ALWAYS;
}

static void
RenderFogOfLight(const CRegisteredPointLight &light, float fogginess)
{
	if(light.type == CPointLights::LIGHT_DIRECTIONAL){
		RenderDirectionalFog(light, fogginess);
	}else if(HasPointFog(light)){
		RenderPointFog(light, fogginess);
	}
}

void
CPointLights::RenderFogEffect(void)
{
	int i;
	float fogginess;

	PUSH_RENDERGROUP("CPointLights::RenderFogEffect");

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gpPointlightRaster);

	for(i = 0; i < NumLights; i++){
		if(!MakesFog(aLights[i]))
			continue;

		fogginess = aLights[i].fogType == FOG_NORMAL ? CWeather::Foggyness : 1.0f;
		if(fogginess == 0.0f)
			continue;

		RenderFogOfLight(aLights[i], fogginess);
	}

	POP_RENDERGROUP();
}
