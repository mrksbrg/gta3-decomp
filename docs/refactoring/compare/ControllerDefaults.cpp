// The old and the new buttons of a joypad side by side: every number of buttons, with those that were set before, for both kinds of joypads
// settings: XINPUT, LOAD_INI_SETTINGS, RW_D3D9, RWLIBS, BIND_VEHICLE_FIREWEAPON
// not compared under: GTA_PC_CONTROLS, without it the file holds none of these functions
// drawn: src/core/ControllerDefaults.cpp a8da82ee6 78db202b4
// missed: ControllerDefaults.cpp:263 `>=` -> `>` if (buttonMin >= btn), with equal numbers no button is left
// missed: ControllerDefaults.cpp:258 `>` -> `>=` if (buttons > 16), 16 gives 16
// missed: CControllerConfigManager::InitDefaultControlConfigJoyPad: ` >= ` for ` > ` in `if (buttons > 16)`, 16 gives 16
// missed: CControllerConfigManager::InitDefaultControlConfigJoyPad: `>` for `>=` in `if (buttonMin >= btn)`, with equal numbers no button is left
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
#define Min(a,b) ((a) < (b) ? (a) : (b))
#define Max(a,b) ((a) > (b) ? (a) : (b))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
enum{JOYSTICK=3,JOYSTICK1=0};struct{struct{int m_nVendorID,m_nProductID;}m_aJoys[1];}AllValidWinJoys;uint32 ms_padButtonsInited;
enum e_ControllerAction{CAMERA_CHANGE_VIEW_ALL_SITUATIONS,GO_BACK,GO_FORWARD,GO_LEFT,GO_RIGHT,PED_CENTER_CAMERA_BEHIND_PLAYER,PED_CYCLE_WEAPON_LEFT,PED_CYCLE_WEAPON_RIGHT,PED_FIREWEAPON,PED_JUMPING,PED_LOCK_TARGET,PED_LOOKBEHIND,PED_SNIPER_ZOOM_IN,PED_SNIPER_ZOOM_OUT,PED_SPRINT,TOGGLE_SUBMISSIONS,VEHICLE_ACCELERATE,VEHICLE_BRAKE,VEHICLE_CHANGE_RADIO_STATION,VEHICLE_ENTER_EXIT,VEHICLE_FIREWEAPON,VEHICLE_HANDBRAKE,VEHICLE_HORN,VEHICLE_LOOKLEFT,VEHICLE_LOOKRIGHT};
namespace Old {
struct CControllerConfigManager{bool m_bFirstCapture;void SetControllerKeyAssociatedWithAction(e_ControllerAction a,int k,int t){L(a);L(k);L(t);}void InitDefaultControlConfigJoyPad(uint32 buttons);};
void CControllerConfigManager::InitDefaultControlConfigJoyPad(uint32 buttons)
{
#ifdef XINPUT
	// No manual bindings for you, honey.
	return;
#endif

	m_bFirstCapture = true;

	uint32 btn = buttons;
	if (buttons > 16)
		btn = 16;

#ifdef LOAD_INI_SETTINGS
	uint32 buttonMin = ms_padButtonsInited;
	if (buttonMin >= btn)
		return;

	ms_padButtonsInited = btn;

	#define IF_BTN_IN_RANGE(n) \
		case n: \
		if (n <= buttonMin) \
			return;
#else
	#define IF_BTN_IN_RANGE(n) \
		case n:
#endif

	// Now we use SDL Game Controller DB
#if defined RW_D3D9 || defined RWLIBS
	if (   AllValidWinJoys.m_aJoys[JOYSTICK1].m_nVendorID == 0x3427
		&& AllValidWinJoys.m_aJoys[JOYSTICK1].m_nProductID == 0x1190)
#else
	if (0)
#endif
	{
		//GIC USB Joystick, PS2 Gamepad ?

		switch (btn)
		{
		IF_BTN_IN_RANGE(16)
			SetControllerKeyAssociatedWithAction(GO_LEFT,                           16, JOYSTICK);
		IF_BTN_IN_RANGE(15)											                        
			SetControllerKeyAssociatedWithAction(GO_BACK,                           15, JOYSTICK);
		IF_BTN_IN_RANGE(14)											                        
			SetControllerKeyAssociatedWithAction(GO_RIGHT,                          14, JOYSTICK);
		IF_BTN_IN_RANGE(13)											                        
			SetControllerKeyAssociatedWithAction(GO_FORWARD,                        13, JOYSTICK);
		IF_BTN_IN_RANGE(12)													                
		IF_BTN_IN_RANGE(11)													                
			SetControllerKeyAssociatedWithAction(PED_LOOKBEHIND,                    11, JOYSTICK);
			SetControllerKeyAssociatedWithAction(TOGGLE_SUBMISSIONS,                11, JOYSTICK);
		IF_BTN_IN_RANGE(10)
			SetControllerKeyAssociatedWithAction(VEHICLE_HORN,                      10, JOYSTICK);
		IF_BTN_IN_RANGE(9)
			SetControllerKeyAssociatedWithAction(CAMERA_CHANGE_VIEW_ALL_SITUATIONS,  9, JOYSTICK);
		IF_BTN_IN_RANGE(8)
			SetControllerKeyAssociatedWithAction(VEHICLE_HANDBRAKE,                  8, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_LOCK_TARGET,                    8, JOYSTICK);
		IF_BTN_IN_RANGE(7)
			SetControllerKeyAssociatedWithAction(PED_CENTER_CAMERA_BEHIND_PLAYER,    7, JOYSTICK);
			SetControllerKeyAssociatedWithAction(VEHICLE_CHANGE_RADIO_STATION,       7, JOYSTICK);
		IF_BTN_IN_RANGE(6)
			SetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_RIGHT,             6, JOYSTICK);
			SetControllerKeyAssociatedWithAction(VEHICLE_LOOKRIGHT,                  6, JOYSTICK);
		IF_BTN_IN_RANGE(5)
			SetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_LEFT,              5, JOYSTICK);
			SetControllerKeyAssociatedWithAction(VEHICLE_LOOKLEFT,                   5, JOYSTICK);
		/*******************************************************************************************/
		IF_BTN_IN_RANGE(4)
			SetControllerKeyAssociatedWithAction(VEHICLE_BRAKE,                      4, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_JUMPING,                        4, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_IN,                 4, JOYSTICK);
		IF_BTN_IN_RANGE(3)
			SetControllerKeyAssociatedWithAction(VEHICLE_ACCELERATE,                 3, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_SPRINT,                         3, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_OUT,                3, JOYSTICK);
		IF_BTN_IN_RANGE(2)
			SetControllerKeyAssociatedWithAction(PED_FIREWEAPON,                     2, JOYSTICK);
#ifdef BIND_VEHICLE_FIREWEAPON	
			SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON,                 2, JOYSTICK);
#endif
		IF_BTN_IN_RANGE(1)
			SetControllerKeyAssociatedWithAction(VEHICLE_ENTER_EXIT,                 1, JOYSTICK);
		/*******************************************************************************************/
		}
	}
	else
	{
		switch (btn)
		{
		IF_BTN_IN_RANGE(16)
			SetControllerKeyAssociatedWithAction(GO_LEFT,                           16, JOYSTICK);
		IF_BTN_IN_RANGE(15)
			SetControllerKeyAssociatedWithAction(GO_BACK,                           15, JOYSTICK);
		IF_BTN_IN_RANGE(14)
			SetControllerKeyAssociatedWithAction(GO_RIGHT,                          14, JOYSTICK);
		IF_BTN_IN_RANGE(13)
			SetControllerKeyAssociatedWithAction(GO_FORWARD,                        13, JOYSTICK);
		IF_BTN_IN_RANGE(12)
		IF_BTN_IN_RANGE(11)
			SetControllerKeyAssociatedWithAction(PED_LOOKBEHIND,                    11, JOYSTICK);
			SetControllerKeyAssociatedWithAction(TOGGLE_SUBMISSIONS,                11, JOYSTICK);
		IF_BTN_IN_RANGE(10)
			SetControllerKeyAssociatedWithAction(VEHICLE_HORN,                      10, JOYSTICK);
		IF_BTN_IN_RANGE(9)
			SetControllerKeyAssociatedWithAction(CAMERA_CHANGE_VIEW_ALL_SITUATIONS,  9, JOYSTICK);
		IF_BTN_IN_RANGE(8)
			SetControllerKeyAssociatedWithAction(VEHICLE_HANDBRAKE,                  8, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_LOCK_TARGET,                    8, JOYSTICK);
		IF_BTN_IN_RANGE(7)
			SetControllerKeyAssociatedWithAction(PED_CENTER_CAMERA_BEHIND_PLAYER,    7, JOYSTICK);
			SetControllerKeyAssociatedWithAction(VEHICLE_CHANGE_RADIO_STATION,       7, JOYSTICK);
		IF_BTN_IN_RANGE(6)
			SetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_RIGHT,             6, JOYSTICK);
			SetControllerKeyAssociatedWithAction(VEHICLE_LOOKRIGHT,                  6, JOYSTICK);
		IF_BTN_IN_RANGE(5)
			SetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_LEFT,              5, JOYSTICK);
			SetControllerKeyAssociatedWithAction(VEHICLE_LOOKLEFT,                   5, JOYSTICK);
		/*******************************************************************************************/
		IF_BTN_IN_RANGE(4)
			SetControllerKeyAssociatedWithAction(VEHICLE_ENTER_EXIT,                 4, JOYSTICK);
		IF_BTN_IN_RANGE(3)
			SetControllerKeyAssociatedWithAction(VEHICLE_BRAKE,                      3, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_JUMPING,                        3, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_IN,                 3, JOYSTICK);
		IF_BTN_IN_RANGE(2)
			SetControllerKeyAssociatedWithAction(VEHICLE_ACCELERATE,                 2, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_SPRINT,                         2, JOYSTICK);
			SetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_OUT,                2, JOYSTICK);
		IF_BTN_IN_RANGE(1)
			SetControllerKeyAssociatedWithAction(PED_FIREWEAPON,                     1, JOYSTICK);
#ifdef BIND_VEHICLE_FIREWEAPON
			SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON,                 1, JOYSTICK);
#endif
		/*******************************************************************************************/
		}
	}
}

#undef IF_BTN_IN_RANGE
}
namespace New {
struct CControllerConfigManager{bool m_bFirstCapture;void SetControllerKeyAssociatedWithAction(e_ControllerAction a,int k,int t){L(a);L(k);L(t);}void InitDefaultControlConfigJoyPad(uint32 buttons);};
// NEW CODE: above stand the stand-ins, below the words of the draft
// Which action belongs to which button, from the last button to the first
struct ActionOfJoyButton
{
	uint32 button;
	e_ControllerAction action;
};

// GIC USB Joystick, PS2 Gamepad ?
static const ActionOfJoyButton aActionsOfPS2Gamepad[] = {
	{ 16, GO_LEFT },
	{ 15, GO_BACK },
	{ 14, GO_RIGHT },
	{ 13, GO_FORWARD },
	{ 11, PED_LOOKBEHIND },
	{ 11, TOGGLE_SUBMISSIONS },
	{ 10, VEHICLE_HORN },
	{ 9, CAMERA_CHANGE_VIEW_ALL_SITUATIONS },
	{ 8, VEHICLE_HANDBRAKE },
	{ 8, PED_LOCK_TARGET },
	{ 7, PED_CENTER_CAMERA_BEHIND_PLAYER },
	{ 7, VEHICLE_CHANGE_RADIO_STATION },
	{ 6, PED_CYCLE_WEAPON_RIGHT },
	{ 6, VEHICLE_LOOKRIGHT },
	{ 5, PED_CYCLE_WEAPON_LEFT },
	{ 5, VEHICLE_LOOKLEFT },
	{ 4, VEHICLE_BRAKE },
	{ 4, PED_JUMPING },
	{ 4, PED_SNIPER_ZOOM_IN },
	{ 3, VEHICLE_ACCELERATE },
	{ 3, PED_SPRINT },
	{ 3, PED_SNIPER_ZOOM_OUT },
	{ 2, PED_FIREWEAPON },
#ifdef BIND_VEHICLE_FIREWEAPON
	{ 2, VEHICLE_FIREWEAPON },
#endif
	{ 1, VEHICLE_ENTER_EXIT },
};

static const ActionOfJoyButton aActionsOfJoypad[] = {
	{ 16, GO_LEFT },
	{ 15, GO_BACK },
	{ 14, GO_RIGHT },
	{ 13, GO_FORWARD },
	{ 11, PED_LOOKBEHIND },
	{ 11, TOGGLE_SUBMISSIONS },
	{ 10, VEHICLE_HORN },
	{ 9, CAMERA_CHANGE_VIEW_ALL_SITUATIONS },
	{ 8, VEHICLE_HANDBRAKE },
	{ 8, PED_LOCK_TARGET },
	{ 7, PED_CENTER_CAMERA_BEHIND_PLAYER },
	{ 7, VEHICLE_CHANGE_RADIO_STATION },
	{ 6, PED_CYCLE_WEAPON_RIGHT },
	{ 6, VEHICLE_LOOKRIGHT },
	{ 5, PED_CYCLE_WEAPON_LEFT },
	{ 5, VEHICLE_LOOKLEFT },
	{ 4, VEHICLE_ENTER_EXIT },
	{ 3, VEHICLE_BRAKE },
	{ 3, PED_JUMPING },
	{ 3, PED_SNIPER_ZOOM_IN },
	{ 2, VEHICLE_ACCELERATE },
	{ 2, PED_SPRINT },
	{ 2, PED_SNIPER_ZOOM_OUT },
	{ 1, PED_FIREWEAPON },
#ifdef BIND_VEHICLE_FIREWEAPON
	{ 1, VEHICLE_FIREWEAPON },
#endif
};

static void
BindJoyButtons(CControllerConfigManager *manager, const ActionOfJoyButton (&actions)[ARRAY_SIZE(aActionsOfJoypad)], uint32 above, uint32 last)
{
	for (uint32 i = 0; i < ARRAY_SIZE(actions); i++) {
		if (actions[i].button > above && actions[i].button <= last)
			manager->SetControllerKeyAssociatedWithAction(actions[i].action, actions[i].button, JOYSTICK);
	}
}

void CControllerConfigManager::InitDefaultControlConfigJoyPad(uint32 buttons)
{
#ifdef XINPUT
	// No manual bindings for you, honey.
	return;
#endif

	m_bFirstCapture = true;

	uint32 btn = buttons;
	if (buttons > 16)
		btn = 16;

#ifdef LOAD_INI_SETTINGS
	uint32 buttonMin = ms_padButtonsInited;
	if (buttonMin >= btn)
		return;

	ms_padButtonsInited = btn;

#else
	uint32 buttonMin = 0;
#endif

	// Now we use SDL Game Controller DB
#if defined RW_D3D9 || defined RWLIBS
	if (   AllValidWinJoys.m_aJoys[JOYSTICK1].m_nVendorID == 0x3427
		&& AllValidWinJoys.m_aJoys[JOYSTICK1].m_nProductID == 0x1190)
#else
	if (0)
#endif
	{
		BindJoyButtons(this, aActionsOfPS2Gamepad, buttonMin, btn);
	}
	else
	{
		BindJoyButtons(this, aActionsOfJoypad, buttonMin, btn);
	}
}

#undef IF_BTN_IN_RANGE
}
// END OF NEW
template<class M>void run(uint32 before,uint32 k){M c;c.m_bFirstCapture=false;ms_padButtonsInited=before;c.InitDefaultControlConfigJoyPad(k);L(ms_padButtonsInited);L(c.m_bFirstCapture);}
int main(){int n=0;std::vector<uint32>a,b;for(int pad=0;pad<4;pad++)for(uint32 m=0;m<20;m++)for(uint32 k=0;k<300;k++){AllValidWinJoys.m_aJoys[0]={pad&1?0x3427:1,pad&2?0x1190:2};a.clear();lg=&a;run<Old::CControllerConfigManager>(m,k);b.clear();lg=&b;run<New::CControllerConfigManager>(m,k);if(a!=b){printf("differs at joypad %d with %u buttons, %u before\n",pad,k,m);return 1;}n++;}printf("same: %d joypads\n",n);}
