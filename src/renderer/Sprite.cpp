#include "common.h"

#include "main.h"
#include "Draw.h"
#include "Camera.h"
#include "Sprite.h"

#ifdef ASPECT_RATIO_SCALE
#include "Frontend.h"
#endif

float CSprite::m_f2DNearScreenZ;
float CSprite::m_f2DFarScreenZ;
float CSprite::m_fRecipNearClipPlane;
int32 CSprite::m_bFlushSpriteBufferSwitchZTest;

float 
CSprite::CalcHorizonCoors(void)
{
	CVector p = TheCamera.GetPosition() + CVector(TheCamera.CamFrontXNorm, TheCamera.CamFrontYNorm, 0.0f)*3000.0f;
	p.z = 0.0f;
	p = TheCamera.m_viewMatrix * p;
	return p.y * SCREEN_HEIGHT / p.z;
}

bool 
CSprite::CalcScreenCoors(const RwV3d &in, RwV3d *out, const CSpriteSize &size, bool farclip)
{
	CVector viewvec = TheCamera.m_viewMatrix * in;
	*out = viewvec;
	if(out->z <= CDraw::GetNearClipZ() + 1.0f) return false;
	if(out->z >= CDraw::GetFarClipZ() && farclip) return false;
	float recip = 1.0f/out->z;
	out->x *= SCREEN_WIDTH * recip;
	out->y *= SCREEN_HEIGHT * recip;
	const float fov = DefaultFOV;
	// this is used to scale correctly if you zoom in with sniper rifle
	float fovScale = fov / CDraw::GetFOV();

#ifdef FIX_SPRITES
	*size.outw = CDraw::ms_bFixSprites ? (fovScale * recip * SCREEN_HEIGHT) : (fovScale * SCREEN_SCALE_AR(recip) * SCREEN_WIDTH);
#else
	*size.outw = fovScale * SCREEN_SCALE_AR(recip) * SCREEN_WIDTH;
#endif
	*size.outh = fovScale * recip * SCREEN_HEIGHT;

	return true;
}

#define SPRITEBUFFERSIZE 64
static int32 nSpriteBufferIndex;
static RwIm2DVertex SpriteBufferVerts[SPRITEBUFFERSIZE*6];
static RwIm2DVertex verts[4];

void
CSprite::InitSpriteBuffer(void)
{
	m_f2DNearScreenZ = RwIm2DGetNearScreenZ();
	m_f2DFarScreenZ = RwIm2DGetFarScreenZ();
}

void
CSprite::InitSpriteBuffer2D(void)
{
	m_fRecipNearClipPlane = 1.0f / RwCameraGetNearClipPlane(Scene.camera);
	InitSpriteBuffer();
}

void
CSprite::FlushSpriteBuffer(void)
{
	if(nSpriteBufferIndex > 0){
		if(m_bFlushSpriteBufferSwitchZTest){
			RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
			RwIm2DRenderPrimitive(rwPRIMTYPETRILIST, SpriteBufferVerts, nSpriteBufferIndex*6);
			RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
		}else
			RwIm2DRenderPrimitive(rwPRIMTYPETRILIST, SpriteBufferVerts, nSpriteBufferIndex*6);
		nSpriteBufferIndex = 0;
	}
}

void
CSprite::RenderOneXLUSprite(const CSpritePlace &place, const CSpriteShade &shade, float recipz)
{
	static short indices[] = { 0, 1, 2, 3 };
	// 0---3
	// |   |
	// 1---2
	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int i;

	xs[0] = place.x-place.w;	us[0] = 0.0f;
	xs[1] = place.x-place.w;	us[1] = 0.0f;
	xs[2] = place.x+place.w;	us[2] = 1.0f;
	xs[3] = place.x+place.w;	us[3] = 1.0f;

	ys[0] = place.y-place.h;	vs[0] = 0.0f;
	ys[1] = place.y+place.h;	vs[1] = 1.0f;
	ys[2] = place.y+place.h;	vs[2] = 1.0f;
	ys[3] = place.y-place.h;	vs[3] = 0.0f;

	// clip
	for(i = 0; i < 4; i++){
		if(xs[i] < 0.0f){
			us[i] = -xs[i] / (2.0f*place.w);
			xs[i] = 0.0f;
		}
		if(xs[i] > SCREEN_WIDTH){
			us[i] = 1.0f - (xs[i]-SCREEN_WIDTH) / (2.0f*place.w);
			xs[i] = SCREEN_WIDTH;
		}
		if(ys[i] < 0.0f){
			vs[i] = -ys[i] / (2.0f*place.h);
			ys[i] = 0.0f;
		}
		if(ys[i] > SCREEN_HEIGHT){
			vs[i] = 1.0f - (ys[i]-SCREEN_HEIGHT) / (2.0f*place.h);
			ys[i] = SCREEN_HEIGHT;
		}
	}

	// (DrawZ - DrawNear)/(DrawFar - DrawNear) = (SpriteZ-SpriteNear)/(SpriteFar-SpriteNear)
	// So to calculate SpriteZ:
	float screenz = m_f2DNearScreenZ +
		(place.z-CDraw::GetNearClipZ())*(m_f2DFarScreenZ-m_f2DNearScreenZ)*CDraw::GetFarClipZ() /
		((CDraw::GetFarClipZ()-CDraw::GetNearClipZ())*place.z);

	for(i = 0; i < 4; i++){
		RwIm2DVertexSetScreenX(&verts[i], xs[i]);
		RwIm2DVertexSetScreenY(&verts[i], ys[i]);
		RwIm2DVertexSetScreenZ(&verts[i], screenz);
		RwIm2DVertexSetCameraZ(&verts[i], place.z);
		RwIm2DVertexSetRecipCameraZ(&verts[i], recipz);
		RwIm2DVertexSetIntRGBA(&verts[i], shade.r*shade.intens>>8, shade.g*shade.intens>>8, shade.b*shade.intens>>8, shade.a);
		RwIm2DVertexSetU(&verts[i], us[i], recipz);
		RwIm2DVertexSetV(&verts[i], vs[i], recipz);
	}
	RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, verts, 4);
}

static bool
AreAllNegative(const float *coords)
{
	return coords[0] < 0.0f && coords[1] < 0.0f && coords[2] < 0.0f && coords[3] < 0.0f;
}

static bool
IsRightOfScreen(const float *xs)
{
	return xs[0] > SCREEN_WIDTH && xs[1] > SCREEN_WIDTH &&
	   xs[2] > SCREEN_WIDTH && xs[3] > SCREEN_WIDTH;
}

static bool
IsBelowScreen(const float *ys)
{
	return ys[0] > SCREEN_HEIGHT && ys[1] > SCREEN_HEIGHT &&
	   ys[2] > SCREEN_HEIGHT && ys[3] > SCREEN_HEIGHT;
}

static bool
IsSpriteOffScreen(const float *xs, const float *ys)
{
	if(AreAllNegative(xs)) return true;
	if(AreAllNegative(ys)) return true;
	if(IsRightOfScreen(xs)) return true;
	if(IsBelowScreen(ys)) return true;
	return false;
}

void
CSprite::RenderOneXLUSprite_Rotate_Aspect(const CSpritePlace &place, CSpriteShade shade, const CSpriteTurn &turn)
{
	float c = Cos(turn.rotation);
	float s = Sin(turn.rotation);

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int i;

	// Fade out when too near
	// why not in buffered version?
	if(place.z < 3.0f){
		if(place.z < 1.5f)
			return;
		int f = (place.z - 1.5f)/1.5f * 255;
		shade.r = f*shade.r >> 8;
		shade.g = f*shade.g >> 8;
		shade.b = f*shade.b >> 8;
		shade.intens = f*shade.intens >> 8;
	}

	xs[0] = place.x + place.w*(-c-s);	us[0] = 0.0f;
	xs[1] = place.x + place.w*(-c+s);	us[1] = 0.0f;
	xs[2] = place.x + place.w*(+c+s);	us[2] = 1.0f;
	xs[3] = place.x + place.w*(+c-s);	us[3] = 1.0f;

	ys[0] = place.y + place.h*(-c+s);	vs[0] = 0.0f;
	ys[1] = place.y + place.h*(+c+s);	vs[1] = 1.0f;
	ys[2] = place.y + place.h*(+c-s);	vs[2] = 1.0f;
	ys[3] = place.y + place.h*(-c-s);	vs[3] = 0.0f;

	// No clipping, just culling
	if(IsSpriteOffScreen(xs, ys)) return;

	float screenz = m_f2DNearScreenZ +
		(place.z-CDraw::GetNearClipZ())*(m_f2DFarScreenZ-m_f2DNearScreenZ)*CDraw::GetFarClipZ() /
		((CDraw::GetFarClipZ()-CDraw::GetNearClipZ())*place.z);

	for(i = 0; i < 4; i++){
		RwIm2DVertexSetScreenX(&verts[i], xs[i]);
		RwIm2DVertexSetScreenY(&verts[i], ys[i]);
		RwIm2DVertexSetScreenZ(&verts[i], screenz);
		RwIm2DVertexSetCameraZ(&verts[i], place.z);
		RwIm2DVertexSetRecipCameraZ(&verts[i], turn.recipz);
		RwIm2DVertexSetIntRGBA(&verts[i], shade.r*shade.intens>>8, shade.g*shade.intens>>8, shade.b*shade.intens>>8, shade.a);
		RwIm2DVertexSetU(&verts[i], us[i], turn.recipz);
		RwIm2DVertexSetV(&verts[i], vs[i], turn.recipz);
	}
	RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, verts, 4);
}

struct CSpriteCorners
{
	const float *xs;
	const float *ys;
	const float *us;
	const float *vs;
	float screenz;
	float z;
	float recipz;
};

static void
AddSpriteToBuffer(const CSpriteCorners &corners, const CSpriteShade &shade)
{
	int i;
	RwIm2DVertex *vert = &SpriteBufferVerts[nSpriteBufferIndex*6];
	static int indices[6] = { 0, 1, 2, 3, 0, 2 };
	for(i = 0; i < 6; i++){
		RwIm2DVertexSetScreenX(&vert[i], corners.xs[indices[i]]);
		RwIm2DVertexSetScreenY(&vert[i], corners.ys[indices[i]]);
		RwIm2DVertexSetScreenZ(&vert[i], corners.screenz);
		RwIm2DVertexSetCameraZ(&vert[i], corners.z);
		RwIm2DVertexSetRecipCameraZ(&vert[i], corners.recipz);
		RwIm2DVertexSetIntRGBA(&vert[i], shade.r*shade.intens>>8, shade.g*shade.intens>>8, shade.b*shade.intens>>8, shade.a);
		RwIm2DVertexSetU(&vert[i], corners.us[indices[i]], corners.recipz);
		RwIm2DVertexSetV(&vert[i], corners.vs[indices[i]], corners.recipz);
	}
	nSpriteBufferIndex++;
	if(nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		CSprite::FlushSpriteBuffer();
}

void
CSprite::RenderBufferedOneXLUSprite(const CSpritePlace &place, const CSpriteShade &shade, float recipz)
{
	m_bFlushSpriteBufferSwitchZTest = 0;

	// 0---3
	// |   |
	// 1---2
	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int i;

	xs[0] = place.x-place.w;	us[0] = 0.0f;
	xs[1] = place.x-place.w;	us[1] = 0.0f;
	xs[2] = place.x+place.w;	us[2] = 1.0f;
	xs[3] = place.x+place.w;	us[3] = 1.0f;

	ys[0] = place.y-place.h;	vs[0] = 0.0f;
	ys[1] = place.y+place.h;	vs[1] = 1.0f;
	ys[2] = place.y+place.h;	vs[2] = 1.0f;
	ys[3] = place.y-place.h;	vs[3] = 0.0f;

	// clip
	for(i = 0; i < 4; i++){
		if(xs[i] < 0.0f){
			us[i] = -xs[i] / (2.0f*place.w);
			xs[i] = 0.0f;
		}
		if(xs[i] > SCREEN_WIDTH){
			us[i] = 1.0f - (xs[i]-SCREEN_WIDTH) / (2.0f*place.w);
			xs[i] = SCREEN_WIDTH;
		}
		if(ys[i] < 0.0f){
			vs[i] = -ys[i] / (2.0f*place.h);
			ys[i] = 0.0f;
		}
		if(ys[i] > SCREEN_HEIGHT){
			vs[i] = 1.0f - (ys[i]-SCREEN_HEIGHT) / (2.0f*place.h);
			ys[i] = SCREEN_HEIGHT;
		}
	}

	float screenz = m_f2DNearScreenZ +
		(place.z-CDraw::GetNearClipZ())*(m_f2DFarScreenZ-m_f2DNearScreenZ)*CDraw::GetFarClipZ() /
		((CDraw::GetFarClipZ()-CDraw::GetNearClipZ())*place.z);

	AddSpriteToBuffer({ xs, ys, us, vs, screenz, place.z, recipz }, { shade.r, shade.g, shade.b, shade.intens, shade.a });
}

void
CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(const CSpritePlace &place, const CSpriteShade &shade, const CSpriteTurn &turn)
{
	m_bFlushSpriteBufferSwitchZTest = 0;
	// TODO: replace with lookup
	float c = Cos(DEGTORAD(turn.rotation));
	float s = Sin(DEGTORAD(turn.rotation));

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];

	xs[0] = place.x - c*place.w - s*place.h;	us[0] = 0.0f;
	xs[1] = place.x - c*place.w + s*place.h;	us[1] = 0.0f;
	xs[2] = place.x + c*place.w + s*place.h;	us[2] = 1.0f;
	xs[3] = place.x + c*place.w - s*place.h;	us[3] = 1.0f;

	ys[0] = place.y - c*place.h + s*place.w;	vs[0] = 0.0f;
	ys[1] = place.y + c*place.h + s*place.w;	vs[1] = 1.0f;
	ys[2] = place.y + c*place.h - s*place.w;	vs[2] = 1.0f;
	ys[3] = place.y - c*place.h - s*place.w;	vs[3] = 0.0f;

	// No clipping, just culling
	if(IsSpriteOffScreen(xs, ys)) return;

	float screenz = m_f2DNearScreenZ +
		(place.z-CDraw::GetNearClipZ())*(m_f2DFarScreenZ-m_f2DNearScreenZ)*CDraw::GetFarClipZ() /
		((CDraw::GetFarClipZ()-CDraw::GetNearClipZ())*place.z);

	AddSpriteToBuffer({ xs, ys, us, vs, screenz, place.z, turn.recipz }, { shade.r, shade.g, shade.b, shade.intens, shade.a });
}

void
CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(const CSpritePlace &place, const CSpriteShade &shade, const CSpriteTurn &turn)
{
	m_bFlushSpriteBufferSwitchZTest = 0;
	float c = Cos(turn.rotation);
	float s = Sin(turn.rotation);

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];

	xs[0] = place.x + place.w*(-c-s);	us[0] = 0.0f;
	xs[1] = place.x + place.w*(-c+s);	us[1] = 0.0f;
	xs[2] = place.x + place.w*(+c+s);	us[2] = 1.0f;
	xs[3] = place.x + place.w*(+c-s);	us[3] = 1.0f;

	ys[0] = place.y + place.h*(-c+s);	vs[0] = 0.0f;
	ys[1] = place.y + place.h*(+c+s);	vs[1] = 1.0f;
	ys[2] = place.y + place.h*(+c-s);	vs[2] = 1.0f;
	ys[3] = place.y + place.h*(-c-s);	vs[3] = 0.0f;

	// No clipping, just culling
	if(IsSpriteOffScreen(xs, ys)) return;

	float screenz = m_f2DNearScreenZ +
		(place.z-CDraw::GetNearClipZ())*(m_f2DFarScreenZ-m_f2DNearScreenZ)*CDraw::GetFarClipZ() /
		((CDraw::GetFarClipZ()-CDraw::GetNearClipZ())*place.z);

	AddSpriteToBuffer({ xs, ys, us, vs, screenz, place.z, turn.recipz }, { shade.r, shade.g, shade.b, shade.intens, shade.a });
}

void
CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours(const CSpritePlace &place, const CSpriteColourChange &change, const CSpriteTurn &turn)
{
	m_bFlushSpriteBufferSwitchZTest = 0;
	float c = Cos(turn.rotation);
	float s = Sin(turn.rotation);

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	float cf[4];
	int i;

	xs[0] = place.x + place.w*(-c-s);	us[0] = 0.0f;
	xs[1] = place.x + place.w*(-c+s);	us[1] = 0.0f;
	xs[2] = place.x + place.w*(+c+s);	us[2] = 1.0f;
	xs[3] = place.x + place.w*(+c-s);	us[3] = 1.0f;

	ys[0] = place.y + place.h*(-c+s);	vs[0] = 0.0f;
	ys[1] = place.y + place.h*(+c+s);	vs[1] = 1.0f;
	ys[2] = place.y + place.h*(+c-s);	vs[2] = 1.0f;
	ys[3] = place.y + place.h*(-c-s);	vs[3] = 0.0f;

	// No clipping, just culling
	if(IsSpriteOffScreen(xs, ys)) return;

	// Colour factors, cx/y is the direction in which colours change from rgb1 to rgb2
	cf[0] = (change.cx*(-c-s) + change.cy*(-c+s))*0.5f + 0.5f;
	cf[0] = Clamp(cf[0], 0.0f, 1.0f);
	cf[1] = (change.cx*(-c+s) + change.cy*( c+s))*0.5f + 0.5f;
	cf[1] = Clamp(cf[1], 0.0f, 1.0f);
	cf[2] = (change.cx*( c+s) + change.cy*( c-s))*0.5f + 0.5f;
	cf[2] = Clamp(cf[2], 0.0f, 1.0f);
	cf[3] = (change.cx*( c-s) + change.cy*(-c-s))*0.5f + 0.5f;
	cf[3] = Clamp(cf[3], 0.0f, 1.0f);

	float screenz = m_f2DNearScreenZ +
		(place.z-CDraw::GetNearClipZ())*(m_f2DFarScreenZ-m_f2DNearScreenZ)*CDraw::GetFarClipZ() /
		((CDraw::GetFarClipZ()-CDraw::GetNearClipZ())*place.z);

	RwIm2DVertex *vert = &SpriteBufferVerts[nSpriteBufferIndex*6];
	static int indices[6] = { 0, 1, 2, 3, 0, 2 };
	for(i = 0; i < 6; i++){
		RwIm2DVertexSetScreenX(&vert[i], xs[indices[i]]);
		RwIm2DVertexSetScreenY(&vert[i], ys[indices[i]]);
		RwIm2DVertexSetScreenZ(&vert[i], screenz);
		RwIm2DVertexSetCameraZ(&vert[i], place.z);
		RwIm2DVertexSetRecipCameraZ(&vert[i], turn.recipz);
		RwIm2DVertexSetIntRGBA(&vert[i],
			change.r1*cf[indices[i]] + change.r2*(1.0f - cf[indices[i]]),
			change.g1*cf[indices[i]] + change.g2*(1.0f - cf[indices[i]]),
			change.b1*cf[indices[i]] + change.b2*(1.0f - cf[indices[i]]),
			change.a);
		RwIm2DVertexSetU(&vert[i], us[indices[i]], turn.recipz);
		RwIm2DVertexSetV(&vert[i], vs[indices[i]], turn.recipz);
	}
	nSpriteBufferIndex++;
	if(nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}

void
CSprite::Set6Vertices2D(RwIm2DVertex *verts, const CRect &r, const CRGBA *colours)
{
	CVector2D corners[4] = {
		CVector2D(r.left, r.bottom),
		CVector2D(r.right, r.bottom),
		CVector2D(r.left, r.top),
		CVector2D(r.right, r.top)
	};
	Set6Vertices2D(verts, corners, colours);
}

void
CSprite::Set6Vertices2D(RwIm2DVertex *verts, const CVector2D *corners, const CRGBA *colours)
{
	float screenz, recipz;
	float z = RwCameraGetNearClipPlane(Scene.camera);	// not done by game

	screenz = m_f2DNearScreenZ;
	recipz = m_fRecipNearClipPlane;

	RwIm2DVertexSetScreenX(&verts[0], corners[2].x);
	RwIm2DVertexSetScreenY(&verts[0], corners[2].y);
	RwIm2DVertexSetScreenZ(&verts[0], screenz);
	RwIm2DVertexSetCameraZ(&verts[0], z);
	RwIm2DVertexSetRecipCameraZ(&verts[0], recipz);
	RwIm2DVertexSetIntRGBA(&verts[0], colours[2].r, colours[2].g, colours[2].b, colours[2].a);
	RwIm2DVertexSetU(&verts[0], 0.0f, recipz);
	RwIm2DVertexSetV(&verts[0], 0.0f, recipz);

	RwIm2DVertexSetScreenX(&verts[1], corners[3].x);
	RwIm2DVertexSetScreenY(&verts[1], corners[3].y);
	RwIm2DVertexSetScreenZ(&verts[1], screenz);
	RwIm2DVertexSetCameraZ(&verts[1], z);
	RwIm2DVertexSetRecipCameraZ(&verts[1], recipz);
	RwIm2DVertexSetIntRGBA(&verts[1], colours[3].r, colours[3].g, colours[3].b, colours[3].a);
	RwIm2DVertexSetU(&verts[1], 1.0f, recipz);
	RwIm2DVertexSetV(&verts[1], 0.0f, recipz);

	RwIm2DVertexSetScreenX(&verts[2], corners[1].x);
	RwIm2DVertexSetScreenY(&verts[2], corners[1].y);
	RwIm2DVertexSetScreenZ(&verts[2], screenz);
	RwIm2DVertexSetCameraZ(&verts[2], z);
	RwIm2DVertexSetRecipCameraZ(&verts[2], recipz);
	RwIm2DVertexSetIntRGBA(&verts[2], colours[1].r, colours[1].g, colours[1].b, colours[1].a);
	RwIm2DVertexSetU(&verts[2], 1.0f, recipz);
	RwIm2DVertexSetV(&verts[2], 1.0f, recipz);

	RwIm2DVertexSetScreenX(&verts[3], corners[0].x);
	RwIm2DVertexSetScreenY(&verts[3], corners[0].y);
	RwIm2DVertexSetScreenZ(&verts[3], screenz);
	RwIm2DVertexSetCameraZ(&verts[3], z);
	RwIm2DVertexSetRecipCameraZ(&verts[3], recipz);
	RwIm2DVertexSetIntRGBA(&verts[3], colours[0].r, colours[0].g, colours[0].b, colours[0].a);
	RwIm2DVertexSetU(&verts[3], 0.0f, recipz);
	RwIm2DVertexSetV(&verts[3], 1.0f, recipz);

	RwIm2DVertexSetScreenX(&verts[4], corners[2].x);
	RwIm2DVertexSetScreenY(&verts[4], corners[2].y);
	RwIm2DVertexSetScreenZ(&verts[4], screenz);
	RwIm2DVertexSetCameraZ(&verts[4], z);
	RwIm2DVertexSetRecipCameraZ(&verts[4], recipz);
	RwIm2DVertexSetIntRGBA(&verts[4], colours[2].r, colours[2].g, colours[2].b, colours[2].a);
	RwIm2DVertexSetU(&verts[4], 0.0f, recipz);
	RwIm2DVertexSetV(&verts[4], 0.0f, recipz);

	RwIm2DVertexSetScreenX(&verts[5], corners[1].x);
	RwIm2DVertexSetScreenY(&verts[5], corners[1].y);
	RwIm2DVertexSetScreenZ(&verts[5], screenz);
	RwIm2DVertexSetCameraZ(&verts[5], z);
	RwIm2DVertexSetRecipCameraZ(&verts[5], recipz);
	RwIm2DVertexSetIntRGBA(&verts[5], colours[1].r, colours[1].g, colours[1].b, colours[1].a);
	RwIm2DVertexSetU(&verts[5], 1.0f, recipz);
	RwIm2DVertexSetV(&verts[5], 1.0f, recipz);
}

void
CSprite::RenderBufferedOneXLUSprite2D(const CSpritePlace2D &place, const RwRGBA &colour, int16 intens, uint8 alpha)
{
	m_bFlushSpriteBufferSwitchZTest = 1;
	CRGBA col(intens * colour.red >> 8, intens * colour.green >> 8, intens * colour.blue >> 8, alpha);
	CRect rect(place.x - place.w, place.y - place.h, place.x + place.h, place.y + place.h);
	CRGBA colours[4] = { col, col, col, col };
	Set6Vertices2D(&SpriteBufferVerts[6 * nSpriteBufferIndex], rect, colours);
	nSpriteBufferIndex++;
	if(nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}

void
CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension(const CSpritePlace2D &place, const CSpriteShade2D &shade, float rotation)
{
	m_bFlushSpriteBufferSwitchZTest = 1;
	CRGBA col(shade.intens * shade.colour->red >> 8, shade.intens * shade.colour->green >> 8, shade.intens * shade.colour->blue >> 8, shade.alpha);
	float c = Cos(DEGTORAD(rotation));
	float s = Sin(DEGTORAD(rotation));

	CVector2D corners[4] = {
		CVector2D(place.x + c*place.w - s*place.h, place.y - c*place.h - s*place.w),
		CVector2D(place.x + c*place.w + s*place.h, place.y + c*place.h - s*place.w),
		CVector2D(place.x - c*place.w - s*place.h, place.y - c*place.h + s*place.w),
		CVector2D(place.x - c*place.w + s*place.h, place.y + c*place.h + s*place.w)
	};
	CRGBA colours[4] = { col, col, col, col };
	Set6Vertices2D(&SpriteBufferVerts[6 * nSpriteBufferIndex], corners, colours);
	nSpriteBufferIndex++;
	if(nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}
