#ifndef __GTA_CLOUDS_H__
#define __GTA_CLOUDS_H__

// The colours of the sky behind everything, at the top and at the bottom
struct SkyColours
{
	int16 TopRed;
	int16 TopGreen;
	int16 TopBlue;
	int16 BottomRed;
	int16 BottomGreen;
	int16 BottomBlue;
};

class CClouds
{
public:
	static float CloudRotation;
	static uint32 IndividualRotation;

	static float ms_cameraRoll;
	static float ms_horizonZ;
	static CRGBA ms_colourTop;
	static CRGBA ms_colourBottom;

	static void Init(void);
	static void Shutdown(void);
	static void Update(void);
	static void Render(void);
	static void RenderBackground(const SkyColours &colours, int16 alpha);
	static void RenderHorizon(void);
};

#endif // __GTA_CLOUDS_H__
