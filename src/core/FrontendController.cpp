#define FORCE_PC_SCALING
#define WITHWINDOWS
#define WITHDINPUT
#include "common.h"
#include "harness.h"
#ifndef PS2_MENU
#include "crossplatform.h"
#include "platform.h"
#include "Frontend.h"
#include "Font.h"
#include "Pad.h"
#include "Text.h"
#include "main.h"
#include "RwHelper.h"
#include "Timer.h"
#include "Game.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "General.h"
#include "GenericGameStorage.h"
#include "Script.h"
#include "Camera.h"
#include "ControllerConfig.h"
#include "Vehicle.h"
#include "MBlur.h"
#include "PlayerSkin.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Renderer.h"
#include "CdStream.h"
#include "Radar.h"
#include "Stats.h"
#include "Messages.h"
#include "FileLoader.h"
#include "frontendoption.h"

extern const char* FrontendFilenames[][2];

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
const char* controllerTypesPaths[] = {
	nil,
	"MODELS/FRONTEND_DS3.TXD",
	"MODELS/FRONTEND_DS4.TXD",
	"MODELS/FRONTEND_X360.TXD",
	"MODELS/FRONTEND_XONE.TXD",
	"MODELS/FRONTEND_NSW.TXD",
};

static bool
IsControllerTxdMissing(int8 type)
{
	bool bTxdMissing = true;
	if (controllerTypesPaths[type])
		if (int file = CFileMgr::OpenFile(controllerTypesPaths[type])) {
			CFileMgr::CloseFile(file);
			bTxdMissing = false;
		}
	return bTxdMissing;
}

static int
ReplaceControllerTxd(CMenuManager *menu, int8 type)
{
	for (int i = FE_CONTROLLER; i <= FE_ARROWS4; i++)
		menu->m_aFrontEndSprites[i].Delete();

	// Unload txd
	int frontend_controller = CTxdStore::FindTxdSlot("frontend_controller");
	if (frontend_controller != -1)
		CTxdStore::RemoveTxd(frontend_controller);

	// Find the new txd to load
	bool bTxdMissing = IsControllerTxdMissing(type);

	int txdSlot = -1;

	if (bTxdMissing)
		// Not found, fall back to original textures
		txdSlot = CTxdStore::FindTxdSlot("frontend");
	else {
		// Found, load txd
		txdSlot = frontend_controller;
		if (txdSlot == -1)
			txdSlot = CTxdStore::AddTxdSlot("frontend_controller");
		CTxdStore::LoadTxd(txdSlot, controllerTypesPaths[type]);
		CTxdStore::AddRef(txdSlot);
	}
	return txdSlot;
}

void
CMenuManager::LoadController(int8 type)
{
	switch (type)
	{
	case CONTROLLER_DUALSHOCK2:
	case CONTROLLER_DUALSHOCK3:
	case CONTROLLER_DUALSHOCK4:
		CFont::LoadButtons("MODELS/PS3BTNS.TXD");
		break;
	case CONTROLLER_NINTENDO_SWITCH:
		CFont::LoadButtons("MODELS/NSWBTNS.TXD");
		break;
	default:
		CFont::LoadButtons("MODELS/X360BTNS.TXD");
		break;
	}

	// Unload current textures
	int txdSlot = ReplaceControllerTxd(this, type);

	assert(txdSlot != -1);
	// Load new textures
	CTxdStore::SetCurrentTxd(txdSlot);
	for (int i = FE_CONTROLLER; i <= FE_ARROWS4; i++) {
		m_aFrontEndSprites[i].SetTexture(FrontendFilenames[i][0], FrontendFilenames[i][1]);
		m_aFrontEndSprites[i].SetAddressing(rwTEXTUREADDRESSBORDER);
	}
}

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
#endif
