#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"
#include "Bones.h"
#include "Range2D.h"
#include "Range3D.h"
#include "AnimBlendSequence.h"
#include "obrstr.h"
#include "Quaternion.h"

namespace harness {

// "questions": in every frame the game is asked things that it asks itself seldom or never: what a key is called, how
// wide a text is, what the police say about the player's car, and the like. Everything that has to be changed for a
// question is put back at once. Only the answers go into the player's hash. Use it with "car=".
bool gQuestions;
static Hasher gQuestionHash;

static void
HashQuestionText(const wchar *text)
{
	for(int32 i = 0; text && text[i] && i < 256; i++)
		gQuestionHash.I32(text[i]);
	gQuestionHash.I32(text ? -1 : -2);
}

static void
HashQuestionText(const char *text)
{
	for(int32 i = 0; text && text[i] && i < 256; i++)
		gQuestionHash.I32(text[i]);
	gQuestionHash.I32(text ? -1 : -2);
}

static float
QuestionFloat(int32 most)
{
	return GenRange(-most * 16, most * 16) / 16.0f;
}

// words, the names of colours and buttons between "~", and signs that not every font has
static void
MakeQuestionText(wchar *text, int32 parts)
{
	static const char marks[] = "bglprwyXOQTKMAJVCUn";
	int32 n = 0;
	for(; parts > 0; parts--){
		switch(GenRange(0, 5)){
		case 0:
			text[n++] = '~';
			text[n++] = marks[GenRange(0, sizeof(marks) - 2)];
			text[n++] = '~';
			break;
		case 1: text[n++] = ' '; break;
		case 2: text[n++] = GenRange(33, 125); break;
		default:
			for(int32 i = GenRange(1, 8); i > 0; i--)
				text[n++] = GenRange('a', 'z');
			break;
		}
	}
	text[n++] = GenRange('a', 'z'); // the width of a Japanese text that ends with a mark is read beyond its end
	text[n] = '\0';
}

#ifdef MORE_LANGUAGES
static void
AskJapaneseFont(wchar *text)
{
	gQuestionHash.F(CFont::GetStringWidth_Jap(text));
	for(int32 i = 0; i < 8; i++){
		wchar sign = GenRange(0, 3) == 0 ? GenRange(0x90, 0x130) : GenRange(32, 126);
		gQuestionHash.U32(CFont::IsAnsiCharacter(&sign));
		gQuestionHash.U32(CFont::IsJapanesePunctuation(&sign));
	}
}
#endif

// the game never finds the end of a line that is too short for one of its words
static float
WidestWord(wchar *text)
{
	float widest = 20.0f;
	for(int32 i = 0; text[i]; i++)
		if(i == 0 || text[i-1] == ' ')
			widest = Max(widest, CFont::GetStringWidth(&text[i], false) + 20.0f);
	return widest;
}

static void
AskFont(void)
{
	wchar text[256];
	CFontDetails details = CFont::Details;
	MakeQuestionText(text, GenRange(1, 24));
	CFont::Details.style = GenRange(FONT_BANK, FONT_HEADING);
	CFont::Details.scaleX = GenRange(1, 24) / 8.0f;
	CFont::Details.scaleY = GenRange(1, 24) / 8.0f;
	CFont::Details.proportional = GenRange(0, 3) != 0;
	CFont::Details.centre = GenRange(0, 2) == 0;
	CFont::Details.rightJustify = !CFont::Details.centre && GenRange(0, 2) == 0;
	CFont::Details.justify = GenRange(0, 1);
	CFont::Details.background = GenRange(0, 1);
	CFont::Details.backgroundOnlyText = GenRange(0, 1);
	gQuestionHash.F(CFont::GetStringWidth(text, false));
	gQuestionHash.F(CFont::GetStringWidth(text, true));
#ifdef MORE_LANGUAGES
	AskJapaneseFont(text);
#endif
	float widest = WidestWord(text);
	float x = (float)GenRange(100, 500), y = (float)GenRange(0, 300);
	CFont::Details.wrapX = x + widest + GenRange(0, 300);
	CFont::Details.centreSize = widest + GenRange(0, 300);
	CFont::Details.rightJustifyWrap = x - widest - GenRange(0, 300);
	gQuestionHash.I32(CFont::GetNumberLines(x, y, text));
	CRect rect;
	CFont::GetTextRect(&rect, x, y, text);
	gQuestionHash.F(rect.left);
	gQuestionHash.F(rect.top);
	gQuestionHash.F(rect.right);
	gQuestionHash.F(rect.bottom);
	CFont::Details = details;

	CRGBA colour(1, 2, 3, 4);
	FrontEndMenuManager.FilterOutColorMarkersFromString(text, colour);
	HashQuestionText(text);
	gQuestionHash.U32(colour.red | colour.green << 8 | colour.blue << 16 | colour.alpha << 24);
	text[0] = GenRange(200, 400);
	HashQuestionText(UnicodeToAsciiForMemoryCard(text));
}

static void
AskKeys(void)
{
	for(int32 i = 0; i < 8; i++){
		e_ControllerAction action = (e_ControllerAction)GenRange(0, MAX_CONTROLLERACTIONS - 1);
		uint8 before[sizeof(ControlsManager.m_aSettings[0])];
		memcpy(before, ControlsManager.m_aSettings[action], sizeof(before));
		for(int32 type = 0; type < MAX_CONTROLLERTYPES; type++){
			bool key = type == KEYBOARD || type == OPTIONAL_EXTRA;
			ControlsManager.m_aSettings[action][type].m_Key = !key ? GenRange(0, 12) : GenRange(0, 3) == 0 ? GenRange(0, 255) : GenRange(rsESC, rsNULL);
			ControlsManager.m_aSettings[action][type].m_ContSetOrder = (eContSetOrder)GenRange(SETORDER_NONE, SETORDER_4);
		}
		HashQuestionText(ControlsManager.GetControllerSettingTextKeyBoard(action, KEYBOARD));
		HashQuestionText(ControlsManager.GetControllerSettingTextKeyBoard(action, OPTIONAL_EXTRA));
		HashQuestionText(ControlsManager.GetControllerSettingTextMouse(action));
		HashQuestionText(ControlsManager.GetControllerSettingTextJoystick(action));
		HashQuestionText(ControlsManager.GetControllerSettingTextWithOrderNumber(action, (eContSetOrder)GenRange(SETORDER_1, SETORDER_4)));
		HashQuestionText(ControlsManager.GetButtonComboText(action));
		gQuestionHash.U32(ControlsManager.GetIsActionAButtonCombo(action));
		gQuestionHash.I32(ControlsManager.GetNumOfSettingsForAction(action));
		memcpy(ControlsManager.m_aSettings[action], before, sizeof(before));
	}
}

// a name is typed with some random keys, and a key is chosen for an action
static void
AskTyping(void)
{
	CKeyboardState now = CPad::NewKeyState, old = CPad::OldKeyState;
	memset(&CPad::OldKeyState, 0, sizeof(CPad::OldKeyState));
	char name[12] = "";
	for(int32 i = 0; i < 10; i++){
		memset(&CPad::NewKeyState, 0, sizeof(CPad::NewKeyState));
		if(GenRange(0, 2) != 0)
			CPad::NewKeyState.VK_KEYS[GenRange(' ', 'z')] = 255;
		else
			((int16*)&CPad::NewKeyState)[GenRange(0, sizeof(CKeyboardState) / sizeof(int16) - 1)] = 255;
		gQuestionHash.U32(CPad::EditString(name, sizeof(name)) != nil);
		HashQuestionText(name);
		int32 key = 0;
		gQuestionHash.U32(CPad::EditCodesForControls(&key, 1) != nil);
		gQuestionHash.I32(key);
	}
	CPad::NewKeyState = now;
	CPad::OldKeyState = old;
}

static void
AskPoliceRadio(void)
{
	cPoliceRadioQueue queue = AudioManager.m_sPoliceRadioQueue;
	CVehicle *car = FindPlayerVehicle();
	uint32 model = car ? car->GetModelIndex() : 0;
	uint8 colour = car ? car->m_currentColour1 : 0;
	for(int32 i = 0; i < 4; i++){
		AudioManager.m_sPoliceRadioQueue.Reset();
		if(car){
			car->CEntity::SetModelIndexNoCreate(GenRange(MI_LANDSTAL, MI_GHOST));
			car->m_currentColour1 = GenRange(0, 95);
		}
		AudioManager.SetupSuspectLastSeenReport();
		gQuestionHash.I32(AudioManager.m_sPoliceRadioQueue.m_nSamplesInQueue);
		while(AudioManager.m_sPoliceRadioQueue.m_nSamplesInQueue != 0)
			gQuestionHash.U32(AudioManager.m_sPoliceRadioQueue.Remove());
	}
	if(car){
		car->CEntity::SetModelIndexNoCreate(model);
		car->m_currentColour1 = colour;
	}
	AudioManager.m_sPoliceRadioQueue = queue;
	gQuestionHash.U32(AudioManager.GetEntityStatus(GenRange(-1, NUM_AUDIOENTITIES)));
}

static void
AskPlaces(void)
{
	CVector pos = FindPlayerCoors(), least, most;
	least.x = pos.x - GenRange(1, 40);
	least.y = pos.y - GenRange(1, 40);
	least.z = pos.z - GenRange(1, 40);
	most.x = pos.x + GenRange(1, 40);
	most.y = pos.y + GenRange(1, 40);
	most.z = pos.z + GenRange(1, 40);
	CRange2D flat(least, most);
	CRange3D box(least, most);
	for(int32 i = 0; i < 6; i++){
		CVector at;
		at.x = pos.x + QuestionFloat(50);
		at.y = pos.y + QuestionFloat(50);
		at.z = pos.z + QuestionFloat(50);
		gQuestionHash.U32(flat.IsInRange(at));
		gQuestionHash.U32(box.IsInRange(at));
	}
	float level = 0.0f, x = QuestionFloat(2000);
	gQuestionHash.U32(CWaterLevel::WaterLevelAccordingToRectangles(x, QuestionFloat(2000), &level));
	gQuestionHash.F(level);
	CVector phone = gPhoneInfo.m_aPhones[GenRange(0, NUMPHONES - 1)].m_vecPos;
	if(GenRange(0, 1))
		phone.y += 1.0f;
	gQuestionHash.U32(gPhoneInfo.PhoneAtThisPosition(phone));
	CGarage &garage = CGarages::aGarages[GenRange(0, NUM_GARAGES - 1)];
	int32 model = GenRange(MI_LANDSTAL, MI_GHOST);
	uint8 collected = garage.m_bCollectedCarsState;
	garage.m_bCollectedCarsState = GenRange(0, 255);
	gQuestionHash.U32(garage.Does60SecondsNeedThisCarAtAll(model));
	gQuestionHash.U32(garage.Does60SecondsNeedThisCar(model));
	garage.MarkThisCarAsCollectedFor60Seconds(model);
	gQuestionHash.U32(garage.m_bCollectedCarsState);
	garage.m_bCollectedCarsState = collected;
}

static void
HashKeyFrames(CAnimBlendSequence &sequence)
{
	for(int32 i = 0; i < sequence.numFrames; i++){
		KeyFrame *frame = sequence.GetKeyFrame(i);
		gQuestionHash.F(frame->rotation.x);
		gQuestionHash.F(frame->rotation.y);
		gQuestionHash.F(frame->rotation.z);
		gQuestionHash.F(frame->rotation.w);
		gQuestionHash.F(frame->deltaTime);
		if(sequence.HasTranslation())
			gQuestionHash.Vec(((KeyFrameTrans*)frame)->translation);
	}
}

static void
AskAnimation(void)
{
	CAnimBlendSequence sequence;
	sequence.SetNumFrames(GenRange(1, 6), GenRange(0, 1) != 0);
	for(int32 i = 0; i < sequence.numFrames; i++){
		KeyFrame *frame = sequence.GetKeyFrame(i);
		frame->rotation.x = GenRange(-100, 100) / 100.0f;
		frame->rotation.y = GenRange(-100, 100) / 100.0f;
		frame->rotation.z = GenRange(-100, 100) / 100.0f;
		frame->rotation.w = GenRange(-100, 100) / 100.0f;
		frame->deltaTime = GenRange(0, 90) / 30.0f;
		if(sequence.HasTranslation()){
			CVector &move = ((KeyFrameTrans*)frame)->translation;
			move.x = QuestionFloat(20);
			move.y = QuestionFloat(20);
			move.z = QuestionFloat(20);
		}
	}
	sequence.RemoveQuaternionFlips();
	HashKeyFrames(sequence);
	sequence.RemoveUncompressedData();
	sequence.Uncompress();
	HashKeyFrames(sequence);

	CQuaternion turn;
	float a = QuestionFloat(3), b = QuestionFloat(3);
	turn.Set(a, b, QuestionFloat(3));
	float c;
	turn.Get(&a, &b, &c);
	gQuestionHash.F(a);
	gQuestionHash.F(b);
	gQuestionHash.F(c);
	RwV3d axis = { 0.6f, 0.0f, 0.8f }, back;
	turn.Set(&axis, GenRange(1, 60) / 10.0f);
	turn.Get(&back, &a);
	gQuestionHash.F(a);
	gQuestionHash.F(back.x);
	gQuestionHash.F(back.y);
	gQuestionHash.F(back.z);
#ifdef PED_SKIN
	int32 bone = ConvertPedNode2BoneTag(GenRange(-1, PED_NODE_MAX));
	gQuestionHash.I32(bone);
	HashQuestionText(ConvertBoneTag2BoneName(bone));
	HashQuestionText(ConvertBoneTag2BoneName(GenRange(0, 40)));
#endif
}

static void
AskNumbers(void)
{
	char text[20];
	int32 most = 1;
	for(int32 i = GenRange(0, 9); i > 0; i--)
		most *= 10;
	IntToStr(GenRange(-most, most), text);
	HashQuestionText(text);
	for(int32 i = 0; i < 10; i++)
		gQuestionHash.U32(FindPlayerPed()->GetPedRadioCategory(GenRange(0, MI_GHOST)));
}

void
AskQuestions(void)
{
	gQuestionHash = Hasher();
	if(FindPlayerPed() == nil)
		return;
	AskFont();
	AskKeys();
	AskTyping();
	AskPoliceRadio();
	AskPlaces();
	AskAnimation();
	AskNumbers();
	gAnswers = gQuestionHash.h;
}

} // namespace harness

#endif
