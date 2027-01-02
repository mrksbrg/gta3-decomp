// The old and the new SelectOptionOfScreen side by side: every screen, layer and option with every answer of what they call; each call, both flags and the answer compared, and their order
// not compared under: PS2_MENU, it leaves the whole file out, old and new alike
// missed: PickInListScreen: `;` for `break;` in `break;`, it is the last statement of its switch
// missed: CMenuManager::DoActionOfOption: `;` for `break;` in `break;`, the next case but one sets the same flag, or the end of the switch follows
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef uint32_t uint32; typedef int32_t int32;
std::vector<uint32>*lg; void L(uint32 v){if(lg->size()>100000)exit(3);lg->push_back(v);}
enum{HOVEROPTION_NOT_HOVERING,HOVEROPTION_BACK=5,HOVEROPTION_LIST=9,HOVEROPTION_USESKIN=8};
enum{MENUPAGE_KEYBOARD_CONTROLS,MENUPAGE_SKIN_SELECT,MENUPAGE_MULTIPLAYER_FIND_GAME,MENUPAGE_NEW_GAME_RELOAD,MENUPAGE_OTHER,PAGES};
enum{MENUACTION_RADIO,MENUACTION_MEMCARDSAVECONFIRM,MENUACTION_SPEAKERCONF,MENUACTION_CTRLMETHOD,MENUACTION_POPULATESLOTS_CHANGEMENU,MENUACTION_CHANGEMENU,MENUACTION_RESUME,MENUACTION_OTHER,ACTIONS};
struct Entry{int m_Action;char m_EntryName[8];int m_SaveSlot,m_TargetMenu;};struct Screen{Entry m_aEntries[2];}aScreens[PAGES];
struct{void PopulateSlotInfo(){L(1);}}PcSaveHelper; struct Player{void SetPlayerSkin(char*s){L(2);L(s[0]);}}; struct CWorld{static Player Players[1];};Player CWorld::Players[1];
struct Skin{Skin*nextSkin;}; uint32 say; // what the functions that stay answer
struct CMenuManager{int m_nCurrExLayer,m_nCurrScreen,m_nCurrOption,m_nHoverOption,m_nSkinsTotal;bool m_bGameNotLoaded;Skin*m_pSelectedSkin,m_pSkinListHead;char m_PrefsSkinFile[8],m_aSkinName[8];
void SaveSettings(){L(3);}void DoSettingsBeforeStartingAGame(){L(4);}void ChangeScreen(int a,int b,bool c,bool d){L(5);L(a);L(b);L(c);L(d);}
bool ShowPageOfOption(int o){L(6);L(o);return say&1;}bool ChooseMap(int o){L(7);L(o);return say&2;}bool ChooseGameType(int o){L(8);L(o);return say&4;}};
static void StartWaitingForKey(CMenuManager*){L(9);}static void PutOnChosenSkin(CMenuManager*){L(10);}static bool HasUsableSlot(CMenuManager*){L(11);return say&8;}
namespace Old {
struct CMenuManager : ::CMenuManager{void OpenTargetPage(bool &goBack);bool DoActionOfOption(int option, bool &goBack, bool &assumeIncrease);};
static void
PickInListScreen(CMenuManager *menu, bool &goBack)
{
	switch (menu->m_nCurrExLayer) {
		default:
			goBack = true;
			break;
		case HOVEROPTION_LIST:
			if (menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
				StartWaitingForKey(menu);
			}
			if (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
				PutOnChosenSkin(menu);
			}
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			break;
		case HOVEROPTION_USESKIN:
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			PutOnChosenSkin(menu);
			break;
	}
}

static void
SelectSkin(CMenuManager *menu, bool &goBack)
{
	if (menu->m_nSkinsTotal > 0) {
		menu->m_pSelectedSkin = menu->m_pSkinListHead.nextSkin;
		strcpy(menu->m_PrefsSkinFile, menu->m_aSkinName);
		CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
		menu->SaveSettings();
	} else {
		goBack = true;
	}
}

void
CMenuManager::OpenTargetPage(bool &goBack)
{
	if (HasUsableSlot(this)) {
		if (strcmp(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_EntryName, "FEDS_TB") == 0) {
			goBack = true;
		} else {
			ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
		}
	}
}

static bool
OpenOrLeavePage(CMenuManager *menu, int option, bool &goBack)
{
	switch (option) {
		case MENUACTION_POPULATESLOTS_CHANGEMENU:
			PcSaveHelper.PopulateSlotInfo();
			menu->OpenTargetPage(goBack);
			break;
		case MENUACTION_CHANGEMENU:
		{
			menu->OpenTargetPage(goBack);
			break;
		}
		case MENUACTION_RESUME:
			goBack = true;
			break;
		default:
			return menu->ShowPageOfOption(option);
	}
	return false;
}

bool
CMenuManager::DoActionOfOption(int option, bool &goBack, bool &assumeIncrease)
{
	if (ChooseMap(option))
		return false;

	if (ChooseGameType(option))
		return false;

	switch (option) {
		case MENUACTION_RADIO:
			assumeIncrease = true;
			break;
		case MENUACTION_MEMCARDSAVECONFIRM:
			return true;
		case MENUACTION_SPEAKERCONF:
			assumeIncrease = true;
			break;
		case MENUACTION_CTRLMETHOD:
			assumeIncrease = true;
			break;
		default:
			return OpenOrLeavePage(this, option, goBack);
	}
	return false;
}

bool
SelectOptionOfScreen(CMenuManager *menu, int option, bool &goBack, bool &assumeIncrease)
{
	if ((menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) || (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT)) {
		PickInListScreen(menu, goBack);
	} else if (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_TargetMenu == MENUPAGE_NEW_GAME_RELOAD && menu->m_bGameNotLoaded) {
		menu->DoSettingsBeforeStartingAGame();
/*		} else if (m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
		// .. either empty or there was some outer if. :shrug: pointless anyway, keyboard_controls is handled in first if.
*/
	} else if (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
		SelectSkin(menu, goBack);
	} else if (menu->m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME) {
		option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action;
		if (menu->DoActionOfOption(option, goBack, assumeIncrease))
			return true;
	}
	return false;
}
}
// END OF OLD
namespace New {
// What a chosen option asks the menu to do next
struct WishOfOption
{
	bool goBack;
	bool assumeIncrease;
};
struct CMenuManager : ::CMenuManager{void OpenTargetPage(WishOfOption &wish);bool DoActionOfOption(int option, WishOfOption &wish);};

static void
PickInListScreen(CMenuManager *menu, WishOfOption &wish)
{
	switch (menu->m_nCurrExLayer) {
		default:
			wish.goBack = true;
			break;
		case HOVEROPTION_LIST:
			if (menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
				StartWaitingForKey(menu);
			}
			if (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
				PutOnChosenSkin(menu);
			}
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			break;
		case HOVEROPTION_USESKIN:
			menu->m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			PutOnChosenSkin(menu);
			break;
	}
}

static void
SelectSkin(CMenuManager *menu, WishOfOption &wish)
{
	if (menu->m_nSkinsTotal > 0) {
		menu->m_pSelectedSkin = menu->m_pSkinListHead.nextSkin;
		strcpy(menu->m_PrefsSkinFile, menu->m_aSkinName);
		CWorld::Players[0].SetPlayerSkin(menu->m_PrefsSkinFile);
		menu->SaveSettings();
	} else {
		wish.goBack = true;
	}
}

void
CMenuManager::OpenTargetPage(WishOfOption &wish)
{
	if (HasUsableSlot(this)) {
		if (strcmp(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_EntryName, "FEDS_TB") == 0) {
			wish.goBack = true;
		} else {
			ChangeScreen(aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_TargetMenu, 0, true, true);
		}
	}
}

static bool
OpenOrLeavePage(CMenuManager *menu, int option, WishOfOption &wish)
{
	switch (option) {
		case MENUACTION_POPULATESLOTS_CHANGEMENU:
			PcSaveHelper.PopulateSlotInfo();
			menu->OpenTargetPage(wish);
			break;
		case MENUACTION_CHANGEMENU:
		{
			menu->OpenTargetPage(wish);
			break;
		}
		case MENUACTION_RESUME:
			wish.goBack = true;
			break;
		default:
			return menu->ShowPageOfOption(option);
	}
	return false;
}

bool
CMenuManager::DoActionOfOption(int option, WishOfOption &wish)
{
	if (ChooseMap(option))
		return false;

	if (ChooseGameType(option))
		return false;

	switch (option) {
		case MENUACTION_RADIO:
			wish.assumeIncrease = true;
			break;
		case MENUACTION_MEMCARDSAVECONFIRM:
			return true;
		case MENUACTION_SPEAKERCONF:
			wish.assumeIncrease = true;
			break;
		case MENUACTION_CTRLMETHOD:
			wish.assumeIncrease = true;
			break;
		default:
			return OpenOrLeavePage(this, option, wish);
	}
	return false;
}

bool
SelectOptionOfScreen(CMenuManager *menu, int option, bool &goBack, bool &assumeIncrease)
{
	WishOfOption wish = { goBack, assumeIncrease };
	bool leave = false;
	if ((menu->m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) || (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT)) {
		PickInListScreen(menu, wish);
	} else if (aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_TargetMenu == MENUPAGE_NEW_GAME_RELOAD && menu->m_bGameNotLoaded) {
		menu->DoSettingsBeforeStartingAGame();
/*		} else if (m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
		// .. either empty or there was some outer if. :shrug: pointless anyway, keyboard_controls is handled in first if.
*/
	} else if (menu->m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
		SelectSkin(menu, wish);
	} else if (menu->m_nCurrScreen != MENUPAGE_MULTIPLAYER_FIND_GAME) {
		option = aScreens[menu->m_nCurrScreen].m_aEntries[menu->m_nCurrOption].m_Action;
		leave = menu->DoActionOfOption(option, wish);
	}
	goBack = wish.goBack;
	assumeIncrease = wish.assumeIncrease;
	return leave;
}
}
// END OF NEW

template<class T>void fill(T&m,int k){memset((void*)&m,0,sizeof m);m.m_nCurrScreen=k%PAGES;m.m_nCurrOption=k/7%2;m.m_nCurrExLayer=k/3%11;m.m_nSkinsTotal=k/5%2;m.m_bGameNotLoaded=k/11%2;strcpy(m.m_aSkinName,"new");strcpy(m.m_PrefsSkinFile,"old");m.m_pSkinListHead.nextSkin=&m.m_pSkinListHead;m.m_nHoverOption=77;}
template<class T>void end(T&m,bool r,bool g,bool a){L(r);L(g);L(a);L(m.m_nHoverOption);L(m.m_nCurrExLayer);L(m.m_PrefsSkinFile[0]);L(m.m_pSelectedSkin!=0);}
int main(){std::vector<uint32>a,b;int n=0;for(int action=0;action<ACTIONS;action++)for(int target=3;target<PAGES;target++)for(int tb=0;tb<2;tb++)for(say=0;say<16;say++)for(int k=0;k<PAGES*7*11*6;k++){
for(int s=0;s<PAGES;s++)for(int e=0;e<2;e++){Entry x={action,"",0,target};strcpy(x.m_EntryName,tb?"FEDS_TB":"FEM_X");aScreens[s].m_aEntries[e]=x;}
bool g0=k/2%2,a0=k/13%2;{Old::CMenuManager m;fill(m,k);bool g=g0,i=a0;a.clear();lg=&a;bool r=Old::SelectOptionOfScreen(&m,k%4,g,i);end(m,r,g,i);}
{New::CMenuManager m;fill(m,k);bool g=g0,i=a0;b.clear();lg=&b;bool r=New::SelectOptionOfScreen(&m,k%4,g,i);end(m,r,g,i);}
n++;if(a!=b){printf("differs: action %d, %d\n",action,k);return 1;}}
// the two below whose screen never asks for them in the old and the new function
for(int k=0;k<4;k++){Old::CMenuManager m;fill(m,k*5);bool g=k&1;a.clear();lg=&a;Old::SelectSkin(&m,g);end(m,0,g,0);New::CMenuManager w;fill(w,k*5);New::WishOfOption x={(k&1)!=0,false};b.clear();lg=&b;New::SelectSkin(&w,x);end(w,0,x.goBack,x.assumeIncrease);if(a!=b){printf("differs: skin %d\n",k);return 1;}}
printf("same: %d choices\n",n);}
