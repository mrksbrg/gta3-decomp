#pragma once

#ifndef PS2_MENU
void GetNameOfControllerConfig(wchar *&rightText);
void GetNameOfSpeakers(CMenuManager *menu, wchar *&rightText);
void GetTextsOfSavedGame(const int &i, wchar *&leftText, wchar *&rightText);
bool HasText(int action, const char *name);
bool IsSaveSlot(int saveSlot);
void FindTextOfTargetMenu(CMenuManager *menu, int i, wchar *&rightText);
void FindNameOfControlMethod(CMenuManager *menu, wchar *&leftText);
#endif
