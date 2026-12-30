#ifndef __GTA_CLOUDS_H__
#define __GTA_CLOUDS_H__

// The colours at the top and at the bottom of the sky
struct CBackgroundColours
{
	int16 topred;
	int16 topgreen;
	int16 topblue;
	int16 botred;
	int16 botgreen;
	int16 botblue;
	int16 alpha;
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
	static void RenderBackground(const CBackgroundColours &sky);
	static void RenderHorizon(void);
};

#endif // __GTA_CLOUDS_H__
