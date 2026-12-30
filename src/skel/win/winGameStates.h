#pragma once

#if defined RW_D3D9 || defined RWLIBS || defined __MWERKS__

void PlayGameFrame(void);
void SetDefaultResolution(void);
void StartGameEngine(void);
void InitPlayingGame(void);
void StartIntroMovie(int cmdShow);
void StartLogoMovie(int cmdShow);

#endif
