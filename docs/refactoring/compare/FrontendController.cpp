// The old and the new CMenuManager::PrintController side by side: every kind of controller and some that don't exist, every setup, on foot and in a car; each call with all its numbers compared
// settings: GAMEPAD_MENU, ASPECT_RATIO_SCALE
// not compared under: PS2_MENU, with it the file holds none of these functions
// missed: CMenuManager::PrintController: `;` for `return;` in `return;`, every mode stands in the table once, so no second row is printed
// missed: FindTextMove: ` <= ` for ` < ` in `if (type < 0 || type >= ARRAY_SIZE(aTextMoves))`, the row of type 0 holds only zeros, which is the same answer
// missed: FindArrowsSprite: `` for `!` in `bool blink = (CTimer::GetTimeInMillisecondsPauseMode() & 0x400) != 0;`, it does not build where this half is compiled, and the other setting leaves it out
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint16_t wchar; typedef uint8 bool8;
#define nil nullptr
#define ARRAY_SIZE(a) (sizeof(a)/sizeof(*(a)))
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);} void S(const char*s){uint32 h=5;for(;*s;s++)h=h*33+*s;L(h);}
#define DEFAULT_SCREEN_WIDTH (640)
#define SMALLESTTEXT_X_SCALE 0.4f
#define SMALLESTTEXT_Y_SCALE 0.6f
#define SCREEN_WIDTH screen[0]
float screen[2];
#define SCALE_AND_CENTER_X(x) ((x)*screen[0]/640.0f+screen[1])
#define SCREEN_SCALE_X(x) ((x)*screen[0]/640.0f)
#define SCREEN_SCALE_Y(y) ((y)*screen[1]/448.0f)
#define FONT_LOCALE(f) (f)
enum{FONT_BANK=3};enum{FE_CONTROLLER,FE_CONTROLLERSH,FE_ARROWS1,FE_ARROWS2,FE_ARROWS3,FE_ARROWS4,NUM_FE_SPRITES};
struct CRGBA{uint8 r,g,b,a;CRGBA(int x,int y,int z,int w):r(x),g(y),b(z),a(w){}};void C(const CRGBA&c){L(c.r);L(c.g);L(c.b);L(c.a);}
struct CSprite2d{int id;void Draw(float x,float y,float w,float h,const CRGBA&c){L(1);L(id);F(x);F(y);F(w);F(h);C(c);}};
uint32 now;struct CTimer{static uint32 GetTimeInMillisecondsPauseMode(){return now;}};struct CPad{int16 Mode;static CPad*GetPad(int i){static CPad p[2];return &p[i];}};
struct CFont{static void SetFontStyle(int s){L(2);L(s);}static void SetScale(float x,float y){L(3);F(x);F(y);}static void SetDropColor(const CRGBA&c){L(4);C(c);}static void SetDropShadowPosition(int p){L(5);L(p);}static void SetColor(const CRGBA&c){L(6);C(c);}static void SetWrapx(float x){L(7);F(x);}static void SetRightJustifyOn(){L(8);}static void SetJustifyOn(){L(9);}static void PrintString(float x,float y,const char*t){L(10);F(x);F(y);S(t);}};
struct{const char*Get(const char*k){return k;}}TheText;
namespace Old {
struct CMenuManager{enum{CONTROLLER_DUALSHOCK2=0,CONTROLLER_DUALSHOCK3,CONTROLLER_DUALSHOCK4,CONTROLLER_XBOX360,CONTROLLER_XBOXONE,CONTROLLER_NINTENDO_SWITCH};static int8 m_PrefsControllerType,m_DisplayControllerOnFoot;CSprite2d m_aFrontEndSprites[NUM_FE_SPRITES];int FadeIn(int a){return a-5;}float StretchX(float x){return x*screen[0]/640;}float StretchY(float y){return y*screen[1]/447;}void PrintController(void);};int8 CMenuManager::m_PrefsControllerType,CMenuManager::m_DisplayControllerOnFoot;CMenuManager FrontEndMenuManager;
#ifdef ASPECT_RATIO_SCALE
#define MENU_X_LEFT_ALIGNED(x) SCALE_AND_CENTER_X(x)
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)
#else
#define MENU_X_LEFT_ALIGNED(x) StretchX(x)
#define MENU_X(x) StretchX(x)
#define MENU_Y(y) StretchY(y)
#endif
#ifdef GAMEPAD_MENU
// The texts beside the buttons of a player on foot, for each setup of the controller
struct tTextsOnFoot
{
	int16 mode;
	const char *l2;
	const char *l1;
	const char *dpad;
	const char *leftStick;
	const char *select;
	const char *start;
	const char *r2;
	const char *r1;
	const char *square;
	const char *triangle;
	const char *circle;
	const char *cross;
	const char *rightStick;
	const char *leaveR3;
	const char *r3;
};

static const tTextsOnFoot aTextsOnFoot[] = {
	{ 0, "FEC_CWL", "FEC_LOF", "FEC_MOV", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_ENV", "FEC_ATT", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 1, "FEC_CWL", "FEC_LOF", "FEC_CAM", "FEC_MOV", "FEC_NA", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_ENV", "FEC_ATT", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 2, "FEC_CWL", "FEC_ENV", "FEC_MOV", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_LOF", "FEC_RUN", "FEC_ATT", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 3, "FEC_CWL", "FEC_TAR", "FEC_NA", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_ATT", "FEC_JUM", "FEC_ENV", "FEC_LOF", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
};

// The texts beside the buttons of a player in a car, for each setup of the controller
struct tTextsInCar
{
	int16 mode;
	const char *l2;
	const char *l1;
	const char *dpad;
	const char *leftStick;
	const char *l3;
	const char *select;
	const char *start;
	const char *r2;
	const char *r1;
	const char *square;
	const char *triangle;
	const char *circle;
	const char *cross;
	const char *rightStick;
	const char *r3;
};

static const tTextsInCar aTextsInCar[] = {
	{ 0, "FEC_LL", "FEC_RSC", "FEC_VES", "FEC_VES", "FEC_HO3", "FEC_CAM", "FEC_PAU", "FEC_LR", "FEC_HAB", "FEC_BRA", "FEC_EXV", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 1, "FEC_LL", "FEC_HOR", "FEC_CAM", "FEC_VES", "FEC_NA", "FEC_RSC", "FEC_PAU", "FEC_LR", "FEC_HAB", "FEC_BRA", "FEC_EXV", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 2, "FEC_LL", "FEC_EXV", "FEC_VES", "FEC_VES", "FEC_RS3", "FEC_CAM", "FEC_PAU", "FEC_LR", "FEC_HOR", "FEC_BRA", "FEC_HAB", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 3, "FEC_LL", "FEC_HAB", "FEC_TUC", "FEC_VES", "FEC_HO3", "FEC_CAM", "FEC_PAU", "FEC_LR", "FEC_CAW", "FEC_SMT", "FEC_EXV", "FEC_RSC", "FEC_NA", "FEC_ACC", "FEC_BRA" },
};

void
CMenuManager::PrintController(void)
{
	const float scale = 0.9f;
	const float CONTROLLER_SIZE_X = 235.2f;
	const float CONTROLLER_SIZE_Y = 175.2f;
	const float CONTROLLER_POS_X = (DEFAULT_SCREEN_WIDTH - CONTROLLER_SIZE_X) / 2.0f;
	const float CONTROLLER_POS_Y = 160.0f;

	float centerX = CONTROLLER_POS_X + CONTROLLER_SIZE_X / 2;
	float centerY = CONTROLLER_POS_Y + CONTROLLER_SIZE_Y / 2;

#define X(f) ((f)*scale + centerX)
#define Y(f) ((f)*scale + centerY)

	m_aFrontEndSprites[FE_CONTROLLERSH].Draw(MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X((CONTROLLER_SIZE_X + 4.8f) * scale), MENU_Y((CONTROLLER_SIZE_Y + 4.8f) * scale), CRGBA(0, 0, 0, 255));
	m_aFrontEndSprites[FE_CONTROLLER].Draw(MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), CRGBA(255, 255, 255, 255));
	if (m_DisplayControllerOnFoot) {
		if (CTimer::GetTimeInMillisecondsPauseMode() & 0x400)
			m_aFrontEndSprites[FE_ARROWS1].Draw(MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), CRGBA(255, 255, 255, 255));
		else
			m_aFrontEndSprites[FE_ARROWS3].Draw(MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), CRGBA(255, 255, 255, 255));
	} else {
		if (CTimer::GetTimeInMillisecondsPauseMode() & 0x400)
			m_aFrontEndSprites[FE_ARROWS2].Draw(MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), CRGBA(255, 255, 255, 255));
		else
			m_aFrontEndSprites[FE_ARROWS4].Draw(MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), CRGBA(255, 255, 255, 255));
	}

	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE * scale), MENU_Y(SMALLESTTEXT_Y_SCALE * scale)); // X

	// CFont::SetColor(CRGBA(128, 128, 128, FadeIn(255)));
	CFont::SetDropColor(CRGBA(0, 0, 0, FadeIn(255)));
	CFont::SetDropShadowPosition(1);
	CFont::SetColor(CRGBA(255, 255, 255, FadeIn(255)));
	CFont::SetWrapx(SCREEN_WIDTH);

	float TEXT_L2_X = 50.0f + CONTROLLER_POS_X - centerX, TEXT_L2_Y = -14.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_L1_X = -4.0f + CONTROLLER_POS_X - centerX, TEXT_L1_Y = 25.0f + CONTROLLER_POS_Y - centerY, TEXT_L1_Y_VEH = 3.0f + TEXT_L1_Y;
	float TEXT_DPAD_X = -4.0f + CONTROLLER_POS_X - centerX, TEXT_DPAD_Y = 65.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_LSTICK_X = -4.0f + CONTROLLER_POS_X - centerX, TEXT_LSTICK_Y = 97.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_SELECT_X = 103.0f + CONTROLLER_POS_X - centerX, TEXT_SELECT_Y = 141.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_START_X = 130.0f + CONTROLLER_POS_X - centerX, TEXT_START_Y = 128.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_R2_X = 184.0F + CONTROLLER_POS_X - centerX, TEXT_R2_Y = -14.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_R1_X = 238.0f + CONTROLLER_POS_X - centerX, TEXT_R1_Y = 25.0f + CONTROLLER_POS_Y - centerY;

	float TEXT_SQUARE_X = 144.0f + CONTROLLER_POS_X - centerX, TEXT_SQUARE_Y = 18.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_TRIANGLE_X = 238.0f + CONTROLLER_POS_X - centerX, TEXT_TRIANGLE_Y = 52.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_CIRCLE_X = 238.0f + CONTROLLER_POS_X - centerX, TEXT_CIRCLE_Y = 65.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_CROSS_X = 238.0f + CONTROLLER_POS_X - centerX, TEXT_CROSS_Y = 78.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_RSTICK_X = 238.0f + CONTROLLER_POS_X - centerX, TEXT_RSTICK_Y = 94.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_R3_X = 238.0f + CONTROLLER_POS_X - centerX, TEXT_R3_Y = 109.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_L3_X = 84.0f + CONTROLLER_POS_X - centerX, TEXT_L3_Y = 162.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_L2R2_X = 74.0f + CONTROLLER_POS_X - centerX, TEXT_L2R2_Y = -6.0f + CONTROLLER_POS_Y - centerY;

	switch (m_PrefsControllerType)
	{
	case CONTROLLER_DUALSHOCK4:
		TEXT_L1_Y += 7.0f;
		TEXT_L1_Y_VEH = TEXT_L1_Y;
		TEXT_R1_Y += 7.0f;
		TEXT_TRIANGLE_Y -= 1.0f;
		TEXT_CIRCLE_Y -= 1.0f;
		TEXT_CROSS_Y -= 1.0f;
		TEXT_RSTICK_Y -= 4.0f;
		TEXT_R3_Y -= 4.0f;
		TEXT_DPAD_Y -= 1.0f;
		TEXT_LSTICK_Y -= 6.0f;
		TEXT_L3_X -= 2.0f;
		break;
	case CONTROLLER_XBOXONE:
		TEXT_L2_X -= 2.0f;
		TEXT_R2_X += 2.0f;
		TEXT_L1_Y += 15.0f;
		TEXT_L1_Y_VEH = TEXT_L1_Y;
		TEXT_R1_Y += 15.0f;
		TEXT_TRIANGLE_Y += 4.0f;
		TEXT_CIRCLE_Y += 4.0f;
		TEXT_CROSS_Y += 4.0f;
		TEXT_RSTICK_Y += 1.0f;
		TEXT_R3_Y += 1.0f;
		TEXT_DPAD_Y += 29.0f;
		TEXT_LSTICK_Y -= 22.0f;
		TEXT_L3_X -= 36.0f;
		TEXT_L2R2_Y += 5.0f;
		TEXT_SELECT_X += 4.0f;
		break;
	case CONTROLLER_XBOX360:
		TEXT_L2_X += 8.0f;
		TEXT_R2_X -= 8.0f;
		TEXT_L1_Y += 15.0f;
		TEXT_L1_Y_VEH = TEXT_L1_Y;
		TEXT_R1_Y += 15.0f;
		TEXT_TRIANGLE_Y += 4.0f;
		TEXT_CIRCLE_Y += 4.0f;
		TEXT_CROSS_Y += 4.0f;
		TEXT_RSTICK_Y += 4.0f;
		TEXT_R3_Y += 4.0f;
		TEXT_DPAD_Y += 30.0f;
		TEXT_LSTICK_Y -= 21.0f;
		TEXT_L3_X -= 36.0f;
		TEXT_L2R2_Y += 5.0f;
		TEXT_SELECT_X += 3.0f;
		break;
	case CONTROLLER_NINTENDO_SWITCH:
		TEXT_L1_Y += 5.0f;
		TEXT_L1_Y_VEH = TEXT_L1_Y;
		TEXT_R1_Y += 5.0f;
		TEXT_TRIANGLE_Y += 3.0f;
		TEXT_CIRCLE_Y += 3.0f;
		TEXT_CROSS_Y += 3.0f;
		TEXT_LSTICK_Y -= 23.0f;
		TEXT_DPAD_Y += 25.0;
		TEXT_RSTICK_Y += 1.0f;
		TEXT_R3_Y += 1.0f;
		break;
	};

	if (m_DisplayControllerOnFoot) {
		for (const tTextsOnFoot &texts : aTextsOnFoot)
			if (texts.mode == CPad::GetPad(0)->Mode) {
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), TheText.Get(texts.l2));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y)), TheText.Get(texts.l1));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), TheText.Get(texts.dpad));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), TheText.Get(texts.leftStick));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), TheText.Get(texts.select));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), TheText.Get(texts.start));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), TheText.Get(texts.r2));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), TheText.Get(texts.r1));
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), TheText.Get(texts.square));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), TheText.Get(texts.triangle));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), TheText.Get(texts.circle));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), TheText.Get(texts.cross));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), TheText.Get(texts.rightStick));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), TheText.Get(texts.leaveR3));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y + 13.0f)), TheText.Get(texts.r3));
				CFont::SetDropShadowPosition(0); // X
				return;
			}

		return;
	} else {
		CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2R2_X)), MENU_Y(Y(TEXT_L2R2_Y)), TheText.Get("FEC_LB"));
		for (const tTextsInCar &carTexts : aTextsInCar)
			if (carTexts.mode == CPad::GetPad(0)->Mode) {
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), TheText.Get(carTexts.l2));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y_VEH)), TheText.Get(carTexts.l1));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), TheText.Get(carTexts.dpad));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), TheText.Get(carTexts.leftStick));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L3_X)), MENU_Y(Y(TEXT_L3_Y)), TheText.Get(carTexts.l3));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), TheText.Get(carTexts.select));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), TheText.Get(carTexts.start));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), TheText.Get(carTexts.r2));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), TheText.Get(carTexts.r1));
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), TheText.Get(carTexts.square));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), TheText.Get(carTexts.triangle));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), TheText.Get(carTexts.circle));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), TheText.Get(carTexts.cross));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), TheText.Get(carTexts.rightStick));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), TheText.Get(carTexts.r3));
				CFont::SetDropShadowPosition(0); // X
				return;
			}

		return;
	}

	CFont::SetDropShadowPosition(0); // X

#undef X
#undef Y
}

#else
// The texts beside the buttons of a player on foot, for each setup of the controller
struct tTextsOnFoot
{
	int16 mode;
	const char *text1;
	const char *text2;
	const char *text3;
	const char *text4;
	const char *text5;
	const char *text6;
	const char *text7;
	const char *text8;
	const char *text9;
	const char *text10;
	const char *text11;
	const char *text12;
	const char *text13;
	const char *text14;
	const char *text15;
};

static const tTextsOnFoot aTextsOnFoot[] = {
	{ 0, "FEC_CWL", "FEC_LOF", "FEC_MOV", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_ENV", "FEC_ATT", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 1, "FEC_CWL", "FEC_LOF", "FEC_CAM", "FEC_MOV", "FEC_NA", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_ENV", "FEC_ATT", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 2, "FEC_CWL", "FEC_ENV", "FEC_MOV", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_LOF", "FEC_RUN", "FEC_ATT", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 3, "FEC_CWL", "FEC_TAR", "FEC_NA", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_LOF", "FEC_RUN", "FEC_ATT", "FEC_FPC", "FEC_LB3", "FEC_R3" },
};

// The texts beside the buttons of a player in a car, for each setup of the controller
struct tTextsInCar
{
	int16 mode;
	const char *text1;
	const char *text2;
	const char *text3;
	const char *text4;
	const char *text5;
	const char *text6;
	const char *text7;
	const char *text8;
	const char *text9;
	const char *text10;
	const char *text11;
	const char *text12;
	const char *text13;
	const char *text14;
	const char *text15;
	const char *text16;
};

static const tTextsInCar aTextsInCar[] = {
	{ 0, "FEC_LL", "FEC_RSC", "FEC_VES", "FEC_VES", "FEC_HO3", "FEC_CAM", "FEC_PAU", "FEC_LB", "FEC_LR", "FEC_HAB", "FEC_BRA", "FEC_EXV", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 1, "FEC_LL", "FEC_HOR", "FEC_CAM", "FEC_VES", "FEC_NA", "FEC_RSC", "FEC_PAU", "FEC_LB", "FEC_LR", "FEC_HAB", "FEC_BRA", "FEC_EXV", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 2, "FEC_LL", "FEC_EXV", "FEC_VES", "FEC_VES", "FEC_RS3", "FEC_CAM", "FEC_PAU", "FEC_LB", "FEC_LR", "FEC_HOR", "FEC_BRA", "FEC_HAB", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 3, "FEC_LL", "FEC_HAB", "FEC_TUC", "FEC_VES", "FEC_HO3", "FEC_CAM", "FEC_PAU", "FEC_LB", "FEC_LR", "FEC_CAW", "FEC_SMT", "FEC_EXV", "FEC_RSC", "FEC_NA", "FEC_ACC", "FEC_BRA" },
};

void
CMenuManager::PrintController(void)
{
	// FIX: Originally this function doesn't have StretchX/Y, everything had constant pixel size (due to screen was abandoned early?)
	//		Also texts and their alignment were very bad, so I tried to make them readable (commented out the original code, and marked the ones I added with X)

	m_aFrontEndSprites[FE_CONTROLLERSH].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(240.0f), MENU_Y(180.0f), CRGBA(0, 0, 0, 255));
	m_aFrontEndSprites[FE_CONTROLLER].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
	if (m_DisplayControllerOnFoot) {
		if (CTimer::GetTimeInMillisecondsPauseMode() & 0x400)
			m_aFrontEndSprites[FE_ARROWS1].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
		else
			m_aFrontEndSprites[FE_ARROWS3].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
	} else {
		if (CTimer::GetTimeInMillisecondsPauseMode() & 0x400)
			m_aFrontEndSprites[FE_ARROWS2].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
		else
			m_aFrontEndSprites[FE_ARROWS4].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
	}

	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));  // X

	// CFont::SetScale(0.4f, 0.4f);
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE)); // X

	// CFont::SetColor(CRGBA(128, 128, 128, FadeIn(255)));
	CFont::SetDropColor(CRGBA(0, 0, 0, FadeIn(255))); // X
	CFont::SetDropShadowPosition(1); // X
	CFont::SetColor(CRGBA(255, 255, 255, FadeIn(255))); // X

	if (m_DisplayControllerOnFoot) {
		for (const tTextsOnFoot &texts : aTextsOnFoot)
			if (texts.mode == CPad::GetPad(0)->Mode) {
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(210.0f), MENU_Y(146.0f), TheText.Get(texts.text1));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(185.0f), TheText.Get(texts.text2));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(225.0f), TheText.Get(texts.text3));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(257.0f), TheText.Get(texts.text4));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(263.0f), MENU_Y(301.0f), TheText.Get(texts.text5));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(290.0f), MENU_Y(288.0f), TheText.Get(texts.text6));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(344.0f), MENU_Y(146.0f), TheText.Get(texts.text7));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(185.0f), TheText.Get(texts.text8));
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(304.0f), MENU_Y(178.0f), TheText.Get(texts.text9));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(212.0f), TheText.Get(texts.text10));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(225.0f), TheText.Get(texts.text11));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(238.0f), TheText.Get(texts.text12));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(254.0f), TheText.Get(texts.text13));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(269.0f), TheText.Get(texts.text14));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(282.0f), TheText.Get(texts.text15));
				CFont::SetDropShadowPosition(0); // X
				return;
			}

		return;
	} else {
		for (const tTextsInCar &carTexts : aTextsInCar)
			if (carTexts.mode == CPad::GetPad(0)->Mode) {
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(210.0f), MENU_Y(146.0f), TheText.Get(carTexts.text1));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(185.0f), TheText.Get(carTexts.text2));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(225.0f), TheText.Get(carTexts.text3));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(257.0f), TheText.Get(carTexts.text4));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(263.0f), MENU_Y(301.0f), TheText.Get(carTexts.text5));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(290.0f), MENU_Y(288.0f), TheText.Get(carTexts.text6));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(344.0f), MENU_Y(146.0f), TheText.Get(carTexts.text7));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(185.0f), TheText.Get(carTexts.text8));
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(304.0f), MENU_Y(178.0f), TheText.Get(carTexts.text9));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(212.0f), TheText.Get(carTexts.text10));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(225.0f), TheText.Get(carTexts.text11));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(238.0f), TheText.Get(carTexts.text12));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(254.0f), TheText.Get(carTexts.text13));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(269.0f), TheText.Get(carTexts.text14));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(282.0f), TheText.Get(carTexts.text15));
				// FIX: Coordinates of this line is undefined in PC...
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(304.0f), TheText.Get(carTexts.text16));
				CFont::SetDropShadowPosition(0); // X
				return;
			}

		return;
	}

	CFont::SetDropShadowPosition(0); // X
}

#endif
#undef MENU_X_LEFT_ALIGNED
#undef MENU_X
#undef MENU_Y

}
// END OF OLD
namespace New {
struct CMenuManager{enum{CONTROLLER_DUALSHOCK2=0,CONTROLLER_DUALSHOCK3,CONTROLLER_DUALSHOCK4,CONTROLLER_XBOX360,CONTROLLER_XBOXONE,CONTROLLER_NINTENDO_SWITCH};static int8 m_PrefsControllerType,m_DisplayControllerOnFoot;CSprite2d m_aFrontEndSprites[NUM_FE_SPRITES];int FadeIn(int a){return a-5;}float StretchX(float x){return x*screen[0]/640;}float StretchY(float y){return y*screen[1]/447;}void PrintController(void);};int8 CMenuManager::m_PrefsControllerType,CMenuManager::m_DisplayControllerOnFoot;CMenuManager FrontEndMenuManager;
#ifdef ASPECT_RATIO_SCALE
#define MENU_X_LEFT_ALIGNED(x) SCALE_AND_CENTER_X(x)
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)
#else
#define MENU_X_LEFT_ALIGNED(x) FrontEndMenuManager.StretchX(x)
#define MENU_X(x) FrontEndMenuManager.StretchX(x)
#define MENU_Y(y) FrontEndMenuManager.StretchY(y)
#endif
#ifdef GAMEPAD_MENU
// The texts beside the buttons, for one setup of the controller
struct tButtonTexts
{
	int16 mode;
	const char *l2;
	const char *l1;
	const char *dpad;
	const char *leftStick;
	const char *l3;
	const char *select;
	const char *start;
	const char *r2;
	const char *r1;
	const char *square;
	const char *triangle;
	const char *circle;
	const char *cross;
	const char *rightStick;
	const char *r3;
	const char *r3Second;
};

// ... of a player on foot
static const tButtonTexts aTextsOnFoot[] = {
	{ 0, "FEC_CWL", "FEC_LOF", "FEC_MOV", "FEC_MOV", nil, "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_ENV", "FEC_ATT", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 1, "FEC_CWL", "FEC_LOF", "FEC_CAM", "FEC_MOV", nil, "FEC_NA", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_ENV", "FEC_ATT", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 2, "FEC_CWL", "FEC_ENV", "FEC_MOV", "FEC_MOV", nil, "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_LOF", "FEC_RUN", "FEC_ATT", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 3, "FEC_CWL", "FEC_TAR", "FEC_NA", "FEC_MOV", nil, "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_ATT", "FEC_JUM", "FEC_ENV", "FEC_LOF", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
};

// ... and in a car
static const tButtonTexts aTextsInCar[] = {
	{ 0, "FEC_LL", "FEC_RSC", "FEC_VES", "FEC_VES", "FEC_HO3", "FEC_CAM", "FEC_PAU", "FEC_LR", "FEC_HAB", "FEC_BRA", "FEC_EXV", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3", nil },
	{ 1, "FEC_LL", "FEC_HOR", "FEC_CAM", "FEC_VES", "FEC_NA", "FEC_RSC", "FEC_PAU", "FEC_LR", "FEC_HAB", "FEC_BRA", "FEC_EXV", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3", nil },
	{ 2, "FEC_LL", "FEC_EXV", "FEC_VES", "FEC_VES", "FEC_RS3", "FEC_CAM", "FEC_PAU", "FEC_LR", "FEC_HOR", "FEC_BRA", "FEC_HAB", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3", nil },
	{ 3, "FEC_LL", "FEC_HAB", "FEC_TUC", "FEC_VES", "FEC_HO3", "FEC_CAM", "FEC_PAU", "FEC_LR", "FEC_CAW", "FEC_SMT", "FEC_EXV", "FEC_RSC", "FEC_NA", "FEC_ACC", "FEC_BRA", nil },
};

// The places of the texts, as seen from the left upper corner of the picture
enum
{
	PLACE_L2,
	PLACE_L1,
	PLACE_L1_IN_CAR,
	PLACE_DPAD,
	PLACE_LEFT_STICK,
	PLACE_L3,
	PLACE_SELECT,
	PLACE_START,
	PLACE_R2,
	PLACE_R1,
	PLACE_SQUARE,
	PLACE_TRIANGLE,
	PLACE_CIRCLE,
	PLACE_CROSS,
	PLACE_RIGHT_STICK,
	PLACE_R3,
	PLACE_R3_SECOND,
	PLACE_L2_AND_R2,
	NUM_TEXT_PLACES
};

struct tTextPlace
{
	float x;
	float y;
};

static const tTextPlace aTextPlaces[NUM_TEXT_PLACES] = {
	{ 50.0f, -14.0f }, { -4.0f, 25.0f }, { -4.0f, 28.0f }, { -4.0f, 65.0f }, { -4.0f, 97.0f }, { 84.0f, 162.0f },
	{ 103.0f, 141.0f }, { 130.0f, 128.0f }, { 184.0f, -14.0f }, { 238.0f, 25.0f }, { 144.0f, 18.0f }, { 238.0f, 52.0f },
	{ 238.0f, 65.0f }, { 238.0f, 78.0f }, { 238.0f, 94.0f }, { 238.0f, 109.0f }, { 238.0f, 122.0f }, { 74.0f, -6.0f }
};

// How far the texts move for the picture of each type of controller
static const tTextPlace aTextMoves[][NUM_TEXT_PLACES] = {
	{ // CONTROLLER_DUALSHOCK2
		{ 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f },
		{ 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f },
		{ 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }
	},
	{ // CONTROLLER_DUALSHOCK3
		{ 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f },
		{ 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f },
		{ 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }
	},
	{ // CONTROLLER_DUALSHOCK4
		{ 0.0f, 0.0f }, { 0.0f, 7.0f }, { 0.0f, 4.0f }, { 0.0f, -1.0f }, { 0.0f, -6.0f }, { -2.0f, 0.0f },
		{ 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 7.0f }, { 0.0f, 0.0f }, { 0.0f, -1.0f },
		{ 0.0f, -1.0f }, { 0.0f, -1.0f }, { 0.0f, -4.0f }, { 0.0f, -4.0f }, { 0.0f, -4.0f }, { 0.0f, 0.0f }
	},
	{ // CONTROLLER_XBOX360
		{ 8.0f, 0.0f }, { 0.0f, 15.0f }, { 0.0f, 12.0f }, { 0.0f, 30.0f }, { 0.0f, -21.0f }, { -36.0f, 0.0f },
		{ 3.0f, 0.0f }, { 0.0f, 0.0f }, { -8.0f, 0.0f }, { 0.0f, 15.0f }, { 0.0f, 0.0f }, { 0.0f, 4.0f },
		{ 0.0f, 4.0f }, { 0.0f, 4.0f }, { 0.0f, 4.0f }, { 0.0f, 4.0f }, { 0.0f, 4.0f }, { 0.0f, 5.0f }
	},
	{ // CONTROLLER_XBOXONE
		{ -2.0f, 0.0f }, { 0.0f, 15.0f }, { 0.0f, 12.0f }, { 0.0f, 29.0f }, { 0.0f, -22.0f }, { -36.0f, 0.0f },
		{ 4.0f, 0.0f }, { 0.0f, 0.0f }, { 2.0f, 0.0f }, { 0.0f, 15.0f }, { 0.0f, 0.0f }, { 0.0f, 4.0f },
		{ 0.0f, 4.0f }, { 0.0f, 4.0f }, { 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 5.0f }
	},
	{ // CONTROLLER_NINTENDO_SWITCH
		{ 0.0f, 0.0f }, { 0.0f, 5.0f }, { 0.0f, 2.0f }, { 0.0f, 25.0f }, { 0.0f, -23.0f }, { 0.0f, 0.0f },
		{ 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f }, { 0.0f, 5.0f }, { 0.0f, 0.0f }, { 0.0f, 3.0f },
		{ 0.0f, 3.0f }, { 0.0f, 3.0f }, { 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f }
	},
};

const float CONTROLLER_SCALE = 0.9f;
const float CONTROLLER_SIZE_X = 235.2f;
const float CONTROLLER_SIZE_Y = 175.2f;
const float CONTROLLER_POS_X = (DEFAULT_SCREEN_WIDTH - CONTROLLER_SIZE_X) / 2.0f;
const float CONTROLLER_POS_Y = 160.0f;
const float CONTROLLER_CENTER_X = CONTROLLER_POS_X + CONTROLLER_SIZE_X / 2;
const float CONTROLLER_CENTER_Y = CONTROLLER_POS_Y + CONTROLLER_SIZE_Y / 2;

#define X(f) ((f)*CONTROLLER_SCALE + CONTROLLER_CENTER_X)
#define Y(f) ((f)*CONTROLLER_SCALE + CONTROLLER_CENTER_Y)

static tTextPlace
FindTextMove(int32 place)
{
	int32 type = CMenuManager::m_PrefsControllerType;
	if (type < 0 || type >= ARRAY_SIZE(aTextMoves))
		return { 0.0f, 0.0f };
	return aTextMoves[type][place];
}

static void
PrintButtonText(int32 place, const char *name)
{
	if (!name)
		return;
	tTextPlace move = FindTextMove(place);
	float x = aTextPlaces[place].x + CONTROLLER_POS_X - CONTROLLER_CENTER_X + move.x;
	float y = aTextPlaces[place].y + CONTROLLER_POS_Y - CONTROLLER_CENTER_Y + move.y;
	CFont::PrintString(MENU_X_LEFT_ALIGNED(X(x)), MENU_Y(Y(y)), TheText.Get(name));
}

static void
DrawControllerSprite(CSprite2d &sprite, float border, const CRGBA &color)
{
	sprite.Draw(MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)),
		MENU_X((CONTROLLER_SIZE_X + border) * CONTROLLER_SCALE), MENU_Y((CONTROLLER_SIZE_Y + border) * CONTROLLER_SCALE), color);
}

#undef X
#undef Y

static int32
FindArrowsSprite(void)
{
	bool blink = (CTimer::GetTimeInMillisecondsPauseMode() & 0x400) != 0;
	if (CMenuManager::m_DisplayControllerOnFoot)
		return blink ? FE_ARROWS1 : FE_ARROWS3;
	return blink ? FE_ARROWS2 : FE_ARROWS4;
}

static void
PrintButtonTexts(const tButtonTexts &texts, int32 placeOfL1)
{
	CFont::SetRightJustifyOn(); // X
	PrintButtonText(PLACE_L2, texts.l2);
	PrintButtonText(placeOfL1, texts.l1);
	PrintButtonText(PLACE_DPAD, texts.dpad);
	PrintButtonText(PLACE_LEFT_STICK, texts.leftStick);
	CFont::SetJustifyOn(); // X
	PrintButtonText(PLACE_L3, texts.l3);
	PrintButtonText(PLACE_SELECT, texts.select);
	PrintButtonText(PLACE_START, texts.start);
	PrintButtonText(PLACE_R2, texts.r2);
	PrintButtonText(PLACE_R1, texts.r1);
	CFont::SetRightJustifyOn(); // X
	PrintButtonText(PLACE_SQUARE, texts.square);
	CFont::SetJustifyOn(); // X
	PrintButtonText(PLACE_TRIANGLE, texts.triangle);
	PrintButtonText(PLACE_CIRCLE, texts.circle);
	PrintButtonText(PLACE_CROSS, texts.cross);
	PrintButtonText(PLACE_RIGHT_STICK, texts.rightStick);
	PrintButtonText(PLACE_R3, texts.r3);
	PrintButtonText(PLACE_R3_SECOND, texts.r3Second);
	CFont::SetDropShadowPosition(0); // X
}

static void
PrintTextsOnFoot(void)
{
	for (const tButtonTexts &texts : aTextsOnFoot)
		if (texts.mode == CPad::GetPad(0)->Mode)
			PrintButtonTexts(texts, PLACE_L1);
}

static void
PrintTextsInCar(void)
{
	PrintButtonText(PLACE_L2_AND_R2, "FEC_LB");
	for (const tButtonTexts &texts : aTextsInCar)
		if (texts.mode == CPad::GetPad(0)->Mode)
			PrintButtonTexts(texts, PLACE_L1_IN_CAR);
}

void
CMenuManager::PrintController(void)
{
	DrawControllerSprite(m_aFrontEndSprites[FE_CONTROLLERSH], 4.8f, CRGBA(0, 0, 0, 255));
	DrawControllerSprite(m_aFrontEndSprites[FE_CONTROLLER], 0.0f, CRGBA(255, 255, 255, 255));
	DrawControllerSprite(m_aFrontEndSprites[FindArrowsSprite()], 0.0f, CRGBA(255, 255, 255, 255));

	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE * CONTROLLER_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE * CONTROLLER_SCALE)); // X

	// CFont::SetColor(CRGBA(128, 128, 128, FadeIn(255)));
	CFont::SetDropColor(CRGBA(0, 0, 0, FadeIn(255)));
	CFont::SetDropShadowPosition(1);
	CFont::SetColor(CRGBA(255, 255, 255, FadeIn(255)));
	CFont::SetWrapx(SCREEN_WIDTH);

	if (m_DisplayControllerOnFoot)
		PrintTextsOnFoot();
	else
		PrintTextsInCar();
}

#else
// The texts beside the buttons of a player on foot, for each setup of the controller
struct tTextsOnFoot
{
	int16 mode;
	const char *text1;
	const char *text2;
	const char *text3;
	const char *text4;
	const char *text5;
	const char *text6;
	const char *text7;
	const char *text8;
	const char *text9;
	const char *text10;
	const char *text11;
	const char *text12;
	const char *text13;
	const char *text14;
	const char *text15;
};

static const tTextsOnFoot aTextsOnFoot[] = {
	{ 0, "FEC_CWL", "FEC_LOF", "FEC_MOV", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_ENV", "FEC_ATT", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 1, "FEC_CWL", "FEC_LOF", "FEC_CAM", "FEC_MOV", "FEC_NA", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_ENV", "FEC_ATT", "FEC_RUN", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 2, "FEC_CWL", "FEC_ENV", "FEC_MOV", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_LOF", "FEC_RUN", "FEC_ATT", "FEC_FPC", "FEC_LB3", "FEC_R3" },
	{ 3, "FEC_CWL", "FEC_TAR", "FEC_NA", "FEC_MOV", "FEC_CAM", "FEC_PAU", "FEC_CWR", "FEC_TAR", "FEC_JUM", "FEC_LOF", "FEC_RUN", "FEC_ATT", "FEC_FPC", "FEC_LB3", "FEC_R3" },
};

// The texts beside the buttons of a player in a car, for each setup of the controller
struct tTextsInCar
{
	int16 mode;
	const char *text1;
	const char *text2;
	const char *text3;
	const char *text4;
	const char *text5;
	const char *text6;
	const char *text7;
	const char *text8;
	const char *text9;
	const char *text10;
	const char *text11;
	const char *text12;
	const char *text13;
	const char *text14;
	const char *text15;
	const char *text16;
};

static const tTextsInCar aTextsInCar[] = {
	{ 0, "FEC_LL", "FEC_RSC", "FEC_VES", "FEC_VES", "FEC_HO3", "FEC_CAM", "FEC_PAU", "FEC_LB", "FEC_LR", "FEC_HAB", "FEC_BRA", "FEC_EXV", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 1, "FEC_LL", "FEC_HOR", "FEC_CAM", "FEC_VES", "FEC_NA", "FEC_RSC", "FEC_PAU", "FEC_LB", "FEC_LR", "FEC_HAB", "FEC_BRA", "FEC_EXV", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 2, "FEC_LL", "FEC_EXV", "FEC_VES", "FEC_VES", "FEC_RS3", "FEC_CAM", "FEC_PAU", "FEC_LB", "FEC_LR", "FEC_HOR", "FEC_BRA", "FEC_HAB", "FEC_CAW", "FEC_ACC", "FEC_TUC", "FEC_SM3" },
	{ 3, "FEC_LL", "FEC_HAB", "FEC_TUC", "FEC_VES", "FEC_HO3", "FEC_CAM", "FEC_PAU", "FEC_LB", "FEC_LR", "FEC_CAW", "FEC_SMT", "FEC_EXV", "FEC_RSC", "FEC_NA", "FEC_ACC", "FEC_BRA" },
};

void
CMenuManager::PrintController(void)
{
	// FIX: Originally this function doesn't have StretchX/Y, everything had constant pixel size (due to screen was abandoned early?)
	//		Also texts and their alignment were very bad, so I tried to make them readable (commented out the original code, and marked the ones I added with X)

	m_aFrontEndSprites[FE_CONTROLLERSH].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(240.0f), MENU_Y(180.0f), CRGBA(0, 0, 0, 255));
	m_aFrontEndSprites[FE_CONTROLLER].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
	if (m_DisplayControllerOnFoot) {
		if (CTimer::GetTimeInMillisecondsPauseMode() & 0x400)
			m_aFrontEndSprites[FE_ARROWS1].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
		else
			m_aFrontEndSprites[FE_ARROWS3].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
	} else {
		if (CTimer::GetTimeInMillisecondsPauseMode() & 0x400)
			m_aFrontEndSprites[FE_ARROWS2].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
		else
			m_aFrontEndSprites[FE_ARROWS4].Draw(MENU_X_LEFT_ALIGNED(160.0f), MENU_Y(160.0f), MENU_X(235.2f), MENU_Y(175.2f), CRGBA(255, 255, 255, 255));
	}

	CFont::SetFontStyle(FONT_LOCALE(FONT_BANK));  // X

	// CFont::SetScale(0.4f, 0.4f);
	CFont::SetScale(MENU_X(SMALLESTTEXT_X_SCALE), MENU_Y(SMALLESTTEXT_Y_SCALE)); // X

	// CFont::SetColor(CRGBA(128, 128, 128, FadeIn(255)));
	CFont::SetDropColor(CRGBA(0, 0, 0, FadeIn(255))); // X
	CFont::SetDropShadowPosition(1); // X
	CFont::SetColor(CRGBA(255, 255, 255, FadeIn(255))); // X

	if (m_DisplayControllerOnFoot) {
		for (const tTextsOnFoot &texts : aTextsOnFoot)
			if (texts.mode == CPad::GetPad(0)->Mode) {
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(210.0f), MENU_Y(146.0f), TheText.Get(texts.text1));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(185.0f), TheText.Get(texts.text2));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(225.0f), TheText.Get(texts.text3));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(257.0f), TheText.Get(texts.text4));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(263.0f), MENU_Y(301.0f), TheText.Get(texts.text5));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(290.0f), MENU_Y(288.0f), TheText.Get(texts.text6));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(344.0f), MENU_Y(146.0f), TheText.Get(texts.text7));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(185.0f), TheText.Get(texts.text8));
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(304.0f), MENU_Y(178.0f), TheText.Get(texts.text9));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(212.0f), TheText.Get(texts.text10));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(225.0f), TheText.Get(texts.text11));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(238.0f), TheText.Get(texts.text12));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(254.0f), TheText.Get(texts.text13));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(269.0f), TheText.Get(texts.text14));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(282.0f), TheText.Get(texts.text15));
				CFont::SetDropShadowPosition(0); // X
				return;
			}

		return;
	} else {
		for (const tTextsInCar &carTexts : aTextsInCar)
			if (carTexts.mode == CPad::GetPad(0)->Mode) {
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(210.0f), MENU_Y(146.0f), TheText.Get(carTexts.text1));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(185.0f), TheText.Get(carTexts.text2));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(225.0f), TheText.Get(carTexts.text3));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(156.0f), MENU_Y(257.0f), TheText.Get(carTexts.text4));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(263.0f), MENU_Y(301.0f), TheText.Get(carTexts.text5));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(290.0f), MENU_Y(288.0f), TheText.Get(carTexts.text6));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(344.0f), MENU_Y(146.0f), TheText.Get(carTexts.text7));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(185.0f), TheText.Get(carTexts.text8));
				CFont::SetRightJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(304.0f), MENU_Y(178.0f), TheText.Get(carTexts.text9));
				CFont::SetJustifyOn(); // X
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(212.0f), TheText.Get(carTexts.text10));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(225.0f), TheText.Get(carTexts.text11));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(238.0f), TheText.Get(carTexts.text12));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(254.0f), TheText.Get(carTexts.text13));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(269.0f), TheText.Get(carTexts.text14));
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(282.0f), TheText.Get(carTexts.text15));
				// FIX: Coordinates of this line is undefined in PC...
				CFont::PrintString(MENU_X_LEFT_ALIGNED(398.0f), MENU_Y(304.0f), TheText.Get(carTexts.text16));
				CFont::SetDropShadowPosition(0); // X
				return;
			}

		return;
	}

	CFont::SetDropShadowPosition(0); // X
}

#endif
#undef MENU_X_LEFT_ALIGNED
#undef MENU_X
#undef MENU_Y

}
// END OF NEW

template<class M>void run(int type,int onFoot){M m;for(int i=0;i<NUM_FE_SPRITES;i++)m.m_aFrontEndSprites[i].id=i;M::m_PrefsControllerType=type;M::m_DisplayControllerOnFoot=onFoot;m.PrintController();}
int main(){std::vector<uint32>a,b;const float sizes[][2]={{640,448},{1280,720},{1920,1080},{1366,768},{800,600},{3440,1440}};int n=0;
for(const float*s:sizes)for(int type=-3;type<10;type++)for(int mode=-1;mode<6;mode++)for(int foot=0;foot<3;foot++)for(uint32 t:{0u,0x3ffu,0x400u,0x7ffu,0x800u,0xc00u,0xfffffbffu}){screen[0]=s[0];screen[1]=s[1];now=t;CPad::GetPad(0)->Mode=mode;CPad::GetPad(1)->Mode=mode+1;
a.clear();lg=&a;run<Old::CMenuManager>(type,foot);b.clear();lg=&b;run<New::CMenuManager>(type,foot);n++;if(a!=b){printf("differs: type %d, mode %d, foot %d, time %u\n",type,mode,foot,t);return 1;}}printf("same: %d pages\n",n);}
