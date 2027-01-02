// The old and the new RenderPickUpText side by side: same messages, and every call of the font compared
// drawn: src/control/PickupText.cpp a8da82ee6 5e6ae4aa7
// missed: SetFontOfPickupMessage: ` >= ` for ` > ` in `if (fScaleX > MAX_SCALE) fScaleX = MAX_SCALE;`, with equal numbers both ways give the same
// missed: SetFontOfPickupMessage: ` >= ` for ` > ` in `if (fScaleY > MAX_SCALE) fScaleY = MAX_SCALE;`, with equal numbers both ways give the same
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
enum eWeaponType{W0,WEAPONTYPE_TOTALWEAPONS=13}; struct CVector2D{float x,y;}; struct CRGBA{uint8 red,green,blue,alpha;CRGBA(){}CRGBA(uint8 a,uint8 b,uint8 c,uint8 d):red(a),green(b),blue(c),alpha(d){}};
struct tPickupMessage{CVector2D m_pos;eWeaponType m_weaponType;CVector2D m_dist;CRGBA m_color;uint8 m_bOutOfStock:1;uint8 m_quantity;};
#define SCREEN_SCALE_X(a) ((a)*1.5f)
#define SCREEN_SCALE_Y(a) ((a)*1.25f)
#define SCREEN_WIDTH 640.0f
#define FONT_BANK 0
struct CFont{static void SetPropOn(){L(1);}static void SetBackgroundOff(){L(2);}static void SetScale(float a,float b){L(3);F(a);F(b);}static void SetCentreOn(){L(4);}static void SetCentreSize(float a){L(5);F(a);}static void SetJustifyOff(){L(6);}static void SetColor(CRGBA c){L(7);L(c.red);L(c.green);L(c.blue);L(c.alpha);}static void SetBackGroundOnlyTextOff(){L(8);}static void SetFontStyle(int a){L(9);L(a);}static void PrintString(float x,float y,wchar*s){L(10);F(x);F(y);for(;*s;s++)L(*s);}};
wchar made[16]; struct{wchar*Get(const char*k){L(11);S(k);static wchar t[64][16];int h=0;for(const char*c=k;*c;c++)h=(h*31+*c)&63;int i=0;for(;k[i];i++)t[h][i]=k[i];t[h][i]=0;return t[h];}}TheText;
char gString[256];wchar gUString[256];void AsciiToUnicode(const char*a,wchar*b){while((*b++=*a++));}
struct CWorld{struct P{int m_nCollectedPackages;};static P Players[2];static int PlayerInFocus;};CWorld::P CWorld::Players[2]={{5},{77}};int CWorld::PlayerInFocus=1;
uint16 CostOfWeapon[16]={1,20,250,800,1500,3000,5000,10000,25000,25000,2000,2000,0,50000,0,3000};
#define NUMPICKUPMESSAGES 16
int16 N_;tPickupMessage M_[NUMPICKUPMESSAGES];
namespace Old {
struct CPickups{static int16&NumMessages;static tPickupMessage(&aMessages)[NUMPICKUPMESSAGES];static void RenderPickUpText();};int16&CPickups::NumMessages=N_;tPickupMessage(&CPickups::aMessages)[NUMPICKUPMESSAGES]=M_;

static void
SetFontOfPickupMessage(const tPickupMessage &message)
{
	CFont::SetPropOn();
	CFont::SetBackgroundOff();

	const float MAX_SCALE = 1.0f;

	float fScaleY = message.m_dist.y / 100.0f;
	if (fScaleY > MAX_SCALE) fScaleY = MAX_SCALE;

	float fScaleX = message.m_dist.x / 100.0f;
	if (fScaleX > MAX_SCALE) fScaleX = MAX_SCALE;

#ifdef FIX_BUGS
	CFont::SetScale(SCREEN_SCALE_X(fScaleX), SCREEN_SCALE_Y(fScaleY));
#else
	CFont::SetScale(fScaleX, fScaleY);
#endif
	CFont::SetCentreOn();
	CFont::SetCentreSize(SCREEN_WIDTH);
	CFont::SetJustifyOff();

	CFont::SetColor(CRGBA(message.m_color.red, message.m_color.green, message.m_color.blue, message.m_color.alpha));
	CFont::SetBackGroundOnlyTextOff();
	CFont::SetFontStyle(FONT_BANK);
}

static wchar *
GetTextOfWeaponPrice(const tPickupMessage &message)
{
	wchar *strToPrint;
	if (message.m_bOutOfStock)
		strToPrint = TheText.Get("STOCK");
	else {
		sprintf(gString, "$%d", CostOfWeapon[message.m_weaponType]);
		AsciiToUnicode(gString, gUString);
		strToPrint = gUString;
	}
	return strToPrint;
}

void
CPickups::RenderPickUpText()
{
	wchar *strToPrint;
	for (int32 i = 0; i < NumMessages; i++) {
		if (aMessages[i].m_quantity <= 39) {
			switch (aMessages[i].m_quantity) // could use some enum maybe
			{
			case 0:
				if (aMessages[i].m_weaponType == WEAPONTYPE_TOTALWEAPONS) { // unreachable code?
					// what is this??
					sprintf(gString, "%d/%d", CWorld::Players[CWorld::PlayerInFocus].m_nCollectedPackages, 2903);
				} else {
					strToPrint = GetTextOfWeaponPrice(aMessages[i]);
				}
				break;
			case 1:
				strToPrint = TheText.Get("SECURI");
				break;
			case 2:
				strToPrint = TheText.Get("MOONBM");
				break;
			case 3:
				strToPrint = TheText.Get("COACH");
				break;
			case 4:
				strToPrint = TheText.Get("FLATBED");
				break;
			case 5:
				strToPrint = TheText.Get("LINERUN");
				break;
			case 6:
				strToPrint = TheText.Get("TRASHM");
				break;
			case 7:
				strToPrint = TheText.Get("PATRIOT");
				break;
			case 8:
				strToPrint = TheText.Get("WHOOPEE");
				break;
			case 9:
				strToPrint = TheText.Get("BLISTA");
				break;
			case 10:
				strToPrint = TheText.Get("MULE");
				break;
			case 11:
				strToPrint = TheText.Get("YANKEE");
				break;
			case 12:
				strToPrint = TheText.Get("BOBCAT");
				break;
			case 13:
				strToPrint = TheText.Get("DODO");
				break;
			case 14:
				strToPrint = TheText.Get("BUS");
				break;
			case 15:
				strToPrint = TheText.Get("RUMPO");
				break;
			case 16:
				strToPrint = TheText.Get("PONY");
				break;
			case 17:
				strToPrint = TheText.Get("SENTINL");
				break;
			case 18:
				strToPrint = TheText.Get("CHEETAH");
				break;
			case 19:
				strToPrint = TheText.Get("BANSHEE");
				break;
			case 20:
				strToPrint = TheText.Get("IDAHO");
				break;
			case 21:
				strToPrint = TheText.Get("INFERNS");
				break;
			case 22:
				strToPrint = TheText.Get("TAXI");
				break;
			case 23:
				strToPrint = TheText.Get("KURUMA");
				break;
			case 24:
				strToPrint = TheText.Get("STRETCH");
				break;
			case 25:
				strToPrint = TheText.Get("PEREN");
				break;
			case 26:
				strToPrint = TheText.Get("STINGER");
				break;
			case 27:
				strToPrint = TheText.Get("MANANA");
				break;
			case 28:
				strToPrint = TheText.Get("LANDSTK");
				break;
			case 29:
				strToPrint = TheText.Get("STALION");
				break;
			case 30:
				strToPrint = TheText.Get("BFINJC");
				break;
			case 31:
				strToPrint = TheText.Get("CABBIE");
				break;
			case 32:
				strToPrint = TheText.Get("ESPERAN");
				break;
			case 33:
				strToPrint = TheText.Get("FIRETRK");
				break;
			case 34:
				strToPrint = TheText.Get("AMBULAN");
				break;
			case 35:
				strToPrint = TheText.Get("ENFORCR");
				break;
			case 36:
				strToPrint = TheText.Get("FBICAR");
				break;
			case 37:
				strToPrint = TheText.Get("RHINO");
				break;
			case 38:
				strToPrint = TheText.Get("BARRCKS");
				break;
			case 39:
				strToPrint = TheText.Get("POLICAR");
				break;
			default:
				break;
			}
		}
		SetFontOfPickupMessage(aMessages[i]);
		CFont::PrintString(aMessages[i].m_pos.x, aMessages[i].m_pos.y, strToPrint);
	}
	NumMessages = 0;
}
}
namespace New {
struct CPickups{static int16&NumMessages;static tPickupMessage(&aMessages)[NUMPICKUPMESSAGES];static void RenderPickUpText();};int16&CPickups::NumMessages=N_;tPickupMessage(&CPickups::aMessages)[NUMPICKUPMESSAGES]=M_;
// NEW CODE: above stand the stand-ins, below the words of the draft

static void
SetFontOfPickupMessage(const tPickupMessage &message)
{
	CFont::SetPropOn();
	CFont::SetBackgroundOff();

	const float MAX_SCALE = 1.0f;

	float fScaleY = message.m_dist.y / 100.0f;
	if (fScaleY > MAX_SCALE) fScaleY = MAX_SCALE;

	float fScaleX = message.m_dist.x / 100.0f;
	if (fScaleX > MAX_SCALE) fScaleX = MAX_SCALE;

#ifdef FIX_BUGS
	CFont::SetScale(SCREEN_SCALE_X(fScaleX), SCREEN_SCALE_Y(fScaleY));
#else
	CFont::SetScale(fScaleX, fScaleY);
#endif
	CFont::SetCentreOn();
	CFont::SetCentreSize(SCREEN_WIDTH);
	CFont::SetJustifyOff();

	CFont::SetColor(CRGBA(message.m_color.red, message.m_color.green, message.m_color.blue, message.m_color.alpha));
	CFont::SetBackGroundOnlyTextOff();
	CFont::SetFontStyle(FONT_BANK);
}

static wchar *
GetTextOfWeaponPrice(const tPickupMessage &message)
{
	wchar *strToPrint;
	if (message.m_bOutOfStock)
		strToPrint = TheText.Get("STOCK");
	else {
		sprintf(gString, "$%d", CostOfWeapon[message.m_weaponType]);
		AsciiToUnicode(gString, gUString);
		strToPrint = gUString;
	}
	return strToPrint;
}

// The name of the car that a message asks for, by its m_quantity
static const char *const aCarKeys[] = {
	nil,
	"SECURI",
	"MOONBM",
	"COACH",
	"FLATBED",
	"LINERUN",
	"TRASHM",
	"PATRIOT",
	"WHOOPEE",
	"BLISTA",
	"MULE",
	"YANKEE",
	"BOBCAT",
	"DODO",
	"BUS",
	"RUMPO",
	"PONY",
	"SENTINL",
	"CHEETAH",
	"BANSHEE",
	"IDAHO",
	"INFERNS",
	"TAXI",
	"KURUMA",
	"STRETCH",
	"PEREN",
	"STINGER",
	"MANANA",
	"LANDSTK",
	"STALION",
	"BFINJC",
	"CABBIE",
	"ESPERAN",
	"FIRETRK",
	"AMBULAN",
	"ENFORCR",
	"FBICAR",
	"RHINO",
	"BARRCKS",
	"POLICAR",
};

static void
FindTextOfMessage(const tPickupMessage &message, wchar *&strToPrint)
{
	if (message.m_quantity == 0) {
		if (message.m_weaponType == WEAPONTYPE_TOTALWEAPONS) { // unreachable code?
			// what is this??
			sprintf(gString, "%d/%d", CWorld::Players[CWorld::PlayerInFocus].m_nCollectedPackages, 2903);
		} else {
			strToPrint = GetTextOfWeaponPrice(message);
		}
	} else if (message.m_quantity < ARRAY_SIZE(aCarKeys)) {
		strToPrint = TheText.Get(aCarKeys[message.m_quantity]);
	}
}

void
CPickups::RenderPickUpText()
{
	wchar *strToPrint;
	for (int32 i = 0; i < NumMessages; i++) {
		FindTextOfMessage(aMessages[i], strToPrint);
		SetFontOfPickupMessage(aMessages[i]);
		CFont::PrintString(aMessages[i].m_pos.x, aMessages[i].m_pos.y, strToPrint);
	}
	NumMessages = 0;
}
}
// END OF NEW
int main(){const int n=100000;int16 had;for(int k=0;k<n;k++){N_=R(NUMPICKUPMESSAGES+1);for(int i=0;i<N_;i++){tPickupMessage&m=M_[i];m.m_pos.x=R(640);m.m_pos.y=R(480);m.m_weaponType=(eWeaponType)R(14);m.m_dist.x=R(9)==0?100:R(200);m.m_dist.y=R(9)==0?100:R(200);{uint8 c[4];for(uint8&x:c)x=R(256);m.m_color=CRGBA(c[0],c[1],c[2],c[3]);}m.m_bOutOfStock=R(3)==0;m.m_quantity=R(3)?R(44):R(2)?0:R(256);
 if(i==0&&(m.m_quantity>39||(m.m_quantity==0&&m.m_weaponType==13)))m.m_quantity=k%39+1;} // the first message has to find a text: without one the old code reads an unset value, too
 had=N_;std::vector<uint32>a,b;gString[0]=0;gUString[0]=0;lg=&a;Old::CPickups::RenderPickUpText();S(gString);L(N_);N_=had;gString[0]=0;gUString[0]=0;lg=&b;New::CPickups::RenderPickUpText();S(gString);L(N_);if(a!=b){printf("differs at try %d\n",k);return 1;}}printf("same: %d screens\n",n);}
