#if defined RW_GL3 && !defined LIBRW_SDL2

#ifdef _WIN32
#include <shlobj.h>
#include <basetsd.h>
#include <mmsystem.h>
#include <regstr.h>
#include <shellapi.h>
#include <windowsx.h>

#include "resource.h"
#else
#ifndef __SWITCH__
#ifndef __APPLE__
#include <sys/sysinfo.h>
#else
#include <mach/mach_host.h>
#include <sys/sysctl.h>
#endif
#endif
#include <errno.h>
#include <locale.h>
#include <signal.h>
#include <stddef.h>
#endif

#include "common.h"
#if (defined(_MSC_VER))
#include <tchar.h>
#endif /* (defined(_MSC_VER)) */
#include <stdio.h>
#include "rwcore.h"
#include "skeleton.h"
#include "platform.h"
#include "crossplatform.h"

#include "main.h"
#include "FileMgr.h"
#include "Text.h"
#include "Pad.h"
#include "Timer.h"
#include "DMAudio.h"
#include "ControllerConfig.h"
#include "Frontend.h"
#include "Game.h"
#include "PCSave.h"
#include "MemoryCard.h"
#include "Sprite2d.h"
#include "AnimViewer.h"
#include "Font.h"
#include "MemoryMgr.h"

// This is defined on project-level, via premake5 or cmake
#ifdef GET_KEYBOARD_INPUT_FROM_X11
#include <X11/Xlib.h>
#include <X11/XKBlib.h>
#define GLFW_EXPOSE_NATIVE_X11
#include <GLFW/glfw3native.h>
#endif

#ifdef _WIN32
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif

#include "glfwGameStates.h"

#include "glfwCommandLine.h"

#include "glfwVideoMode.h"


#define MAX_SUBSYSTEMS		(16)
static RwSubSystemInfo GsubSysInfo[MAX_SUBSYSTEMS];
static RwInt32		GnumSubSystems = 0;
#ifndef IMPROVED_VIDEOMODE
#else
static RwInt32 bestWndMode = -1;
#endif
#define PSGLOBAL(var) (((psGlobalType *)(RsGlobal.ps))->var)
#ifdef _WIN32
#pragma comment( lib, "Winmm.lib" ) // Needed for time
#else
#endif       
/*
UINT GetBestRefreshRate(UINT width, UINT height, UINT depth)
{
	LPDIRECT3D8 d3d = Direct3DCreate8(D3D_SDK_VERSION);
	
	ASSERT(d3d != nil);
	
	UINT refreshRate = INT_MAX;
	D3DFORMAT format;

	if ( depth == 32 )
		format = D3DFMT_X8R8G8B8;
	else if ( depth == 24 )
		format = D3DFMT_R8G8B8;
	else
		format = D3DFMT_R5G6B5;
	
	UINT modeCount = d3d->GetAdapterModeCount(GcurSel);
	
	for ( UINT i = 0; i < modeCount; i++ )
	{
		D3DDISPLAYMODE mode;
		
		d3d->EnumAdapterModes(GcurSel, i, &mode);
		
		if ( mode.Width == width && mode.Height == height && mode.Format == format )
		{
			if ( mode.RefreshRate == 0 )
				return 0;

			if ( mode.RefreshRate < refreshRate && mode.RefreshRate >= 60 )
				refreshRate = mode.RefreshRate;
		}
	}
	
#ifdef FIX_BUGS
	d3d->Release();
#endif
	
	if ( refreshRate == -1 )
		return -1;

	return refreshRate;
}
*/
/*
 *****************************************************************************
 */
static void
SetScreenSize(const RwVideoMode &vm)
{
#ifndef IMPROVED_VIDEOMODE
	if (vm.flags & rwVIDEOMODEEXCLUSIVE)
	{
		RsGlobal.maximumWidth = vm.width;
		RsGlobal.maximumHeight = vm.height;
		RsGlobal.width = vm.width;
		RsGlobal.height = vm.height;
		
		PSGLOBAL(fullScreen) = TRUE;
	}
#else
		RsGlobal.maximumWidth = FrontEndMenuManager.m_nPrefsWidth;
		RsGlobal.maximumHeight = FrontEndMenuManager.m_nPrefsHeight;
		RsGlobal.width = FrontEndMenuManager.m_nPrefsWidth;
		RsGlobal.height = FrontEndMenuManager.m_nPrefsHeight;
		
		PSGLOBAL(fullScreen) = !FrontEndMenuManager.m_nPrefsWindowed;
#endif
}

static void
ChooseSubSystem(void)
{
	RwInt32				subSysNum;

	/* Just to be sure ... */
	GnumSubSystems = (GnumSubSystems > MAX_SUBSYSTEMS) ? MAX_SUBSYSTEMS : GnumSubSystems;
	
	/* Get the names of all the sub systems */
	for (subSysNum = 0; subSysNum < GnumSubSystems; subSysNum++)
	{
		RwEngineGetSubSystemInfo(&GsubSysInfo[subSysNum], subSysNum);
	}
	
	/* Get the default selection */
	GcurSel = RwEngineGetCurrentSubSystem();
#ifdef IMPROVED_VIDEOMODE
	if(FrontEndMenuManager.m_nPrefsSubsystem < GnumSubSystems)
		GcurSel = FrontEndMenuManager.m_nPrefsSubsystem;
#endif
}

#ifdef IMPROVED_VIDEOMODE
static bool
FitsBetter(const RwVideoMode &vm, RwInt32 bestWidth, RwInt32 bestHeight, RwInt32 bestDepth)
{
	return vm.width >= bestWidth && vm.width <= FrontEndMenuManager.m_nPrefsWidth &&
	   vm.height >= bestHeight && vm.height <= FrontEndMenuManager.m_nPrefsHeight &&
	   vm.depth >= bestDepth && vm.depth <= FrontEndMenuManager.m_nPrefsDepth;
}
#endif
#ifdef IMPROVED_VIDEOMODE
static void
FindBestFullScreenMode(RwVideoMode &vm, RwInt32 &bestFsMode)
{
	RwInt32 bestWidth = -1;
	RwInt32 bestHeight = -1;
	RwInt32 bestDepth = -1;
	for(GcurSelVM = 0; GcurSelVM < RwEngineGetNumVideoModes(); GcurSelVM++){
		RwEngineGetVideoModeInfo(&vm, GcurSelVM);

		if (!(vm.flags & rwVIDEOMODEEXCLUSIVE)){
			bestWndMode = GcurSelVM;
		} else if(FitsBetter(vm, bestWidth, bestHeight, bestDepth)){
			// try the largest one that isn't larger than what we wanted
			bestWidth = vm.width;
			bestHeight = vm.height;
			bestDepth = vm.depth;
			bestFsMode = GcurSelVM;
		}
	}
}
#endif
#ifndef IMPROVED_VIDEOMODE
static bool
IsUnwantedVideoMode(const RwVideoMode &vm, int w, int h, int d)
{
	return defaultFullscreenRes && vm.width != w ||
	       vm.height != h ||
	       vm.depth != d ||
	       !(vm.flags & rwVIDEOMODEEXCLUSIVE);
}
#endif
#ifndef IMPROVED_VIDEOMODE
static void
FindDefaultVideoMode(RwVideoMode &vm, RwBool &modeFound)
{
#ifdef DEFAULT_NATIVE_RESOLUTION
	// get the native video mode
	HDC hDevice = GetDC(NULL);
	int w = GetDeviceCaps(hDevice, HORZRES);
	int h = GetDeviceCaps(hDevice, VERTRES);
	int d = GetDeviceCaps(hDevice, BITSPIXEL);
#else
	const int w = 640;
	const int h = 480;
	const int d = 16;
#endif
	while ( !modeFound && GcurSelVM < RwEngineGetNumVideoModes() )
	{
		RwEngineGetVideoModeInfo(&vm, GcurSelVM);
		if ( IsUnwantedVideoMode(vm, w, h, d) )
			++GcurSelVM;
		else
			modeFound = TRUE;
	}
}
#endif
#ifdef IMPROVED_VIDEOMODE
static void
StoreChosenVideoMode(const RwVideoMode &vm)
{
	if (FrontEndMenuManager.m_nPrefsWindowed)
		GcurSelVM = bestWndMode;

	// Now GcurSelVM is 0 but vm has sizes(and fullscreen flag) of the video mode we want, that's why we changed the rwVIDEOMODEEXCLUSIVE conditions below
	FrontEndMenuManager.m_nPrefsWidth = vm.width;
	FrontEndMenuManager.m_nPrefsHeight = vm.height;
	FrontEndMenuManager.m_nPrefsDepth = vm.depth;
}
#endif
#ifdef IMPROVED_VIDEOMODE
static bool
IsScreenSizeUnset(void)
{
	return FrontEndMenuManager.m_nPrefsWidth == 0 ||
	       FrontEndMenuManager.m_nPrefsHeight == 0 ||
	       FrontEndMenuManager.m_nPrefsDepth == 0;
}
#endif
#ifdef IMPROVED_VIDEOMODE
static void
UseScreenOfDesktopIfUnset(void)
{
	if(IsScreenSizeUnset()){
		// Defaults if nothing specified
		const GLFWvidmode *mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
		FrontEndMenuManager.m_nPrefsWidth = mode->width;
		FrontEndMenuManager.m_nPrefsHeight = mode->height;
		FrontEndMenuManager.m_nPrefsDepth = 32;
		FrontEndMenuManager.m_nPrefsWindowed = 0;
	}
}
#endif
#ifdef IMPROVED_VIDEOMODE
static void
UseBestFullScreenMode(RwInt32 bestFsMode)
{
	GcurSelVM = bestFsMode;

	FrontEndMenuManager.m_nDisplayVideoMode = GcurSelVM;
	FrontEndMenuManager.m_nPrefsVideoMode = FrontEndMenuManager.m_nDisplayVideoMode;

	FrontEndMenuManager.m_nSelectedScreenMode = FrontEndMenuManager.m_nPrefsWindowed;
}
#endif
#ifdef IMPROVED_VIDEOMODE
static RwBool
ChooseWantedVideoMode(RwVideoMode &vm)
{
	UseScreenOfDesktopIfUnset();

	// Find the videomode that best fits what we got from the settings file
	RwInt32 bestFsMode = -1;
	FindBestFullScreenMode(vm, bestFsMode);

	if(bestFsMode < 0){
		printf("WARNING: Cannot find desired video mode, selecting device cancelled\n");
		return FALSE;
	}
	UseBestFullScreenMode(bestFsMode);
	return TRUE;
}
#endif

#ifndef IMPROVED_VIDEOMODE
static RwBool
ChooseDisplayedOrDefaultMode(RwVideoMode &vm, RwBool &modeFound)
{
	if ( IsDisplayModeChosen() )
	{
		FrontEndMenuManager.m_nPrefsVideoMode = FrontEndMenuManager.m_nDisplayVideoMode;
		GcurSelVM = FrontEndMenuManager.m_nDisplayVideoMode;
	}
	else
	{
		FindDefaultVideoMode(vm, modeFound);
			
		if ( !modeFound )
		{
#ifdef DEFAULT_NATIVE_RESOLUTION
			GcurSelVM = 1;
#else
			printf("WARNING: Cannot find 640x480 video mode, selecting device cancelled\n");
			return FALSE;
#endif
		}
	}
	return TRUE;
}
#endif

static RwBool
ChooseVideoMode(RwVideoMode &vm, RwBool &modeFound)
{
#ifndef IMPROVED_VIDEOMODE
	if ( !useDefault && !ChooseDisplayedOrDefaultMode(vm, modeFound) )
		return FALSE;
#else
	if ( !useDefault && !ChooseWantedVideoMode(vm) )
		return FALSE;
#endif
	return TRUE;
}

RwBool
psSelectDevice()
{
	RwVideoMode			vm;
	RwInt32				AutoRenderer = 0;
	

	RwBool modeFound = FALSE;
	
	if ( !useDefault )
	{
		GnumSubSystems = RwEngineGetNumSubSystems();
		if ( !GnumSubSystems )
		{
			 return FALSE;
		}
		
		ChooseSubSystem();
	}
	
	/* Set the driver to use the correct sub system */
	if (!RwEngineSetSubSystem(GcurSel))
	{
		return FALSE;
	}

#ifdef IMPROVED_VIDEOMODE
	FrontEndMenuManager.m_nPrefsSubsystem = GcurSel;
#endif

	if ( !ChooseVideoMode(vm, modeFound) )
		return FALSE;

	RwEngineGetVideoModeInfo(&vm, GcurSelVM);

#ifdef IMPROVED_VIDEOMODE
	StoreChosenVideoMode(vm);
#endif

#ifndef PS2_MENU
	FrontEndMenuManager.m_nCurrOption = 0;
#endif
	
	/* Set up the video mode and set the apps window
	* dimensions to match */
	if (!RwEngineSetVideoMode(GcurSelVM))
	{
		return FALSE;
	}
	/*
	TODO
	if (vm.flags & rwVIDEOMODEEXCLUSIVE)
	{
		debug("%dx%dx%d", vm.width, vm.height, vm.depth);
		
		UINT refresh = GetBestRefreshRate(vm.width, vm.height, vm.depth);
		
		if ( refresh != (UINT)-1 )
		{
			debug("refresh %d", refresh);
			RwD3D8EngineSetRefreshRate((RwUInt32)refresh);
		}
	}
	*/
	SetScreenSize(vm);

#ifdef MULTISAMPLING
	RwD3D8EngineSetMultiSamplingLevels(1 << FrontEndMenuManager.m_nPrefsMSAALevel);
#endif
	return TRUE;
}

#endif
