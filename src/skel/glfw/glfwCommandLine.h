#pragma once

#if defined RW_GL3 && !defined LIBRW_SDL2

RwChar ** CommandLineToArgv(RwChar *cmdLine, RwInt32 *argCount);

#endif
