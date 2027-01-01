// The old and the new functions side by side: same input, and everything they do compared in order. Try it with -DRW_D3D9 (both tables), with -DLOAD_INI_SETTINGS and with neither
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
typedef uint32_t uint32;
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
std::vector<int>*lg; uint32 ms_padButtonsInited; enum{JOYSTICK=3,JOYSTICK1=0}; struct{struct{int m_nVendorID,m_nProductID;}m_aJoys[1];}AllValidWinJoys;
struct CCamera{bool m_bStartingSpline;}; std::string in;size_t ip;
struct CFileMgr{static int Read(int,char*c,int n){lg->push_back(-7000-n);if(ip<in.size()){*c=in[ip++];}else*c=0;return 1;}};
void ClearPathSplines(CCamera*){lg->push_back(-1);} void StorePathValue(CCamera*,int i,int j,const char*t){lg->push_back(i);lg->push_back(j);for(int k=0;k<32;k++)lg->push_back(t[k]);}
template<class... T>bool IsOneOf(char c,T... t){bool r=false;int x[]={(r=r||c==t,0)...};return r;}
enum e_ControllerAction{CAMERA_CHANGE_VIEW_ALL_SITUATIONS,GO_BACK,GO_FORWARD,GO_LEFT,GO_RIGHT,PED_CENTER_CAMERA_BEHIND_PLAYER,PED_CYCLE_WEAPON_LEFT,PED_CYCLE_WEAPON_RIGHT,PED_FIREWEAPON,PED_JUMPING,PED_LOCK_TARGET,PED_LOOKBEHIND,PED_SNIPER_ZOOM_IN,PED_SNIPER_ZOOM_OUT,PED_SPRINT,TOGGLE_SUBMISSIONS,VEHICLE_ACCELERATE,VEHICLE_BRAKE,VEHICLE_CHANGE_RADIO_STATION,VEHICLE_ENTER_EXIT,VEHICLE_FIREWEAPON,VEHICLE_HANDBRAKE,VEHICLE_HORN,VEHICLE_LOOKBEHIND,VEHICLE_LOOKLEFT,VEHICLE_LOOKRIGHT};
struct CControllerConfigManager{bool m_bFirstCapture;void SetControllerKeyAssociatedWithAction(e_ControllerAction a,int k,int t){lg->push_back(a*100+k);}void InitDefaultControlConfigJoyPad(uint32 b);};
namespace Old {
void InitDefaultControlConfigJoyPad(CControllerConfigManager*self,uint32 buttons)
{
#ifdef XINPUT
	// No manual bindings for you, honey.
	return;
#endif

	self->m_bFirstCapture = true;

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
			self->SetControllerKeyAssociatedWithAction(GO_LEFT,                           16, JOYSTICK);
		IF_BTN_IN_RANGE(15)											                        
			self->SetControllerKeyAssociatedWithAction(GO_BACK,                           15, JOYSTICK);
		IF_BTN_IN_RANGE(14)											                        
			self->SetControllerKeyAssociatedWithAction(GO_RIGHT,                          14, JOYSTICK);
		IF_BTN_IN_RANGE(13)											                        
			self->SetControllerKeyAssociatedWithAction(GO_FORWARD,                        13, JOYSTICK);
		IF_BTN_IN_RANGE(12)													                
		IF_BTN_IN_RANGE(11)													                
			self->SetControllerKeyAssociatedWithAction(PED_LOOKBEHIND,                    11, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(TOGGLE_SUBMISSIONS,                11, JOYSTICK);
		IF_BTN_IN_RANGE(10)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_HORN,                      10, JOYSTICK);
		IF_BTN_IN_RANGE(9)
			self->SetControllerKeyAssociatedWithAction(CAMERA_CHANGE_VIEW_ALL_SITUATIONS,  9, JOYSTICK);
		IF_BTN_IN_RANGE(8)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_HANDBRAKE,                  8, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_LOCK_TARGET,                    8, JOYSTICK);
		IF_BTN_IN_RANGE(7)
			self->SetControllerKeyAssociatedWithAction(PED_CENTER_CAMERA_BEHIND_PLAYER,    7, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(VEHICLE_CHANGE_RADIO_STATION,       7, JOYSTICK);
		IF_BTN_IN_RANGE(6)
			self->SetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_RIGHT,             6, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(VEHICLE_LOOKRIGHT,                  6, JOYSTICK);
		IF_BTN_IN_RANGE(5)
			self->SetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_LEFT,              5, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(VEHICLE_LOOKLEFT,                   5, JOYSTICK);
		/*******************************************************************************************/
		IF_BTN_IN_RANGE(4)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_BRAKE,                      4, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_JUMPING,                        4, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_IN,                 4, JOYSTICK);
		IF_BTN_IN_RANGE(3)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_ACCELERATE,                 3, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_SPRINT,                         3, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_OUT,                3, JOYSTICK);
		IF_BTN_IN_RANGE(2)
			self->SetControllerKeyAssociatedWithAction(PED_FIREWEAPON,                     2, JOYSTICK);
#ifdef BIND_VEHICLE_FIREWEAPON	
			self->SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON,                 2, JOYSTICK);
#endif
		IF_BTN_IN_RANGE(1)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_ENTER_EXIT,                 1, JOYSTICK);
		/*******************************************************************************************/
		}
	}
	else
	{
		switch (btn)
		{
		IF_BTN_IN_RANGE(16)
			self->SetControllerKeyAssociatedWithAction(GO_LEFT,                           16, JOYSTICK);
		IF_BTN_IN_RANGE(15)
			self->SetControllerKeyAssociatedWithAction(GO_BACK,                           15, JOYSTICK);
		IF_BTN_IN_RANGE(14)
			self->SetControllerKeyAssociatedWithAction(GO_RIGHT,                          14, JOYSTICK);
		IF_BTN_IN_RANGE(13)
			self->SetControllerKeyAssociatedWithAction(GO_FORWARD,                        13, JOYSTICK);
		IF_BTN_IN_RANGE(12)
		IF_BTN_IN_RANGE(11)
			self->SetControllerKeyAssociatedWithAction(PED_LOOKBEHIND,                    11, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(TOGGLE_SUBMISSIONS,                11, JOYSTICK);
		IF_BTN_IN_RANGE(10)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_HORN,                      10, JOYSTICK);
		IF_BTN_IN_RANGE(9)
			self->SetControllerKeyAssociatedWithAction(CAMERA_CHANGE_VIEW_ALL_SITUATIONS,  9, JOYSTICK);
		IF_BTN_IN_RANGE(8)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_HANDBRAKE,                  8, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_LOCK_TARGET,                    8, JOYSTICK);
		IF_BTN_IN_RANGE(7)
			self->SetControllerKeyAssociatedWithAction(PED_CENTER_CAMERA_BEHIND_PLAYER,    7, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(VEHICLE_CHANGE_RADIO_STATION,       7, JOYSTICK);
		IF_BTN_IN_RANGE(6)
			self->SetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_RIGHT,             6, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(VEHICLE_LOOKRIGHT,                  6, JOYSTICK);
		IF_BTN_IN_RANGE(5)
			self->SetControllerKeyAssociatedWithAction(PED_CYCLE_WEAPON_LEFT,              5, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(VEHICLE_LOOKLEFT,                   5, JOYSTICK);
		/*******************************************************************************************/
		IF_BTN_IN_RANGE(4)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_ENTER_EXIT,                 4, JOYSTICK);
		IF_BTN_IN_RANGE(3)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_BRAKE,                      3, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_JUMPING,                        3, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_IN,                 3, JOYSTICK);
		IF_BTN_IN_RANGE(2)
			self->SetControllerKeyAssociatedWithAction(VEHICLE_ACCELERATE,                 2, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_SPRINT,                         2, JOYSTICK);
			self->SetControllerKeyAssociatedWithAction(PED_SNIPER_ZOOM_OUT,                2, JOYSTICK);
		IF_BTN_IN_RANGE(1)
			self->SetControllerKeyAssociatedWithAction(PED_FIREWEAPON,                     1, JOYSTICK);
#ifdef BIND_VEHICLE_FIREWEAPON
			self->SetControllerKeyAssociatedWithAction(VEHICLE_FIREWEAPON,                 1, JOYSTICK);
#endif
		/*******************************************************************************************/
		}
	}
}
#undef IF_BTN_IN_RANGE
void
LoadPathSplines(CCamera*self,int file)
{
	bool reading = true;
	char c, token[32] = { 0 };
	int i, j, n;

	n = 0;

	ClearPathSplines(self);

	self->m_bStartingSpline = false;

	i = 0;
	j = 0;
	while(reading){
		CFileMgr::Read(file, &c, 1);
		if(IsOneOf(c, '+', '-', '.',
		              '0', '1', '2', '3', '4',
		              '5', '6', '7', '8', '9',
		              'e', 'E')){
			token[n++] = c;
		}else switch(c){
		case '\0':
			reading = false;
			break;

		case ',':
			StorePathValue(self, i, j, token);
			j++;
			memset(token, 0, 32);
			n = 0;
			break;

		case ';':
			StorePathValue(self, i, j, token);
			i++;
			j = 0;
			memset(token, 0, 32);
			n = 0;
		}
	}
}
}
namespace New {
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

void InitDefaultControlConfigJoyPad(CControllerConfigManager*self,uint32 buttons)
{
#ifdef XINPUT
	// No manual bindings for you, honey.
	return;
#endif

	self->m_bFirstCapture = true;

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
		BindJoyButtons(self, aActionsOfPS2Gamepad, buttonMin, btn);
	}
	else
	{
		BindJoyButtons(self, aActionsOfJoypad, buttonMin, btn);
	}
}
#undef IF_BTN_IN_RANGE
// Which value comes next, and the part of its text that was read
struct PathValueReader
{
	int i;
	int j;
	int n;
	char token[32];

	void StartToken(void) { memset(token, 0, 32); n = 0; }
};

static bool
IsPartOfNumber(char c)
{
	return IsOneOf(c, '+', '-', '.',
	                  '0', '1', '2', '3', '4',
	                  '5', '6', '7', '8', '9',
	                  'e', 'E');
}

// false at the end of the text
static bool
TakePathCharacter(CCamera *cam, PathValueReader &reader, char c)
{
	if(IsPartOfNumber(c)){
		reader.token[reader.n++] = c;
		return true;
	}
	if(c == ',' || c == ';'){
		StorePathValue(cam, reader.i, reader.j, reader.token);
		if(c == ','){
			reader.j++;
		}else{
			reader.i++;
			reader.j = 0;
		}
		reader.StartToken();
	}
	return c != '\0';
}

void
LoadPathSplines(CCamera*self,int file)
{
	bool reading = true;
	char c;
	PathValueReader reader;

	reader.i = 0;
	reader.j = 0;
	reader.StartToken();

	ClearPathSplines(self);

	self->m_bStartingSpline = false;

	while(reading){
		CFileMgr::Read(file, &c, 1);
		reading = TakePathCharacter(self, reader, c);
	}
}
}
int main(){std::vector<int>a,b;long n=0;
for(int pad=0;pad<2;pad++)for(uint32 m=0;m<20;m++)for(uint32 k=0;k<25;k++){AllValidWinJoys.m_aJoys[0]={pad?0x3427:1,0x1190};CControllerConfigManager c;c.m_bFirstCapture=false;a.clear();b.clear();lg=&a;ms_padButtonsInited=m;Old::InitDefaultControlConfigJoyPad(&c,k);a.push_back(ms_padButtonsInited);a.push_back(c.m_bFirstCapture);c.m_bFirstCapture=false;lg=&b;ms_padButtonsInited=m;New::InitDefaultControlConfigJoyPad(&c,k);b.push_back(ms_padButtonsInited);b.push_back(c.m_bFirstCapture);if(a!=b){printf("joy differs %u %u\n",m,k);return 1;}n++;}
uint32 s=1;const char al[]="0123456789+-.eE,;,;,; \nxf";long p=0;for(int i=0;i<300000;i++){in="";int run=0;int len=(s=s*1103515245+12345)>>8&63;for(int k=0;k<len;k++){s=s*1103515245+12345;char c=al[(s>>10)%25];if(strchr(",;",c))run=0;else if(++run>30)c=',',run=0;in+=c;}CCamera c;c.m_bStartingSpline=true;a.clear();b.clear();lg=&a;ip=0;Old::LoadPathSplines(&c,0);a.push_back(ip);a.push_back(c.m_bStartingSpline);c.m_bStartingSpline=true;lg=&b;ip=0;New::LoadPathSplines(&c,0);b.push_back(ip);b.push_back(c.m_bStartingSpline);if(a!=b){printf("path differs\n");return 1;}p++;}
printf("same: %ld joypads, %ld paths\n",n,p);}
