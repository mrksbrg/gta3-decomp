#include "common.h"

#include "main.h"
#include "Draw.h"
#include "Camera.h"
#include "Sprite2d.h"
#include "Font.h"

// Arguments:
// 2---3
// |   |
// 0---1
struct SpriteDepth
{
	float screenz;
	float z;
	float recipz;
};

struct SpriteCorner
{
	float x;
	float y;
	float u;
	float v;
};

static void
SetSpriteVertex(RwIm2DVertex *vertex, const SpriteCorner &corner, const CRGBA &col, const SpriteDepth &depth)
{
	RwIm2DVertexSetScreenX(vertex, corner.x);
	RwIm2DVertexSetScreenY(vertex, corner.y);
	RwIm2DVertexSetScreenZ(vertex, depth.screenz);
	RwIm2DVertexSetCameraZ(vertex, depth.z);
	RwIm2DVertexSetRecipCameraZ(vertex, depth.recipz);
	RwIm2DVertexSetIntRGBA(vertex, col.r, col.g, col.b, col.a);
	RwIm2DVertexSetU(vertex, corner.u, depth.recipz);
	RwIm2DVertexSetV(vertex, corner.v, depth.recipz);
}

void
CSprite2d::SetVertices(const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3, uint32 far)
{
	float screenz, z, recipz;

	if(far){
		screenz = RwIm2DGetFarScreenZ();
		z = RwCameraGetFarClipPlane(Scene.camera);
	}else{
		screenz = RwIm2DGetNearScreenZ();
		z = 1.0f/RecipNearClip;
	}
	recipz = 1.0f/z;
	float offset = 1.0f/1024.0f;

	// This is what we draw:
	// 0---1
	// | / |
	// 3---2
	RwIm2DVertexSetScreenX(&maVertices[0], r.left);
	RwIm2DVertexSetScreenY(&maVertices[0], r.top);
	RwIm2DVertexSetScreenZ(&maVertices[0], screenz);
	RwIm2DVertexSetCameraZ(&maVertices[0], z);
	RwIm2DVertexSetRecipCameraZ(&maVertices[0], recipz);
	RwIm2DVertexSetIntRGBA(&maVertices[0], c2.r, c2.g, c2.b, c2.a);
	RwIm2DVertexSetU(&maVertices[0], 0.0f+offset, recipz);
	RwIm2DVertexSetV(&maVertices[0], 0.0f+offset, recipz);

	RwIm2DVertexSetScreenX(&maVertices[1], r.right);
	RwIm2DVertexSetScreenY(&maVertices[1], r.top);
	RwIm2DVertexSetScreenZ(&maVertices[1], screenz);
	RwIm2DVertexSetCameraZ(&maVertices[1], z);
	RwIm2DVertexSetRecipCameraZ(&maVertices[1], recipz);
	RwIm2DVertexSetIntRGBA(&maVertices[1], c3.r, c3.g, c3.b, c3.a);
	RwIm2DVertexSetU(&maVertices[1], 1.0f+offset, recipz);
	RwIm2DVertexSetV(&maVertices[1], 0.0f+offset, recipz);

	RwIm2DVertexSetScreenX(&maVertices[2], r.right);
	RwIm2DVertexSetScreenY(&maVertices[2], r.bottom);
	RwIm2DVertexSetScreenZ(&maVertices[2], screenz);
	RwIm2DVertexSetCameraZ(&maVertices[2], z);
	RwIm2DVertexSetRecipCameraZ(&maVertices[2], recipz);
	RwIm2DVertexSetIntRGBA(&maVertices[2], c1.r, c1.g, c1.b, c1.a);
	RwIm2DVertexSetU(&maVertices[2], 1.0f+offset, recipz);
	RwIm2DVertexSetV(&maVertices[2], 1.0f+offset, recipz);

	RwIm2DVertexSetScreenX(&maVertices[3], r.left);
	RwIm2DVertexSetScreenY(&maVertices[3], r.bottom);
	RwIm2DVertexSetScreenZ(&maVertices[3], screenz);
	RwIm2DVertexSetCameraZ(&maVertices[3], z);
	RwIm2DVertexSetRecipCameraZ(&maVertices[3], recipz);
	RwIm2DVertexSetIntRGBA(&maVertices[3], c0.r, c0.g, c0.b, c0.a);
	RwIm2DVertexSetU(&maVertices[3], 0.0f+offset, recipz);
	RwIm2DVertexSetV(&maVertices[3], 1.0f+offset, recipz);
}

void
CSprite2d::SetVertices(const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3,
	float u0, float v0, float u1, float v1, float u3, float v3, float u2, float v2)
{
	float screenz, z, recipz;

	screenz = RwIm2DGetNearScreenZ();
	z = 1.0f/RecipNearClip;
	recipz = 1.0f/z;

	// This is what we draw:
	// 0---1
	// | / |
	// 3---2
	SpriteDepth depth = { screenz, z, recipz };
	SpriteCorner corner0 = { r.left, r.top, u0, v0 };
	SetSpriteVertex(&maVertices[0], corner0, c2, depth);

	SpriteCorner corner1 = { r.right, r.top, u1, v1 };
	SetSpriteVertex(&maVertices[1], corner1, c3, depth);

	SpriteCorner corner2 = { r.right, r.bottom, u2, v2 };
	SetSpriteVertex(&maVertices[2], corner2, c1, depth);

	RwIm2DVertexSetScreenX(&maVertices[3], r.left);
	RwIm2DVertexSetScreenY(&maVertices[3], r.bottom);
	RwIm2DVertexSetScreenZ(&maVertices[3], screenz);
	RwIm2DVertexSetCameraZ(&maVertices[3], z);
	RwIm2DVertexSetRecipCameraZ(&maVertices[3], recipz);
	RwIm2DVertexSetIntRGBA(&maVertices[3], c0.r, c0.g, c0.b, c0.a);
	RwIm2DVertexSetU(&maVertices[3], u3, recipz);
	RwIm2DVertexSetV(&maVertices[3], v3, recipz);
}

void
CSprite2d::SetVertices(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4,
		const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3)
{
	float screenz, recipz;
	float z = RwCameraGetNearClipPlane(Scene.camera);	// not done by game

	screenz = RwIm2DGetNearScreenZ();
	recipz = RecipNearClip;

	SpriteDepth depth = { screenz, z, recipz };
	SpriteCorner corner0 = { x3, y3, 0.0f, 0.0f };
	SetSpriteVertex(&maVertices[0], corner0, c2, depth);

	SpriteCorner corner1 = { x4, y4, 1.0f, 0.0f };
	SetSpriteVertex(&maVertices[1], corner1, c3, depth);

	SpriteCorner corner2 = { x2, y2, 1.0f, 1.0f };
	SetSpriteVertex(&maVertices[2], corner2, c1, depth);

	RwIm2DVertexSetScreenX(&maVertices[3], x1);
	RwIm2DVertexSetScreenY(&maVertices[3], y1);
	RwIm2DVertexSetScreenZ(&maVertices[3], screenz);
	RwIm2DVertexSetCameraZ(&maVertices[3], z);
	RwIm2DVertexSetRecipCameraZ(&maVertices[3], recipz);
	RwIm2DVertexSetIntRGBA(&maVertices[3], c0.r, c0.g, c0.b, c0.a);
	RwIm2DVertexSetU(&maVertices[3], 0.0f, recipz);
	RwIm2DVertexSetV(&maVertices[3], 1.0f, recipz);
}

void
CSprite2d::SetVertices(int n, float *positions, float *uvs, const CRGBA &col)
{
	int i;
	float screenz, recipz, z;

	screenz = RwIm2DGetNearScreenZ();
	recipz = RecipNearClip;
	z = RwCameraGetNearClipPlane(Scene.camera);	// not done by game


	for(i = 0; i < n; i++){
		RwIm2DVertexSetScreenX(&maVertices[i], positions[i*2 + 0]);
		RwIm2DVertexSetScreenY(&maVertices[i], positions[i*2 + 1]);
#ifdef GTA_PS2
		RwIm2DVertexSetScreenZ(&maVertices[i], screenz - 1.0f);
#else
		RwIm2DVertexSetScreenZ(&maVertices[i], screenz + 0.0001f);
#endif
		RwIm2DVertexSetCameraZ(&maVertices[i], z);
		RwIm2DVertexSetRecipCameraZ(&maVertices[i], recipz);
		RwIm2DVertexSetIntRGBA(&maVertices[i], col.r, col.g, col.b, col.a);
		RwIm2DVertexSetU(&maVertices[i], uvs[i*2 + 0], recipz);
		RwIm2DVertexSetV(&maVertices[i], uvs[i*2 + 1], recipz);
	}
}

void
CSprite2d::SetVertices(RwIm2DVertex *verts, const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3,
		float u0, float v0, float u1, float v1, float u3, float v3, float u2, float v2)
{
	float screenz, recipz, z;

	screenz = RwIm2DGetNearScreenZ();
	recipz = RecipNearClip;
	z = RwCameraGetNearClipPlane(Scene.camera);	// not done by game

	SpriteDepth depth = { screenz, z, recipz };
	SpriteCorner corner0 = { r.left, r.top, u0, v0 };
	SetSpriteVertex(&verts[0], corner0, c2, depth);

	SpriteCorner corner1 = { r.left, r.bottom, u2, v2 };
	SetSpriteVertex(&verts[1], corner1, c0, depth);

	SpriteCorner corner2 = { r.right, r.bottom, u3, v3 };
	SetSpriteVertex(&verts[2], corner2, c1, depth);

	SpriteCorner corner3 = { r.left, r.top, u0, v0 };
	SetSpriteVertex(&verts[3], corner3, c2, depth);

	SpriteCorner corner4 = { r.right, r.bottom, u3, v3 };
	SetSpriteVertex(&verts[4], corner4, c1, depth);

	SpriteCorner corner5 = { r.right, r.top, u1, v1 };
	SetSpriteVertex(&verts[5], corner5, c3, depth);

}
