#include "common.h"

#ifdef REPLAY_HARNESS

#include "HarnessShared.h"

namespace harness {

// "texts": in every frame a few made-up texts are measured and printed in all ways the game knows: with and without a
// background, centred, justified, slanted, from below, with colours, buttons and forced new lines between "~". Every 250
// frames the letters of another language are loaded, the Japanese ones too, and the pictures of another kind of pad. The
// answers go into the player's hash and what is drawn into the hash of the drawings; nothing of it comes onto the screen.
bool gTexts;
enum { LETTERS_FRAMES = 250, TEXTS_A_FRAME = 3, MAX_TEXT = 256 };

static Hasher gTextHash;

static float
Eighths(int32 least, int32 most)
{
	return GenRange(least, most) / 8.0f;
}

static bool
OneIn(int32 n)
{
	return GenRange(1, n) == 1;
}

static CRGBA
TextColour(void)
{
	return CRGBA(GenRange(0, 255), GenRange(0, 255), GenRange(0, 255), GenRange(0, 255));
}

#ifdef MORE_LANGUAGES
static void
LoadLetters(int32 turn)
{
	static const uint8 letters[] = { FONT_LANGSET_JAPANESE, FONT_LANGSET_EFIGS, FONT_LANGSET_RUSSIAN, FONT_LANGSET_JAPANESE, FONT_LANGSET_POLISH };
	CFont::ReloadFonts(letters[turn % ARRAY_SIZE(letters)]);
}
static bool AreLettersJapanese(void) { return CFont::IsJapanese(); }
static bool HasJapaneseWidths(void) { return CFont::Details.style == FONT_JAPANESE || CFont::Details.style == FONT_PAGER; }
#else
static void LoadLetters(int32) { }
static bool AreLettersJapanese(void) { return false; }
static bool HasJapaneseWidths(void) { return false; }
#endif

static void
LoadButtonPictures(int32 turn)
{
#ifdef BUTTON_ICONS
	static const char *files[] = { "MODELS/X360BTNS.TXD", "MODELS/PS3BTNS.TXD", "MODELS/NOBTNS.TXD", "MODELS/NSWBTNS.TXD" };
	CFont::LoadButtons(files[turn % ARRAY_SIZE(files)]);
#endif
}

// "~r~" and the like; a Japanese text may write the same with other signs
static int32
PutMark(wchar *text)
{
	static const char marks[] = "bghlprwyXOQTKMAJVCn";
	wchar high = AreLettersJapanese() && OneIn(2) ? 0x8000 : 0;
	text[0] = high | '~';
	text[1] = high | marks[GenRange(0, sizeof(marks) - 2)];
	text[2] = high | '~';
	return 3;
}

static wchar
TextSign(void)
{
	static const wchar punctuation[] = { ',', '>', '!', 0x99, '?', ':' }; // where a Japanese line may not begin
	if(AreLettersJapanese() && OneIn(8))
		return punctuation[GenRange(0, ARRAY_SIZE(punctuation) - 1)];
	if(!OneIn(5))
		return GenRange('a', 'z');
	return OneIn(2) ? GenRange(33, 125) : GenRange(127, 220);
}

// Every mark has a letter behind it, because a Japanese text that ends with a mark is read beyond its end.
static void
MakeText(wchar *text)
{
	int32 n = 0;
	for(int32 words = GenRange(1, 14); words > 0; words--){
		if(OneIn(3))
			n += PutMark(text + n);
		for(int32 i = GenRange(1, 7); i > 0; i--){
			wchar sign = TextSign();
			text[n++] = sign == '~' ? 'x' : sign;
		}
		text[n++] = ' ';
	}
	text[n++] = GenRange('a', 'z');
	text[n] = '\0';
}

static int16
TextStyle(void)
{
#ifdef MORE_LANGUAGES
	if(AreLettersJapanese())
		return GenRange(FONT_BANK, FONT_JAPANESE);
#endif
	return GenRange(FONT_BANK, FONT_HEADING);
}

static void
SetLook(void)
{
	CFontDetails &look = CFont::Details;
	look.style = TextStyle();
	look.scaleX = Eighths(1, 8);
	look.scaleY = Eighths(1, 12);
	look.proportional = !OneIn(4);
	look.justify = OneIn(2);
	look.centre = OneIn(3);
	look.rightJustify = !look.centre && OneIn(3);
	look.background = OneIn(2);
	look.backgroundOnlyText = OneIn(2);
	look.slant = OneIn(3) ? Eighths(-4, 4) : 0.0f;
	look.dropShadowPosition = OneIn(2) ? GenRange(1, 3) : 0;
	look.color = OneIn(6) ? CRGBA(0, 0, 0, 255) : TextColour();
	look.dropColor = TextColour();
	look.backgroundColor = TextColour();
}

// The game never finds the end of a line that is too short for one of its words.
static void
SetWidth(float x)
{
	float width = 420.0f * CFont::Details.scaleX + 180.0f + GenRange(0, 200);
	CFont::Details.wrapX = x + width;
	CFont::Details.centreSize = width;
	CFont::Details.rightJustifyWrap = x - width;
}

static void
HashText(const wchar *text)
{
	for(int32 i = 0; text[i]; i++)
		gTextHash.U32(text[i]);
}

// The game does not check whether its table of widths goes that far.
static bool
HasWidth(wchar letter)
{
	return letter < 193 || AreLettersJapanese() && HasJapaneseWidths();
}

static void
MeasureText(float x, float y, wchar *text)
{
	for(int32 i = 0; i < 8 && text[i] >= ' '; i++)
		if(HasWidth(text[i] - ' '))
			gTextHash.F(CFont::GetCharacterWidth(text[i] - ' '));
	gTextHash.F(CFont::GetStringWidth(text, false));
	gTextHash.F(CFont::GetStringWidth(text, true));
	gTextHash.I32(CFont::GetNumberLines(x, y, text));
	CRect rect;
	CFont::GetTextRect(&rect, x, y, text);
	gTextHash.F(rect.left);
	gTextHash.F(rect.top);
	gTextHash.F(rect.right);
	gTextHash.F(rect.bottom);
}

static void
PrintText(float x, float y, wchar *text)
{
	switch(GenRange(0, 3)){
	case 0: CFont::PrintStringFromBottom(x, y, text); break;
#ifdef XBOX_SUBTITLES
	case 1: CFont::PrintOutlinedString(x, y, text, 2.0f, OneIn(2), TextColour()); break;
#endif
	default: CFont::PrintString(x, y, text); break;
	}
}

static void
MeasureAndPrint(void)
{
	wchar text[MAX_TEXT], copy[MAX_TEXT];
	MakeText(text);
	copy[0] = '\0';
	UnicodeStrcat(copy, text);
	gTextHash.I32(UnicodeStrlen(copy));
	SetLook();
	float x = (float)GenRange(10, 400), y = (float)GenRange(10, 400);
	SetWidth(x);
	CFont::SetSlantRefPoint(x, y);
	MeasureText(x, y, text);
	PrintText(x, y, text);
	HashText(text); // printing may shorten it
	CFont::DrawFonts();
}

void
UpdateTexts(void)
{
	CFontDetails details = CFont::Details;
	gTextHash = Hasher();
	HoldDrawing(true);
	CFont::DrawFonts(); // what the game still had to print
	if(gFrame % LETTERS_FRAMES == 0){
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil); // the pictures in use are about to go
		LoadLetters(gFrame / LETTERS_FRAMES);
		LoadButtonPictures(gFrame / LETTERS_FRAMES);
		CSprite2d::InitPerFrame(); // it still holds the old pictures
		CFont::InitPerFrame();
		ForgetPictures();
	}
	for(int32 i = 0; i < TEXTS_A_FRAME; i++)
		MeasureAndPrint();
	HoldDrawing(false);
	int32 bank = CFont::Details.bank;
	CFont::Details = details;
	CFont::Details.bank = bank;
	gAnswers = gTextHash.h;
}

} // namespace harness

#endif
