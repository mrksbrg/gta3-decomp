#pragma once

#if defined RW_GL3 && !defined LIBRW_SDL2

void LoadSettingsFiles(void);
#ifdef PS2_MENU
void CheckMemoryCardAtStartUp(void);
#endif
#ifndef MASTER
void StartModelViewer(void);
#endif
#ifndef PS2_MENU
void RequestFrontend(void);
#endif
#ifndef PS2_MENU
void ProcessFrontend(void);
#endif
void ProcessPlayingGame(void);
void ProcessGameState(void);
#ifndef PS2_MENU
void RestartOrShutDownGame(void);
#endif

#endif
