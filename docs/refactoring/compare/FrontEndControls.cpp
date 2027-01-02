// The old and the new Draw of the texts of one and two lines and of their options side by side: every choice of texts, flags and highlight, colours and places by chance; each call of the font compared
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
typedef uint8_t uint8; typedef uint32_t uint32; typedef int32_t int32; typedef uint16_t wchar;
#define nil nullptr
std::vector<uint32>*lg; void L(uint32 v){lg->push_back(v);} void F(float f){uint32 u;memcpy(&u,&f,4);L(u);}
uint32 sd=1; uint32 R(uint32 n){sd^=sd<<13;sd^=sd>>17;sd^=sd<<5;return (sd*2654435769u>>7)%n;}
struct CRGBA{uint8 red,green,blue,alpha;};struct CVector2D{float x,y;CVector2D(){}CVector2D(float a,float b):x(a),y(b){}};void C(const CRGBA&c){L(c.red|c.green<<8|c.blue<<16|(uint32)c.alpha<<24);}
struct CFont{static void SetRightJustifyOn(){L(1);}static void SetRightJustifyOff(){L(2);}static void SetDropShadowPosition(int p){L(3);L(p);}static void SetDropColor(const CRGBA&c){L(4);C(c);}static void SetColor(const CRGBA&c){L(5);C(c);}static void PrintString(float x,float y,wchar*t){L(6);F(x);F(y);L(t?*t:0);}};
wchar words[3]={11,22,33};
namespace Old {
class CPlaceableText{public:CVector2D m_position;CRGBA m_color;wchar *m_text;};
class CPlaceableTextTwoLines{public:CPlaceableText m_line1,m_line2;};
class CShadowInfo{public:bool m_bRightJustify,m_bDropShadow;CRGBA m_shadowColor;CVector2D m_shadowOffset;};
class CSelectable{public:CRGBA m_selectedColor;bool m_bSelected;};
class CPlaceableShText:public CPlaceableText,public CShadowInfo{public:void Draw(float x,float y);void Draw(const CRGBA&color,float x,float y);};
class CPlaceableShTextTwoLines:public CPlaceableTextTwoLines,public CShadowInfo{public:void Draw(float x,float y);void Draw(const CRGBA&color,float x,float y);};
class CPlaceableShOption:public CPlaceableShText,public CSelectable{public:using CPlaceableShText::Draw;void Draw(const CRGBA&highlightColor,float x,float y,bool bHighlight);};
class CPlaceableShOptionTwoLines:public CPlaceableShTextTwoLines,public CSelectable{public:using CPlaceableShTextTwoLines::Draw;void Draw(const CRGBA&highlightColor,float x,float y,bool bHighlight);};
static void
SetTextStyle(const CShadowInfo &shadow)
{
	if(shadow.m_bRightJustify)
		CFont::SetRightJustifyOn();
	if(shadow.m_bDropShadow){
		CFont::SetDropShadowPosition(shadow.m_shadowOffset.x);
		CFont::SetDropColor(shadow.m_shadowColor);
	}
}

static void
ResetTextStyle(const CShadowInfo &shadow)
{
	if(shadow.m_bDropShadow)
		CFont::SetDropShadowPosition(0);
	if(shadow.m_bRightJustify)
		CFont::SetRightJustifyOff();
}

static void
PrintInColor(const CPlaceableText &text, const CRGBA &color, float x, float y)
{
	CFont::SetColor(color);
	CFont::PrintString(x+text.m_position.x, y+text.m_position.y, text.m_text);
}

void
CPlaceableShText::Draw(float x, float y)
{
	if(m_text == nil)
		return;

	SetTextStyle(*this);
	PrintInColor(*this, m_color, x, y);
	ResetTextStyle(*this);
}

void
CPlaceableShText::Draw(const CRGBA &color, float x, float y)
{
	if(m_text == nil)
		return;

	SetTextStyle(*this);
	PrintInColor(*this, color, x, y);
	ResetTextStyle(*this);
}

void
CPlaceableShTextTwoLines::Draw(float x, float y)
{
	if(m_line1.m_text == nil && m_line2.m_text == nil)
		return;

	SetTextStyle(*this);

	if(m_line1.m_text){
		PrintInColor(m_line1, m_line1.m_color, x, y);
	}
	if(m_line2.m_text){
		PrintInColor(m_line2, m_line2.m_color, x, y);
	}

	ResetTextStyle(*this);
}

void
CPlaceableShTextTwoLines::Draw(const CRGBA &color, float x, float y)
{
	if(m_line1.m_text == nil && m_line2.m_text == nil)
		return;

	SetTextStyle(*this);

	if(m_line1.m_text){
		PrintInColor(m_line1, color, x, y);
	}
	if(m_line2.m_text){
		PrintInColor(m_line2, color, x, y);
	}

	ResetTextStyle(*this);
}

void
CPlaceableShOption::Draw(const CRGBA &highlightColor, float x, float y, bool bHighlight)
{
	if(bHighlight)
		CPlaceableShText::Draw(highlightColor, x, y);
	else if(m_bSelected)
		CPlaceableShText::Draw(m_selectedColor, x, y);
	else
		CPlaceableShText::Draw(x, y);
}

void
CPlaceableShOptionTwoLines::Draw(const CRGBA &highlightColor, float x, float y, bool bHighlight)
{
	if(bHighlight)
		CPlaceableShTextTwoLines::Draw(highlightColor, x, y);
	else if(m_bSelected)
		CPlaceableShTextTwoLines::Draw(m_selectedColor, x, y);
	else
		CPlaceableShTextTwoLines::Draw(x, y);
}

}
// END OF OLD
namespace New {
class CPlaceableText{public:CVector2D m_position;CRGBA m_color;wchar *m_text;};
class CPlaceableTextTwoLines{public:CPlaceableText m_line1,m_line2;};
class CShadowInfo{public:bool m_bRightJustify,m_bDropShadow;CRGBA m_shadowColor;CVector2D m_shadowOffset;};
class CSelectable{public:CRGBA m_selectedColor;bool m_bSelected;};
class CPlaceableShText:public CPlaceableText,public CShadowInfo{public:void Draw(float x,float y);void Draw(const CRGBA&color,float x,float y);};
class CPlaceableShTextTwoLines:public CPlaceableTextTwoLines,public CShadowInfo{public:void Draw(float x,float y);void Draw(const CRGBA&color,float x,float y);};
class CPlaceableShOption:public CPlaceableShText,public CSelectable{public:using CPlaceableShText::Draw;void Draw(const CRGBA&highlightColor,float x,float y,bool bHighlight);};
class CPlaceableShOptionTwoLines:public CPlaceableShTextTwoLines,public CSelectable{public:using CPlaceableShTextTwoLines::Draw;void Draw(const CRGBA&highlightColor,float x,float y,bool bHighlight);};
static void
SetTextStyle(const CShadowInfo &shadow)
{
	if(shadow.m_bRightJustify)
		CFont::SetRightJustifyOn();
	if(shadow.m_bDropShadow){
		CFont::SetDropShadowPosition(shadow.m_shadowOffset.x);
		CFont::SetDropColor(shadow.m_shadowColor);
	}
}

static void
ResetTextStyle(const CShadowInfo &shadow)
{
	if(shadow.m_bDropShadow)
		CFont::SetDropShadowPosition(0);
	if(shadow.m_bRightJustify)
		CFont::SetRightJustifyOff();
}

static void
PrintInColor(const CPlaceableText &text, const CRGBA &color, float x, float y)
{
	CFont::SetColor(color);
	CFont::PrintString(x+text.m_position.x, y+text.m_position.y, text.m_text);
}

void
CPlaceableShText::Draw(float x, float y)
{
	if(m_text == nil)
		return;

	SetTextStyle(*this);
	PrintInColor(*this, m_color, x, y);
	ResetTextStyle(*this);
}

void
CPlaceableShText::Draw(const CRGBA &color, float x, float y)
{
	if(m_text == nil)
		return;

	SetTextStyle(*this);
	PrintInColor(*this, color, x, y);
	ResetTextStyle(*this);
}

static void
DrawTwoLines(CPlaceableShTextTwoLines &text, const CRGBA &color1, const CRGBA &color2, const CVector2D &pos)
{
	if(text.m_line1.m_text == nil && text.m_line2.m_text == nil)
		return;

	SetTextStyle(text);

	if(text.m_line1.m_text)
		PrintInColor(text.m_line1, color1, pos.x, pos.y);
	if(text.m_line2.m_text)
		PrintInColor(text.m_line2, color2, pos.x, pos.y);

	ResetTextStyle(text);
}

void
CPlaceableShTextTwoLines::Draw(float x, float y)
{
	DrawTwoLines(*this, m_line1.m_color, m_line2.m_color, CVector2D(x, y));
}

void
CPlaceableShTextTwoLines::Draw(const CRGBA &color, float x, float y)
{
	DrawTwoLines(*this, color, color, CVector2D(x, y));
}

template<class T>
static void
DrawOption(T &option, const CRGBA &highlightColor, const CVector2D &pos, bool bHighlight)
{
	if(bHighlight)
		option.Draw(highlightColor, pos.x, pos.y);
	else if(option.m_bSelected)
		option.Draw(option.m_selectedColor, pos.x, pos.y);
	else
		option.Draw(pos.x, pos.y);
}

void
CPlaceableShOption::Draw(const CRGBA &highlightColor, float x, float y, bool bHighlight)
{
	DrawOption(*this, highlightColor, CVector2D(x, y), bHighlight);
}

void
CPlaceableShOptionTwoLines::Draw(const CRGBA &highlightColor, float x, float y, bool bHighlight)
{
	DrawOption(*this, highlightColor, CVector2D(x, y), bHighlight);
}

}
// END OF NEW

uint32 seed;CRGBA RC(){CRGBA c={(uint8)R(256),(uint8)R(256),(uint8)R(256),(uint8)R(256)};return c;} CVector2D RP(){float x=(int32)R(9000)/7.0f-500;float y=(int32)R(9000)/11.0f-300;return CVector2D(x,y);}
template<class T>void texts(T&t,int k){t.m_position=RP();t.m_color=RC();t.m_text=k&1?&words[0]:nil;}
template<class T>void texts2(T&t,int k){t.m_line1.m_position=RP();t.m_line1.m_color=RC();t.m_line1.m_text=k&1?&words[1]:nil;t.m_line2.m_position=RP();t.m_line2.m_color=RC();t.m_line2.m_text=k&2?&words[2]:nil;}
template<class T>void rest(T&t,int k){t.m_bRightJustify=(k&4)!=0;t.m_bDropShadow=(k&8)!=0;t.m_shadowColor=RC();t.m_shadowOffset=RP();}
template<class O,class P>void run(int k){sd=seed;CVector2D p=RP();CRGBA c=RC();O o;texts(o,k);rest(o,k);o.m_selectedColor=RC();o.m_bSelected=(k&16)!=0;P q;texts2(q,k);rest(q,k);q.m_selectedColor=RC();q.m_bSelected=(k&16)!=0;bool hi=(k&32)!=0;
L(91);o.Draw(c,p.x,p.y,hi);L(92);q.Draw(c,p.x,p.y,hi);L(93);o.Draw(p.x,p.y);L(94);q.Draw(p.x,p.y);L(95);o.Draw(c,p.x,p.y);L(96);q.Draw(c,p.x,p.y);L(97);o.Draw(o.m_color,p.x,p.y,hi);L(98);q.Draw(q.m_line2.m_color,p.x,p.y,hi);}
int main(){std::vector<uint32>a,b;int n=0;for(uint32 s=1;s<400;s++)for(int k=0;k<64;k++){seed=s*7919+k;a.clear();lg=&a;run<Old::CPlaceableShOption,Old::CPlaceableShOptionTwoLines>(k);b.clear();lg=&b;run<New::CPlaceableShOption,New::CPlaceableShOptionTwoLines>(k);n++;if(a!=b){printf("differs: case %d, seed %u\n",k,s);return 1;}}printf("same: %d cases\n",n);}
