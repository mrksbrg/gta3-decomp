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

// Two colours, and the direction (cx/y) in which one changes to the other
struct CSpriteColourChange
{
	uint8 r1;
	uint8 g1;
	uint8 b1;
	uint8 r2;
	uint8 g2;
	uint8 b2;
	float cx;
	float cy;
	uint8 a;
};

// How far a sprite is turned, and one divided by its depth
struct CSpriteTurn
{
	float recipz;
	float rotation;
};

// Where a sprite stands on the screen if it has no depth, and how big it is
struct CSpritePlace2D
{
	float x;
	float y;
	float w;
	float h;
};

// The colour of a sprite without depth, how strong it is and how much shines through
struct CSpriteShade2D
{
	const RwRGBA *colour;
	int16 intens;
	uint8 alpha;
};

// Where to put how big a thing is on the screen
struct CSpriteSize
{
	float *outw;
	float *outh;
};

class CSprite
{
	static float m_f2DNearScreenZ;
	static float m_f2DFarScreenZ;
	static float m_fRecipNearClipPlane;
	static int32 m_bFlushSpriteBufferSwitchZTest;
public:
	static float CalcHorizonCoors(void);
	static bool CalcScreenCoors(const RwV3d &in, RwV3d *out, const CSpriteSize &size, bool farclip);
	static void InitSpriteBuffer(void);
	static void InitSpriteBuffer2D(void);
	static void FlushSpriteBuffer(void);
	static void RenderOneXLUSprite(const CSpritePlace &place, const CSpriteShade &shade, float recipz);
	static void RenderOneXLUSprite_Rotate_Aspect(const CSpritePlace &place, CSpriteShade shade, const CSpriteTurn &turn);
	static void RenderBufferedOneXLUSprite(const CSpritePlace &place, const CSpriteShade &shade, float recipz);
	static void RenderBufferedOneXLUSprite_Rotate_Dimension(const CSpritePlace &place, const CSpriteShade &shade, float recipz, float roll);
	static void RenderBufferedOneXLUSprite_Rotate_Aspect(const CSpritePlace &place, const CSpriteShade &shade, float recipz, float roll);
	static void RenderBufferedOneXLUSprite_Rotate_2Colours(const CSpritePlace &place, const CSpriteColourChange &change, float recipz, float rotation);
	static void Set6Vertices2D(RwIm2DVertex *verts, const CRect &r, const CRGBA *colours);
	static void Set6Vertices2D(RwIm2DVertex *verts, const CVector2D *corners, const CRGBA *colours);
	static void RenderBufferedOneXLUSprite2D(const CSpritePlace2D &place, const RwRGBA &colour, int16 intens, uint8 alpha);
	static void RenderBufferedOneXLUSprite2D_Rotate_Dimension(const CSpritePlace2D &place, const CSpriteShade2D &shade, float rotation);

};

#endif // __GTA_SPRITE_H__
