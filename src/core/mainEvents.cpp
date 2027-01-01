#include "common.h"
#include "harness.h"
#include "rpmatfx.h"
#include "rphanim.h"
#include "rpskin.h"
#ifdef ANISOTROPIC_FILTERING
#include "rpanisot.h"
#endif
#include "main.h"
#include "Renderer.h"
#include "Weather.h"
#include "PointLights.h"
#include "World.h"
#include "Pad.h"
#include "Garages.h"
#include "VisibilityPlugins.h"
#include "NodeName.h"
#include "DMAudio.h"
#include "CutsceneMgr.h"
#include "Lights.h"
#include "Credits.h"
#include "ZoneCull.h"
#include "Timecycle.h"
#include "RpAnimBlend.h"
#include "Frontend.h"
#include "AnimViewer.h"
#include "Script.h"
#include "timebars.h"
#include "GenericGameStorage.h"
#include "MemoryCard.h"
#include "debugmenu.h"
#include "postfx.h"
#include "custompipes.h"
#include "screendroplets.h"
#include "MemoryHeap.h"

extern bool g_SlowMode;
extern RwRGBA gColourTop;

#ifdef NEW_RENDERER
#define CLEARMODE (rwCAMERACLEARZ | rwCAMERACLEARSTENCIL)
#else
#define CLEARMODE (rwCAMERACLEARZ)
#endif

#ifdef DEBUGMENU
void DebugMenuPopulate(void);
#endif

extern void RenderScene(void);
extern void RenderDebugShit(void);
extern void RenderEffects(void);
extern void Render2dStuff(void);
extern void RenderMenus(void);
extern void Render2dStuffAfterFade(void);

#ifdef PS2_MENU
#define WANT_TO_LOAD TheMemoryCard.m_bWantToLoad
#define FOUND_GAME_TO_LOAD TheMemoryCard.b_FoundRecentSavedGameWantToLoad
#else
#define WANT_TO_LOAD FrontEndMenuManager.m_bWantToLoad
#define FOUND_GAME_TO_LOAD b_FoundRecentSavedGameWantToLoad
#endif

static void
FindFadeColor(int fadeValue, float brightness, CRGBA &fadeColor)
{
	float fade = fadeValue + 256 - brightness;
	if(fade == 0){
		fadeColor.r = 0;
		fadeColor.g = 0;
		fadeColor.b = 0;
		fadeColor.a = 0;
	}else{
		fadeColor.r = fadeValue * CDraw::FadeRed / fade;
		fadeColor.g = fadeValue * CDraw::FadeGreen / fade;
		fadeColor.b = fadeValue * CDraw::FadeBlue / fade;
		int alpha = 255 - brightness*(256 - fadeValue)/256;
		if(alpha < 0)
			alpha = 0;
		fadeColor.a = alpha;
	}
}

static float
FindBrightness()
{
	float brightness = Min(CMenuManager::m_PrefsBrightness, 256);
	if(brightness <= 50)
		brightness = 50;
	if(FrontEndMenuManager.m_bMenuActive)
		brightness = 256;
	return brightness;
}

static void
DrawFadingSplash(CSprite2d *splash, CRGBA &fadeColor)
{
	if(CDraw::FadeValue != 0 && TheCamera.m_FadeTargetIsSplashScreen){
		fadeColor.r = 255;
		fadeColor.g = 255;
		fadeColor.b = 255;
		fadeColor.a = CDraw::FadeValue;
		splash->Draw(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), fadeColor, fadeColor, fadeColor, fadeColor);
	}
}

static void
ProcessFadeAfterLoading(void)
{
	TheCamera.Fade(3.0f, FADE_IN);
	TheCamera.ProcessFade();
	TheCamera.ProcessMusicFade();
}

static void
FindFadeRect(CRect &rect)
{
	if(TheCamera.m_WideScreenOn
#ifdef CUTSCENE_BORDERS_SWITCH
		&& CMenuManager::m_PrefsCutsceneBorders
#endif
		){
		// what's this?
		float y = SCREEN_HEIGHT/2 * TheCamera.m_ScreenReductionPercentage/100.0f;
		rect.left = 0.0f;
		rect.right = SCREEN_WIDTH;
#ifdef FIX_BUGS
		rect.top = y - SCREEN_SCALE_Y(8.0f);
		rect.bottom = SCREEN_HEIGHT - y - SCREEN_SCALE_Y(8.0f);
#else
		rect.top = y - 8.0f;
		rect.bottom = SCREEN_HEIGHT - y - 8.0f;
#endif // FIX_BUGS
	}else{
		rect.left = 0.0f;
		rect.right = SCREEN_WIDTH;
		rect.top = 0.0f;
		rect.bottom = SCREEN_HEIGHT;
	}
}

static void
DrawFade()
{
	if(CDraw::FadeValue != 0 || CMenuManager::m_PrefsBrightness < 256){
		CSprite2d *splash = LoadSplash(nil);

		CRGBA fadeColor;
		CRect rect;
		int fadeValue = CDraw::FadeValue;
		float brightness = FindBrightness();

		if(TheCamera.m_FadeTargetIsSplashScreen)
			fadeValue = 0;

		FindFadeColor(fadeValue, brightness, fadeColor);

		FindFadeRect(rect);
		CSprite2d::DrawRect(rect, fadeColor);

		DrawFadingSplash(splash, fadeColor);
	}
}

static void
StartCountingForFade(void)
{
#ifdef PS2_MENU
	if(TheMemoryCard.JustLoadedDontFadeInYet){
		TheMemoryCard.JustLoadedDontFadeInYet = false;
		TheMemoryCard.TimeStartedCountingForFade = CTimer::GetTimeInMilliseconds();
	}
#else
	if(JustLoadedDontFadeInYet){
		JustLoadedDontFadeInYet = false;
		TimeStartedCountingForFade = CTimer::GetTimeInMilliseconds();
	}
#endif
}

static void
FadeOutAfterLoading(void)
{
#ifdef PS2_MENU
	if(!TheMemoryCard.StillToFadeOut)
		return;
	if(CTimer::GetTimeInMilliseconds() - TheMemoryCard.TimeStartedCountingForFade > TheMemoryCard.TimeToStayFadedBeforeFadeOut){
		TheMemoryCard.StillToFadeOut = false;
#else
	if(!StillToFadeOut)
		return;
	if(CTimer::GetTimeInMilliseconds() - TimeStartedCountingForFade > TimeToStayFadedBeforeFadeOut){
		StillToFadeOut = false;
#endif
		ProcessFadeAfterLoading();
	}else{
		TheCamera.SetFadeColour(0, 0, 0);
		TheCamera.Fade(0.0f, FADE_OUT);
		TheCamera.ProcessFade();
	}
}

void
DoFade(void)
{
	if(CTimer::GetIsPaused())
		return;

	StartCountingForFade();

	FadeOutAfterLoading();

	DrawFade();
}

static RwBool 
PluginAttach(void)
{
	if( !RpWorldPluginAttach() )
	{
		printf("Couldn't attach world plugin\n");
		
		return FALSE;
	}
	
	if( !RpSkinPluginAttach() )
	{
		printf("Couldn't attach RpSkin plugin\n");
		
		return FALSE;
	}
	
	if( !RpHAnimPluginAttach() )
	{
		printf("Couldn't attach RpHAnim plugin\n");
		
		return FALSE;
	}
	
	if( !NodeNamePluginAttach() )
	{
		printf("Couldn't attach node name plugin\n");
		
		return FALSE;
	}
	
	if( !CVisibilityPlugins::PluginAttach() )
	{
		printf("Couldn't attach visibility plugins\n");
		
		return FALSE;
	}
	
	if( !RpAnimBlendPluginAttach() )
	{
		printf("Couldn't attach RpAnimBlend plugin\n");
		
		return FALSE;
	}
	
	if( !RpMatFXPluginAttach() )
	{
		printf("Couldn't attach RpMatFX plugin\n");
		
		return FALSE;
	}
#ifdef ANISOTROPIC_FILTERING
	RpAnisotPluginAttach();
#endif
#ifdef EXTENDED_PIPELINES
	CustomPipes::CustomPipeRegister();
#endif

	return TRUE;
}

static RwBool 
Initialise3D(void *param)
{
	if (RsRwInitialize(param))
	{
#ifdef DEBUGMENU
		DebugMenuInit();
		DebugMenuPopulate();
#endif // !DEBUGMENU
		return CGame::InitialiseRenderWare();
	}

	return (FALSE);
}

static void 
Terminate3D(void)
{
	CGame::ShutdownRenderWare();
#ifdef DEBUGMENU
	DebugMenuShutdown();
#endif // !DEBUGMENU
	
	RsRwTerminate();

	return;
}

static void
WaitInSlowMode(int16 stop)
{
	do
	{
		if ( CPad::GetPad(1)->GetLeftShoulder1JustDown() || CPad::GetPad(1)->GetRightShoulder1() )
			break;
		
		if ( stop )
		{
			CTimer::Stop();
			stop = false;
		}
		
		CPad::UpdatePads();
		
		RwCameraBeginUpdate(Scene.camera);
		RwCameraEndUpdate(Scene.camera);
		
		if ( CPad::GetPad(1)->GetLeftShoulder1JustDown() || CPad::GetPad(1)->GetRightShoulder1() )
			break;
	
	} while (!CPad::GetPad(1)->GetRightShoulder1());
}

void
ProcessSlowMode(void)
{  
	int16 lX = CPad::GetPad(0)->NewState.LeftStickX;
	int16 lY = CPad::GetPad(0)->NewState.LeftStickY;
	int16 rX = CPad::GetPad(0)->NewState.RightStickX;
	int16 rY = CPad::GetPad(0)->NewState.RightStickY;
	int16 L1 = CPad::GetPad(0)->NewState.LeftShoulder1;
	int16 L2 = CPad::GetPad(0)->NewState.LeftShoulder2;
	int16 R1 = CPad::GetPad(0)->NewState.RightShoulder1;
	int16 R2 = CPad::GetPad(0)->NewState.RightShoulder2;
	int16 up = CPad::GetPad(0)->NewState.DPadUp;
	int16 down = CPad::GetPad(0)->NewState.DPadDown;
	int16 left = CPad::GetPad(0)->NewState.DPadLeft;
	int16 right = CPad::GetPad(0)->NewState.DPadRight;
	int16 start = CPad::GetPad(0)->NewState.Start;
	int16 select = CPad::GetPad(0)->NewState.Select;
	int16 square = CPad::GetPad(0)->NewState.Square;
	int16 triangle = CPad::GetPad(0)->NewState.Triangle;
	int16 cross = CPad::GetPad(0)->NewState.Cross;
	int16 circle = CPad::GetPad(0)->NewState.Circle;
	int16 L3 = CPad::GetPad(0)->NewState.LeftShock;
	int16 R3 = CPad::GetPad(0)->NewState.RightShock;
	int16 networktalk = CPad::GetPad(0)->NewState.NetworkTalk;
	int16 stop = true;
	
	WaitInSlowMode(stop);
	
	
	CPad::GetPad(0)->OldState.LeftStickX = lX;
	CPad::GetPad(0)->OldState.LeftStickY = lY;
	CPad::GetPad(0)->OldState.RightStickX = rX;
	CPad::GetPad(0)->OldState.RightStickY = rY;
	CPad::GetPad(0)->OldState.LeftShoulder1 = L1;
	CPad::GetPad(0)->OldState.LeftShoulder2 = L2;
	CPad::GetPad(0)->OldState.RightShoulder1 = R1;
	CPad::GetPad(0)->OldState.RightShoulder2 = R2;
	CPad::GetPad(0)->OldState.DPadUp = up;
	CPad::GetPad(0)->OldState.DPadDown = down;
	CPad::GetPad(0)->OldState.DPadLeft = left;
	CPad::GetPad(0)->OldState.DPadRight = right;
	CPad::GetPad(0)->OldState.Start = start;
	CPad::GetPad(0)->OldState.Select = select;
	CPad::GetPad(0)->OldState.Square = square;
	CPad::GetPad(0)->OldState.Triangle = triangle;
	CPad::GetPad(0)->OldState.Cross = cross;
	CPad::GetPad(0)->OldState.Circle = circle;
	CPad::GetPad(0)->OldState.LeftShock = L3;
	CPad::GetPad(0)->OldState.RightShock = R3;
	CPad::GetPad(0)->OldState.NetworkTalk = networktalk;
	CPad::GetPad(0)->NewState.LeftStickX = lX;
	CPad::GetPad(0)->NewState.LeftStickY = lY;
	CPad::GetPad(0)->NewState.RightStickX = rX;
	CPad::GetPad(0)->NewState.RightStickY = rY;
	CPad::GetPad(0)->NewState.LeftShoulder1 = L1;
	CPad::GetPad(0)->NewState.LeftShoulder2 = L2;
	CPad::GetPad(0)->NewState.RightShoulder1 = R1;
	CPad::GetPad(0)->NewState.RightShoulder2 = R2;
	CPad::GetPad(0)->NewState.DPadUp = up;
	CPad::GetPad(0)->NewState.DPadDown = down;
	CPad::GetPad(0)->NewState.DPadLeft = left;
	CPad::GetPad(0)->NewState.DPadRight = right;
	CPad::GetPad(0)->NewState.Start = start;
	CPad::GetPad(0)->NewState.Select = select;
	CPad::GetPad(0)->NewState.Square = square;
	CPad::GetPad(0)->NewState.Triangle = triangle;
	CPad::GetPad(0)->NewState.Cross = cross;
	CPad::GetPad(0)->NewState.Circle = circle;
	CPad::GetPad(0)->NewState.LeftShock = L3;
	CPad::GetPad(0)->NewState.RightShock = R3;
	CPad::GetPad(0)->NewState.NetworkTalk = networktalk;
}

static bool
MustBlurWideScreen(void)
{
	return (TheCamera.m_BlurType == MOTION_BLUR_NONE || TheCamera.m_BlurType == MOTION_BLUR_LIGHT_SCENE) &&
	       TheCamera.m_ScreenReductionPercentage > 0.0f;
}

static bool
IsGameVisible(void)
{
	return (!FrontEndMenuManager.m_bMenuActive || FrontEndMenuManager.m_bRenderGameInMenu) &&
	       TheCamera.GetScreenFadeStatus() != FADE_2;
}

static bool
IsDemoOver(void)
{
	return CGame::bDemoMode && CTimer::GetTimeInMilliseconds() > (3*60 + 30)*1000 && !CCutsceneMgr::IsCutsceneProcessing();
}

static void
PrepareRenderList(void)
{
	CRenderer::ConstructRenderList();
	tbEndTimer("CnstrRenderList");

	tbStartTimer(0, "PreRender");
	CRenderer::PreRender();
	tbEndTimer("PreRender");
	POP_MEMID();
}

static void
FinishFrame(void)
{
	CCredits::Render();


	if (gbShowTimebars)
		tbDisplay();

	DoRWStuffEndOfFrame();

	POP_MEMID();	// MEMID_RENDER

	if(g_SlowMode) 
		ProcessSlowMode();
}

static void
RenderScreenEffects(void)
{
	if(MustBlurWideScreen())
	        TheCamera.SetMotionBlurAlpha(150);

#ifdef SCREEN_DROPLETS
	CPostFX::GetBackBuffer(Scene.camera);
	ScreenDroplets::Process();
	ScreenDroplets::Render();
#endif

	tbStartTimer(0, "RenderMotionBlur");
	TheCamera.RenderMotionBlur();
	tbEndTimer("RenderMotionBlur");
}

static void
RenderOverMenus(void)
{
	tbStartTimer(0, "DoFade");
	DoFade();
	tbEndTimer("DoFade");

	tbStartTimer(0, "Render2dStuff-Fade");
	Render2dStuffAfterFade();
	tbEndTimer("Render2dStuff-Fade");
}

#if defined(GTA_PC) && !defined(RW_GL3) && defined(FIX_BUGS)
static void
CentreMouse(void)
{
	if (!FrontEndMenuManager.m_bRenderGameInMenu) {
		RwV2d pos;
		pos.x = SCREEN_WIDTH / 2.0f;
		pos.y = SCREEN_HEIGHT / 2.0f;
		RsMouseSetPos(&pos);
	}
}
#endif

static void
SetFarClipAndFog(void)
{
	RwCameraSetFarClipPlane(Scene.camera, CTimeCycle::GetFarClip());
	RwCameraSetFogDistance(Scene.camera, CTimeCycle::GetFogStart());
}

static void
RenderGame()
{
	tbStartTimer(0, "RenderScene");
	RenderScene();
	tbEndTimer("RenderScene");

#ifdef EXTENDED_PIPELINES
	CustomPipes::EnvMapRender();
#endif

	RenderDebugShit();
	RenderEffects();

	RenderScreenEffects();

	tbStartTimer(0, "Render2dStuff");
	Render2dStuff();
	tbEndTimer("Render2dStuff");
}

static void
PrepareFrame()
{
	PUSH_MEMID(MEMID_RENDERLIST);
	tbStartTimer(0, "CnstrRenderList");
#ifdef NEW_RENDERER
	if(gbNewRenderer){
		CWorld::AdvanceCurrentScanCode();	// don't think this is even necessary
		CRenderer::ClearForFrame();
	}
#endif
	PrepareRenderList();

#ifdef FIX_BUGS
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE); // TODO: temp? this fixes OpenGL render but there should be a better place for this
	// This has to be done BEFORE RwCameraBeginUpdate
	SetFarClipAndFog();
#endif
}

#ifndef PS2_SAVE_DIALOG
static void
ProcessGame()
{
	PUSH_MEMID(MEMID_GAME_PROCESS);
	CPointLights::InitPerFrame();

	tbStartTimer(0, "CGame::Process");
	CGame::Process();
	tbEndTimer("CGame::Process");
	POP_MEMID();

	tbStartTimer(0, "DMAudio.Service");
	DMAudio.Service();
	tbEndTimer("DMAudio.Service");
}
#endif

static void
ClearScreen(void)
{
#ifdef ASPECT_RATIO_SCALE
	CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, SCREEN_ASPECT_RATIO);
#else
	CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, DEFAULT_ASPECT_RATIO);
#endif
	CVisibilityPlugins::SetRenderWareCamera(Scene.camera);
	RwCameraClear(Scene.camera, &gColourTop, CLEARMODE);
}

static void
RenderMenusOverGame(void)
{
#ifdef PS2_SAVE_DIALOG
	if (FrontEndMenuManager.m_bMenuActive)
		DefinedState();
#endif
	tbStartTimer(0, "RenderMenus");
	RenderMenus();
	tbEndTimer("RenderMenus");
}

static bool
MustRestart(void)
{
	if(IsDemoOver()){
		WANT_TO_LOAD = false;
		FrontEndMenuManager.m_bWantToRestart = true;
		return true;
	}

	return FrontEndMenuManager.m_bWantToRestart || FOUND_GAME_TO_LOAD;
}

#ifdef PS2_SAVE_DIALOG
static void
ProcessMenuOrGame(void)
{
	// Only exists on PC FrontendIdle, probably some PS2 bug fix
	if (FrontEndMenuManager.m_bMenuActive)
		CSprite2d::SetRecipNearClip();
	
	if (FrontEndMenuManager.m_bGameNotLoaded) {
		CPad::UpdatePads();
		FrontEndMenuManager.Process();
	} else {
		PUSH_MEMID(MEMID_GAME_PROCESS);
		CPointLights::InitPerFrame();
		tbStartTimer(0, "CGame::Process");
		CGame::Process();
		tbEndTimer("CGame::Process");
		POP_MEMID();

		tbStartTimer(0, "DMAudio.Service");
		DMAudio.Service();
		tbEndTimer("DMAudio.Service");
	}
}
#endif

static bool
IsNothingToDraw(void *arg)
{
	if(MustRestart())
		return true;
	
	SetLightsWithTimeOfDayColour(Scene.world);

	if(arg == nil)
		return true;

	return false;
}

static bool
StartFrameWithSky(void)
{
	if(CWeather::LightningFlash && !CCullZones::CamNoRain()){
		if(!DoRWStuffStartOfFrame_Horizon({ 255, 255, 255, 255, 255, 255 }, 255))
			return false;
	}else{
		if(!DoRWStuffStartOfFrame_Horizon({ (int16)CTimeCycle::GetSkyTopRed(), (int16)CTimeCycle::GetSkyTopGreen(), (int16)CTimeCycle::GetSkyTopBlue(),
					(int16)CTimeCycle::GetSkyBottomRed(), (int16)CTimeCycle::GetSkyBottomGreen(), (int16)CTimeCycle::GetSkyBottomBlue() },
					255))
			return false;
	}
	return true;
}

static bool
RenderGameOrClearScreen(void)
{
	if(IsGameVisible())
	{
#if defined(GTA_PC) && !defined(RW_GL3) && defined(FIX_BUGS)
		// This is from SA, but it's nice for windowed mode
		CentreMouse();
#endif

		PrepareFrame();

		if(!StartFrameWithSky())
			return false;

		DefinedState();

#ifndef FIX_BUGS
		RwCameraSetFarClipPlane(Scene.camera, CTimeCycle::GetFarClip());
		RwCameraSetFogDistance(Scene.camera, CTimeCycle::GetFogStart());
#endif

		RenderGame();
	}else{
		ClearScreen();
		if(!RsCameraBeginUpdate(Scene.camera))
			return false;
	}

	return true;
}

void
Idle(void *arg)
{
#ifdef ASPECT_RATIO_SCALE
	CDraw::SetAspectRatio(CDraw::FindAspectRatio());
#endif

	CTimer::Update();

	tbInit();

	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();

	// We're basically merging FrontendIdle and Idle (just like TheGame on PS2)
#ifdef PS2_SAVE_DIALOG
	ProcessMenuOrGame();

	if (RsGlobal.quit)
		return;
#else

	ProcessGame();
#endif

#ifdef REPLAY_HARNESS
	if (CHarness::IsActive())
		CHarness::EndFrame();
#endif

	if(IsNothingToDraw(arg))
		return;

	PUSH_MEMID(MEMID_RENDER);

	if(!RenderGameOrClearScreen())
		goto popret;

	RenderMenusOverGame();

#ifdef PS2_MENU
	if ( TheMemoryCard.m_bWantToLoad )
		goto popret;
#endif

	RenderOverMenus();

	FinishFrame();
	return;

popret:	POP_MEMID();	// MEMID_RENDER
}

void
FrontendIdle(void)
{
#ifdef ASPECT_RATIO_SCALE
	CDraw::SetAspectRatio(CDraw::FindAspectRatio());
#endif

	CTimer::Update();
	CSprite2d::SetRecipNearClip(); // this should be on InitialiseRenderWare according to PS2 asm. seems like a bug fix
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	CPad::UpdatePads();
	FrontEndMenuManager.Process();

	if(RsGlobal.quit)
		return;

	ClearScreen();
	if(!RsCameraBeginUpdate(Scene.camera))
		return;

	DefinedState(); // seems redundant, but breaks resolution change.
	RenderMenus();
	DoFade();
	Render2dStuffAfterFade();
//	CFont::DrawFonts(); // redundant
	DoRWStuffEndOfFrame();
}

static RsEventStatus
FindEventStatus(RwBool succeeded)
{
	return succeeded ? rsEVENTPROCESSED : rsEVENTERROR;
}

static RsEventStatus
HandleRunningEvent(RsEvent event, void *param)
{
	switch( event )
	{
		case rsCAMERASIZE:
		{
											
			CameraSize(Scene.camera, (RwRect *)param,
				SCREEN_VIEWWINDOW, DEFAULT_ASPECT_RATIO);
			
			return rsEVENTPROCESSED;
		}

		case rsIDLE:
		{
			Idle(param);

			return rsEVENTPROCESSED;
		}

		case rsFRONTENDIDLE:
		{
#ifdef PS2_SAVE_DIALOG
			Idle((void*)1);
#else
			FrontendIdle();
#endif

			return rsEVENTPROCESSED;
		}

		case rsACTIVATE:
		{
			param ? DMAudio.ReacquireDigitalHandle() : DMAudio.ReleaseDigitalHandle();

			return rsEVENTPROCESSED;
		}

		default:
		{
			return rsEVENTNOTPROCESSED;
		}
	}
}

RsEventStatus
AppEventHandler(RsEvent event, void *param)
{
	switch( event )
	{
		case rsINITIALIZE:
		{
			CGame::InitialiseOnceBeforeRW();
			return FindEventStatus(RsInitialize());
		}

		case rsRWINITIALIZE:
		{
			return FindEventStatus(Initialise3D(param));
		}

		case rsRWTERMINATE:
		{
			Terminate3D();

			return rsEVENTPROCESSED;
		}

		case rsTERMINATE:
		{
			CGame::FinalShutdown();

			return rsEVENTPROCESSED;
		}

		case rsPLUGINATTACH:
		{
			return FindEventStatus(PluginAttach());
		}

		case rsINPUTDEVICEATTACH:
		{
			AttachInputDevices();

			return rsEVENTPROCESSED;
		}

		default:
			return HandleRunningEvent(event, param);
	}
}

#ifndef MASTER
void
TheModelViewer(void)
{
#if (defined(GTA_PS2) || defined(GTA_XBOX))
	//TODO
#else
	// This is III Mobile code. III Xbox code run it like main function, which is impossible to implement on PC's state machine implementation.
	// Also we want 2D things initialized in here to print animation ids etc., our additions for that marked with X

#ifdef ASPECT_RATIO_SCALE
	CDraw::SetAspectRatio(CDraw::FindAspectRatio()); // X
#endif
	CAnimViewer::Update();
	CTimer::Update();
	SetLightsWithTimeOfDayColour(Scene.world);
	CRenderer::ConstructRenderList();
	DoRWStuffStartOfFrame({ (int16)CTimeCycle::GetSkyTopRed(), (int16)CTimeCycle::GetSkyTopGreen(), (int16)CTimeCycle::GetSkyTopBlue(),
		(int16)CTimeCycle::GetSkyBottomRed(), (int16)CTimeCycle::GetSkyBottomGreen(), (int16)CTimeCycle::GetSkyBottomBlue() },
		255);

	CSprite2d::InitPerFrame(); // X
	CFont::InitPerFrame(); // X
	DefinedState();
	CVisibilityPlugins::InitAlphaEntityList();
	CAnimViewer::Render();
	Render2dStuff(); // X
	DoRWStuffEndOfFrame();
#endif
}
#endif
