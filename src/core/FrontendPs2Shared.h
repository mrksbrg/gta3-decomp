#pragma once
#include "Frontend_PS2.h"

#ifdef PS2_MENU
void SlideIn(CMenuManager *menu);
void SlideOut(CMenuManager *menu);
void DrawSplash(void);
void DrawMainPanel(CMenuManager *menu);
void DrawOverwrittenTabs(CMenuManager *menu);
void DrawPanelShadows(CMenuManager *menu);
void DrawActiveTab(CMenuManager *menu);
void DrawPageTitle(CMenuManager *menu);
void DrawControllerButtons(CMenuManager *menu);
void DrawTabTexts(CMenuManager *menu);
void ChooseActivePage(CMenuManager *menu);
void DrawActivePage(CMenuManager *menu);
void SetWrapWhileClosing(CMenuManager *menu);
void DrawIconBackdrop(CMenuManager *menu);
#endif
