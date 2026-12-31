#ifndef __GTA_SPRITE_H__
#define __GTA_SPRITE_H__

// Where a sprite stands on the screen, and how big it is
struct CSpritePlace
{
	float x;
	float y;
	float z;
	float w;
	float h;
};

struct CSpriteShade
{
	uint8 r;
	uint8 g;
	uint8 b;
	int16 intens;
	uint8 a;
};

class CSprite
{
	static float m_f2DNearScreenZ;
	static float m_f2DFarScreenZ;
	static float m_fRecipNearClipPlane;
	static int32 m_bFlushSpriteBufferSwitchZTest;
public:
	static float CalcHorizonCoors(void);
	static bool CalcScreenCoors(const RwV3d &in, RwV3d *out, float *outw, float *outh, bool farclip);
	static void InitSpriteBuffer(void);
	static void InitSpriteBuffer2D(void);
	static void FlushSpriteBuffer(void);
	static void RenderOneXLUSprite(const CSpritePlace &place, const CSpriteShade &shade, float recipz);
	static void RenderOneXLUSprite_Rotate_Aspect(float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, float roll, uint8 a);
	static void RenderBufferedOneXLUSprite(float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, uint8 a);
	static void RenderBufferedOneXLUSprite_Rotate_Dimension(float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, float roll, uint8 a);
	static void RenderBufferedOneXLUSprite_Rotate_Aspect(float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, float roll, uint8 a);
	// cx/y is the direction in which the colour changes
	static void RenderBufferedOneXLUSprite_Rotate_2Colours(float x, float y, float z, float w, float h, uint8 r1, uint8 g1, uint8 b1, uint8 r2, uint8 g2, uint8 b2, float cx, float cy, float recipz, float rotation, uint8 a);
	static void Set6Vertices2D(RwIm2DVertex *verts, const CRect &r, const CRGBA *colours);
	static void Set6Vertices2D(RwIm2DVertex *verts, const CVector2D *corners, const CRGBA *colours);
	static void RenderBufferedOneXLUSprite2D(float x, float y, float w, float h, const RwRGBA &colour, int16 intens, uint8 alpha);
	static void RenderBufferedOneXLUSprite2D_Rotate_Dimension(float x, float y, float w, float h, const RwRGBA &colour, int16 intens, float rotation, uint8 alpha);

};

#endif // __GTA_SPRITE_H__
