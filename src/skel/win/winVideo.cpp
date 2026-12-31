#if defined RW_D3D9 || defined RWLIBS || defined __MWERKS__

#define _WIN32_WINDOWS 0x0500
#define WINVER 0x0500

#include <winerror.h>
#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>

#include <windowsx.h>
#include <basetsd.h>

#include <regstr.h>
#include <shlobj.h>

#include <dbt.h>

#ifdef __MWERKS__
#define MAPVK_VK_TO_CHAR (2) // this is missing from codewarrior win32 headers - but it gets used ... how?
#endif

#include <ddraw.h>
#include <DShow.h>

#define WM_GRAPHNOTIFY	WM_USER+13

#define WITHD3D
#define WITHDINPUT
#include "common.h"
#include "harness.h"
#if (defined(_MSC_VER))
#include <tchar.h>
#endif /* (defined(_MSC_VER)) */
#include <stdio.h>
#include "rwcore.h"
#include "resource.h"
#include "skeleton.h"
#include "platform.h"
#include "crossplatform.h"
#include "winShared.h"

#define MAX_SUBSYSTEMS		(16)

static RwSubSystemInfo GsubSysInfo[MAX_SUBSYSTEMS];
static RwInt32		GnumSubSystems = 0;
static RwBool useDefault;

#define PSGLOBAL(var) (((psGlobalType *)(RsGlobal.ps))->var)

#undef MAKEPOINTS
#define MAKEPOINTS(l)		(*((POINTS /*FAR*/ *)&(l)))

#define SAFE_RELEASE(x) { if (x) x->Release(); x = NULL; }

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
#include "AnimViewer.h"
#include "MemoryMgr.h"

#ifdef PS2_MENU
#include "MemoryCard.h"
#include "Font.h"
#endif

extern DWORD _dwMemTotalVideo;

// What is that for anyway?
#ifndef IMPROVED_VIDEOMODE
#else
static RwInt32 bestWndMode = -1;
#endif

/*
 *****************************************************************************
 */
static RwChar **_VMList;

RwInt32 _psGetNumVideModes()
{
	return RwEngineGetNumVideoModes();
}

/*
 *****************************************************************************
 */
RwBool _psFreeVideoModeList()
{
	RwInt32 numModes;
	RwInt32 i;
	
	numModes = _psGetNumVideModes();
	
	if ( _VMList == nil )
		return TRUE;
	
	for ( i = 0; i < numModes; i++ )
	{
		RwFree(_VMList[i]);
	}
	
	RwFree(_VMList);
	
	_VMList = nil;
	
	return TRUE;
}

/*
 *****************************************************************************
 */							
static bool
IsVideoModeLargeEnough(const RwVideoMode &vm)
{
	return vm.width >= 640
		&& vm.height >= 480;
}

static bool
HasMemoryForVideoMode(const RwVideoMode &vm)
{
	return !(vm.flags & rwVIDEOMODEEXCLUSIVE)
		|| (_dwMemTotalVideo - vm.depth * vm.height * vm.width / 8) > (12 * 1024 * 1024);
}

static bool
IsSmallestVideoMode(const RwVideoMode &vm)
{
	return vm.width == 640
		&& vm.height == 480;
}

static bool
IsOfferedVideoMode(const RwVideoMode &vm)
{
	return IsVideoModeLargeEnough(vm)
		&& IsSmallestVideoMode(vm)
		|| HasMemoryForVideoMode(vm)/*12 MB*/;
}

RwChar **_psGetVideoModeList()
{
	RwInt32 numModes;
	RwInt32 i;
	
	if ( _VMList != nil )
	{
		return _VMList;
	}
	
	numModes = RwEngineGetNumVideoModes();
	
	_VMList = (RwChar **)RwCalloc(numModes, sizeof(RwChar*));
	
	for ( i = 0; i < numModes; i++	)
	{
		RwVideoMode			vm;
		
		RwEngineGetVideoModeInfo(&vm, i);
		
		if ( vm.flags & rwVIDEOMODEEXCLUSIVE )
		{
			if ( IsOfferedVideoMode(vm) )
			{
				_VMList[i] = (RwChar*)RwCalloc(100, sizeof(RwChar));
				rwsprintf(_VMList[i],"%lu X %lu X %lu", vm.width, vm.height, vm.depth);
			}
			else
				_VMList[i] = nil;
		}
		else
			_VMList[i] = nil;
	}
	
	return _VMList;
}

/*
 *****************************************************************************
 */
void _psSelectScreenVM(RwInt32 videoMode)
{
#ifdef REPLAY_HARNESS
	if ( CHarness::IsActive() )
		return; // the menu may change the preference, but the harness window stays as it is
#endif
	RwTexDictionarySetCurrent( nil );
	
	FrontEndMenuManager.UnloadTextures();
	
	if ( !_psSetVideoMode(RwEngineGetCurrentSubSystem(), videoMode) )
	{
		RsGlobal.quit = TRUE;
		
		ShowWindow(PSGLOBAL(window), SW_HIDE);

		MessageBoxW(nil,
			(LPCWSTR)TheText.Get("WIN_RSZ"), // Failed to select new screen resolution
			(LPCWSTR)TheText.Get("WIN_TTL"), // Grand Theft Auto III
			MB_OK);		
	}
	else
		FrontEndMenuManager.LoadAllTextures();
}

static bool
IsSameMode(const D3DFORMAT &format, const UINT &height, const D3DDISPLAYMODE &mode, const UINT &width)
{
	return mode.Width == width && mode.Height == height && mode.Format == format;
}

static D3DFORMAT
FindFormatOfDepth(const UINT &depth)
{
	D3DFORMAT format;

	if ( depth == 32 )
		format = D3DFMT_X8R8G8B8;
	else if ( depth == 24 )
		format = D3DFMT_R8G8B8;
	else
		format = D3DFMT_R5G6B5;
	return format;
}

UINT GetBestRefreshRate(UINT width, UINT height, UINT depth)
{
#ifdef USE_D3D9
	LPDIRECT3D9 d3d = Direct3DCreate9(D3D_SDK_VERSION);
#else
	LPDIRECT3D8 d3d = Direct3DCreate8(D3D_SDK_VERSION);
#endif
	ASSERT(d3d != nil);
	
	UINT refreshRate = INT_MAX;
	D3DFORMAT format = FindFormatOfDepth(depth);
	
#ifdef USE_D3D9
	UINT modeCount = d3d->GetAdapterModeCount(GcurSel, format);
#else
	UINT modeCount = d3d->GetAdapterModeCount(GcurSel);
#endif

	for ( UINT i = 0; i < modeCount; i++ )
	{
		D3DDISPLAYMODE mode;
		
#ifdef USE_D3D9
		d3d->EnumAdapterModes(GcurSel, format, i, &mode);
#else
		d3d->EnumAdapterModes(GcurSel, i, &mode);
#endif	
		if (IsSameMode(format, height, mode, width))
		{
			if ( mode.RefreshRate == 0 ) {
				// From VC
#ifdef FIX_BUGS
				d3d->Release();
#endif
				return 0;
			}

			if ( mode.RefreshRate < refreshRate && mode.RefreshRate >= 60 )
				refreshRate = mode.RefreshRate;
		}
	}
	
	// From VC
#ifdef FIX_BUGS
	d3d->Release();
#endif
	
	if ( refreshRate == -1 )
		return -1;

	return refreshRate;
}

/*
 *****************************************************************************
 */
static void
FindSubSystems(void)
{
	RwInt32 subSysNum;
	GnumSubSystems = (GnumSubSystems > MAX_SUBSYSTEMS) ? MAX_SUBSYSTEMS : GnumSubSystems;
	
	/* Get the names of all the sub systems */
	for (subSysNum = 0; subSysNum < GnumSubSystems; subSysNum++)
	{
		RwEngineGetSubSystemInfo(&GsubSysInfo[subSysNum], subSysNum);
	}
	
	/* Get the default selection */
	GcurSel = RwEngineGetCurrentSubSystem();
}

static RwBool
ChooseSubSystem()
{
	if ( !useDefault )
	{
		GnumSubSystems = RwEngineGetNumSubSystems();
		if ( !GnumSubSystems )
		{
			 return FALSE;
		}
		
		/* Just to be sure ... */
		FindSubSystems();
#ifdef IMPROVED_VIDEOMODE
		if(FrontEndMenuManager.m_nPrefsSubsystem < GnumSubSystems)
			GcurSel = FrontEndMenuManager.m_nPrefsSubsystem;
#endif
	}
	
	/* Set the driver to use the correct sub system */
	if (!RwEngineSetSubSystem(GcurSel))
	{
		return FALSE;
	}

	return TRUE;
}

#ifdef IMPROVED_VIDEOMODE
static bool
IsVideoModeMissing(void)
{
	return FrontEndMenuManager.m_nPrefsWidth == 0 ||
		FrontEndMenuManager.m_nPrefsHeight == 0 ||
		FrontEndMenuManager.m_nPrefsDepth == 0;
}

static void
UseDesktopSizeByDefault(void)
{
	if(IsVideoModeMissing()){
		// Defaults if nothing specified
		FrontEndMenuManager.m_nPrefsWidth = GetSystemMetrics(SM_CXSCREEN);
		FrontEndMenuManager.m_nPrefsHeight = GetSystemMetrics(SM_CYSCREEN);
		FrontEndMenuManager.m_nPrefsDepth = 32;
		FrontEndMenuManager.m_nPrefsWindowed = 0;
	}
}
#endif

#ifdef IMPROVED_VIDEOMODE
static bool
IsBetterFit(RwInt32 value, RwInt32 best, RwInt32 wanted)
{
	return value >= best && value <= wanted;
}

static bool
IsBetterMode(const RwVideoMode &vm, RwInt32 bestWidth, RwInt32 bestHeight, RwInt32 bestDepth)
{
	return IsBetterFit(vm.width, bestWidth, FrontEndMenuManager.m_nPrefsWidth) &&
		IsBetterFit(vm.height, bestHeight, FrontEndMenuManager.m_nPrefsHeight) &&
		IsBetterFit(vm.depth, bestDepth, FrontEndMenuManager.m_nPrefsDepth);
}

static RwInt32
FindBestFullscreenMode(RwVideoMode &vm)
{
	RwInt32 bestFsMode = -1;
	RwInt32 bestWidth = -1;
	RwInt32 bestHeight = -1;
	RwInt32 bestDepth = -1;
	for (GcurSelVM = 0; GcurSelVM < RwEngineGetNumVideoModes(); GcurSelVM++) {
		RwEngineGetVideoModeInfo(&vm, GcurSelVM);

		if (!(vm.flags & rwVIDEOMODEEXCLUSIVE)) {
			bestWndMode = GcurSelVM;
		// try the largest one that isn't larger than what we wanted
		} else if (IsBetterMode(vm, bestWidth, bestHeight, bestDepth)){
			bestWidth = vm.width;
			bestHeight = vm.height;
			bestDepth = vm.depth;
			bestFsMode = GcurSelVM;
		}
	}
	return bestFsMode;
}
#endif

static void
ChooseRefreshRate(const RwVideoMode &vm)
{
	debug("%dx%dx%d", vm.width, vm.height, vm.depth);
	
	UINT refresh = GetBestRefreshRate(vm.width, vm.height, vm.depth);
	
	if ( refresh != (UINT)-1 )
	{
		debug("refresh %d", refresh);
		RwD3D8EngineSetRefreshRate((RwUInt32)refresh);
	}
}

#ifdef IMPROVED_VIDEOMODE
static RwBool
ChooseVideoModeOfSettings(RwVideoMode &vm)
{
	UseDesktopSizeByDefault();

	// Find the videomode that best fits what we got from the settings file
	RwInt32 bestFsMode = FindBestFullscreenMode(vm);

	if(bestFsMode < 0){
		MessageBox(nil, "Cannot find desired video mode", "GTA3", MB_OK);
		return FALSE;
	}
	GcurSelVM = bestFsMode;

	FrontEndMenuManager.m_nDisplayVideoMode = GcurSelVM;
	FrontEndMenuManager.m_nPrefsVideoMode = FrontEndMenuManager.m_nDisplayVideoMode;

	FrontEndMenuManager.m_nSelectedScreenMode = FrontEndMenuManager.m_nPrefsWindowed;
	return TRUE;
}
#endif

#ifdef IMPROVED_VIDEOMODE
static void
GetRectOfWindow(RECT &rect)
{
	rect.left = rect.top = 0;
	rect.right = FrontEndMenuManager.m_nPrefsWidth;
	rect.bottom = FrontEndMenuManager.m_nPrefsHeight;
	AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
}
#endif

#ifdef IMPROVED_VIDEOMODE
static void
TakeSizeOfWindow(RECT &rect)
{
	GetClientRect(PSGLOBAL(window), &rect);
	RsGlobal.maximumWidth = rect.right;
	RsGlobal.maximumHeight = rect.bottom;
	RsGlobal.width = rect.right;
	RsGlobal.height = rect.bottom;
}
#endif

static void
TakeSizeOfScreen(const RwVideoMode &vm)
{
	RsGlobal.maximumWidth = vm.width;
	RsGlobal.maximumHeight = vm.height;
	RsGlobal.width = vm.width;
	RsGlobal.height = vm.height;
}

#ifdef IMPROVED_VIDEOMODE
static void
KeepChosenVideoMode(const RwVideoMode &vm)
{
	if (FrontEndMenuManager.m_nPrefsWindowed)
		GcurSelVM = bestWndMode;

	// Now GcurSelVM is 0 but vm has sizes(and fullscreen flag) of the video mode we want, that's why we changed the rwVIDEOMODEEXCLUSIVE conditions below
	FrontEndMenuManager.m_nPrefsWidth = vm.width;
	FrontEndMenuManager.m_nPrefsHeight = vm.height;
	FrontEndMenuManager.m_nPrefsDepth = vm.depth;
}
#endif

#ifndef IMPROVED_VIDEOMODE
static bool
IsNotDefaultVideoMode(const RwVideoMode &vm, int w, int h, int d)
{
	return defaultFullscreenRes && vm.width != w
		|| vm.height != h
		|| vm.depth != d
		|| !(vm.flags & rwVIDEOMODEEXCLUSIVE);
}

static void
LookForDefaultMode(RwVideoMode &vm, RwBool &modeFound)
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
		if ( IsNotDefaultVideoMode(vm, w, h, d) )
			++GcurSelVM;
		else
			modeFound = TRUE;
	}
}
#endif

#ifndef IMPROVED_VIDEOMODE
static RwBool
ChooseVideoModeOfMenu(RwVideoMode &vm, RwBool &modeFound)
{
	if ( _psGetVideoModeList()[FrontEndMenuManager.m_nDisplayVideoMode] && FrontEndMenuManager.m_nDisplayVideoMode )
	{
		FrontEndMenuManager.m_nPrefsVideoMode = FrontEndMenuManager.m_nDisplayVideoMode;
		GcurSelVM = FrontEndMenuManager.m_nDisplayVideoMode;
	}
	else
	{
		LookForDefaultMode(vm, modeFound);
		
		if ( !modeFound )
		{
#ifdef DEFAULT_NATIVE_RESOLUTION
			GcurSelVM = 1;
#else
			MessageBox(nil, "Cannot find 640x480 video mode", "GTA3", MB_OK);
			return FALSE;
#endif
		}
	}
	return TRUE;
}
#endif

static RwBool
StartChosenMode(const RwVideoMode &vm)
{
	/* Set up the video mode and set the apps window
	* dimensions to match */
	if (!RwEngineSetVideoMode(GcurSelVM))
	{
		return FALSE;
	}

#ifdef IMPROVED_VIDEOMODE
	if (!FrontEndMenuManager.m_nPrefsWindowed)
#else
	if (vm.flags & rwVIDEOMODEEXCLUSIVE)
#endif
	{
		ChooseRefreshRate(vm);
	}
	return TRUE;
}

static RwBool
ChooseModeAtStart(RwVideoMode &vm)
{
	RwBool modeFound = FALSE;

#ifndef IMPROVED_VIDEOMODE
	if ( useDefault )
		return TRUE;

	if ( !ChooseVideoModeOfMenu(vm, modeFound) )
		return FALSE;
#else
	if ( useDefault )
		return TRUE;

	if ( !ChooseVideoModeOfSettings(vm) )
		return FALSE;
#endif
	return TRUE;
}

RwBool
psSelectDevice()
{
	RwVideoMode			vm;
	RwInt32				AutoRenderer = 0;
	

	if ( !ChooseSubSystem() )
		return FALSE;

#ifdef IMPROVED_VIDEOMODE
	FrontEndMenuManager.m_nPrefsSubsystem = GcurSel;
#endif

	if ( !ChooseModeAtStart(vm) )
		return FALSE;

	RwEngineGetVideoModeInfo(&vm, GcurSelVM);

#ifdef IMPROVED_VIDEOMODE
	KeepChosenVideoMode(vm);
#endif

#ifndef PS2_MENU
	FrontEndMenuManager.m_nCurrOption = 0;
#endif
	
	if ( !StartChosenMode(vm) )
		return FALSE;
	
#ifdef IMPROVED_VIDEOMODE
	if (!FrontEndMenuManager.m_nPrefsWindowed)
#else
	if (vm.flags & rwVIDEOMODEEXCLUSIVE)
#endif
	{
		TakeSizeOfScreen(vm);
		
		PSGLOBAL(fullScreen) = TRUE;

#ifdef IMPROVED_VIDEOMODE
		SetWindowLong(PSGLOBAL(window), GWL_STYLE, WS_POPUP);
		SetWindowPos(PSGLOBAL(window), nil, 0, 0, 0, 0,
					SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|
					SWP_FRAMECHANGED);
	}else{
		RECT rect;
		GetRectOfWindow(rect);

		// center it
		int spaceX = GetSystemMetrics(SM_CXSCREEN) - (rect.right-rect.left);
		int spaceY = GetSystemMetrics(SM_CYSCREEN) - (rect.bottom-rect.top);

		SetWindowLong(PSGLOBAL(window), GWL_STYLE, WS_VISIBLE | WS_OVERLAPPEDWINDOW);
		UINT swpFlags = 0;
#ifdef REPLAY_HARNESS
		if ( CHarness::IsActive() )
			swpFlags = SWP_NOACTIVATE; // do not take focus
#endif
		SetWindowPos(PSGLOBAL(window), HWND_NOTOPMOST, spaceX/2, spaceY/2,
			(rect.right - rect.left),
			(rect.bottom - rect.top), swpFlags);

		// Have to get actual size because the window perhaps didn't fit
		TakeSizeOfWindow(rect);
		
		PSGLOBAL(fullScreen) = FALSE;
#endif
	}
#ifdef MULTISAMPLING
	RwD3D8EngineSetMultiSamplingLevels(1 << FrontEndMenuManager.m_nPrefsMSAALevel);
#endif
	return TRUE;
}

/*
 *****************************************************************************
 */
RwBool _psSetVideoMode(RwInt32 subSystem, RwInt32 videoMode)
{
	RwInitialised = FALSE;
	
	RsEventHandler(rsRWTERMINATE, nil);
	
	GcurSel = subSystem;
	GcurSelVM = videoMode;
	
	useDefault = TRUE;
	
	if ( RsEventHandler(rsRWINITIALIZE, PSGLOBAL(window)) == rsEVENTERROR )
		return FALSE;
	
	RwInitialised = TRUE;
	useDefault = FALSE;
	
	RwRect r;
	
	r.x = 0;
	r.y = 0;
	r.w = RsGlobal.maximumWidth;
	r.h = RsGlobal.maximumHeight;

	RsEventHandler(rsCAMERASIZE, &r);
	
	return TRUE;
}

#endif
