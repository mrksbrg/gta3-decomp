// The old and the new CheckCodesForControls side by side: every kind of control with every sort of key, action and setting; each call to the controls with its numbers, and their order, compared
// settings: FIX_BUGS, LOAD_INI_SETTINGS
// not compared under: PS2_MENU, it leaves the whole file out, old and new alike
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <vector>
typedef uint32_t uint32; typedef int32_t int32;
#define nil NULL
std::vector<uint32>*lg; void L(uint32 v){if(lg->size()>100000)exit(3);lg->push_back(v);}
enum e_ControllerAction{ACTION_NONE}; enum eControllerType{KEYBOARD=0,OPTIONAL_EXTRA=1,MOUSE=2,JOYSTICK=3};
enum{rsESC=1000,rsNULL=1056,rsF1=1001,rsF2=1002,rsF3=1003,rsF9=1009,rsLWIN=1050,rsRWIN=1051,rsRALT=1052};
int*pControlEdit; bool DisplayComboButtonErrMsg; int MouseButtonJustClicked,JoyButtonJustClicked; int keyNow; bool combo;
struct Controls{void DeleteMatchingActionInitiators(e_ControllerAction a,int k,eControllerType t){L(1);L(a);L(k);L(t);}void SetControllerKeyAssociatedWithAction(e_ControllerAction a,int k,eControllerType t){L(2);L(a);L(k);L(t);}
int GetControllerKeyAssociatedWithAction(e_ControllerAction a,eControllerType t){L(3);L(a);L(t);return keyNow;}bool GetIsActionAButtonCombo(e_ControllerAction a){L(4);L(a);return combo;}void ClearSettingsAssociatedWithAction(e_ControllerAction a,eControllerType t){L(5);L(a);L(t);}}ControlsManager;
void SaveINIControllerSettings(){L(6);}
struct CMenuManager{int m_CurrCntrlAction;bool m_bWaitingForNewKeyBind,m_bStartWaitingForKeyBind;int m_KeyPressedCode;void SaveSettings(){L(7);}};
// What the step does not change
static bool
IsBindableKey(int32 key)
{
	return key != rsF1 && key != rsF2 && key != rsF3 && key != rsF9 &&
	       key != rsLWIN && key != rsRWIN && key != rsRALT;
}

static bool
HasOtherKey(const e_ControllerAction &action)
{
	return ControlsManager.GetControllerKeyAssociatedWithAction(action, KEYBOARD) != rsNULL &&
		*pControlEdit != ControlsManager.GetControllerKeyAssociatedWithAction(action, KEYBOARD);
}

static void
EndKeyBinding(CMenuManager *menu)
{
	pControlEdit = nil;
	menu->m_bWaitingForNewKeyBind = false;
	menu->m_KeyPressedCode = -1;
	menu->m_bStartWaitingForKeyBind = false;
#ifdef LOAD_INI_SETTINGS
	SaveINIControllerSettings();
#else
	menu->SaveSettings();
#endif
}

static void
CheckButtonForControls(const e_ControllerAction &action, eControllerType &typeToSave)
{
	typeToSave = JOYSTICK;
	if (ControlsManager.GetIsActionAButtonCombo(action))
		DisplayComboButtonErrMsg = true;
}
namespace Old {
struct CMenuManager : ::CMenuManager{void CheckCodesForControls(int typeOfControl);};
static void
DeleteMatchingInitiators(int typeOfControl, e_ControllerAction action)
{
	if (typeOfControl == KEYBOARD) {
		ControlsManager.DeleteMatchingActionInitiators(action, *pControlEdit, KEYBOARD);
		ControlsManager.DeleteMatchingActionInitiators(action, *pControlEdit, OPTIONAL_EXTRA);
	} else {
		if (typeOfControl == MOUSE) {
			ControlsManager.DeleteMatchingActionInitiators(action, MouseButtonJustClicked, MOUSE);
		} else if (typeOfControl == JOYSTICK) {
			ControlsManager.DeleteMatchingActionInitiators(action, JoyButtonJustClicked, JOYSTICK);
		}
	}
}

static void
SetKeyForAction(int typeOfControl, e_ControllerAction action, eControllerType typeToSave)
{
	if (typeOfControl == KEYBOARD) {
		ControlsManager.SetControllerKeyAssociatedWithAction(action, *pControlEdit, typeToSave);

	} else if (typeOfControl == MOUSE) {
		ControlsManager.SetControllerKeyAssociatedWithAction(action, MouseButtonJustClicked, typeToSave);
	} else {
		if (typeOfControl == JOYSTICK) {
			ControlsManager.SetControllerKeyAssociatedWithAction(action, JoyButtonJustClicked, typeToSave);
		}
	}
}

static void
CheckKeyForControls(const e_ControllerAction &action, bool &escPressed, bool &invalidKey, eControllerType &typeToSave)
{
	if (*pControlEdit == rsESC) {
		escPressed = true;
	} else if (IsBindableKey(*pControlEdit)) {
		typeToSave = KEYBOARD;
		if (HasOtherKey(action)) {
			typeToSave = OPTIONAL_EXTRA;
		}
	} else {
		invalidKey = true;
	}
}

static void
ClearKeysOfAction(const e_ControllerAction &action, const eControllerType &typeToSave, const bool &escPressed, const bool &invalidKey)
{
#ifdef FIX_BUGS
	if(!escPressed && !invalidKey)
#endif
		ControlsManager.ClearSettingsAssociatedWithAction(action, typeToSave);
}

static bool
MayBindKey(bool escPressed, bool invalidKey)
{
	return !DisplayComboButtonErrMsg && !escPressed && !invalidKey;
}

void
CMenuManager::CheckCodesForControls(int typeOfControl)
{
	DisplayComboButtonErrMsg = false;
	bool invalidKey = false;
	bool escPressed = false;
	eControllerType typeToSave;
	// GetStartOptionsCntrlConfigScreens();
	e_ControllerAction action = (e_ControllerAction) m_CurrCntrlAction;

	if (typeOfControl == KEYBOARD) {
		CheckKeyForControls(action, escPressed, invalidKey, typeToSave);
	} else if (typeOfControl == MOUSE) {
		typeToSave = MOUSE;
	} else if (typeOfControl == JOYSTICK) {
		CheckButtonForControls(action, typeToSave);
	}

	ClearKeysOfAction(action, typeToSave, escPressed, invalidKey);
	if (MayBindKey(escPressed, invalidKey)) {
		DeleteMatchingInitiators(typeOfControl, action);
		SetKeyForAction(typeOfControl, action, typeToSave);
		EndKeyBinding(this);
	}

	if (escPressed) {
		EndKeyBinding(this);
	}
}
}
// END OF OLD
namespace New {
struct CMenuManager : ::CMenuManager{void CheckCodesForControls(int typeOfControl);};
// A key or button that the player binds to an action
struct NewKeyBinding
{
	int typeOfControl;
	bool escPressed;
	bool invalidKey;
};

static void
DeleteMatchingInitiators(const NewKeyBinding &binding, e_ControllerAction action)
{
	if (binding.typeOfControl == KEYBOARD) {
		ControlsManager.DeleteMatchingActionInitiators(action, *pControlEdit, KEYBOARD);
		ControlsManager.DeleteMatchingActionInitiators(action, *pControlEdit, OPTIONAL_EXTRA);
	} else {
		if (binding.typeOfControl == MOUSE) {
			ControlsManager.DeleteMatchingActionInitiators(action, MouseButtonJustClicked, MOUSE);
		} else if (binding.typeOfControl == JOYSTICK) {
			ControlsManager.DeleteMatchingActionInitiators(action, JoyButtonJustClicked, JOYSTICK);
		}
	}
}

static void
SetKeyForAction(const NewKeyBinding &binding, e_ControllerAction action, eControllerType typeToSave)
{
	if (binding.typeOfControl == KEYBOARD) {
		ControlsManager.SetControllerKeyAssociatedWithAction(action, *pControlEdit, typeToSave);

	} else if (binding.typeOfControl == MOUSE) {
		ControlsManager.SetControllerKeyAssociatedWithAction(action, MouseButtonJustClicked, typeToSave);
	} else {
		if (binding.typeOfControl == JOYSTICK) {
			ControlsManager.SetControllerKeyAssociatedWithAction(action, JoyButtonJustClicked, typeToSave);
		}
	}
}

static void
CheckKeyForControls(const e_ControllerAction &action, NewKeyBinding &binding, eControllerType &typeToSave)
{
	if (*pControlEdit == rsESC) {
		binding.escPressed = true;
	} else if (IsBindableKey(*pControlEdit)) {
		typeToSave = KEYBOARD;
		if (HasOtherKey(action)) {
			typeToSave = OPTIONAL_EXTRA;
		}
	} else {
		binding.invalidKey = true;
	}
}

static void
ClearKeysOfAction(const e_ControllerAction &action, const eControllerType &typeToSave, const NewKeyBinding &binding)
{
#ifdef FIX_BUGS
	if(!binding.escPressed && !binding.invalidKey)
#endif
		ControlsManager.ClearSettingsAssociatedWithAction(action, typeToSave);
}

static bool
MayBindKey(const NewKeyBinding &binding)
{
	return !DisplayComboButtonErrMsg && !binding.escPressed && !binding.invalidKey;
}

void
CMenuManager::CheckCodesForControls(int typeOfControl)
{
	DisplayComboButtonErrMsg = false;
	NewKeyBinding binding = { typeOfControl, false, false };
	eControllerType typeToSave;
	// GetStartOptionsCntrlConfigScreens();
	e_ControllerAction action = (e_ControllerAction) m_CurrCntrlAction;

	if (typeOfControl == KEYBOARD) {
		CheckKeyForControls(action, binding, typeToSave);
	} else if (typeOfControl == MOUSE) {
		typeToSave = MOUSE;
	} else if (typeOfControl == JOYSTICK) {
		CheckButtonForControls(action, typeToSave);
	}

	ClearKeysOfAction(action, typeToSave, binding);
	if (MayBindKey(binding)) {
		DeleteMatchingInitiators(binding, action);
		SetKeyForAction(binding, action, typeToSave);
		EndKeyBinding(this);
	}

	if (binding.escPressed) {
		EndKeyBinding(this);
	}
}
}
// END OF NEW

template<class T>void one(int kind,int key,int action){T m;m.m_CurrCntrlAction=action;m.m_bWaitingForNewKeyBind=true;m.m_bStartWaitingForKeyBind=true;m.m_KeyPressedCode=key;pControlEdit=&m.m_KeyPressedCode;
m.CheckCodesForControls(kind);L(m.m_bWaitingForNewKeyBind);L(m.m_bStartWaitingForKeyBind);L(m.m_KeyPressedCode);L(pControlEdit!=nil);L(DisplayComboButtonErrMsg);}
int main(){static const eControllerType kinds[3]={KEYBOARD,MOUSE,JOYSTICK};std::vector<uint32>a,b;int n=0; // the callers ask for no other kind, and typeToSave would have no value there
for(int k=0;k<3;k++)for(int key=-1;key<1070;key++)for(int action=0;action<3;action++)for(int w=0;w<16;w++){
#ifndef FIX_BUGS
if(k==0&&(key==rsESC||!IsBindableKey(key)))continue; // the old function hands on typeToSave without a value here
#endif
combo=w&1;DisplayComboButtonErrMsg=(w&2)!=0;keyNow=w&4?(int)rsNULL:w&8?key:65;MouseButtonJustClicked=key+5;JoyButtonJustClicked=key+9;bool was=DisplayComboButtonErrMsg;
a.clear();lg=&a;one<Old::CMenuManager>(kinds[k],key,action);DisplayComboButtonErrMsg=was;b.clear();lg=&b;one<New::CMenuManager>(kinds[k],key,action);n++;if(a!=b){printf("differs: kind %d key %d\n",k,key);return 1;}}printf("same: %d keys\n",n);}
