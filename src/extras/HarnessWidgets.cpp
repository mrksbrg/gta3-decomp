#include "common.h"

#ifdef REPLAY_HARNESS

#include <new>
#include "HarnessShared.h"
#include "FrontEndControls.h"

namespace harness {

// "widgets": the building blocks of a menu that the game never opens on a PC. Every 25 frames a page with one of each kind
// is put together with other texts, places and colours, and then somebody moves about on it. What it answers goes into the
// player's hash and what it draws into the hash of the drawings, but nothing of it comes onto the screen.
bool gWidgets;
enum { WIDGET_ROUND = 25, WIDGET_MOVES = 6 };

static Hasher gWidgetHash;

// The memory is empty before every round, because the game leaves some fields of these classes unset.
template<typename T>
struct WidgetPlace
{
	alignas(16) uint8 memory[sizeof(T)];
	T *New(void) { memset(memory, 0, sizeof(memory)); return new (memory) T; }
	T *Get(void) { return (T*)memory; }
};
static WidgetPlace<CMenuPictureAndText> gPicture;
static WidgetPlace<CMenuMultiChoiceTriggeredAlways> gChoice;
static WidgetPlace<CMenuMultiChoicePicturedTriggeredAnyMove> gPictured;
static WidgetPlace<CMenuMultiChoiceTwoLinesTriggered> gTwoLines;
static WidgetPlace<CMenuOnOffTriggered> gOnOff;
static WidgetPlace<CMenuSliderTriggered> gSlider;
static WidgetPlace<CMenuLineLister> gLines;
static WidgetPlace<CMenuDummy> gDummy;
static WidgetPlace<CMenuPage> gPage;
static WidgetPlace<CMenuPageAnyMove> gMovePage;

static bool
Often(void)
{
	return GenRange(0, 3) != 0;
}

static bool
Half(void)
{
	return GenRange(0, 1) == 0;
}

static float
WidgetPos(void)
{
	return (float)GenRange(-20, 400);
}

static CRGBA
WidgetColour(void)
{
	if(GenRange(0, 3) == 0)
		return CRGBA(255, 182, 48, 255); // the slider looks for this one
	int32 r = GenRange(0, 255), g = GenRange(0, 255), b = GenRange(0, 255);
	return CRGBA(r, g, b, GenRange(0, 255));
}

static CVector2D
WidgetSize(void)
{
	float x = GenRange(1, 60) / 10.0f;
	return CVector2D(x, GenRange(1, 60) / 10.0f);
}

static wchar*
WidgetText(void)
{
	static wchar texts[8][16];
	static const char *words[] = { "ON", "Off 12", "a b c", "Liberty", "~g~green", "X", "100%", "long word" };
	int32 i = GenRange(0, ARRAY_SIZE(words) - 1);
	AsciiToUnicode(words[i], texts[i]);
	return GenRange(0, 9) == 0 ? nil : texts[i];
}

static CSprite2d*
WidgetSprite(void)
{
	return GenRange(0, 4) == 0 ? nil : &CHud::Sprites[GenRange(0, NUM_HUD_SPRITES - 1)];
}

static FEC_MOVETAB
WidgetMoves(int32 num)
{
	FEC_MOVETAB moves;
	moves.right = GenRange(-1, num - 1);
	moves.left = GenRange(-1, num - 1);
	moves.down = GenRange(-1, num - 1);
	moves.up = GenRange(-1, num - 1);
	return moves;
}

template<int N, typename T>
static void
WidgetTrigger(T *widget)
{
	gWidgetHash.I32(N);
	gWidgetHash.I32(widget->GetMenuSelection());
}

struct WidgetSpot
{
	float x, y;
};

struct NewText
{
	wchar *text;
	WidgetSpot at;
	CRGBA colour;
	bool right;
};

struct NewPicture
{
	CSprite2d *sprite, *shadow;
	WidgetSpot at, size;
	CRGBA colour;
};

struct NewTitle
{
	wchar *text;
	WidgetSpot at;
	bool selected, right;
};

template<class Trigger> struct NewOption
{
	wchar *text;
	WidgetSpot at;
	Trigger trigger;
	bool selected, right;
};

template<class Trigger> struct NewLines
{
	wchar *text, *below;
	WidgetSpot at, belowAt;
	Trigger trigger;
	bool selected, right;
};

template<class Trigger> struct NewIcon
{
	CSprite2d *sprite;
	FEC_MOVETAB *moves;
	WidgetSpot at;
	CVector2D size;
	Trigger trigger;
	bool selected;
};

template<class Trigger> struct NewTickBox
{
	WidgetSpot at;
	float width, height, heightRight;
	Trigger trigger, always;
};

// The widgets may take some of their arguments in structs: then this file stays as it is.
template<class Widget, class Args> static auto
PutText(Widget &w, const Args &a, int) -> decltype(w.AddText(a.text, a.at.x, a.at.y, a.colour, a.right))
{
	w.AddText(a.text, a.at.x, a.at.y, a.colour, a.right);
}

template<class Widget, class Args> static auto
PutText(Widget &w, const Args &a, long) -> decltype(w.AddText(a.text, { a.at.x, a.at.y }, a.colour, a.right))
{
	w.AddText(a.text, { a.at.x, a.at.y }, a.colour, a.right);
}

template<class Widget, class Args> static auto
PutPicture(Widget &w, const Args &a, int) -> decltype(w.AddPicture(a.sprite, a.at.x, a.at.y, a.size.x, a.size.y, a.colour))
{
	w.AddPicture(a.sprite, a.at.x, a.at.y, a.size.x, a.size.y, a.colour);
}

template<class Widget, class Args> static auto
PutPicture(Widget &w, const Args &a, long) -> decltype(w.AddPicture(a.sprite, { a.at.x, a.at.y, a.size.x, a.size.y }, a.colour))
{
	w.AddPicture(a.sprite, { a.at.x, a.at.y, a.size.x, a.size.y }, a.colour);
}

template<class Widget, class Args> static auto
PutShadowed(Widget &w, const Args &a, int) -> decltype(w.AddPicture(a.sprite, a.shadow, a.at.x, a.at.y, a.size.x, a.size.y, a.colour))
{
	w.AddPicture(a.sprite, a.shadow, a.at.x, a.at.y, a.size.x, a.size.y, a.colour);
}

template<class Widget, class Args> static auto
PutShadowed(Widget &w, const Args &a, long) -> decltype(w.AddPicture(a.sprite, a.shadow, { a.at.x, a.at.y, a.size.x, a.size.y }, a.colour))
{
	w.AddPicture(a.sprite, a.shadow, { a.at.x, a.at.y, a.size.x, a.size.y }, a.colour);
}

template<class Widget, class Args> static auto
PutSwitchTitle(Widget &w, const Args &a, int) -> decltype(w.AddTitle(a.text, a.selected, a.at.x, a.at.y, a.right))
{
	w.AddTitle(a.text, a.selected, a.at.x, a.at.y, a.right);
}

template<class Widget, class Args> static auto
PutSwitchTitle(Widget &w, const Args &a, long) -> decltype(w.AddTitle(a.text, a.selected, { a.at.x, a.at.y }, a.right))
{
	w.AddTitle(a.text, a.selected, { a.at.x, a.at.y }, a.right);
}

template<class Widget, class Args> static auto
PutOption(Widget &w, const Args &a, int) -> decltype(w.AddOption(a.text, a.at.x, a.at.y, a.trigger, a.selected, a.right) != nil)
{
	return w.AddOption(a.text, a.at.x, a.at.y, a.trigger, a.selected, a.right) != nil;
}

template<class Widget, class Args> static auto
PutOption(Widget &w, const Args &a, long) -> decltype(w.AddOption(a.text, { a.at.x, a.at.y }, a.trigger, { a.selected, a.right }) != nil)
{
	return w.AddOption(a.text, { a.at.x, a.at.y }, a.trigger, { a.selected, a.right }) != nil;
}

template<class Widget, class Args> static auto
PutLines(Widget &w, const Args &a, int) -> decltype(w.AddOption(a.text, a.at.x, a.at.y, a.below, a.belowAt.x, a.belowAt.y, a.trigger, a.selected, a.right) != nil)
{
	return w.AddOption(a.text, a.at.x, a.at.y, a.below, a.belowAt.x, a.belowAt.y, a.trigger, a.selected, a.right) != nil;
}

template<class Widget, class Args> static auto
PutLines(Widget &w, const Args &a, long) -> decltype(w.AddOption({ a.text, a.at.x, a.at.y }, { a.below, a.belowAt.x, a.belowAt.y }, a.trigger, { a.selected, a.right }) != nil)
{
	return w.AddOption({ a.text, a.at.x, a.at.y }, { a.below, a.belowAt.x, a.belowAt.y }, a.trigger, { a.selected, a.right }) != nil;
}

template<class Widget, class Args> static auto
PutIcon(Widget &w, const Args &a, int) -> decltype(w.AddOption(a.sprite, a.moves, a.at.x, a.at.y, a.size, a.trigger, a.selected) != nil)
{
	return w.AddOption(a.sprite, a.moves, a.at.x, a.at.y, a.size, a.trigger, a.selected) != nil;
}

template<class Widget, class Args> static auto
PutIcon(Widget &w, const Args &a, long) -> decltype(w.AddOption({ a.sprite, a.moves, a.at.x, a.at.y }, a.size, a.trigger, a.selected) != nil)
{
	return w.AddOption({ a.sprite, a.moves, a.at.x, a.at.y }, a.size, a.trigger, a.selected) != nil;
}

template<class Widget, class Args> static auto
PutTickBox(Widget &w, const Args &a, int) -> decltype(w.AddTickBox(a.at.x, a.at.y, a.width, a.height, a.heightRight, a.trigger, a.always))
{
	w.AddTickBox(a.at.x, a.at.y, a.width, a.height, a.heightRight, a.trigger, a.always);
}

template<class Widget, class Args> static auto
PutTickBox(Widget &w, const Args &a, long) -> decltype(w.AddTickBox({ a.at.x, a.at.y, a.width, a.height, a.heightRight }, a.trigger, a.always))
{
	w.AddTickBox({ a.at.x, a.at.y, a.width, a.height, a.heightRight }, a.trigger, a.always);
}

static void
BuildPicture(void)
{
	CMenuPictureAndText *w = gPicture.New();
	w->SetNewOldShadowWrapX(Half(), WidgetPos(), WidgetPos());
	w->SetNewOldTextScale(Half(), WidgetSize(), WidgetSize());
	for(int32 i = GenRange(0, 22); i > 0; i--){
		wchar *text = WidgetText();
		float x = WidgetPos(), y = WidgetPos();
		CRGBA colour = WidgetColour();
		PutText(*w, NewText{ text, { x, y }, colour, Half() }, 0);
	}
	for(int32 i = GenRange(0, 7); i > 0; i--){
		CSprite2d *sprite = WidgetSprite(), *shadow = WidgetSprite();
		float x = WidgetPos(), y = WidgetPos();
		float width = (float)GenRange(1, 80), height = (float)GenRange(1, 80);
		if(Half())
			PutShadowed(*w, NewPicture{ sprite, shadow, { x, y }, { width, height }, WidgetColour() }, 0);
		else
			PutPicture(*w, NewPicture{ sprite, nil, { x, y }, { width, height }, WidgetColour() }, 0);
	}
	if(Half())
		w->SetTextsColor(WidgetColour());
}

template<typename T>
static void
DressChoice(T *w)
{
	wchar *title = WidgetText();
	float x = WidgetPos(), y = WidgetPos();
	w->AddTitle(title, x, y, Half());
	CRGBA titleColour = WidgetColour(), normal = WidgetColour();
	w->SetColors(titleColour, normal, WidgetColour());
	bool scale = Half();
	CVector2D now = WidgetSize(), then = WidgetSize();
	w->SetNewOldTextScale(scale, now, then, Half());
}

static void
BuildChoice(void)
{
	CMenuMultiChoiceTriggeredAlways *w = gChoice.New();
	DressChoice(w);
	for(int32 i = GenRange(1, 18); i > 0; i--){
		wchar *text = WidgetText();
		float x = WidgetPos(), y = WidgetPos();
		bool selected = Half();
		CMenuMultiChoiceTriggered::Trigger trigger = Half() ? WidgetTrigger<1, CMenuMultiChoiceTriggered> : WidgetTrigger<2, CMenuMultiChoiceTriggered>;
		gWidgetHash.U32(PutOption(*w, NewOption<CMenuMultiChoiceTriggered::Trigger>{ text, { x, y }, trigger, selected, Half() }, 0));
	}
	w->m_defaultCancel = Half() ? WidgetTrigger<3, CMenuMultiChoiceTriggered> : nil;
	w->m_alwaysNormalTrigger = Half() ? WidgetTrigger<4, CMenuMultiChoiceTriggered> : nil;
	w->m_alwaysHighlightTrigger = Half() ? WidgetTrigger<5, CMenuMultiChoiceTriggered> : nil;
	w->m_alwaysTrigger = Half() ? WidgetTrigger<6, CMenuMultiChoiceTriggered> : nil;
}

static void
BuildPictured(void)
{
	CMenuMultiChoicePicturedTriggeredAnyMove *w = gPictured.New();
	DressChoice(w);
	int32 num = GenRange(1, 18);
	for(int32 i = 0; i < num; i++){
		FEC_MOVETAB moves = WidgetMoves(Min(num, (int32)NUM_MULTICHOICE_OPTIONS));
		CSprite2d *sprite = WidgetSprite();
		float x = WidgetPos(), y = WidgetPos();
		float width = (float)GenRange(1, 80);
		CVector2D size(width, (float)GenRange(1, 80));
		bool selected = Half();
		CMenuMultiChoicePicturedTriggered::Trigger trigger = Half() ? WidgetTrigger<7, CMenuMultiChoicePicturedTriggered> : WidgetTrigger<8, CMenuMultiChoicePicturedTriggered>;
		gWidgetHash.U32(PutIcon(*w, NewIcon<CMenuMultiChoicePicturedTriggered::Trigger>{ sprite, Often() ? &moves : nil, { x, y }, size, trigger, selected }, 0));
	}
	w->m_defaultCancel = Half() ? WidgetTrigger<9, CMenuMultiChoicePicturedTriggered> : nil;
}

static void
BuildTwoLines(void)
{
	CMenuMultiChoiceTwoLinesTriggered *w = gTwoLines.New();
	DressChoice(w);
	for(int32 i = GenRange(1, 18); i > 0; i--){
		wchar *text = WidgetText(), *below = WidgetText();
		float x = WidgetPos(), y = WidgetPos(), x2 = WidgetPos(), y2 = WidgetPos();
		bool selected = Half(), right = Half();
		CMenuMultiChoiceTwoLinesTriggered::Trigger trigger = WidgetTrigger<10, CMenuMultiChoiceTwoLinesTriggered>;
		if(Half())
			gWidgetHash.U32(PutOption(*w, NewOption<CMenuMultiChoiceTwoLinesTriggered::Trigger>{ text, { x, y }, trigger, selected, right }, 0));
		else
			gWidgetHash.U32(PutLines(*w, NewLines<CMenuMultiChoiceTwoLinesTriggered::Trigger>{ text, below, { x, y }, { x2, y2 }, trigger, selected, right }, 0));
	}
	w->m_defaultCancel = Half() ? WidgetTrigger<11, CMenuMultiChoiceTwoLinesTriggered> : nil;
}

static void
BuildOnOff(void)
{
	CMenuOnOffTriggered *w = gOnOff.New();
	CRGBA title = WidgetColour();
	w->SetColors(title, WidgetColour());
	bool scale = Half();
	CVector2D now = WidgetSize(), then = WidgetSize();
	w->SetNewOldTextScale(scale, now, then, Half());
	float x = WidgetPos(), y = WidgetPos();
	CMenuOnOffTriggered::Trigger trigger = Often() ? WidgetTrigger<12, CMenuOnOffTriggered> : nil;
	w->SetOptionPosition(x, y, trigger, Half());
	wchar *text = WidgetText();
	x = WidgetPos();
	y = WidgetPos();
	bool selected = Half();
	PutSwitchTitle(*w, NewTitle{ text, { x, y }, selected, Half() }, 0);
	w->m_type = GenRange(0, 1);
}

static void
BuildSlider(void)
{
	CMenuSliderTriggered *w = gSlider.New();
	CRGBA title = WidgetColour(), percentage = WidgetColour(), left = WidgetColour();
	w->SetColors(title, percentage, left, WidgetColour());
	float x = WidgetPos(), y = WidgetPos(), width = (float)GenRange(20, 200), height = (float)GenRange(2, 40);
	float heightRight = (float)GenRange(2, 40);
	CMenuSliderTriggered::Trigger trigger = Often() ? WidgetTrigger<13, CMenuSliderTriggered> : nil;
	CMenuSliderTriggered::Trigger always = Half() ? WidgetTrigger<14, CMenuSliderTriggered> : nil;
	PutTickBox(*w, NewTickBox<CMenuSliderTriggered::Trigger>{ { x, y }, width, height, heightRight, trigger, always }, 0);
	wchar *text = WidgetText();
	x = WidgetPos();
	w->AddTitle(text, x, WidgetPos());
	w->m_bDrawPercentage = Half();
	w->m_style = GenRange(0, 2);
	w->SetMenuSelection(GenRange(-2, 102));
}

static void
BuildLines(void)
{
	CMenuLineLister *w = gLines.New();
	w->SetLinesColor(WidgetColour());
	w->m_width = (float)GenRange(100, 500);
	w->m_height = (float)GenRange(50, 450);
	w->m_lineSpacing = (float)GenRange(5, 30);
	for(int32 i = GenRange(0, 53); i > 0; i--){
		wchar *left = WidgetText();
		gWidgetHash.U32(w->AddTextLine(left, WidgetText()));
	}
	if(GenRange(0, 7) == 0)
		w->ResetNumberOfTextLines();
	w->m_scrollPosition = w->m_lineSpacing * GenRange(0, w->m_numLines + 14);
}

static CMenuPage*
WidgetPage(int32 round)
{
	return round % 2 ? gMovePage.Get() : gPage.Get();
}

enum { NUM_WIDGETS = 8 };

// the way from this widget to the others on the page
static FEC_MOVETAB
MovesOnPage(int32 first, int32 num)
{
	FEC_MOVETAB moves = WidgetMoves(Min(num, (int32)NUM_PAGE_WIDGETS));
	// a picture cannot be active, so nothing leads there directly
	int8 *way[] = { &moves.right, &moves.left, &moves.down, &moves.up };
	for(int32 n = 0; n < ARRAY_SIZE(way); n++)
		if(*way[n] >= 0 && (first + *way[n]) % NUM_WIDGETS == 0)
			*way[n] = -1;
	return moves;
}

static void
SetUpPage(CMenuPage *page)
{
	if(Often()){
		bool drop = Often();
		CRGBA colour = WidgetColour();
		page->SetShadows(drop, colour, WidgetSize());
	}
	if(Half())
		page->SetAlpha(GenRange(0, 255));
	page->ActivatePage();
}

static void
PutWidgetsOnPage(int32 round)
{
	CMenuBase *widgets[NUM_WIDGETS] = { gPicture.Get(), gChoice.Get(), gPictured.Get(), gTwoLines.Get(), gOnOff.Get(), gSlider.Get(), gLines.Get(), gDummy.Get() };
	int32 first = GenRange(0, NUM_WIDGETS - 1), num = GenRange(0, 9) == 0 ? 12 : GenRange(3, 8);
	for(int32 i = 0; i < num; i++){
		CMenuBase *widget = widgets[(first + i) % NUM_WIDGETS];
		float x = WidgetPos();
		widget->SetPosition(x, WidgetPos());
		widget->m_bTwoState = Half();
		if(round % 2){
			FEC_MOVETAB moves = MovesOnPage(first, num);
			gWidgetHash.U32(gMovePage.Get()->AddMenu(widget, &moves));
		}else
			gWidgetHash.U32(gPage.Get()->AddMenu(widget));
	}
}

static void
BuildWidgets(int32 round)
{
	BuildPicture();
	BuildChoice();
	BuildPictured();
	BuildTwoLines();
	BuildOnOff();
	BuildSlider();
	BuildLines();
	gDummy.New();
	gPage.New();
	gMovePage.New();
	PutWidgetsOnPage(round);
	SetUpPage(WidgetPage(round));
}

static void (*const aPageMoves[])(CMenuPage *page) = {
	[](CMenuPage *page) { page->GoPrev(); },
	[](CMenuPage *page) { page->GoNext(); },
	[](CMenuPage *page) { page->GoLeft(); },
	[](CMenuPage *page) { page->GoRight(); },
	[](CMenuPage *page) { page->GoUp(); },
	[](CMenuPage *page) { page->GoDown(); },
	[](CMenuPage *page) { page->GoLeftStill(); },
	[](CMenuPage *page) { page->GoRightStill(); },
	[](CMenuPage *page) { page->GoUpStill(); },
	[](CMenuPage *page) { page->GoDownStill(); },
	[](CMenuPage *page) { page->SelectDefaultCancelAction(); },
	[](CMenuPage *page) { page->SelectCurrentOptionUnderCursor(); },
	[](CMenuPage *page) { page->GoUpMenuOnPage(); },
	[](CMenuPage *page) { page->GoDownMenuOnPage(); },
	[](CMenuPage *page) { page->GoLeftMenuOnPage(); },
	[](CMenuPage *page) { page->GoRightMenuOnPage(); },
	[](CMenuPage *page) { page->ActiveMenuTwoState_SelectNextPosition(); },
	[](CMenuPage *page) { page->m_pCurrentControl->SetMenuSelection(GenRange(0, 40)); },
	[](CMenuPage *page) { page->m_pCurrentControl->ActivateMenu(Half()); },
	[](CMenuPage *page) { page->m_pCurrentControl->GoLast(); },
};

static void
MoveOnPage(CMenuPage *page)
{
	aPageMoves[GenRange(0, ARRAY_SIZE(aPageMoves) - 1)](page);
}

static void
HashPage(CMenuPage *page)
{
	gWidgetHash.I32(page->m_cursor);
	gWidgetHash.I32(page->m_numControls);
	gWidgetHash.U32(page->IsActiveMenuTwoState());
	for(int32 i = 0; i < page->m_numControls; i++)
		gWidgetHash.I32(page->m_controls[i]->GetMenuSelection());
	gWidgetHash.I32(gChoice.Get()->m_cursor);
	gWidgetHash.I32(gPictured.Get()->m_cursor);
	gWidgetHash.I32(gTwoLines.Get()->m_cursor);
	gWidgetHash.I32(gSlider.Get()->m_value);
	gWidgetHash.F(gLines.Get()->m_scrollPosition);
	gWidgetHash.F(gLines.Get()->m_scrollSpeed);
}

static void
DrawPage(CMenuPage *page)
{
	CRGBA option = WidgetColour(), title = WidgetColour();
	float x = WidgetPos() / 4.0f, y = WidgetPos() / 4.0f;
	switch(GenRange(0, 3)){
	case 0: page->DrawNormal(x, y); break;
	case 1: page->DrawHighlighted(title, x, y); break;
	default: page->Draw(option, title, x, y); break;
	}
	CFont::DrawFonts();
}

void
UpdateWidgets(void)
{
	int32 round = gFrame / WIDGET_ROUND;
	gWidgetHash = Hasher();
	if(gFrame % WIDGET_ROUND == 0 || gPage.Get()->m_numControls + gMovePage.Get()->m_numControls == 0)
		BuildWidgets(round);
	CMenuPage *page = WidgetPage(round);
	for(int32 i = 0; i < WIDGET_MOVES; i++){
		MoveOnPage(page);
		HashPage(page);
	}
	CFontDetails details = CFont::Details;
	HoldDrawing(true);
	CFont::DrawFonts(); // what the game still had to print
	DrawPage(page);
	HoldDrawing(false);
	CFont::Details = details;
	gAnswers = gWidgetHash.h;
}

} // namespace harness

#endif
