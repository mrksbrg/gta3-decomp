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


#ifdef _WIN32
#pragma comment( lib, "Winmm.lib" ) // Needed for time
#else
#endif       
/*
 *****************************************************************************
 */
static void
EndArgument(RwChar *str, RwInt32 i)
{
	if( str[i-1] == '"' )
	{
		str[i-1] = '\0';
	}
	else
	{
		str[i] = '\0';
	}
}

static bool
IsEndOfArgument(const RwChar *cmdLine, RwInt32 i, RwInt32 len, RwBool inString)
{
	return (cmdLine[i] <= ' ' && !inString) || i == len;
}

static void
FollowQuotes(RwChar c, RwBool &inString)
{
	if( c == '"' )
	{
		inString = !inString;
	}
}

static void
CountArguments(const RwChar *cmdLine, RwInt32 len, RwInt32 &numArgs)
{
	RwBool inArg, inString;
	RwInt32 i;

	inString = FALSE;
	inArg = FALSE;

	for(i=0; i<=len; i++)
	{
		FollowQuotes(cmdLine[i], inString);

		if( IsEndOfArgument(cmdLine, i, len, inString) )
		{
			if( inArg ) 
			{
				inArg = FALSE;
				
				numArgs++;
			}
		} 
		else if( !inArg )
		{
			inArg = TRUE;
		}
	}
}

static void
StoreArguments(const RwChar *cmdLine, RwInt32 len, RwChar *str, RwChar **aptr)
{
	RwBool inArg, inString;
	RwInt32 i;

	inArg = FALSE;
	inString = FALSE;

	for(i=0; i<=len; i++)
	{
		FollowQuotes(cmdLine[i], inString);

		if( IsEndOfArgument(cmdLine, i, len, inString) )
		{
			if( inArg ) 
			{
				EndArgument(str, i);
				
				inArg = FALSE;
			}
		} 
		else if( !inArg && cmdLine[i] != '"' )
		{
			inArg = TRUE; 
			
			*aptr++ = &str[i];
		}
	}
}

RwChar **
CommandLineToArgv(RwChar *cmdLine, RwInt32 *argCount)
{
	RwInt32 numArgs = 0;
	RwInt32 len;
	RwChar *res, *str, **aptr;

	len = strlen(cmdLine);

	/* 
	 * Count the number of arguments...
	 */
	CountArguments(cmdLine, len, numArgs);

	/* 
	 * Allocate memory for result...
	 */
	res = (RwChar *)malloc(sizeof(RwChar *) * numArgs + len + 1);
	str = res + sizeof(RwChar *) * numArgs;
	aptr = (RwChar **)res;

	strcpy(str, cmdLine);

	/*
	 * Walk through cmdLine again this time setting pointer to each arg...
	 */
	StoreArguments(cmdLine, len, str, aptr);

	*argCount = numArgs;

	return (RwChar **)res;
}

#endif
