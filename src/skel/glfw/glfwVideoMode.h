#pragma once

#if defined RW_GL3 && !defined LIBRW_SDL2

extern RwInt32 GcurSel, GcurSelVM;
extern RwBool useDefault;
extern RwBool defaultFullscreenRes;
#ifndef IMPROVED_VIDEOMODE
bool IsDisplayModeChosen(void);
#endif

#endif
