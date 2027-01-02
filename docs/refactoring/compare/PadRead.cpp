// The old and the new CPad::Update side by side: every phase of the controller, answers of the library by chance, every call and all that is kept compared. Needs -DGTA_PS2 for the phases; try it with and without GTA_PC_CONTROLS and FIX_BUGS
// settings: FIX_BUGS, GTA_PC_CONTROLS, GTA_PS2
// drawn: src/core/PadRead.cpp a8da82ee6 a1912adb4
// missed: PadRead.cpp:477 `EndDemoMode();` -> `nothing` EndDemoMode();, CPad::Update does the same at its end
// missed: PadRead.cpp:457 `false` -> `true` CGame::bDemoMode = false;, CPad::Update does the same at its end
// missed: EndDemoMode: `true` for `false` in `CGame::bDemoMode = false;`, CPad::Update does the same at its end
// missed: FinishSettingMotors: `` for `!` in `if ( scePadGetState(pad, 0) != scePadStateExecCmd )`, it builds in no setting that holds this line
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
enum{scePadStateDiscon,scePadStateFindPad,scePadStateFindCTP1,scePadStateExecCmd=5,scePadStateStable=6,scePadStateError=7,scePadReqStateComplete=0,scePadReqStateFaild,scePadReqStateBusy,InfoModeCurID=1,InfoModeCurExID,InfoModeIdTable=4};
uint32 ans; uint32 A(uint32 n){ans=ans*1103515245+12345;return (ans>>12)%n;} // the same row of answers for both
int scePadGetState(int p,int s){L(1);L(p);L(s);static const int v[]={0,1,2,2,5,6,6,6,6,7};return v[A(10)];}int scePadGetReqState(int p,int s){L(2);L(p);L(s);return A(3);}int scePadInfoMode(int p,int s,int t,int i){L(3);L(p);L(s);L(t);L(i);return A(3)?(int)A(8):A(2)?0:-1;}int scePadSetMainMode(int p,int s,int a,int b){L(4);L(p);L(s);L(a);L(b);return A(2);}int scePadInfoPressMode(int p,int s){L(5);L(p);L(s);return A(2);}int scePadEnterPressMode(int p,int s){L(6);L(p);L(s);return A(2);}
int scePadRead(int p,int s,unsigned char*r){L(7);L(p);L(s);if(A(4)==0)return 0;for(int i=0;i<32;i++)r[i]=A(256);r[0]=A(4)?0:A(3);if(A(8))r[1]=A(2)?0x73:0x41;return 32;}
struct CControllerState{int b[4];void Clear(){for(int&x:b)x=0;}bool IsAnyButtonPressed(){L(8);return b[0]|b[1];}};
struct CRecordDataForGame{static bool IsPlayingBack(){L(9);return A(5)==0;}};struct CRecordDataForChase{static bool ShouldThisPadBeLeftAlone(int p){L(10);L(p);return A(5)==0;}};struct CTimer{static uint32 GetTimeInMilliseconds(){L(11);return A(9999);}};struct CGame{static bool bDemoMode;};bool CGame::bDemoMode;
struct PadData{enum{HORNHISTORY_SIZE=5};CControllerState NewState,OldState,PCTempKeyState,PCTempJoyState,PCTempMouseState;int16 Phase;bool bHornHistory[HORNHISTORY_SIZE];uint8 iCurrHornHistory;uint32 LastTimeTouched;static bool bObsoleteControllerMessage,bDisplayNoControllerMessage;
 bool GetHorn(){L(12);L(NewState.b[2]);return NewState.b[2]&1;}void ProcessPCSpecificStuff(){L(13);}CControllerState ReconcileTwoControllersInput(const CControllerState&a,const CControllerState&b){CControllerState c;for(int i=0;i<4;i++)c.b[i]=a.b[i]?a.b[i]:b.b[i];return c;}PadData(){}};bool PadData::bObsoleteControllerMessage,PadData::bDisplayNoControllerMessage;
void UpdateNoControllerMessage(PadData*c,int16 s){L(20);L(s);c->bDisplayNoControllerMessage=s!=scePadStateStable;}void ReadDualShock(CControllerState&n,const unsigned char*r,unsigned short p,int t){L(21);L(p);L(t);n.b[0]=A(3)?p:0;n.b[1]=0;n.b[2]=p>>3;}void ChoosePhaseByController(PadData*c,int16 id){L(22);L(id);c->Phase=id==4?40:id==7?50:99;}void UpdateShake(PadData*c,int16 p){L(23);L(p);}void FinishLockRequest(PadData*c,int16 p,int16 n){L(24);L(p);L(n);if(A(3)==0)c->Phase--;else if(A(2))c->Phase=n?n:80;}void AlignMotors(PadData*c,int16 p){L(25);L(p);if(A(2))c->Phase++;}
namespace Old {
struct CPad:PadData{void Update(int16);};
#ifdef GTA_PS2
extern unsigned char act_direct[6];
extern unsigned char act_align[6];
static void
FinishPressureRequest(CPad *pPad, int16 pad)
{
	if (scePadGetReqState(pad, 0)==scePadReqStateFaild) pPad->Phase--;
	if (scePadGetReqState(pad, 0)==scePadReqStateComplete)
	{
		pPad->Phase=80;
	}
}
static void
FinishSettingMotors(CPad *pPad, int16 pad)
{
	if ( scePadGetState(pad, 0) != scePadStateExecCmd )
	{
		pPad->Phase = 99;
	}
}
static void
IgnoreDigitalController(CPad *pPad, int16 pad)
{
	pPad->NewState.Clear();
	if ( pad == 0 )
		CPad::bObsoleteControllerMessage = true;
}
static void
ReadController(CPad *pPad, int16 pad, const unsigned char *rdata)
{
	int rterm_id = 0;
	unsigned short paddata;

	paddata = (unsigned short) ( 0xffff ^ ((rdata[2]<<8)|rdata[3]) );
	rterm_id = (rdata[1]);

	if ( (rterm_id>>4) == 7 ) // DUALSHOCK
	{
		if (!CRecordDataForGame::IsPlayingBack() && !CRecordDataForChase::ShouldThisPadBeLeftAlone(pad))
		{
			ReadDualShock(pPad->NewState, rdata, paddata, rterm_id);
		}
	}
	else if ( (rterm_id>>4) == 4 ) // Controller (digital)
	{
		IgnoreDigitalController(pPad, pad);
	}
}
#endif

static void
RememberHorn(CPad *controller)
{
	if ( ++controller->iCurrHornHistory >= CPad::HORNHISTORY_SIZE )
		controller->iCurrHornHistory = 0;

	controller->bHornHistory[controller->iCurrHornHistory] = controller->GetHorn();
}

void CPad::Update(int16 pad)
{
	OldState = NewState;

#ifdef GTA_PS2
	if(pad != 0)
		bObsoleteControllerMessage = false;

	//int iPressureBtn;
	int i;
	int16 id;
	int16 ext_id=0;
	int16 state;
	unsigned short tpad;
	unsigned char rdata[32];

	state = scePadGetState(pad, 0);

	switch(Phase)
	{
	case 0:
		if (state != scePadStateStable && state != scePadStateFindCTP1)
			break;
		id = scePadInfoMode(pad, 0, InfoModeCurID, 0);
		if (id==0) break;

		ext_id = scePadInfoMode(pad, 0, InfoModeCurExID, 0);
		if (ext_id>0) id = ext_id;

		ChoosePhaseByController(this, id);
		break;

		// Analog Controller (old dualshock)
	case 40: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(pad, 0, InfoModeIdTable, -1)==0)
		{
			Phase = 99;
			break;
		}
		Phase++;

	case 41: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(pad, 0, 1, 3)==1) Phase++;
		break;

	case 42: // Analog controller: Check state of previous request
		FinishLockRequest(this, pad, 0);
		break;

		// DualShock 2 Controller
	case 50: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(pad, 0, InfoModeIdTable, -1)==0)
		{
			Phase = 99;
			break;
		}
		Phase++;

	case 51: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(pad, 0, 1, 3)==1) Phase++;
		break;

	case 52: // Analog controller: Check state of previous request
		FinishLockRequest(this, pad, 70);
		break;

	case 70: // DualShock 2 check pressure sensitive possible
		if (scePadInfoPressMode(pad, 0)==1)
		{
			Phase = 76;
			break;
		}
		Phase = 99;
		break;

	case 76: // DualShock2 enable pressure sensitive mode (asynchronous function)
		if (scePadEnterPressMode(pad, 0)==1) Phase++;
		break;

	case 77: // Dualshock2 check status of request pressure sensitive mode
		FinishPressureRequest(this, pad);
		break;

		// DualShock 2 Controller
	case 80: // Set motors
		AlignMotors(this, pad);
		break;


	case 81:
		FinishSettingMotors(this, pad);

		break;

	default:
		if ( state == scePadStateError ) break;

		if ( state == scePadStateStable || state == scePadStateFindCTP1 )
		{
			UpdateShake(this, pad);

			if (scePadRead( pad, 0, rdata )==0)
			{
				NewState.Clear();
				break;
			}

			if ((rdata[0] == 0))
			{
				ReadController(this, pad, rdata);

				if ( NewState.IsAnyButtonPressed() )
					LastTimeTouched = CTimer::GetTimeInMilliseconds();

				break;
			}

			RememberHorn(this);
			NewState.Clear();
			return;
		}
		break;
	}

	if ( pad == 0 )
	{
		UpdateNoControllerMessage(this, state);
	}

	RememberHorn(this);

	if ( !bDisplayNoControllerMessage )
		CGame::bDemoMode = false;
#endif

#ifdef GTA_PC_CONTROLS
#if (defined GTA_PS2 || defined FIX_BUGS)
	if (!CRecordDataForGame::IsPlayingBack() && !CRecordDataForChase::ShouldThisPadBeLeftAlone(pad))
#endif
	{
		NewState = ReconcileTwoControllersInput(PCTempKeyState, PCTempJoyState);
		NewState = ReconcileTwoControllersInput(PCTempMouseState, NewState);
	}

	PCTempJoyState.Clear();
	PCTempKeyState.Clear();
	PCTempMouseState.Clear();

	ProcessPCSpecificStuff();
#endif

	RememberHorn(this);


	if ( !bDisplayNoControllerMessage )
		CGame::bDemoMode = false;
}
}
namespace New {
struct CPad:PadData{void Update(int16);};
// NEW CODE: above stand the stand-ins, below the words of the draft
#ifdef GTA_PS2
extern unsigned char act_direct[6];
extern unsigned char act_align[6];
static void
FinishPressureRequest(CPad *pPad, int16 pad)
{
	if (scePadGetReqState(pad, 0)==scePadReqStateFaild) pPad->Phase--;
	if (scePadGetReqState(pad, 0)==scePadReqStateComplete)
	{
		pPad->Phase=80;
	}
}
static void
FinishSettingMotors(CPad *pPad, int16 pad)
{
	if ( scePadGetState(pad, 0) != scePadStateExecCmd )
	{
		pPad->Phase = 99;
	}
}
static void
IgnoreDigitalController(CPad *pPad, int16 pad)
{
	pPad->NewState.Clear();
	if ( pad == 0 )
		CPad::bObsoleteControllerMessage = true;
}
static void
ReadController(CPad *pPad, int16 pad, const unsigned char *rdata)
{
	int rterm_id = 0;
	unsigned short paddata;

	paddata = (unsigned short) ( 0xffff ^ ((rdata[2]<<8)|rdata[3]) );
	rterm_id = (rdata[1]);

	if ( (rterm_id>>4) == 7 ) // DUALSHOCK
	{
		if (!CRecordDataForGame::IsPlayingBack() && !CRecordDataForChase::ShouldThisPadBeLeftAlone(pad))
		{
			ReadDualShock(pPad->NewState, rdata, paddata, rterm_id);
		}
	}
	else if ( (rterm_id>>4) == 4 ) // Controller (digital)
	{
		IgnoreDigitalController(pPad, pad);
	}
}
#endif

static void
RememberHorn(CPad *controller)
{
	if ( ++controller->iCurrHornHistory >= CPad::HORNHISTORY_SIZE )
		controller->iCurrHornHistory = 0;

	controller->bHornHistory[controller->iCurrHornHistory] = controller->GetHorn();
}

#ifdef GTA_PS2
static void
RecogniseController(CPad *pPad, int16 pad, int16 state)
{
	if (state != scePadStateStable && state != scePadStateFindCTP1)
		return;
	int16 id = scePadInfoMode(pad, 0, InfoModeCurID, 0);
	if (id==0) return;

	int16 ext_id = scePadInfoMode(pad, 0, InfoModeCurExID, 0);
	if (ext_id>0) id = ext_id;

	ChoosePhaseByController(pPad, id);
}

// Request Lock analog mode (asynchronous)
static void
RequestLock(CPad *pPad, int16 pad)
{
	if (scePadSetMainMode(pad, 0, 1, 3)==1) pPad->Phase++;
}

// Analog Contoller check valid (otherwise fail phase)
static void
CheckAndRequestLock(CPad *pPad, int16 pad)
{
	if (scePadInfoMode(pad, 0, InfoModeIdTable, -1)==0)
	{
		pPad->Phase = 99;
		return;
	}
	pPad->Phase++;
	RequestLock(pPad, pad);
}

// true: the controller was in one of these phases
static bool
LockAnalogMode(CPad *pPad, int16 pad)
{
	switch(pPad->Phase)
	{
	case 40: // Analog Controller (old dualshock)
	case 50: // DualShock 2 Controller
		CheckAndRequestLock(pPad, pad);
		return true;
	case 41:
	case 51:
		RequestLock(pPad, pad);
		return true;
	case 42: // Analog controller: Check state of previous request
		FinishLockRequest(pPad, pad, 0);
		return true;
	case 52: // Analog controller: Check state of previous request
		FinishLockRequest(pPad, pad, 70);
		return true;
	default:
		return false;
	}
}

static void
ChoosePhaseByPressure(CPad *pPad, int16 pad)
{
	pPad->Phase = scePadInfoPressMode(pad, 0)==1 ? 76 : 99;
}

static void
RequestPressure(CPad *pPad, int16 pad)
{
	if (scePadEnterPressMode(pad, 0)==1) pPad->Phase++;
}

// true: the controller was in one of these phases
static bool
SetUpPressureAndMotors(CPad *pPad, int16 pad)
{
	switch(pPad->Phase)
	{
	case 70: // DualShock 2 check pressure sensitive possible
		ChoosePhaseByPressure(pPad, pad);
		return true;
	case 76: // DualShock2 enable pressure sensitive mode (asynchronous function)
		RequestPressure(pPad, pad);
		return true;
	case 77: // Dualshock2 check status of request pressure sensitive mode
		FinishPressureRequest(pPad, pad);
		return true;
	case 80: // Set motors
		AlignMotors(pPad, pad);
		return true;
	case 81:
		FinishSettingMotors(pPad, pad);
		return true;
	default:
		return false;
	}
}

// false: what was read is no good, and the update ends here
static bool
ReadReadyController(CPad *pPad, int16 pad, int16 state)
{
	unsigned char rdata[32];

	if ( state != scePadStateStable && state != scePadStateFindCTP1 )
		return true;

	UpdateShake(pPad, pad);

	if (scePadRead( pad, 0, rdata )==0)
	{
		pPad->NewState.Clear();
		return true;
	}

	if ((rdata[0] == 0))
	{
		ReadController(pPad, pad, rdata);

		if ( pPad->NewState.IsAnyButtonPressed() )
			pPad->LastTimeTouched = CTimer::GetTimeInMilliseconds();

		return true;
	}

	RememberHorn(pPad);
	pPad->NewState.Clear();
	return false;
}

static bool
PassPhase(CPad *pPad, int16 pad, int16 state)
{
	if (pPad->Phase == 0)
	{
		RecogniseController(pPad, pad, state);
		return true;
	}
	if (LockAnalogMode(pPad, pad) || SetUpPressureAndMotors(pPad, pad))
		return true;
	return ReadReadyController(pPad, pad, state);
}

static void
EndDemoMode(void)
{
	if ( !CPad::bDisplayNoControllerMessage )
		CGame::bDemoMode = false;
}

// false: the update ends here
static bool
UpdateFromPS2Controller(CPad *pPad, int16 pad)
{
	if(pad != 0)
		CPad::bObsoleteControllerMessage = false;

	int16 state = scePadGetState(pad, 0);

	if (!PassPhase(pPad, pad, state))
		return false;

	if ( pad == 0 )
		UpdateNoControllerMessage(pPad, state);

	RememberHorn(pPad);

	EndDemoMode();
	return true;
}
#endif

void CPad::Update(int16 pad)
{
	OldState = NewState;

#ifdef GTA_PS2
	if (!UpdateFromPS2Controller(this, pad))
		return;
#endif

#ifdef GTA_PC_CONTROLS
#if (defined GTA_PS2 || defined FIX_BUGS)
	if (!CRecordDataForGame::IsPlayingBack() && !CRecordDataForChase::ShouldThisPadBeLeftAlone(pad))
#endif
	{
		NewState = ReconcileTwoControllersInput(PCTempKeyState, PCTempJoyState);
		NewState = ReconcileTwoControllersInput(PCTempMouseState, NewState);
	}

	PCTempJoyState.Clear();
	PCTempKeyState.Clear();
	PCTempMouseState.Clear();

	ProcessPCSpecificStuff();
#endif

	RememberHorn(this);


	if ( !bDisplayNoControllerMessage )
		CGame::bDemoMode = false;
}
}
// END OF NEW
int main(){const int n=2000000;static Old::CPad o;static New::CPad w;PadData&d=o;memset((void*)&d,0,sizeof d);static const int16 ph[]={0,40,41,42,50,51,52,70,76,77,80,81,99,1,39,43,78,79,82,-1};std::vector<uint32>a,b;for(int k=0;k<n;k++){if(R(4)==0)d.Phase=ph[R(20)];for(CControllerState*s:{&d.PCTempKeyState,&d.PCTempJoyState,&d.PCTempMouseState})for(int&x:s->b)x=R(3)?0:R(9);if(R(9)==0){int a=R(4);d.NewState.b[a]=R(7);}static_cast<PadData&>(w)=d;int16 p=R(2);uint32 s=R(1<<20);bool ob=R(2),no=R(2),demo=R(2);
 PadData*q[]={&o,&w};for(int i=0;i<2;i++){std::vector<uint32>&l=i?b:a;l.clear();lg=&l;ans=s;PadData::bObsoleteControllerMessage=ob;PadData::bDisplayNoControllerMessage=no;CGame::bDemoMode=demo;if(i)w.Update(p);else o.Update(p);L(PadData::bObsoleteControllerMessage|PadData::bDisplayNoControllerMessage<<1|CGame::bDemoMode<<2);PadData&x=*q[i];for(CControllerState*c:{&x.NewState,&x.OldState,&x.PCTempKeyState,&x.PCTempJoyState,&x.PCTempMouseState})for(int v:c->b)L(v);L(x.Phase);L(x.iCurrHornHistory);L(x.LastTimeTouched);for(bool h:x.bHornHistory)L(h);}
 if(a!=b){printf("differs at update %d\n",k);return 1;}}printf("same: %d updates\n",n);}
