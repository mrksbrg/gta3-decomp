#include "common.h"
#include "harness.h"
#include <time.h>
#include "rpmatfx.h"
#include "rphanim.h"
#include "rpskin.h"
#include "rtbmp.h"
#include "rtpng.h"
#ifdef ANISOTROPIC_FILTERING
#include "rpanisot.h"
#endif

#include "main.h"
#include "CdStream.h"
#include "General.h"
#include "RwHelper.h"
#include "Clouds.h"
#include "Draw.h"
#include "Sprite2d.h"
#include "Renderer.h"
#include "Coronas.h"
#include "WaterLevel.h"
#include "Weather.h"
#include "Glass.h"
#include "WaterCannon.h"
#include "SpecialFX.h"
#include "Shadows.h"
#include "Skidmarks.h"
#include "Antennas.h"
#include "Rubbish.h"
#include "Particle.h"
#include "Pickups.h"
#include "WeaponEffects.h"
#include "PointLights.h"
#include "Fluff.h"
#include "Replay.h"
#include "Camera.h"
#include "World.h"
#include "Ped.h"
#include "Font.h"
#include "Pad.h"
#include "Hud.h"
#include "User.h"
#include "Messages.h"
#include "Darkel.h"
#include "Garages.h"
#include "MusicManager.h"
#include "VisibilityPlugins.h"
#include "NodeName.h"
#include "DMAudio.h"
#include "CutsceneMgr.h"
#include "Lights.h"
#include "Credits.h"
#include "ZoneCull.h"
#include "Timecycle.h"
#include "TxdStore.h"
#include "FileMgr.h"
#include "Text.h"
#include "RpAnimBlend.h"
#include "Frontend.h"
#include "AnimViewer.h"
#include "Script.h"
#include "PathFind.h"
#include "Debug.h"
#include "Console.h"
#include "timebars.h"
#include "GenericGameStorage.h"
#include "MemoryCard.h"
#include "SceneEdit.h"
#include "debugmenu.h"
#include "Clock.h"
#include "postfx.h"
#include "custompipes.h"
#include "screendroplets.h"
#include "MemoryHeap.h"
#ifdef USE_OUR_VERSIONING
#include "GitSHA1.h"
#endif

extern void DoFade(void);
extern void ProcessSlowMode(void);
extern void RenderScene(void);
extern void RenderDebugShit(void);
extern void RenderEffects(void);
extern void Render2dStuff(void);
extern void RenderMenus(void);
extern void Render2dStuffAfterFade(void);

extern GlobalScene Scene;

volatile int32 frameCount;

extern RwRGBA gColourTop;

bool gameAlreadyInitialised;

extern bool g_SlowMode;
extern char version_name[64];

extern void GameInit(void);
extern void SystemInit(void);
extern void TheGame(void);

#ifdef DEBUGMENU
extern void DebugMenuPopulate(void);
#endif

#ifdef PS2_MENU
#define WANT_TO_LOAD TheMemoryCard.m_bWantToLoad
#define FOUND_GAME_TO_LOAD TheMemoryCard.b_FoundRecentSavedGameWantToLoad
#else
#define WANT_TO_LOAD FrontEndMenuManager.m_bWantToLoad
#define FOUND_GAME_TO_LOAD b_FoundRecentSavedGameWantToLoad
#endif

#ifdef NEW_RENDERER
#define CLEARMODE (rwCAMERACLEARZ | rwCAMERACLEARSTENCIL)
#else
#define CLEARMODE (rwCAMERACLEARZ)
#endif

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

extern CSprite2d splash;

#ifdef GTA_PS2
static bool
IsMostRecentGameUsable(void)
{
	return TheMemoryCard.CheckCardInserted(CARD_ONE) == CMemoryCard::NO_ERR_SUCCESS
		&& TheMemoryCard.ChangeDirectory(CARD_ONE, TheMemoryCard.Cards[CARD_ONE].dir)
		&& TheMemoryCard.FindMostRecentFileName(CARD_ONE, TheMemoryCard.MostRecentFile) == true
		&& TheMemoryCard.CheckDataNotCorrupt(TheMemoryCard.MostRecentFile);
}

static void
LoadMostRecentGame(void)
{
	if (IsMostRecentGameUsable())
	{
		strcpy(TheMemoryCard.LoadFileName, TheMemoryCard.MostRecentFile);
		TheMemoryCard.b_FoundRecentSavedGameWantToLoad = true;

		if (CMenuManager::m_PrefsLanguage != TheMemoryCard.GetLanguageToLoad())
		{
			CMenuManager::m_PrefsLanguage = TheMemoryCard.GetLanguageToLoad();
			TheText.Unload();
			TheText.Load();
		}

		CGame::currLevel = (eLevelName)TheMemoryCard.GetLevelToLoad();
	}
}

static bool
IsBlurOfScreenNeeded(void)
{
	return (TheCamera.m_BlurType == MOTION_BLUR_NONE || TheCamera.m_BlurType == MOTION_BLUR_LIGHT_SCENE) && TheCamera.m_ScreenReductionPercentage > 0.0f;
}

static void
RenderGame(void)
{
	PUSH_MEMID(MEMID_RENDERLIST);
	CRenderer::ConstructRenderList();
	CRenderer::PreRender();
	POP_MEMID();

#ifdef FIX_BUGS
	// This has to be done BEFORE RwCameraBeginUpdate
	RwCameraSetFarClipPlane(Scene.camera, CTimeCycle::GetFarClip());
	RwCameraSetFogDistance(Scene.camera, CTimeCycle::GetFogStart());
#endif

	if (CWeather::LightningFlash && !CCullZones::CamNoRain())
		DoRWStuffStartOfFrame_Horizon({ 255, 255, 255, 255, 255, 255 }, 255);
	else
		DoRWStuffStartOfFrame_Horizon({ (int16)CTimeCycle::GetSkyTopRed(), (int16)CTimeCycle::GetSkyTopGreen(), (int16)CTimeCycle::GetSkyTopBlue(), (int16)CTimeCycle::GetSkyBottomRed(), (int16)CTimeCycle::GetSkyBottomGreen(), (int16)CTimeCycle::GetSkyBottomBlue() }, 255);

	DefinedState();
#ifndef FIX_BUGS
	RwCameraSetFarClipPlane(Scene.camera, CTimeCycle::GetFarClip());
	RwCameraSetFogDistance(Scene.camera, CTimeCycle::GetFogStart());
#endif

	RenderScene();
	RenderDebugShit();
	RenderEffects();

	if (IsBlurOfScreenNeeded())
		TheCamera.SetMotionBlurAlpha(150);
	TheCamera.RenderMotionBlur();

	Render2dStuff();
}

static void
ClearScreenBehindMenu(void)
{
#ifdef ASPECT_RATIO_SCALE
	CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, SCREEN_ASPECT_RATIO);
#else
	CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, DEFAULT_ASPECT_RATIO);
#endif
	CVisibilityPlugins::SetRenderWareCamera(Scene.camera);
	RwCameraClear(Scene.camera, &gColourTop, CLEARMODE);
	RsCameraBeginUpdate(Scene.camera);
}

static void
EndFrame(void)
{
	DoFade();
	Render2dStuffAfterFade();
	CCredits::Render();

	DoRWStuffEndOfFrame();

	while (frameCount < 2)
		;

	frameCount = 0;

	CTimer::Update();

	POP_MEMID();	// MEMID_RENDER

	if (g_SlowMode)
		ProcessSlowMode();
}

static void
RestartGame(void)
{
	if (FOUND_GAME_TO_LOAD)
	{
		FrontEndMenuManager.m_bWantToRestart = true;
		WANT_TO_LOAD = true;
	}

	CGame::InitialiseWhenRestarting();
	DMAudio.ChangeMusicMode(MUSICMODE_GAME);
	FrontEndMenuManager.m_bWantToRestart = false;
}

static bool
IsDemoOver(void)
{
	return CGame::bDemoMode && CTimer::GetTimeInMilliseconds() > (3*60 + 30)*1000 && !CCutsceneMgr::IsCutsceneProcessing();
}

static bool
IsGameVisible(void)
{
	return (!FrontEndMenuManager.m_bMenuActive || FrontEndMenuManager.m_bRenderGameInMenu == true) && TheCamera.GetScreenFadeStatus() != FADE_2;
}

static bool
IsGameToRestart(void)
{
	return FrontEndMenuManager.m_bWantToRestart || FOUND_GAME_TO_LOAD;
}

static void
DrawGameOrMenuBackground(void)
{
	if (IsGameVisible() )
	{

		RenderGame();
	}
	else
	{
		ClearScreenBehindMenu();
	}
}

static void
LoadSplashOfLevel(void)
{
	if (WANT_TO_LOAD)
	{
		Const char *splash1 = GetLevelSplashScreen(CGame::currLevel);
		LoadSplash(splash1);
	}
}

void TheGame(void)
{
	printf("Into TheGame!!!\n");

	PUSH_MEMID(MEMID_GAME);	// NB: not popped

	CTimer::Initialise();

#if GTA_VERSION <= GTA3_PS2_160
	CGame::Initialise();
#else
	CGame::Initialise("DATA\\GTA3.DAT");
#endif

	Const char *splash = GetRandomSplashScreen(); // inlined here

	LoadingScreen("Starting Game", NULL, splash);

#ifdef GTA_PS2
	LoadMostRecentGame();
#else
	//TODO
#endif

	while (true)
	{
		LoadSplashOfLevel();

		WANT_TO_LOAD = false;

		CTimer::Update();

		while (!(IsGameToRestart()))
		{
			CSprite2d::InitPerFrame();
			CFont::InitPerFrame();

			PUSH_MEMID(MEMID_GAME_PROCESS);
			CPointLights::InitPerFrame();
			CGame::Process();
			POP_MEMID();

			DMAudio.Service();

			if (IsDemoOver())
			{
				WANT_TO_LOAD = false;
				FrontEndMenuManager.m_bWantToRestart = true;
				break;
			}

			if (IsGameToRestart())
				break;

			SetLightsWithTimeOfDayColour(Scene.world);

			PUSH_MEMID(MEMID_RENDER);

			DrawGameOrMenuBackground();

			RenderMenus();

			if (WANT_TO_LOAD)
			{
				POP_MEMID();	// MEMID_RENDER
				break;
			}

			EndFrame();
		}

		CPad::ResetCheats();
		CPad::StopPadsShaking();
		DMAudio.ChangeMusicMode(MUSICMODE_DISABLE);
		CGame::ShutDownForRestart();
		CTimer::Stop();

		if (IsGameToRestart())
		{
			RestartGame();

			continue;
		}

		break;
	}

	DMAudio.Terminate();
}

#ifdef GTA_PS2
static void
LoadModuleFromDisc(char *path, const char *name)
{
	strcpy(path, "cdrom0:\\");
	strcat(path, "SYSTEM\\");
	strcat(path, name);
	LoadModule(path);
}
#endif

#ifdef GTA_PS2
static void
SetLanguageOfConsole(void)
{
	int32 lang = sceScfGetLanguage();
	if ( lang  == SCE_ITALIAN_LANGUAGE )
		CMenuManager::m_PrefsLanguage = LANGUAGE_ITALIAN;
	else if ( lang  == SCE_SPANISH_LANGUAGE )
		CMenuManager::m_PrefsLanguage = LANGUAGE_SPANISH;
	else if ( lang  == SCE_GERMAN_LANGUAGE )
	{
		CGame::germanGame = true;
		CGame::nastyGame = false;
		CMenuManager::m_PrefsAllowNastyGame = false;
		CMenuManager::m_PrefsLanguage = LANGUAGE_GERMAN;
	}
	else if ( lang  == SCE_FRENCH_LANGUAGE )
	{
		CGame::frenchGame = true;
		CGame::nastyGame = false;
		CMenuManager::m_PrefsAllowNastyGame = false;
		CMenuManager::m_PrefsLanguage = LANGUAGE_FRENCH;
	}
	else
		CMenuManager::m_PrefsLanguage = LANGUAGE_AMERICAN;
}
#endif

void SystemInit()
{
#ifdef __MWERKS__
	mwInit();
#endif
	
#ifdef USE_CUSTOM_ALLOCATOR
	InitMemoryMgr();
#endif
	
#ifdef GTA_PS2
	CFileMgr::InitCdSystem();
	
	char path[256];
	
	sprintf(path, "cdrom0:\\%s%s;1", "SYSTEM\\", "IOPRP23.IMG");
	
	sceSifInitRpc(0);
	
	while ( !sceSifRebootIop(path) )
		;
	while( !sceSifSyncIop() )
		;
	
	sceSifInitRpc(0);
	
	CFileMgr::InitCdSystem();
	
	sceFsReset();
#endif

	CFileMgr::Initialise();
	
#ifdef GTA_PS2
	CFileMgr::InitCd();
	
	char modulepath[256];
	
	LoadModuleFromDisc(modulepath, "SIO2MAN.IRX");
	
	LoadModuleFromDisc(modulepath, "PADMAN.IRX");
	
	LoadModuleFromDisc(modulepath, "LIBSD.IRX");
	
	LoadModuleFromDisc(modulepath, "SDRDRV.IRX");
	
	LoadModuleFromDisc(modulepath, "MCMAN.IRX");
	
	LoadModuleFromDisc(modulepath, "MCSERV.IRX");
#endif
	

#ifdef GTA_PS2
	ThreadParam param;
	
	param.entry = &IdleThread;
	param.stack = idleThreadStack;
	param.stackSize = 2048;
	param.initPriority = 127;
	param.gpReg = &_gp;
	
	int thread = CreateThread(&param);
	StartThread(thread, NULL);
#else
	//
#endif
	
#ifdef GTA_PS2_STUFF
	CPad::Initialise();
#endif
	CPad::GetPad(0)->Mode = 0;
	
	CGame::frenchGame = false;
	CGame::germanGame = false;
	CGame::nastyGame = true;
	CMenuManager::m_PrefsAllowNastyGame = true;
	
#ifdef GTA_PS2
	SetLanguageOfConsole();
	
	FrontEndMenuManager.InitialiseMenuContentsAfterLoadingGame();
#else
	//
#endif
	
#ifdef GTA_PS2
	TheMemoryCard.Init();
#endif
}

int VBlankCounter(int ca)
{
	frameCount++;
	ExitHandler();
	return 0;
}

// linked against by RW!
extern "C" void WaitVBlank(void)
{
	int32 startFrame = frameCount;
	while(startFrame == frameCount);
}

#ifdef GTA_PS2
static void
RegisterFilesOnDisc(void)
{
	char *files[] =
	{
		"\\ANIM\\CUTS.IMG;1",
		"\\ANIM\\CUTS.DIR;1",
		"\\ANIM\\PED.IFP;1",
		"\\MODELS\\FRONTEND.TXD;1",
		"\\MODELS\\FONTS.TXD;1",
		"\\MODELS\\HUD.TXD;1",
		"\\MODELS\\PARTICLE.TXD;1",
		"\\MODELS\\MISC.TXD;1",
		"\\MODELS\\GENERIC.TXD;1",
		"\\MODELS\\GTA3.DIR;1",
		// TODO: japanese?
#ifdef GTA_PAL
		"\\TEXT\\ENGLISH.GXT;1",
		"\\TEXT\\FRENCH.GXT;1",
		"\\TEXT\\GERMAN.GXT;1",
		"\\TEXT\\ITALIAN.GXT;1",
		"\\TEXT\\SPANISH.GXT;1",
#else
		"\\TEXT\\AMERICAN.GXT;1",
#endif
		"\\TXD\\LOADSC0.TXD;1",
		"\\TXD\\LOADSC1.TXD;1",
		"\\TXD\\LOADSC2.TXD;1",
		"\\TXD\\LOADSC3.TXD;1",
		"\\TXD\\LOADSC4.TXD;1",
		"\\TXD\\LOADSC5.TXD;1",
		"\\TXD\\LOADSC6.TXD;1",
		"\\TXD\\LOADSC7.TXD;1",
		"\\TXD\\LOADSC8.TXD;1",
		"\\TXD\\LOADSC9.TXD;1",
		"\\TXD\\LOADSC10.TXD;1",
		"\\TXD\\LOADSC11.TXD;1",
		"\\TXD\\LOADSC12.TXD;1",
		"\\TXD\\LOADSC13.TXD;1",
		"\\TXD\\LOADSC14.TXD;1",
		"\\TXD\\LOADSC15.TXD;1",
		"\\TXD\\LOADSC16.TXD;1",
		"\\TXD\\LOADSC17.TXD;1",
		"\\TXD\\LOADSC18.TXD;1",
		"\\TXD\\LOADSC19.TXD;1",
		"\\TXD\\LOADSC20.TXD;1",
		"\\TXD\\LOADSC21.TXD;1",
		"\\TXD\\LOADSC22.TXD;1",
		"\\TXD\\LOADSC23.TXD;1",
		"\\TXD\\LOADSC24.TXD;1",
		"\\TXD\\LOADSC25.TXD;1",
		"\\TXD\\NEWS.TXD;1",
		"\\MODELS\\COLL\\GENERIC.COL;1",
		"\\MODELS\\COLL\\INDUST.COL;1",
		"\\MODELS\\COLL\\COMMER.COL;1",
		"\\MODELS\\COLL\\SUBURB.COL;1",
		"\\MODELS\\COLL\\WEAPONS.COL;1",
		"\\MODELS\\COLL\\VEHICLES.COL;1",
		"\\MODELS\\COLL\\PEDS.COL;1",
		"\\MODELS\\GENERIC\\AIR_VLO.DFF;1",
		"\\MODELS\\GENERIC\\WEAPONS.DFF;1",
		"\\MODELS\\GENERIC\\WHEELS.DFF;1",
		"\\MODELS\\GENERIC\\LOPLYGUY.DFF;1",
		"\\MODELS\\GENERIC\\ARROW.DFF;1",
		"\\MODELS\\GENERIC\\ZONECYLB.DFF;1",
		"\\DATA\\MAPS\\COMNTOP.IPL;1",
		"\\DATA\\MAPS\\COMNBTM.IPL;1",
		"\\DATA\\MAPS\\COMSE.IPL;1",
		"\\DATA\\MAPS\\COMSW.IPL;1",
		"\\DATA\\MAPS\\CULL.IPL;1",
		"\\DATA\\MAPS\\INDUSTNE.IPL;1",
		"\\DATA\\MAPS\\INDUSTNW.IPL;1",
		"\\DATA\\MAPS\\INDUSTSE.IPL;1",
		"\\DATA\\MAPS\\INDUSTSW.IPL;1",
		"\\DATA\\MAPS\\SUBURBNE.IPL;1",
		"\\DATA\\MAPS\\SUBURBSW.IPL;1",
		"\\DATA\\MAPS\\OVERVIEW.IPL;1",
		"\\DATA\\MAPS\\PROPS.IPL;1",
		"\\DATA\\MAPS\\GTA3.IDE;1",
		"\\DATA\\PATHS\\FLIGHT.DAT;1",
		"\\DATA\\PATHS\\FLIGHT2.DAT;1",
		"\\DATA\\PATHS\\FLIGHT3.DAT;1",
		"\\DATA\\PATHS\\FLIGHT4.DAT;1",
		"\\DATA\\PATHS\\TRACKS.DAT;1",
		"\\DATA\\PATHS\\TRACKS2.DAT;1",
		"\\DATA\\PATHS\\CHASE0.DAT;1",
		"\\DATA\\PATHS\\CHASE1.DAT;1",
		"\\DATA\\PATHS\\CHASE2.DAT;1",
		"\\DATA\\PATHS\\CHASE3.DAT;1",
		"\\DATA\\PATHS\\CHASE4.DAT;1",
		"\\DATA\\PATHS\\CHASE5.DAT;1",
		"\\DATA\\PATHS\\CHASE6.DAT;1",
		"\\DATA\\PATHS\\CHASE7.DAT;1",
		"\\DATA\\PATHS\\CHASE10.DAT;1",
		"\\DATA\\PATHS\\CHASE11.DAT;1",
		"\\DATA\\PATHS\\CHASE14.DAT;1",
		"\\DATA\\PATHS\\CHASE16.DAT;1",
		"\\DATA\\PATHS\\CHASE18.DAT;1",
		"\\DATA\\PATHS\\CHASE19.DAT;1"
	};
	
	for ( int32 i = 0; i < ARRAY_SIZE(files); i++ )
		SkyRegisterFileOnCd([i]);
}
#endif

void GameInit()
{
	if ( !gameAlreadyInitialised )
	{
#ifdef GTA_PS2
		char path[256];
		
		LoadModuleFromDisc(path, "CDSTREAM.IRX");
		
		LoadModuleFromDisc(path, "SAMPMAN.IRX");
		
		LoadModuleFromDisc(path, "MUSICSTR.IRX");
#endif
		CdStreamInit(MAX_CDCHANNELS);
		
#ifdef GTA_PS2
		Initialise3D(); //no params
#else
		//TODO
#endif
		
#ifdef GTA_PS2
		RegisterFilesOnDisc();
#endif
		
		CreateDebugFont();
		
#ifdef GTA_PS2
		AddIntcHandler(INTC_VBLANK_S, VBlankCounter, 0);
#endif
		
		CameraSize(Scene.camera, NULL, DEFAULT_VIEWWINDOW, DEFAULT_ASPECT_RATIO);
		
		CSprite2d::SetRecipNearClip();
		CTxdStore::Initialise();

		PUSH_MEMID(MEMID_TEXTURES);
		CFont::Initialise();
		CHud::Initialise();
		POP_MEMID();

		ValidateVersion();
		
#ifdef GTA_PS2
		sceCdCLOCK rtc;
		sceCdReadClock(&rtc);
		uint32 seed = rtc.minute + rtc.day;
		uint32 seed2 = (seed << 4)-seed;
		uint32 seed3 = (seed2 << 4)-seed2;
		srand ((seed3<<4)+rtc.second);
#else
		//TODO: mysrand();
#endif
		
		gameAlreadyInitialised = true;
	}
}

void PlayIntroMPEGs()
{
#ifdef GTA_PS2
	if (gameAlreadyInitialised)
		RpSkySuspend();

	InitMPEGPlayer();

#ifdef GTA_PAL
	PlayMPEG("cdrom0:\\MOVIES\\DMAPAL.PSS;1", false);

	if (CGame::frenchGame || CGame::germanGame)
		PlayMPEG("cdrom0:\\MOVIES\\INTROPAF.PSS;1", true);
	else
		PlayMPEG("cdrom0:\\MOVIES\\INTROPAL.PSS;1", true);
#else
	PlayMPEG("cdrom0:\\MOVIES\\DMANTSC.PSS;1", false);

	PlayMPEG("cdrom0:\\MOVIES\\INTRNTSC.PSS;1", true);
#endif

	ShutdownMPEGPlayer();

	if ( gameAlreadyInitialised )
		RpSkyResume();
#else
	//TODO
#endif
}

int
main(int argc, char *argv[])
{
#ifdef __MWERKS__
	mwInit(); // metrowerks initialisation
#endif

	SystemInit();
	
#ifdef GTA_PS2
	int32 r = TheMemoryCard.CheckCardStateAtGameStartUp(CARD_ONE);
		
	if ( r == CMemoryCard::ERR_DIRNOENTRY  || r == CMemoryCard::ERR_NOFORMAT )
	{
		GameInit();
		
		TheText.Unload();
		TheText.Load();
		
		CFont::Initialise();
		
		FrontEndMenuManager.DrawMemoryCardStartUpMenus();
	}else if(r == CMemoryCard::ERR_OPENNOENTRY || r == CMemoryCard::ERR_NONE){
		// eh?
	}
#endif

	PlayIntroMPEGs();

	GameInit();

	if ( CGame::frenchGame || CGame::germanGame )
		LoadingScreen(NULL, version_name, "loadsc24");
	else
		LoadingScreen(NULL, version_name, "loadsc0");
	
	DMAudio.Initialise();
	
	TheGame();
	
	CGame::ShutDown();
	
	RwEngineStop();
	RwEngineClose();
	RwEngineTerm();
	
#ifdef __MWERKS__
	mwExit(); // metrowerks shutdown
#endif
	
	return 0;
}
#endif
