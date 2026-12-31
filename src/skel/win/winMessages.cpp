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

extern void WaitForState(FILTER_STATE State);
extern void HandleGraphEvent(void);
extern IMediaControl *pMC;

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

extern RwUInt32 gGameState;

/*
 *****************************************************************************
 */

static bool
CanDrawInWindow(const RwRect &r)
{
	return RwInitialised && r.h > 0 && r.w > 0;
}

static void
WaitForAudioCD(void)
{
	OutputDebugString("About to check CD drive...");
	
	while ( true )
	{
		FrontEndMenuManager.WaitForUserCD();
		
		if ( !FrontEndMenuManager.m_bQuitGameNoCD )
		{
			if ( DMAudio.CheckForAnAudioFileOnCD() )
			{
				OutputDebugString("GTA3 Audio CD has been inserted");
				break;
			}
		}
		else
		{
			OutputDebugString("Exiting game as Audio CD was not inserted");
			break;
		}
	}
}

static bool
IsAudioDrive(const PDEV_BROADCAST_VOLUME &pVol)
{
	char c = DMAudio.GetCDAudioDriveLetter();

	return c >= 'A' && pVol->dbcv_unitmask & (1 << (c - 'A'));
}

static void
OnAudioDriveRemoved(const PDEV_BROADCAST_HDR &pDev)
{
	if ( DMAudio.IsAudioInitialised() )
	{
		PDEV_BROADCAST_VOLUME pVol = (PDEV_BROADCAST_VOLUME)pDev;
		if ( pVol->dbcv_flags & DBTF_MEDIA )
		{
			if ( IsAudioDrive(pVol) )
			{
				WaitForAudioCD();
			}
		}
	}
}

static void
ResumeMovie(const LONG &state, const HWND &window)
{
	CenterVideo();
	
	if ( state != State_Running && pMC != nil )
	{
		HRESULT hr = pMC->Run();

		if ( hr == S_FALSE )
			OutputDebugString("Failed to run the MPEG");
		else
		{
			WaitForState(State_Running);
			SetFocus(PSGLOBAL(window));
		}
	}
}

static void
PauseMovie(const LONG &state)
{
	if ( state == State_Running && pMC != nil )
	{
		HRESULT hr = pMC->Pause();

		if (hr == S_FALSE)
			OutputDebugString("Failed to pause the MPEG");
		else
			WaitForState(State_Paused);
	}
}

static void
PauseOrResumeMovie(const WPARAM &wParam, const HWND &window)
{
	LONG state;
	pMC->GetState(10, &state);
	
	if ( !(BOOL)wParam ) // losing activation
	{
		PauseMovie(state);
	}
	else
	{
		ResumeMovie(state, window);
	}
}

static void
TellMaximisedWindow(const HWND &window)
{
	WINDOWPLACEMENT		wp;

	GetWindowPlacement(window, &wp);
	if (wp.showCmd == SW_SHOWMAXIMIZED)
	{
		SendMessage(window, WM_WINDOWPOSCHANGED, 0, 0);
	}
}

static void
ResizeCamera(const LPARAM &lParam, BOOL &noMemory, const HWND &window)
{
	RwRect r;

	r.x = 0;
	r.y = 0;
	r.w = LOWORD(lParam);
	r.h = HIWORD(lParam);

	if (CanDrawInWindow(r))
	{
		RsEventHandler(rsCAMERASIZE, &r);

		if (r.w != LOWORD(lParam) && r.h != HIWORD(lParam))
		{
			/* failed to create window of required size */
			noMemory = TRUE;

			/* stop re-sizing */
			ReleaseCapture();

			/* handle maximised window */
			TellMaximisedWindow(window);
		}
		else
		{
			noMemory = FALSE;
		}

	}
}

static void
RedrawPlayingGame(void)
{
	if (RwInitialised && gGameState == GS_PLAYING_GAME)
	{
		RsEventHandler(rsIDLE, (void *)TRUE);
	}
}

static void
PressKey(const LPARAM &lParam, const WPARAM &wParam)
{
	RsKeyCodes ks;
	
	if ( _InputTranslateKey(&ks, lParam, wParam) )
		RsKeyboardEventHandler(rsKEYDOWN, &ks);

	if ( wParam == VK_SHIFT )
		_InputTranslateShiftKeyUpDown(&ks);
}

static void
ReleaseKey(const LPARAM &lParam, const WPARAM &wParam)
{
	RsKeyCodes ks;

	if ( _InputTranslateKey(&ks, lParam, wParam) )
		RsKeyboardEventHandler(rsKEYUP, &ks);

	if ( wParam == VK_SHIFT )
		_InputTranslateShiftKeyUpDown(&ks);
}

static void
SetNewWindowSize(HWND window, LPARAM lParam)
{
	RECT			   *newPos = (LPRECT) lParam;
	RECT				rect;

	/* redraw window */

	RedrawPlayingGame();

	/* Manually resize window */
	rect.left = rect.top = 0;
	rect.bottom = newPos->bottom - newPos->top;
	rect.right = newPos->right - newPos->left;

	SetWindowPos(window, HWND_TOP, rect.left, rect.top,
				 (rect.right - rect.left),
				 (rect.bottom - rect.top), SWP_NOMOVE);
}

static void
HandleActivation(WPARAM wParam, HWND window)
{
	switch ( gGameState )
	{
		case GS_LOGO_MPEG:
		case GS_INTRO_MPEG:
		{
			ASSERT(pMC != nil);
			
			PauseOrResumeMovie(wParam, window);
			
			break;
		}
		
		case GS_START_UP:
		{
			if ( !(BOOL)wParam && PSGLOBAL(fullScreen) ) // losing activation
				startupDeactivate = TRUE;
			
			break;
		}
	}
}

static void
HandleRemovedDevice(LPARAM lParam)
{
	PDEV_BROADCAST_HDR pDev = (PDEV_BROADCAST_HDR)lParam;
	
	if (pDev->dbch_devicetype != DBT_DEVTYP_VOLUME)
		return;

	OnAudioDriveRemoved(pDev);
}

static LRESULT CALLBACK
HandleKeyMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch( message )
	{
		case WM_KEYDOWN:
		{
			PressKey(lParam, wParam);
#ifdef FIX_BUGS
			break;
#else
			return 0L;
#endif
		}

		case WM_KEYUP:
		{
			ReleaseKey(lParam, wParam);

#ifdef FIX_BUGS
			break;
#else
			return 0L;
#endif
		}

		case WM_SYSKEYDOWN:
		{
			PressKey(lParam, wParam);

#ifdef FIX_BUGS
			break;
#else
			return 0L;
#endif
		}

		case WM_SYSKEYUP:
		{
			ReleaseKey(lParam, wParam);

#ifdef FIX_BUGS
			break;
#else
			return 0L;
#endif
		}

	}
	return DefWindowProc(window, message, wParam, lParam);
}

static LRESULT CALLBACK
HandleMouseButtonMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch( message )
	{
		case WM_LBUTTONDOWN:
		case WM_RBUTTONDOWN:
		case WM_MBUTTONDOWN:
		{
			SetCapture(window);

			return 0L;
		}

		case WM_LBUTTONUP:
		case WM_RBUTTONUP:
		case WM_MBUTTONUP:
		{
			ReleaseCapture();

			return 0L;
		}

		default:
			return HandleKeyMessage(window, message, wParam, lParam);
	}
	return DefWindowProc(window, message, wParam, lParam);
}

static void
CloseGameWindow(void)
{
	ClipCursor(nil);
	
	_InputShutdown();

	PostQuitMessage(0);
}

static LRESULT CALLBACK
HandleWindowMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch( message )
	{
		case WM_SIZING:
		{
			/* 
			 * Handle event to ensure window contents are displayed during re-size
			 * as this can be disabled by the user, then if there is not enough 
			 * memory things don't work.
			 */
			SetNewWindowSize(window, lParam);

			return 0L;
		}

		case WM_CLOSE:
		case WM_DESTROY:
		{
			/*
			 * Quit message handling.
			 */
			CloseGameWindow();

			return 0L;
		}

		case WM_DEVICECHANGE:
		{
			if( wParam == DBT_DEVICEREMOVECOMPLETE )
			{
				HandleRemovedDevice(lParam);
			}
			
			break;
		}

		default:
			return HandleMouseButtonMessage(window, message, wParam, lParam);
	}
	return DefWindowProc(window, message, wParam, lParam);
}

static LRESULT CALLBACK
HandleMovieMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch( message )
	{
		case WM_MOUSEWHEEL:
		case WM_TIMER:
		{
			return 0L;
		}

		case WM_GRAPHNOTIFY:
		{
			if (gGameState == GS_INTRO_MPEG || gGameState == GS_LOGO_MPEG)
				HandleGraphEvent();

			break;
		}

		default:
			return HandleWindowMessage(window, message, wParam, lParam);
	}
	return DefWindowProc(window, message, wParam, lParam);
}

static LRESULT CALLBACK
HandleSizeMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	static BOOL noMemory = FALSE;

	switch( message )
	{
		case WM_SIZE:
		{
			ResizeCamera(lParam, noMemory, window);

			return 0L;
		}

		default:
			return HandleMovieMessage(window, message, wParam, lParam);
	}

	return DefWindowProc(window, message, wParam, lParam);
}

LRESULT CALLBACK
MainWndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	POINTS points;

	
	switch( message )
	{
		case WM_SETCURSOR:
		{
#ifdef REPLAY_HARNESS
			if ( CHarness::IsActive() )
				break; // keep the normal cursor over the harness window
#endif
			ShowCursor(FALSE);
			
			SetCursor(nil);
			
			break; // is this correct ?
		}
		
		case WM_MOUSEMOVE:
		{
			points = MAKEPOINTS(lParam);

#ifdef REPLAY_HARNESS
			if ( CHarness::IsActive() )
				return 0L; // a real mouse over the window must not steer the menu
#endif
			FrontEndMenuManager.m_nMouseTempPosX = points.x;
			FrontEndMenuManager.m_nMouseTempPosY = points.y;

			return 0L;
		}

		case WM_ACTIVATEAPP:
		{
#ifdef REPLAY_HARNESS
			if ( CHarness::IsActive() )
				return 0L; // focus changes are the user's, not the run's: no pad clearing
#endif
			HandleActivation(wParam, window);
			
			CPad::GetPad(0)->Clear(false);
			CPad::GetPad(1)->Clear(false);
			
			return 0L;
		}
		
		default:
			return HandleSizeMessage(window, message, wParam, lParam);
	}

	/*
	 * Let Windows handle all other messages.
	 */
	return DefWindowProc(window, message, wParam, lParam);
}

#endif
