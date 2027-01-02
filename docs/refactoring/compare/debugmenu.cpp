// The old and the new debug menu side by side: a menu with numbers of all ten types is filled, and then keys, the mouse and its wheel are used by chance. Drawing writes down every text and its place
// drawn: src/extras/debugmenu.cpp 6d4469f73 636b50940
#include <cinttypes>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint32_t uint32; typedef int32_t int32; typedef uint64_t uint64; typedef int64_t int64;
#define nil NULL
enum RsKeyCodes{rsLEFT=1,rsRIGHT,rsUP,rsDOWN,rsPGUP,rsPGDN,rsENTER,rsBACKSP,rsRSHIFT,rsLSHIFT,rsLCTRL,rsRCTRL,KEYS}; enum{MENUFONT_NORMAL,MENUFONT_SEL_ACTIVE,MENUFONT_SEL_INACTIVE,MENUFONT_MOUSE};
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void S(const char*s){while(*s)L(*s++);L(0);}
struct RwRect{int x,y,w,h;}; struct RwRaster; struct Pt{int x,y;}; int fontscale=1;
bool down[KEYS],was[KEYS]; struct{bool GetIsKeyboardKeyJustDown(int k){return down[k]&&!was[k];}bool GetIsKeyboardKeyDown(int k){return down[k];}}ControlsManager;
struct CPad{struct State{bool WHEELUP,WHEELDN;};static State NewMouseControllerState;}; CPad::State CPad::NewMouseControllerState; int now; struct CTimer{static int GetTimeInMilliseconds(){return now;}};
Pt fontGetStringSize(const char*s){return{(int)strlen(s)*8,14};} Pt fontPrint(const char*s,float x,float y,int st){S(s);L((int)x);L((int)y);L(st);return fontGetStringSize(s);} int fontGetLen(int n){return n*8;}
namespace Old {
typedef void (*TriggerFunc)(void); struct Menu;
struct MenuEntry{int type;const char*name;MenuEntry*next;RwRect r;Menu*menu;MenuEntry(const char*name);virtual~MenuEntry(void){free((void*)name);}};
enum EntryType
{
	MENUEMPTY = 0,
	MENUSUB,
	MENUVAR,

	MENUVAR_INT,
	MENUVAR_FLOAT,
	MENUVAR_CMD,

	MENUSCROLL	// dummy
};

struct Menu
{
	Menu *parent;
	RwRect r;
	MenuEntry *entries;
	int numEntries;
	int maxNameWidth, maxValWidth;

	MenuEntry *findEntry(const char *entryname);
	void insertEntrySorted(MenuEntry *entry);
	void appendEntry(MenuEntry *entry);

	bool isScrollingUp, isScrollingDown;
	int scrollStart;
	int numVisible;
	RwRect scrollUpR, scrollDownR;
	void scroll(int off);

	int selection;
	MenuEntry *selectedEntry;	// updated by update
	void changeSelection(int newsel);
	void changeSelection(MenuEntry *e);

	void update(void);
	void draw(void);
	Menu(void){ memset(this, 0, sizeof(Menu)); }
	~Menu(void);
};
extern Menu toplevel;

struct MenuEntry_Sub : MenuEntry
{
	Menu *submenu;

	MenuEntry_Sub(const char *name, Menu *menu);
	~MenuEntry_Sub(void) { delete submenu; }
};

struct MenuEntry_Var : MenuEntry
{
	int maxvallen;
	int vartype;
	bool wrapAround;

	virtual void processInput(bool mouseOver, bool selected) = 0;
	int getValWidth(void) { return maxvallen; }
	virtual void getValStr(char *str, int len) = 0;
	MenuEntry_Var(const char *name, int type);
};

struct MenuEntry_Int : MenuEntry_Var
{
	virtual void setStrings(const char **strings) = 0;
	virtual int findStringLen(void) = 0;
	MenuEntry_Int(const char *name);
};

#define INTTYPES \
	X(Int8, int8, 4, "%4" PRId8) \
	X(Int16, int16, 6, "%6" PRId16) \
	X(Int32, int32, 11, "%11" PRId32) \
	X(Int64, int64, 21, "%21" PRId64) \
	X(UInt8, uint8, 4, "%4" PRIu8) \
	X(UInt16, uint16, 6, "%6" PRIu16) \
	X(UInt32, uint32, 11, "%11" PRIu32) \
	X(UInt64, uint64, 21, "%21" PRIu64)
#define FLOATTYPES \
	X(Float32, float, 11, "%11.3f") \
	X(Float64, double, 11, "%11.3lf")

#define X(NAME, TYPE, MAXLEN, FMT) \
struct MenuEntry_##NAME : MenuEntry_Int														       \
{																		       \
	TYPE *variable;																       \
	TYPE lowerBound, upperBound;														       \
	TYPE step;																       \
	TriggerFunc triggerFunc;														       \
	const char *fmt;															       \
	const char **strings;															       \
																		       \
	void processInput(bool mouseOver, bool selected);														       \
	void getValStr(char *str, int len);													       \
																		       \
	void setStrings(const char **strings);													       \
	int findStringLen(void);														       \
	MenuEntry_##NAME(const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings);     \
};
INTTYPES
#undef X

#define X(NAME, TYPE, MAXLEN, FMT) \
struct MenuEntry_##NAME : MenuEntry_Var												 \
{																 \
	TYPE *variable;														 \
	TYPE lowerBound, upperBound;												 \
	TYPE step;														 \
	TriggerFunc triggerFunc;												 \
	const char *fmt;													 \
																 \
	void processInput(bool mouseOver, bool selected);												 \
	void getValStr(char *str, int len);											 \
																 \
	MenuEntry_##NAME(const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound);	 \
};
FLOATTYPES
#undef X

struct MenuEntry_Cmd : MenuEntry_Var
{
	TriggerFunc triggerFunc;

	void processInput(bool mouseOver, bool selected);
	void getValStr(char *str, int len);

	MenuEntry_Cmd(const char *name, TriggerFunc triggerFunc);
};


Menu *findMenu(const char *name);



#define MUHKEYS \
	X(leftjustdown, rsLEFT) \
	X(rightjustdown, rsRIGHT) \
	X(upjustdown, rsUP) \
	X(downjustdown, rsDOWN) \
	X(pgupjustdown, rsPGUP) \
	X(pgdnjustdown, rsPGDN)

#define MUHBUTTONS \
	X(button1justdown, 1) \
	X(button2justdown, 2) \
	X(button3justdown, 3)

#define REPEATDELAY 700
#define REPEATINTERVAL 50
#define X(var, keycode) static int var;
MUHKEYS
#undef X
static int downtime;
static int repeattime;
static int lastkeydown;
static int *keyptr;

static int buttondown[3];
static int lastbuttondown;
static int *buttonptr;
static int button1justdown, button2justdown, button3justdown;
static float mouseX, mouseY;

static int menuOn;
static int menuInitialized;
static int screenWidth, screenHeight;
static RwRaster *cursor, *arrow;

static int firstBorder = 10;
static int topBorder = 40;	//10;
static int leading = 4;
static int gap = 10;
static int minwidth = 100;

void drawMouse(void);
void drawArrow(RwRect r, int direction, int style);

Menu toplevel;
Menu *activeMenu = &toplevel;
Menu *deepestMenu = &toplevel;
Menu *mouseOverMenu;
MenuEntry *mouseOverEntry;
MenuEntry scrollUpEntry("SCROLLUP"), scrollDownEntry("SCROLLDOWN");	// dummies


#define KEYJUSTDOWN(k) ControlsManager.GetIsKeyboardKeyJustDown((RsKeyCodes)k)
#define KEYDOWN(k) ControlsManager.GetIsKeyboardKeyDown((RsKeyCodes)k)
#define CTRLJUSTDOWN(key) \
	       ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYJUSTDOWN((RsKeyCodes)key) || \
	        (KEYJUSTDOWN(rsLCTRL) || KEYJUSTDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#define CTRLDOWN(key) ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))


bool
isMouseInRect(RwRect r)
{
	return (mouseX >= r.x && mouseX < r.x+r.w &&
		mouseY >= r.y && mouseY < r.y+r.h);
}

/*
 * MenuEntry
 */

MenuEntry::MenuEntry(const char *name)
{
	this->type = MENUEMPTY;
	this->name = strdup(name);
	this->next = nil;
	this->menu = nil;
}

MenuEntry_Sub::MenuEntry_Sub(const char *name, Menu *menu)
: MenuEntry(name)
{
	this->type = MENUSUB;
	this->submenu = menu;
}

MenuEntry_Var::MenuEntry_Var(const char *name, int vartype)
: MenuEntry(name)
{
	this->type = MENUVAR;
	this->vartype = vartype;
	this->maxvallen = 0;
	this->wrapAround = false;
}

/*
 * *****************************
 * MenuEntry_Int
 * *****************************
 */

MenuEntry_Int::MenuEntry_Int(const char *name)
: MenuEntry_Var(name, MENUVAR_INT)
{
}

#define X(NAME, TYPE, MAXLEN, FMT) \
int								     \
MenuEntry_##NAME::findStringLen(void){				     \
	TYPE i;							     \
	int len, maxlen = 0;					     \
	for(i = this->lowerBound; i <= this->upperBound; i++){	     \
		len = strlen(this->strings[i-this->lowerBound]);     \
		if(len > maxlen)				     \
			maxlen = len;				     \
	}							     \
	return maxlen;						     \
}								     \
void								     \
MenuEntry_##NAME::processInput(bool mouseOver, bool selected)				     \
{								     \
	TYPE v, oldv;						     \
	int overflow = 0;					     \
	int underflow = 0;					     \
								     \
	v = *this->variable;					     \
	oldv = v;						     \
								     \
	if((selected && leftjustdown) || (mouseOver && button3justdown)){					     \
		v -= this->step;				     \
		if(v > oldv)					     \
			underflow = 1;				     \
	}							     \
	if((selected && rightjustdown) || (mouseOver && button1justdown)){					     \
		v += this->step;				     \
		if(v < oldv)					     \
			overflow = 1;				     \
	}							     \
	if(this->wrapAround){					     \
		if(v > this->upperBound || overflow) v = this->lowerBound;	     \
		if(v < this->lowerBound || underflow) v = this->upperBound;	     \
	}else{									     \
		if(v > this->upperBound || overflow) v = this->upperBound;	     \
		if(v < this->lowerBound || underflow) v = this->lowerBound;	     \
	}							     \
								     \
	*this->variable = v;					     \
	if(oldv != v && this->triggerFunc)			     \
		this->triggerFunc();				     \
}								     \
void											       \
MenuEntry_##NAME::getValStr(char *str, int len)						       \
{											       \
	static char tmp[20];								       \
	if(this->strings){								       \
		snprintf(tmp, 20, "%%%ds", this->maxvallen);				       \
		if(*this->variable < this->lowerBound || *this->variable > this->upperBound){  \
			snprintf(str, len, "ERROR");					       \
			return;								       \
		}									       \
		snprintf(str, len, tmp, this->strings[*this->variable-this->lowerBound]);      \
	}else										       \
		snprintf(str, len, this->fmt, *this->variable);				       \
}											       \
void																			   \
MenuEntry_##NAME::setStrings(const char **strings)													   \
{																			   \
	this->strings = strings;															   \
	if(this->strings)																   \
		this->maxvallen = findStringLen();													   \
}																			   \
MenuEntry_##NAME::MenuEntry_##NAME(const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings)   \
: MenuEntry_Int(name)																	   \
{																			   \
	this->variable = ptr;																   \
	this->step = step;																   \
	this->lowerBound = lowerBound;															   \
	this->upperBound = upperBound;															   \
	this->triggerFunc = triggerFunc;														   \
	this->maxvallen = MAXLEN;															   \
	this->fmt = FMT;																   \
	this->setStrings(strings);																   \
}
INTTYPES
#undef X

/*
 * *****************************
 * MenuEntry_Float
 * *****************************
 */

#define X(NAME, TYPE, MAXLEN, FMT) \
MenuEntry_##NAME::MenuEntry_##NAME(const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound)	     \
: MenuEntry_Var(name, MENUVAR_FLOAT)															     \
{																	     \
	this->variable = ptr;														     \
	this->step = step;														     \
	this->lowerBound = lowerBound;													     \
	this->upperBound = upperBound;													     \
	this->triggerFunc = triggerFunc;												     \
	this->maxvallen = MAXLEN;													     \
	this->fmt = FMT;														     \
}																	     \
void																	     \
MenuEntry_##NAME::getValStr(char *str, int len)												     \
{																	     \
	snprintf(str, len, this->fmt, *this->variable);											     \
}																	     \
void																	     \
MenuEntry_##NAME::processInput(bool mouseOver, bool selected)													     \
{																	     \
	float v, oldv;															     \
	int overflow = 0;					     \
	int underflow = 0;					     \
																	     \
	v = *this->variable;														     \
	oldv = v;															     \
																	     \
	if((selected && leftjustdown) || (mouseOver && button3justdown)){					     \
		v -= this->step;				     \
		if(v > oldv)					     \
			underflow = 1;				     \
	}							     \
	if((selected && rightjustdown) || (mouseOver && button1justdown)){					     \
		v += this->step;				     \
		if(v < oldv)					     \
			overflow = 1;				     \
	}							     \
	if(this->wrapAround){					     \
		if(v > this->upperBound || overflow) v = this->lowerBound;	     \
		if(v < this->lowerBound || underflow) v = this->upperBound;	     \
	}else{									     \
		if(v > this->upperBound || overflow) v = this->upperBound;	     \
		if(v < this->lowerBound || underflow) v = this->lowerBound;	     \
	}							     \
																	     \
	*this->variable = v;														     \
	if(oldv != v && this->triggerFunc)												     \
		this->triggerFunc();													     \
}

FLOATTYPES
#undef X

/*
 * *****************************
 * MenuEntry_Cmd
 * *****************************
 */

static bool
IsTriggered(MenuEntry_Cmd *entry, bool mouseOver, bool selected)
{
	return entry->triggerFunc && (selected && (leftjustdown || rightjustdown) || (mouseOver && button1justdown));
}

void
MenuEntry_Cmd::processInput(bool mouseOver, bool selected)
{
	// Don't execute on button3
	if(IsTriggered(this, mouseOver, selected))
		this->triggerFunc();
}

void
MenuEntry_Cmd::getValStr(char *str, int len)
{
	strncpy(str, "<", len);
}

MenuEntry_Cmd::MenuEntry_Cmd(const char *name, TriggerFunc triggerFunc)
: MenuEntry_Var(name, MENUVAR_CMD)
{
	this->maxvallen = 1;
	this->triggerFunc = triggerFunc;
}


/*
 * *****************************
 * Menu
 * *****************************
 */

void
Menu::scroll(int off) {
	if(isScrollingUp && off < 0)
		scrollStart += off;
	if(isScrollingDown && off > 0)
		scrollStart += off;
	if(scrollStart < 0) scrollStart = 0;
	if(scrollStart > numEntries-numVisible) scrollStart = numEntries-numVisible;
}

void
Menu::changeSelection(int newsel){
	selection = newsel;
	if(selection < 0) selection = 0;
	if(selection >= numEntries) selection = numEntries-1;
	if(selection < scrollStart) scrollStart = selection;
	if(selection >= scrollStart+numVisible) scrollStart = selection-numVisible+1;
}

void
Menu::changeSelection(MenuEntry *sel)
{
	MenuEntry *e;
	int i = 0;
	for(e = this->entries; e; e = e->next){
		if(e == sel){
			this->selection = i;
			this->selectedEntry = sel;
			break;
		}
		i++;
	}
}



MenuEntry*
Menu::findEntry(const char *entryname)
{
	MenuEntry *m;
	for(m = this->entries; m; m = m->next)
		if(strcmp(entryname, m->name) == 0)
			return m;
	return nil;
}

void
Menu::insertEntrySorted(MenuEntry *entry)
{
	MenuEntry **mp;
	int cmp;
	for(mp = &this->entries; *mp; mp = &(*mp)->next){
		cmp = strcmp(entry->name, (*mp)->name);
		if(cmp == 0)
			return;
		if(cmp < 0)
			break;
	}
	entry->next = *mp;
	*mp = entry;
	entry->menu = this;
	this->numEntries++;
}

void
Menu::appendEntry(MenuEntry *entry)
{
	MenuEntry **mp;
	for(mp = &this->entries; *mp; mp = &(*mp)->next);
	entry->next = *mp;
	*mp = entry;
	entry->menu = this;
	this->numEntries++;
}

static void
GrowValueWidth(MenuEntry *e, int &maxValWidth)
{
	int valwidth = fontGetLen(((MenuEntry_Var*)e)->getValWidth());
	if(valwidth > maxValWidth)
		maxValWidth = valwidth;
}

static void
MeasureEntry(Menu *menu, int i, MenuEntry *e, int onscreen)
{
	if(i >= menu->scrollStart && onscreen)
		menu->numVisible++;

	if(e->type == MENUVAR){
		GrowValueWidth(e, menu->maxValWidth);
	}
	if(e->r.w > menu->maxNameWidth)
		menu->maxNameWidth = e->r.w;
}

void
Menu::update(void)
{
	int i;
	int x, y;
	Pt sz;
	MenuEntry *e;
	int onscreen;
	x = this->r.x;
	y = this->r.y + 18;
	int end = this->r.y+this->r.h - 18;
	this->numVisible = 0;

	deepestMenu = this;

	int bottomy = end;
	onscreen = 1;
	i = 0;
	this->maxNameWidth = 0;
	this->maxValWidth = 0;
	this->isScrollingUp = this->scrollStart > 0;
	this->isScrollingDown = false;
	this->selectedEntry = nil;
	for(e = this->entries; e; e = e->next){
		sz = fontGetStringSize(e->name);
		e->r.x = x;
		e->r.y = y;
		e->r.w = sz.x;
		e->r.h = sz.y;

		if(i == this->selection)
			this->selectedEntry = e;

		if(i >= this->scrollStart)
			y += sz.y + leading*fontscale;
		if(y >= end){
			this->isScrollingDown = true;
			onscreen = 0;
		}else
			bottomy = y;
		MeasureEntry(this, i, e, onscreen);
		i++;
	}
	if(this->r.w < maxNameWidth + maxValWidth + gap*fontscale)
		this->r.w = maxNameWidth + maxValWidth + gap*fontscale;

	this->scrollUpR = this->r;
	this->scrollUpR.h = 16;
	this->scrollDownR = this->scrollUpR;
	this->scrollDownR.y = bottomy;

	// Update active submenu
	if(this->selectedEntry && this->selectedEntry->type == MENUSUB){
		Menu *submenu = ((MenuEntry_Sub*)this->selectedEntry)->submenu;
		submenu->r.x = this->r.x+this->r.w + 10;
		submenu->r.y = this->r.y;
		submenu->r.w = minwidth;	// update menu will expand
		submenu->r.h = this->r.h;
		submenu->update();
	}
}

static int
GetEntryStyle(Menu *menu, MenuEntry *e, int i)
{
	int style = MENUFONT_NORMAL;
	if(i == menu->selection)
		style = menu == activeMenu ? MENUFONT_SEL_ACTIVE : MENUFONT_SEL_INACTIVE;
	if(style != MENUFONT_SEL_ACTIVE && e == mouseOverEntry)
		style = MENUFONT_MOUSE;

	return style;
}

static void
DrawScrollArrows(Menu *menu)
{
	if(menu->isScrollingUp)
		drawArrow(menu->scrollUpR, -1, isMouseInRect(menu->scrollUpR));
	if(menu->isScrollingDown)
		drawArrow(menu->scrollDownR, 1, isMouseInRect(menu->scrollDownR));
}

static void
DrawEntry(Menu *menu, MenuEntry *e, int i, char *val)
{
	int style = GetEntryStyle(menu, e, i);
	fontPrint(e->name, e->r.x, e->r.y, style);
	if(e->type == MENUVAR){
		int valw = fontGetLen(((MenuEntry_Var*)e)->getValWidth());
		((MenuEntry_Var*)e)->getValStr(val, 100);
		fontPrint(val, e->r.x+menu->r.w-valw, e->r.y, style);
	}
}

void
Menu::draw(void)
{
	static char val[100];
	int i;
	MenuEntry *e;
	i = 0;
	for(e = this->entries; e; e = e->next){
		if(i >= this->scrollStart+this->numVisible)
			break;
		if(i >= this->scrollStart){
			DrawEntry(this, e, i, val);
		}
		i++;
	}

	DrawScrollArrows(this);

	if(this->selectedEntry && this->selectedEntry->type == MENUSUB)
		((MenuEntry_Sub*)this->selectedEntry)->submenu->draw();
}

Menu::~Menu(void)
{
	MenuEntry *e, *next;
	for(e = entries; e; e = next){
		next = e->next;
		delete e;
	}
	memset(this, 0, sizeof(Menu));
}

static Menu*
AddSubmenu(Menu *m, const char *curname)
{
	Menu *submenu = new Menu();
	submenu->parent = m;
	MenuEntry *me = new MenuEntry_Sub(curname, submenu);
	// Don't sort submenus outside the toplevel menu
	if(m == &toplevel)
		m->insertEntrySorted(me);
	else
		m->appendEntry(me);

	return submenu;
}

static void
CutAtSeparator(char *&next)
{
	while(*next){
		if(*next == '|'){
			*next++ = '\0';
			break;
		}
		next++;
	}
}

Menu*
findMenu(const char *name)
{
	Menu *m;
	MenuEntry *e;
	char *tmppath = strdup(name);
	char *next, *curname;

	curname = tmppath;
	next = curname;

	m = &toplevel;
	while(*next){
		curname = next;
		CutAtSeparator(next);
		e = m->findEntry(curname);
		if(e){
			// return an error if the entry exists but isn't a menu
			if(e->type != MENUSUB){
				free(tmppath);
				return nil;
			}
			m = ((MenuEntry_Sub*)e)->submenu;
		}else{
			// Create submenus that don't exist yet
			Menu *submenu = AddSubmenu(m, curname);
			m = submenu;
		}
	}

	free(tmppath);
	return m;
}

static bool
IsVarSelectedAwayFromMouse(void)
{
	return activeMenu->selectedEntry && activeMenu->selectedEntry->type == MENUVAR &&
		mouseOverEntry != activeMenu->selectedEntry;
}

static bool
IsSubmenuSelected(void)
{
	return activeMenu->selectedEntry && activeMenu->selectedEntry->type == MENUSUB;
}

static void
OpenSelectedSubmenu(void)
{
	if(IsSubmenuSelected())
		activeMenu = ((MenuEntry_Sub*)activeMenu->selectedEntry)->submenu;
}

static void
GoBackToParentMenu(void)
{
	if(activeMenu->parent)
		activeMenu = activeMenu->parent;
}

static void
ProcessInputOfVars(void)
{
	if(mouseOverEntry && mouseOverEntry->type == MENUVAR)
		((MenuEntry_Var*)mouseOverEntry)->processInput(true, mouseOverEntry == activeMenu->selectedEntry);
	if(IsVarSelectedAwayFromMouse())
		((MenuEntry_Var*)activeMenu->selectedEntry)->processInput(false, true);
}

static void
ProcessActiveEntry(void)
{
	if(KEYJUSTDOWN(rsENTER)){
		OpenSelectedSubmenu();
	}else if(KEYJUSTDOWN(rsBACKSP)){
		GoBackToParentMenu();
	}else{
		ProcessInputOfVars();
	}
}

static void
RepeatPress(int *pressed)
{
	int curtime = CTimer::GetTimeInMilliseconds();
	if(curtime - downtime > REPEATDELAY){
		if(curtime - repeattime > REPEATINTERVAL){
			repeattime = curtime;
			*pressed = 1;
		}
	}
}

static void
RepeatLastKey(void)
{
	if(lastkeydown){
		if(KEYDOWN(lastkeydown)){
			RepeatPress(keyptr);
		}else{
			lastkeydown = 0;
		}
	}
}

static void
FindMouseOverMenu(void)
{
	Menu *menu;
	for(menu = deepestMenu; menu; menu = menu->parent)
		if(isMouseInRect(menu->r)){
			mouseOverMenu = menu;
			break;
		}
}

static void
ScrollMenuUnderMouse(int lines)
{
	if(mouseOverMenu)
		activeMenu = mouseOverMenu;
	activeMenu->scroll(lines);
}

static void
ScrollWithMouseWheel(int shift)
{
	if(CPad::NewMouseControllerState.WHEELUP){
		ScrollMenuUnderMouse(shift ? -5 : -1);
	}
	if(CPad::NewMouseControllerState.WHEELDN){
		ScrollMenuUnderMouse(shift ? 5 : 1);
	}
}

static void
ScrollWithUpArrow(int shift)
{
	if(mouseOverEntry == &scrollUpEntry){
		if(button1justdown){
			activeMenu = mouseOverEntry->menu;
			activeMenu->scroll(shift ? -5 : -1);
		}
	}
}

static void
ScrollWithArrows(int shift)
{
	ScrollWithUpArrow(shift);
	if(mouseOverEntry == &scrollDownEntry){
		if(button1justdown){
			activeMenu = mouseOverEntry->menu;
			activeMenu->scroll(shift ? 5 : 1);
		}
	}
}

static bool
IsMouseOverEntry(MenuEntry *e)
{
	RwRect r = e->r;
	r.w = mouseOverMenu->r.w;	// span the whole menu
	return isMouseInRect(r);
}

static void
FindMouseOverEntry(void)
{
	// Walk all visibile entries and figure out which one the mouse is over
	MenuEntry *e;
	int i = 0;
	for(e = mouseOverMenu->entries; e; e = e->next){
		if(i >= mouseOverMenu->scrollStart+mouseOverMenu->numVisible)
			break;
		if(i >= mouseOverMenu->scrollStart && IsMouseOverEntry(e)){
			mouseOverEntry = e;
			break;
		}
		i++;
	}
}

static void
FindMouseOverScrollArrow(void)
{
	if(mouseOverMenu->isScrollingUp && isMouseInRect(mouseOverMenu->scrollUpR)){
		mouseOverEntry = &scrollUpEntry;
		mouseOverEntry->r = mouseOverMenu->scrollUpR;
		mouseOverEntry->menu = mouseOverMenu;
		mouseOverEntry->type = MENUSCROLL;
	}
	if(mouseOverMenu->isScrollingDown && isMouseInRect(mouseOverMenu->scrollDownR)){
		mouseOverEntry = &scrollDownEntry;
		mouseOverEntry->r = mouseOverMenu->scrollDownR;
		mouseOverEntry->menu = mouseOverMenu;
		mouseOverEntry->type = MENUSCROLL;
	}
}

static void
RepeatLastButton(void)
{
	if(lastbuttondown){
		if(buttondown[lastbuttondown-1]){
			RepeatPress(buttonptr);
		}else{
			lastbuttondown = 0;
		}
	}
}

static bool
IsEntryClicked(void)
{
	return (button1justdown || button3justdown) && mouseOverEntry;
}

static void
ScrollWithPageKeys(int shift)
{
	if(pgupjustdown)
		activeMenu->scroll(shift ? -5 : -1);
	if(pgdnjustdown)
		activeMenu->scroll(shift ? 5 : 1);
}

void
processInput(void)
{
	int shift = KEYDOWN(rsRSHIFT) || KEYDOWN(rsLSHIFT);
#define X(var, keycode) var = KEYJUSTDOWN(keycode);
	MUHKEYS
#undef X

	// Implement auto-repeat
#define X(var, keycode) \
	if(var){ \
		repeattime = downtime = CTimer::GetTimeInMilliseconds(); \
		lastkeydown = keycode; \
		keyptr = &var; \
	}
	MUHKEYS
#undef X
	RepeatLastKey();

	// Also for mouse buttons
#define X(var, num)							  \
	if(var){							  \
		repeattime = downtime = CTimer::GetTimeInMilliseconds();	  \
		lastbuttondown = num;					  \
		buttonptr = &var;					  \
	}
	MUHBUTTONS
#undef X
	RepeatLastButton();

	// Walk through all visible menus and figure out which one the mouse is over
	mouseOverMenu = nil;
	mouseOverEntry = nil;
	FindMouseOverMenu();
	if(mouseOverMenu){
		FindMouseOverEntry();
		FindMouseOverScrollArrow();
	}

	ScrollWithPageKeys(shift);
	if(downjustdown)
		activeMenu->changeSelection(activeMenu->selection + (shift ? 5 : 1));
	if(upjustdown)
		activeMenu->changeSelection(activeMenu->selection - (shift ? 5 : 1));

	ScrollWithMouseWheel(shift);

	ScrollWithArrows(shift);

	// Have to call this before processInput below because menu entry can change
	if(IsEntryClicked()){
		activeMenu = mouseOverEntry->menu;
		activeMenu->changeSelection(mouseOverEntry);
	}
	ProcessActiveEntry();
}

/*
 * Generate interfaces
 */


#define X(NAME, TYPE, unused1, unused2) \
MenuEntry*																			\
DebugMenuAdd##NAME(const char *path, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings)	\
{																				\
	Menu *m = findMenu(path);																\
	if(m == nil)																		\
		return nil;																		\
	MenuEntry *e = new MenuEntry_##NAME(name, ptr, triggerFunc, step, lowerBound, upperBound, strings);							\
	m->appendEntry(e);							\
	return e;																		\
}
INTTYPES
#undef X

#define X(NAME, TYPE, unused1, unused2) \
MenuEntry*																			\
DebugMenuAdd##NAME(const char *path, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound)	\
{																				\
	Menu *m = findMenu(path);																\
	if(m == nil)																		\
		return nil;																		\
	MenuEntry *e = new MenuEntry_##NAME(name, ptr, triggerFunc, step, lowerBound, upperBound);								\
	m->appendEntry(e);							\
	return e;																		\
}
FLOATTYPES
#undef X

MenuEntry*																			\
DebugMenuAddCmd(const char *path, const char *name, TriggerFunc triggerFunc)
{
	Menu *m = findMenu(path);
	if(m == nil)
		return nil;
	MenuEntry *e = new MenuEntry_Cmd(name, triggerFunc);
	m->appendEntry(e);
	return e;
}

void
DebugMenuEntrySetWrap(MenuEntry *e, bool wrap)
{
	if(e && e->type == MENUVAR)
		((MenuEntry_Var*)e)->wrapAround = wrap;
}

void
DebugMenuEntrySetStrings(MenuEntry *e, const char **strings)
{
	if(e && e->type == MENUVAR_INT)
		((MenuEntry_Int*)e)->setStrings(strings);
}

void
DebugMenuEntrySetAddress(MenuEntry *e, void *addr)
{
	if(e && e->type == MENUVAR){
		MenuEntry_Var *ev = (MenuEntry_Var*)e;
		// HACK - we know the variable field is at the same address
		// for all int/float classes. let's hope it stays that way.
		if(ev->vartype = MENUVAR_INT)
			((MenuEntry_Int32*)e)->variable = (int32*)addr;
		else if(ev->vartype = MENUVAR_FLOAT)
			((MenuEntry_Float32*)e)->variable = (float*)addr;
	}
}
}
namespace New {
typedef void (*TriggerFunc)(void); struct Menu;
struct MenuEntry{int type;const char*name;MenuEntry*next;RwRect r;Menu*menu;MenuEntry(const char*name);virtual~MenuEntry(void){free((void*)name);}};
// NEW CODE: above stand the stand-ins, below the words of the draft
enum EntryType
{
	MENUEMPTY = 0,
	MENUSUB,
	MENUVAR,

	MENUVAR_INT,
	MENUVAR_FLOAT,
	MENUVAR_CMD,

	MENUSCROLL	// dummy
};

struct Menu
{
	Menu *parent;
	RwRect r;
	MenuEntry *entries;
	int numEntries;
	int maxNameWidth, maxValWidth;

	MenuEntry *findEntry(const char *entryname);
	void insertEntrySorted(MenuEntry *entry);
	void appendEntry(MenuEntry *entry);

	bool isScrollingUp, isScrollingDown;
	int scrollStart;
	int numVisible;
	RwRect scrollUpR, scrollDownR;
	void scroll(int off);

	int selection;
	MenuEntry *selectedEntry;	// updated by update
	void changeSelection(int newsel);
	void changeSelection(MenuEntry *e);

	void update(void);
	void draw(void);
	Menu(void){ memset(this, 0, sizeof(Menu)); }
	~Menu(void);
};
extern Menu toplevel;

struct MenuEntry_Sub : MenuEntry
{
	Menu *submenu;

	MenuEntry_Sub(const char *name, Menu *menu);
	~MenuEntry_Sub(void) { delete submenu; }
};

struct MenuEntry_Var : MenuEntry
{
	int maxvallen;
	int vartype;
	bool wrapAround;

	virtual void processInput(bool mouseOver, bool selected) = 0;
	int getValWidth(void) { return maxvallen; }
	virtual void getValStr(char *str, int len) = 0;
	MenuEntry_Var(const char *name, int type);
};

struct MenuEntry_Int : MenuEntry_Var
{
	virtual void setStrings(const char **strings) = 0;
	virtual int findStringLen(void) = 0;
	MenuEntry_Int(const char *name);
};

#define INTTYPES \
	X(Int8, int8, 4, "%4" PRId8) \
	X(Int16, int16, 6, "%6" PRId16) \
	X(Int32, int32, 11, "%11" PRId32) \
	X(Int64, int64, 21, "%21" PRId64) \
	X(UInt8, uint8, 4, "%4" PRIu8) \
	X(UInt16, uint16, 6, "%6" PRIu16) \
	X(UInt32, uint32, 11, "%11" PRIu32) \
	X(UInt64, uint64, 21, "%21" PRIu64)
#define FLOATTYPES \
	X(Float32, float, 11, "%11.3f") \
	X(Float64, double, 11, "%11.3lf")

#define X(NAME, TYPE, MAXLEN, FMT) \
struct MenuEntry_##NAME : MenuEntry_Int														       \
{																		       \
	TYPE *variable;																       \
	TYPE lowerBound, upperBound;														       \
	TYPE step;																       \
	TriggerFunc triggerFunc;														       \
	const char *fmt;															       \
	const char **strings;															       \
																		       \
	void processInput(bool mouseOver, bool selected);														       \
	void getValStr(char *str, int len);													       \
																		       \
	void setStrings(const char **strings);													       \
	int findStringLen(void);														       \
	MenuEntry_##NAME(const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings);     \
};
INTTYPES
#undef X

#define X(NAME, TYPE, MAXLEN, FMT) \
struct MenuEntry_##NAME : MenuEntry_Var												 \
{																 \
	TYPE *variable;														 \
	TYPE lowerBound, upperBound;												 \
	TYPE step;														 \
	TriggerFunc triggerFunc;												 \
	const char *fmt;													 \
																 \
	void processInput(bool mouseOver, bool selected);												 \
	void getValStr(char *str, int len);											 \
																 \
	MenuEntry_##NAME(const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound);	 \
};
FLOATTYPES
#undef X

struct MenuEntry_Cmd : MenuEntry_Var
{
	TriggerFunc triggerFunc;

	void processInput(bool mouseOver, bool selected);
	void getValStr(char *str, int len);

	MenuEntry_Cmd(const char *name, TriggerFunc triggerFunc);
};


Menu *findMenu(const char *name);



#define MUHKEYS \
	X(leftjustdown, rsLEFT) \
	X(rightjustdown, rsRIGHT) \
	X(upjustdown, rsUP) \
	X(downjustdown, rsDOWN) \
	X(pgupjustdown, rsPGUP) \
	X(pgdnjustdown, rsPGDN)

#define MUHBUTTONS \
	X(button1justdown, 1) \
	X(button2justdown, 2) \
	X(button3justdown, 3)

#define REPEATDELAY 700
#define REPEATINTERVAL 50
#define X(var, keycode) static int var;
MUHKEYS
#undef X
static int downtime;
static int repeattime;
static int lastkeydown;
static int *keyptr;

static int buttondown[3];
static int lastbuttondown;
static int *buttonptr;
static int button1justdown, button2justdown, button3justdown;
static float mouseX, mouseY;

static int menuOn;
static int menuInitialized;
static int screenWidth, screenHeight;
static RwRaster *cursor, *arrow;

static int firstBorder = 10;
static int topBorder = 40;	//10;
static int leading = 4;
static int gap = 10;
static int minwidth = 100;

void drawMouse(void);
void drawArrow(RwRect r, int direction, int style);

Menu toplevel;
Menu *activeMenu = &toplevel;
Menu *deepestMenu = &toplevel;
Menu *mouseOverMenu;
MenuEntry *mouseOverEntry;
MenuEntry scrollUpEntry("SCROLLUP"), scrollDownEntry("SCROLLDOWN");	// dummies


#define KEYJUSTDOWN(k) ControlsManager.GetIsKeyboardKeyJustDown((RsKeyCodes)k)
#define KEYDOWN(k) ControlsManager.GetIsKeyboardKeyDown((RsKeyCodes)k)
#define CTRLJUSTDOWN(key) \
	       ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYJUSTDOWN((RsKeyCodes)key) || \
	        (KEYJUSTDOWN(rsLCTRL) || KEYJUSTDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#define CTRLDOWN(key) ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))


bool
isMouseInRect(RwRect r)
{
	return (mouseX >= r.x && mouseX < r.x+r.w &&
		mouseY >= r.y && mouseY < r.y+r.h);
}

/*
 * MenuEntry
 */

MenuEntry::MenuEntry(const char *name)
{
	this->type = MENUEMPTY;
	this->name = strdup(name);
	this->next = nil;
	this->menu = nil;
}

MenuEntry_Sub::MenuEntry_Sub(const char *name, Menu *menu)
: MenuEntry(name)
{
	this->type = MENUSUB;
	this->submenu = menu;
}

MenuEntry_Var::MenuEntry_Var(const char *name, int vartype)
: MenuEntry(name)
{
	this->type = MENUVAR;
	this->vartype = vartype;
	this->maxvallen = 0;
	this->wrapAround = false;
}

/*
 * *****************************
 * MenuEntry_Int
 * *****************************
 */

MenuEntry_Int::MenuEntry_Int(const char *name)
: MenuEntry_Var(name, MENUVAR_INT)
{
}

static bool
IsSteppedDown(bool mouseOver, bool selected)
{
	return (selected && leftjustdown) || (mouseOver && button3justdown);
}

static bool
IsSteppedUp(bool mouseOver, bool selected)
{
	return (selected && rightjustdown) || (mouseOver && button1justdown);
}

// Whether a step left what the type of the number can hold
struct tNumberFlow
{
	int overflow;
	int underflow;
};

template<class NUMBER, class ENTRY>
static tNumberFlow
StepNumber(ENTRY *entry, bool mouseOver, bool selected, NUMBER &v)
{
	NUMBER oldv = v;
	tNumberFlow flow = { 0, 0 };

	if(IsSteppedDown(mouseOver, selected)){
		v -= entry->step;
		flow.underflow = v > oldv;
	}
	if(IsSteppedUp(mouseOver, selected)){
		v += entry->step;
		flow.overflow = v < oldv;
	}
	return flow;
}

template<class NUMBER, class ENTRY>
static bool
IsTooHigh(ENTRY *entry, const tNumberFlow &flow, NUMBER v)
{
	return v > entry->upperBound || flow.overflow;
}

template<class NUMBER, class ENTRY>
static bool
IsTooLow(ENTRY *entry, const tNumberFlow &flow, NUMBER v)
{
	return v < entry->lowerBound || flow.underflow;
}

template<class NUMBER, class ENTRY>
static void
WrapAround(ENTRY *entry, const tNumberFlow &flow, NUMBER &v)
{
	if(IsTooHigh(entry, flow, v)) v = entry->lowerBound;
	if(IsTooLow(entry, flow, v)) v = entry->upperBound;
}

template<class NUMBER, class ENTRY>
static void
StopAtBounds(ENTRY *entry, const tNumberFlow &flow, NUMBER &v)
{
	if(IsTooHigh(entry, flow, v)) v = entry->upperBound;
	if(IsTooLow(entry, flow, v)) v = entry->lowerBound;
}

// The numbers of every type are changed in the same way
template<class NUMBER, class ENTRY>
static void
ProcessNumber(ENTRY *entry, bool mouseOver, bool selected)
{
	NUMBER v = *entry->variable;
	NUMBER oldv = v;

	tNumberFlow flow = StepNumber(entry, mouseOver, selected, v);
	if(entry->wrapAround)
		WrapAround(entry, flow, v);
	else
		StopAtBounds(entry, flow, v);

	*entry->variable = v;
	if(oldv != v && entry->triggerFunc)
		entry->triggerFunc();
}

#define X(NAME, TYPE, MAXLEN, FMT) \
int								     \
MenuEntry_##NAME::findStringLen(void){				     \
	TYPE i;							     \
	int len, maxlen = 0;					     \
	for(i = this->lowerBound; i <= this->upperBound; i++){	     \
		len = strlen(this->strings[i-this->lowerBound]);     \
		if(len > maxlen)				     \
			maxlen = len;				     \
	}							     \
	return maxlen;						     \
}								     \
void								     \
MenuEntry_##NAME::processInput(bool mouseOver, bool selected)				     \
{								     \
	ProcessNumber<TYPE>(this, mouseOver, selected);				     \
}								     \
void											       \
MenuEntry_##NAME::getValStr(char *str, int len)						       \
{											       \
	static char tmp[20];								       \
	if(this->strings){								       \
		snprintf(tmp, 20, "%%%ds", this->maxvallen);				       \
		if(*this->variable < this->lowerBound || *this->variable > this->upperBound){  \
			snprintf(str, len, "ERROR");					       \
			return;								       \
		}									       \
		snprintf(str, len, tmp, this->strings[*this->variable-this->lowerBound]);      \
	}else										       \
		snprintf(str, len, this->fmt, *this->variable);				       \
}											       \
void																			   \
MenuEntry_##NAME::setStrings(const char **strings)													   \
{																			   \
	this->strings = strings;															   \
	if(this->strings)																   \
		this->maxvallen = findStringLen();													   \
}																			   \
MenuEntry_##NAME::MenuEntry_##NAME(const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings)   \
: MenuEntry_Int(name)																	   \
{																			   \
	this->variable = ptr;																   \
	this->step = step;																   \
	this->lowerBound = lowerBound;															   \
	this->upperBound = upperBound;															   \
	this->triggerFunc = triggerFunc;														   \
	this->maxvallen = MAXLEN;															   \
	this->fmt = FMT;																   \
	this->setStrings(strings);																   \
}
INTTYPES
#undef X

/*
 * *****************************
 * MenuEntry_Float
 * *****************************
 */

#define X(NAME, TYPE, MAXLEN, FMT) \
MenuEntry_##NAME::MenuEntry_##NAME(const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound)	     \
: MenuEntry_Var(name, MENUVAR_FLOAT)															     \
{																	     \
	this->variable = ptr;														     \
	this->step = step;														     \
	this->lowerBound = lowerBound;													     \
	this->upperBound = upperBound;													     \
	this->triggerFunc = triggerFunc;												     \
	this->maxvallen = MAXLEN;													     \
	this->fmt = FMT;														     \
}																	     \
void																	     \
MenuEntry_##NAME::getValStr(char *str, int len)												     \
{																	     \
	snprintf(str, len, this->fmt, *this->variable);											     \
}																	     \
void																	     \
MenuEntry_##NAME::processInput(bool mouseOver, bool selected)													     \
{																	     \
	ProcessNumber<float>(this, mouseOver, selected);				     \
}

FLOATTYPES
#undef X

/*
 * *****************************
 * MenuEntry_Cmd
 * *****************************
 */

static bool
IsTriggered(MenuEntry_Cmd *entry, bool mouseOver, bool selected)
{
	return entry->triggerFunc && (selected && (leftjustdown || rightjustdown) || (mouseOver && button1justdown));
}

void
MenuEntry_Cmd::processInput(bool mouseOver, bool selected)
{
	// Don't execute on button3
	if(IsTriggered(this, mouseOver, selected))
		this->triggerFunc();
}

void
MenuEntry_Cmd::getValStr(char *str, int len)
{
	strncpy(str, "<", len);
}

MenuEntry_Cmd::MenuEntry_Cmd(const char *name, TriggerFunc triggerFunc)
: MenuEntry_Var(name, MENUVAR_CMD)
{
	this->maxvallen = 1;
	this->triggerFunc = triggerFunc;
}


/*
 * *****************************
 * Menu
 * *****************************
 */

void
Menu::scroll(int off) {
	if(isScrollingUp && off < 0)
		scrollStart += off;
	if(isScrollingDown && off > 0)
		scrollStart += off;
	if(scrollStart < 0) scrollStart = 0;
	if(scrollStart > numEntries-numVisible) scrollStart = numEntries-numVisible;
}

void
Menu::changeSelection(int newsel){
	selection = newsel;
	if(selection < 0) selection = 0;
	if(selection >= numEntries) selection = numEntries-1;
	if(selection < scrollStart) scrollStart = selection;
	if(selection >= scrollStart+numVisible) scrollStart = selection-numVisible+1;
}

void
Menu::changeSelection(MenuEntry *sel)
{
	MenuEntry *e;
	int i = 0;
	for(e = this->entries; e; e = e->next){
		if(e == sel){
			this->selection = i;
			this->selectedEntry = sel;
			break;
		}
		i++;
	}
}



MenuEntry*
Menu::findEntry(const char *entryname)
{
	MenuEntry *m;
	for(m = this->entries; m; m = m->next)
		if(strcmp(entryname, m->name) == 0)
			return m;
	return nil;
}

void
Menu::insertEntrySorted(MenuEntry *entry)
{
	MenuEntry **mp;
	int cmp;
	for(mp = &this->entries; *mp; mp = &(*mp)->next){
		cmp = strcmp(entry->name, (*mp)->name);
		if(cmp == 0)
			return;
		if(cmp < 0)
			break;
	}
	entry->next = *mp;
	*mp = entry;
	entry->menu = this;
	this->numEntries++;
}

void
Menu::appendEntry(MenuEntry *entry)
{
	MenuEntry **mp;
	for(mp = &this->entries; *mp; mp = &(*mp)->next);
	entry->next = *mp;
	*mp = entry;
	entry->menu = this;
	this->numEntries++;
}

static void
GrowValueWidth(MenuEntry *e, int &maxValWidth)
{
	int valwidth = fontGetLen(((MenuEntry_Var*)e)->getValWidth());
	if(valwidth > maxValWidth)
		maxValWidth = valwidth;
}

static void
MeasureEntry(Menu *menu, int i, MenuEntry *e, int onscreen)
{
	if(i >= menu->scrollStart && onscreen)
		menu->numVisible++;

	if(e->type == MENUVAR){
		GrowValueWidth(e, menu->maxValWidth);
	}
	if(e->r.w > menu->maxNameWidth)
		menu->maxNameWidth = e->r.w;
}

void
Menu::update(void)
{
	int i;
	int x, y;
	Pt sz;
	MenuEntry *e;
	int onscreen;
	x = this->r.x;
	y = this->r.y + 18;
	int end = this->r.y+this->r.h - 18;
	this->numVisible = 0;

	deepestMenu = this;

	int bottomy = end;
	onscreen = 1;
	i = 0;
	this->maxNameWidth = 0;
	this->maxValWidth = 0;
	this->isScrollingUp = this->scrollStart > 0;
	this->isScrollingDown = false;
	this->selectedEntry = nil;
	for(e = this->entries; e; e = e->next){
		sz = fontGetStringSize(e->name);
		e->r.x = x;
		e->r.y = y;
		e->r.w = sz.x;
		e->r.h = sz.y;

		if(i == this->selection)
			this->selectedEntry = e;

		if(i >= this->scrollStart)
			y += sz.y + leading*fontscale;
		if(y >= end){
			this->isScrollingDown = true;
			onscreen = 0;
		}else
			bottomy = y;
		MeasureEntry(this, i, e, onscreen);
		i++;
	}
	if(this->r.w < maxNameWidth + maxValWidth + gap*fontscale)
		this->r.w = maxNameWidth + maxValWidth + gap*fontscale;

	this->scrollUpR = this->r;
	this->scrollUpR.h = 16;
	this->scrollDownR = this->scrollUpR;
	this->scrollDownR.y = bottomy;

	// Update active submenu
	if(this->selectedEntry && this->selectedEntry->type == MENUSUB){
		Menu *submenu = ((MenuEntry_Sub*)this->selectedEntry)->submenu;
		submenu->r.x = this->r.x+this->r.w + 10;
		submenu->r.y = this->r.y;
		submenu->r.w = minwidth;	// update menu will expand
		submenu->r.h = this->r.h;
		submenu->update();
	}
}

static int
GetEntryStyle(Menu *menu, MenuEntry *e, int i)
{
	int style = MENUFONT_NORMAL;
	if(i == menu->selection)
		style = menu == activeMenu ? MENUFONT_SEL_ACTIVE : MENUFONT_SEL_INACTIVE;
	if(style != MENUFONT_SEL_ACTIVE && e == mouseOverEntry)
		style = MENUFONT_MOUSE;

	return style;
}

static void
DrawScrollArrows(Menu *menu)
{
	if(menu->isScrollingUp)
		drawArrow(menu->scrollUpR, -1, isMouseInRect(menu->scrollUpR));
	if(menu->isScrollingDown)
		drawArrow(menu->scrollDownR, 1, isMouseInRect(menu->scrollDownR));
}

static void
DrawEntry(Menu *menu, MenuEntry *e, int i, char *val)
{
	int style = GetEntryStyle(menu, e, i);
	fontPrint(e->name, e->r.x, e->r.y, style);
	if(e->type == MENUVAR){
		int valw = fontGetLen(((MenuEntry_Var*)e)->getValWidth());
		((MenuEntry_Var*)e)->getValStr(val, 100);
		fontPrint(val, e->r.x+menu->r.w-valw, e->r.y, style);
	}
}

void
Menu::draw(void)
{
	static char val[100];
	int i;
	MenuEntry *e;
	i = 0;
	for(e = this->entries; e; e = e->next){
		if(i >= this->scrollStart+this->numVisible)
			break;
		if(i >= this->scrollStart){
			DrawEntry(this, e, i, val);
		}
		i++;
	}

	DrawScrollArrows(this);

	if(this->selectedEntry && this->selectedEntry->type == MENUSUB)
		((MenuEntry_Sub*)this->selectedEntry)->submenu->draw();
}

Menu::~Menu(void)
{
	MenuEntry *e, *next;
	for(e = entries; e; e = next){
		next = e->next;
		delete e;
	}
	memset(this, 0, sizeof(Menu));
}

static Menu*
AddSubmenu(Menu *m, const char *curname)
{
	Menu *submenu = new Menu();
	submenu->parent = m;
	MenuEntry *me = new MenuEntry_Sub(curname, submenu);
	// Don't sort submenus outside the toplevel menu
	if(m == &toplevel)
		m->insertEntrySorted(me);
	else
		m->appendEntry(me);

	return submenu;
}

static void
CutAtSeparator(char *&next)
{
	while(*next){
		if(*next == '|'){
			*next++ = '\0';
			break;
		}
		next++;
	}
}

Menu*
findMenu(const char *name)
{
	Menu *m;
	MenuEntry *e;
	char *tmppath = strdup(name);
	char *next, *curname;

	curname = tmppath;
	next = curname;

	m = &toplevel;
	while(*next){
		curname = next;
		CutAtSeparator(next);
		e = m->findEntry(curname);
		if(e){
			// return an error if the entry exists but isn't a menu
			if(e->type != MENUSUB){
				free(tmppath);
				return nil;
			}
			m = ((MenuEntry_Sub*)e)->submenu;
		}else{
			// Create submenus that don't exist yet
			Menu *submenu = AddSubmenu(m, curname);
			m = submenu;
		}
	}

	free(tmppath);
	return m;
}

static bool
IsVarSelectedAwayFromMouse(void)
{
	return activeMenu->selectedEntry && activeMenu->selectedEntry->type == MENUVAR &&
		mouseOverEntry != activeMenu->selectedEntry;
}

static bool
IsSubmenuSelected(void)
{
	return activeMenu->selectedEntry && activeMenu->selectedEntry->type == MENUSUB;
}

static void
OpenSelectedSubmenu(void)
{
	if(IsSubmenuSelected())
		activeMenu = ((MenuEntry_Sub*)activeMenu->selectedEntry)->submenu;
}

static void
GoBackToParentMenu(void)
{
	if(activeMenu->parent)
		activeMenu = activeMenu->parent;
}

static void
ProcessInputOfVars(void)
{
	if(mouseOverEntry && mouseOverEntry->type == MENUVAR)
		((MenuEntry_Var*)mouseOverEntry)->processInput(true, mouseOverEntry == activeMenu->selectedEntry);
	if(IsVarSelectedAwayFromMouse())
		((MenuEntry_Var*)activeMenu->selectedEntry)->processInput(false, true);
}

static void
ProcessActiveEntry(void)
{
	if(KEYJUSTDOWN(rsENTER)){
		OpenSelectedSubmenu();
	}else if(KEYJUSTDOWN(rsBACKSP)){
		GoBackToParentMenu();
	}else{
		ProcessInputOfVars();
	}
}

static void
RepeatPress(int *pressed)
{
	int curtime = CTimer::GetTimeInMilliseconds();
	if(curtime - downtime > REPEATDELAY){
		if(curtime - repeattime > REPEATINTERVAL){
			repeattime = curtime;
			*pressed = 1;
		}
	}
}

static void
RepeatLastKey(void)
{
	if(lastkeydown){
		if(KEYDOWN(lastkeydown)){
			RepeatPress(keyptr);
		}else{
			lastkeydown = 0;
		}
	}
}

static void
FindMouseOverMenu(void)
{
	Menu *menu;
	for(menu = deepestMenu; menu; menu = menu->parent)
		if(isMouseInRect(menu->r)){
			mouseOverMenu = menu;
			break;
		}
}

static void
ScrollMenuUnderMouse(int lines)
{
	if(mouseOverMenu)
		activeMenu = mouseOverMenu;
	activeMenu->scroll(lines);
}

static void
ScrollWithMouseWheel(int shift)
{
	if(CPad::NewMouseControllerState.WHEELUP){
		ScrollMenuUnderMouse(shift ? -5 : -1);
	}
	if(CPad::NewMouseControllerState.WHEELDN){
		ScrollMenuUnderMouse(shift ? 5 : 1);
	}
}

static void
ScrollWithUpArrow(int shift)
{
	if(mouseOverEntry == &scrollUpEntry){
		if(button1justdown){
			activeMenu = mouseOverEntry->menu;
			activeMenu->scroll(shift ? -5 : -1);
		}
	}
}

static void
ScrollWithArrows(int shift)
{
	ScrollWithUpArrow(shift);
	if(mouseOverEntry == &scrollDownEntry){
		if(button1justdown){
			activeMenu = mouseOverEntry->menu;
			activeMenu->scroll(shift ? 5 : 1);
		}
	}
}

static bool
IsMouseOverEntry(MenuEntry *e)
{
	RwRect r = e->r;
	r.w = mouseOverMenu->r.w;	// span the whole menu
	return isMouseInRect(r);
}

static void
FindMouseOverEntry(void)
{
	// Walk all visibile entries and figure out which one the mouse is over
	MenuEntry *e;
	int i = 0;
	for(e = mouseOverMenu->entries; e; e = e->next){
		if(i >= mouseOverMenu->scrollStart+mouseOverMenu->numVisible)
			break;
		if(i >= mouseOverMenu->scrollStart && IsMouseOverEntry(e)){
			mouseOverEntry = e;
			break;
		}
		i++;
	}
}

static void
FindMouseOverScrollArrow(void)
{
	if(mouseOverMenu->isScrollingUp && isMouseInRect(mouseOverMenu->scrollUpR)){
		mouseOverEntry = &scrollUpEntry;
		mouseOverEntry->r = mouseOverMenu->scrollUpR;
		mouseOverEntry->menu = mouseOverMenu;
		mouseOverEntry->type = MENUSCROLL;
	}
	if(mouseOverMenu->isScrollingDown && isMouseInRect(mouseOverMenu->scrollDownR)){
		mouseOverEntry = &scrollDownEntry;
		mouseOverEntry->r = mouseOverMenu->scrollDownR;
		mouseOverEntry->menu = mouseOverMenu;
		mouseOverEntry->type = MENUSCROLL;
	}
}

static void
RepeatLastButton(void)
{
	if(lastbuttondown){
		if(buttondown[lastbuttondown-1]){
			RepeatPress(buttonptr);
		}else{
			lastbuttondown = 0;
		}
	}
}

static bool
IsEntryClicked(void)
{
	return (button1justdown || button3justdown) && mouseOverEntry;
}

static void
ScrollWithPageKeys(int shift)
{
	if(pgupjustdown)
		activeMenu->scroll(shift ? -5 : -1);
	if(pgdnjustdown)
		activeMenu->scroll(shift ? 5 : 1);
}

static void
SelectWithArrowKeys(int shift)
{
	if(downjustdown)
		activeMenu->changeSelection(activeMenu->selection + (shift ? 5 : 1));
	if(upjustdown)
		activeMenu->changeSelection(activeMenu->selection - (shift ? 5 : 1));
}

void
processInput(void)
{
	int shift = KEYDOWN(rsRSHIFT) || KEYDOWN(rsLSHIFT);
#define X(var, keycode) var = KEYJUSTDOWN(keycode);
	MUHKEYS
#undef X

	// Implement auto-repeat
#define X(var, keycode) \
	if(var){ \
		repeattime = downtime = CTimer::GetTimeInMilliseconds(); \
		lastkeydown = keycode; \
		keyptr = &var; \
	}
	MUHKEYS
#undef X
	RepeatLastKey();

	// Also for mouse buttons
#define X(var, num)							  \
	if(var){							  \
		repeattime = downtime = CTimer::GetTimeInMilliseconds();	  \
		lastbuttondown = num;					  \
		buttonptr = &var;					  \
	}
	MUHBUTTONS
#undef X
	RepeatLastButton();

	// Walk through all visible menus and figure out which one the mouse is over
	mouseOverMenu = nil;
	mouseOverEntry = nil;
	FindMouseOverMenu();
	if(mouseOverMenu){
		FindMouseOverEntry();
		FindMouseOverScrollArrow();
	}

	ScrollWithPageKeys(shift);
	SelectWithArrowKeys(shift);

	ScrollWithMouseWheel(shift);

	ScrollWithArrows(shift);

	// Have to call this before processInput below because menu entry can change
	if(IsEntryClicked()){
		activeMenu = mouseOverEntry->menu;
		activeMenu->changeSelection(mouseOverEntry);
	}
	ProcessActiveEntry();
}

/*
 * Generate interfaces
 */


#define X(NAME, TYPE, unused1, unused2) \
MenuEntry*																			\
DebugMenuAdd##NAME(const char *path, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings)	\
{																				\
	Menu *m = findMenu(path);																\
	if(m == nil)																		\
		return nil;																		\
	MenuEntry *e = new MenuEntry_##NAME(name, ptr, triggerFunc, step, lowerBound, upperBound, strings);							\
	m->appendEntry(e);							\
	return e;																		\
}
INTTYPES
#undef X

#define X(NAME, TYPE, unused1, unused2) \
MenuEntry*																			\
DebugMenuAdd##NAME(const char *path, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound)	\
{																				\
	Menu *m = findMenu(path);																\
	if(m == nil)																		\
		return nil;																		\
	MenuEntry *e = new MenuEntry_##NAME(name, ptr, triggerFunc, step, lowerBound, upperBound);								\
	m->appendEntry(e);							\
	return e;																		\
}
FLOATTYPES
#undef X

MenuEntry*																			\
DebugMenuAddCmd(const char *path, const char *name, TriggerFunc triggerFunc)
{
	Menu *m = findMenu(path);
	if(m == nil)
		return nil;
	MenuEntry *e = new MenuEntry_Cmd(name, triggerFunc);
	m->appendEntry(e);
	return e;
}

void
DebugMenuEntrySetWrap(MenuEntry *e, bool wrap)
{
	if(e && e->type == MENUVAR)
		((MenuEntry_Var*)e)->wrapAround = wrap;
}

void
DebugMenuEntrySetStrings(MenuEntry *e, const char **strings)
{
	if(e && e->type == MENUVAR_INT)
		((MenuEntry_Int*)e)->setStrings(strings);
}

void
DebugMenuEntrySetAddress(MenuEntry *e, void *addr)
{
	if(e && e->type == MENUVAR){
		MenuEntry_Var *ev = (MenuEntry_Var*)e;
		// HACK - we know the variable field is at the same address
		// for all int/float classes. let's hope it stays that way.
		if(ev->vartype = MENUVAR_INT)
			((MenuEntry_Int32*)e)->variable = (int32*)addr;
		else if(ev->vartype = MENUVAR_FLOAT)
			((MenuEntry_Float32*)e)->variable = (float*)addr;
	}
}
}
// END OF NEW
// not compared: a signed number of 32 or 64 bits that leaves its type, which C++ does not define
struct Numbers{int8 a,a2;int16 b,b2;int32 c,c2;int64 d;uint8 e,e2;uint16 f;uint32 g,g2;uint64 h;float i,i2;double j,j2;}; void T1(){L(7001);} void T2(){L(7002);}
struct Limits{int s[20],l[20],h[20];bool w[20],t[20];}; const char*names[]={"none","some","a lot","all of it"};
#define ARG(q) b.t[q]?T1:T2,b.s[q],b.l[q],b.h[q]
#define FILL(NS) static void fill(Numbers&n,const Limits&b){NS::MenuEntry*e[16];int k=0;\
 e[k++]=NS::DebugMenuAddInt8("A","a",&n.a,ARG(0),NULL);e[k++]=NS::DebugMenuAddInt8("A","a2",&n.a2,b.t[1]?T1:NULL,1,0,3,names);e[k++]=NS::DebugMenuAddInt16("A","b",&n.b,ARG(2),NULL);e[k++]=NS::DebugMenuAddInt16("A|B","b2",&n.b2,NULL,1,1,2,names);\
 e[k++]=NS::DebugMenuAddInt32("A","c",&n.c,ARG(4),NULL);e[k++]=NS::DebugMenuAddInt32("A|B","c2",&n.c2,T2,1,0,3,names);e[k++]=NS::DebugMenuAddInt64("A","d",&n.d,ARG(6),NULL);e[k++]=NS::DebugMenuAddUInt8("A","e",&n.e,ARG(7),NULL);\
 e[k++]=NS::DebugMenuAddUInt8("C","e2",&n.e2,T1,7,3,250,NULL);e[k++]=NS::DebugMenuAddUInt16("A","f",&n.f,ARG(8),NULL);e[k++]=NS::DebugMenuAddUInt32("A","g",&n.g,ARG(9),NULL);e[k++]=NS::DebugMenuAddUInt32("C","g2",&n.g2,T1,0x50000000u,5,0xF0000000u,NULL);e[k++]=NS::DebugMenuAddUInt64("A","h",&n.h,ARG(10),NULL);\
 e[k++]=NS::DebugMenuAddFloat32("A","i",&n.i,ARG(11));e[k++]=NS::DebugMenuAddFloat32("C","i2",&n.i2,NULL,1e38f,-3e38f,3e38f);e[k++]=NS::DebugMenuAddFloat64("A","j",&n.j,b.t[12]?T1:T2,b.s[12]*.1,b.l[12]*.3,b.h[12]*.7);\
 for(int q=0;q<k;q++)NS::DebugMenuEntrySetWrap(e[q],b.w[q]);NS::DebugMenuAddCmd("C","go",T2);NS::DebugMenuAddFloat64("C","j2",&n.j2,T2,1e39,-2.,3e39);NS::DebugMenuAddCmd("","stop",T1);}\
 static void play(Numbers&n,const int*m){NS::toplevel.r={10,70,100,m[5]};NS::toplevel.update();NS::toplevel.draw();NS::mouseX=m[0];NS::mouseY=m[1];NS::button1justdown=m[2]==1;NS::button2justdown=m[2]==2;NS::button3justdown=m[2]==3;for(int i=0;i<3;i++)NS::buttondown[i]=m[3]>>i&1;NS::processInput();L(NS::activeMenu->selection);L(NS::activeMenu->scrollStart);L(NS::activeMenu->numEntries);}\
 static void empty(){NS::toplevel.~Menu();new(&NS::toplevel)NS::Menu();NS::activeMenu=NS::deepestMenu=&NS::toplevel;NS::mouseOverMenu=NULL;NS::mouseOverEntry=NULL;NS::lastkeydown=NS::lastbuttondown=0;}
struct O{FILL(Old)}; struct W{FILL(New)}; namespace Old{void drawArrow(RwRect r,int d,int s){L(r.x);L(r.y);L(d);L(s);}} namespace New{void drawArrow(RwRect r,int d,int s){L(r.x);L(r.y);L(d);L(s);}}
int main(){const int n=3000;std::vector<uint32>a,b;int moves=0;
 for(int k=0;k<n;k++){Limits z;for(int q=0;q<20;q++){z.s[q]=R(4)?1+R(9):R(2)?100:0;z.l[q]=R(3)?R(20):R(100);z.h[q]=z.l[q]+R(28);z.w[q]=R(2);z.t[q]=R(2);}if(R(2)){z.l[0]=-128+R(3);z.h[0]=127-R(3);z.s[0]=1+R(120);z.l[7]=R(3);z.h[7]=255-R(3);z.s[7]=1+R(200);z.l[2]=-32768;z.h[2]=32767;z.s[2]=1+R(30000);z.h[8]=65535;z.s[8]=1+R(60000);z.l[4]=-R(900);}
  Numbers o;memset((void*)&o,0,sizeof o);o.a=R(256);o.a2=R(5);o.b=R(65536);o.b2=R(4);o.c=R(50);o.c2=R(4);o.d=R(50);o.e=R(256);o.e2=R(256);o.f=R(65536);o.g=R(50);o.g2=R(1<<20)*4001u;o.h=R(50);o.i=R(900)*.1f;o.i2=(R(7)-3.f)*1e38f;o.j=R(900)*.1;o.j2=R(9)*1e38;Numbers w;memcpy((void*)&w,&o,sizeof o);lg=&a;O::fill(o,z);lg=&b;W::fill(w,z);memset(down,0,sizeof down);int m[6]={0,0,0,0,0,(int)(60+R(400))};
  for(int j=0;j<150;j++,moves++){memcpy(was,down,sizeof down);if(R(3))memset(down,0,sizeof down);if(R(6))down[R(5)?1+R(6):1+R(KEYS-1)]=true;if(R(20)==0)down[rsENTER]=true;if(R(5)==0)down[R(2)?rsLSHIFT:rsRSHIFT]=true;now+=R(4)?R(60):R(900);if(R(3)==0){m[0]=R(700);m[1]=R(500);}m[2]=R(3)?0:1+R(3);m[3]=R(3)?m[3]:R(8);CPad::NewMouseControllerState={R(9)==0,R(9)==0};
   a.clear();b.clear();lg=&a;O::play(o,m);lg=&b;W::play(w,m);if(a!=b||memcmp(&o,&w,sizeof o)){printf("differs at menu %d, move %d\n",k,j);return 1;}}O::empty();W::empty();}
 printf("same: %d moves in %d menus\n",moves,n);}
