#include "common.h"
#include "main.h"

#include "Entity.h"
#include "Fluff.h"
#include "Camera.h"
#include "Timer.h"
#include "FluffShared.h"

// ---------- CMovingThings ----------
CScrollBar    aScrollBars[11];
CTowerClock   aTowerClocks[2];
CDigitalClock aDigitalClocks[3];

CMovingThing CMovingThings::StartCloseList;
CMovingThing CMovingThings::EndCloseList;
int16 CMovingThings::Num;
CMovingThing CMovingThings::aMovingThings[NUMMOVINGTHINGS];
 
void CMovingThings::Init()
{
	StartCloseList.m_pNext = &CMovingThings::EndCloseList;
	StartCloseList.m_pPrev = nil;
	EndCloseList.m_pNext = nil;
	EndCloseList.m_pPrev = &CMovingThings::StartCloseList;
	Num = 0;
	
	// Initialize scroll bars
	 aScrollBars[0].Init(CVector(  228.3f,    -669.0f,     39.0f  ), SCROLL_BUSINESS,       { 0.0f,     0.5f,     0.5f,   255, 128, 0,   0.3f });
	 aScrollBars[1].Init(CVector(  772.0f,     164.0f,     -9.5f  ), SCROLL_TRAFFIC,        { 0.0f,     0.5f,     0.25f,  128, 255, 0,   0.3f });
	 aScrollBars[2].Init(CVector(-1089.61f,   -584.224f,   13.246f), SCROLL_AIRPORT_DOORS,  { 0.0f,    -0.1706f,  0.107f, 255, 0,   0,   0.11f });
	 aScrollBars[3].Init(CVector(-1089.61f,   -602.04602f, 13.246f), SCROLL_AIRPORT_DOORS,  { 0.0f,    -0.1706f,  0.107f, 0,   255, 0,   0.11f });
	 aScrollBars[4].Init(CVector(-1089.61f,   -619.81702f, 13.246f), SCROLL_AIRPORT_DOORS,  { 0.0f,    -0.1706f,  0.107f, 255, 128, 0,   0.11f });
	 aScrollBars[5].Init(CVector(-754.578f,   -633.50897f, 18.411f), SCROLL_AIRPORT_FRONT,  { 0.0f,     0.591f,   0.52f,  100, 100, 255, 0.3f });
	 aScrollBars[6].Init(CVector( -754.578f,  -586.672f,   18.411f), SCROLL_AIRPORT_FRONT,  { 0.0f,     0.591f,   0.52f,  100, 100, 255, 0.3f });
	 aScrollBars[7].Init(CVector(   85.473f, -1069.512f,   30.5f  ), SCROLL_STORE,          { 0.625f,  -0.3125f,  0.727f, 100, 100, 255, 0.5f });
	 aScrollBars[8].Init(CVector(   74.823f, -1086.879f,   31.495f), SCROLL_ENTERTAINMENT, { -0.2083f,  0.1041f,  0.5f,   255, 255, 128, 0.3f });
	 aScrollBars[9].Init(CVector(  -36.459f, -1031.2371f,  32.534f), SCROLL_ENTERTAINMENT, { -0.1442f,  0.0721f,  0.229f, 150, 255, 50,  0.3f });
	aScrollBars[10].Init(CVector( 1208.0f,     -62.208f,   19.157f), SCROLL_USED_CARS,      { 0.0642f, -0.20365f, 0.229f, 255, 128, 0,   0.3f });

	// Initialize tower clocks
	aTowerClocks[0].Init(CVector(59.4f, -1081.3f, 54.15f), { -1.0f,  0.0f, 0, 0, 0, 80.0f, 2.0f });
	aTowerClocks[1].Init(CVector(55.4f, -1083.6f, 54.15f), { 0.0f, -1.0f, 0, 0, 0, 80.0f, 2.0f });

	// Initialize digital clocks
	CVector2D sz(3.7f, 2.144f);
	sz.Normalise();
	aDigitalClocks[0].Init(
		CVector(54.485f - sz.x * 0.05f + sz.y * 0.3f, -1081.679f - sz.y * 0.05f - sz.x * 0.3f, 32.803f),
		{ sz.y, -sz.x, 255, 0, 0, 100.0f, 0.8f }
	);
	aDigitalClocks[1].Init(
		CVector(60.564f + sz.x * 0.05f - sz.y * 0.3f, -1083.089f + sz.y * 0.05f + sz.x * 0.3f, 32.803f),
		{ -sz.y, sz.x, 0, 0, 255, 100.0f, 0.8f }
	);
	aDigitalClocks[2].Init(
		CVector(58.145f - sz.y * 0.05f - sz.x * 0.3f, -1079.268f + sz.x * 0.05f - sz.y * 0.3f, 32.803f),
		{ -sz.x, -sz.y, 0, 255, 0, 100.0f, 0.8f }
	);
}

void CMovingThings::Shutdown()
{
	int i;
	for (i = 0; i < ARRAY_SIZE(aScrollBars); ++i)
		aScrollBars[i].SetVisibility(false);
	for (i = 0; i < ARRAY_SIZE(aTowerClocks); ++i)
		aTowerClocks[i].SetVisibility(false);
	for (i = 0; i < ARRAY_SIZE(aDigitalClocks); ++i)
		aDigitalClocks[i].SetVisibility(false);
}

static void
UpdateScrollBars(void)
{
	int16 i;

	for (i = 0; i < ARRAY_SIZE(aScrollBars); ++i)
	{
		if (aScrollBars[i].IsVisible() || (CTimer::GetFrameCounter() + i) % 8 == 0)
			aScrollBars[i].Update();
	}
}

static void
UpdateScrollBarsAndTowerClocks()
{
	int16 i;

	UpdateScrollBars();
	for (i = 0; i < ARRAY_SIZE(aTowerClocks); ++i)
	{
		if (aTowerClocks[i].IsVisible() || (CTimer::GetFrameCounter() + i) % 8 == 0)
			aTowerClocks[i].Update();
	}
}

#ifndef SQUEEZE_PERFORMANCE
static void
UpdateFarThings(void)
{
	int16 i;
	const int TIME_SPAN = 64; // frames to process all aMovingThings

	int block = CTimer::GetFrameCounter() % TIME_SPAN;

	for (i = (block * NUMMOVINGTHINGS) / TIME_SPAN; i < ((block + 1) * NUMMOVINGTHINGS) / TIME_SPAN; i++) {
		if (CMovingThings::aMovingThings[i].m_nHidden == 1)
			CMovingThings::aMovingThings[i].Update();
	}
}
#endif

#ifndef SQUEEZE_PERFORMANCE
static void
UpdateThings(void)
{
	int16 i;

	UpdateFarThings();

	for (i = 0; i < CMovingThings::Num; i++) {
		if (CMovingThings::aMovingThings[i].m_nHidden == 0)
			CMovingThings::aMovingThings[i].Update();
	}
}
#endif

void CMovingThings::Update()
{
	int16 i;
#ifndef SQUEEZE_PERFORMANCE
	UpdateThings();
#endif

	UpdateScrollBarsAndTowerClocks();
	for (i = 0; i < ARRAY_SIZE(aDigitalClocks); ++i)
	{
		if (aDigitalClocks[i].IsVisible() || (CTimer::GetFrameCounter() + i) % 8 == 0)
			aDigitalClocks[i].Update();
	}
}

static void
RenderScrollBars(void)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(aScrollBars); ++i)
	{
		if (aScrollBars[i].IsVisible())
			aScrollBars[i].Render();
	}
}

static void
RenderScrollBarsAndTowerClocks(void)
{
	int i;

	RenderScrollBars();
	for (i = 0; i < ARRAY_SIZE(aTowerClocks); ++i)
	{
		if (aTowerClocks[i].IsVisible())
			aTowerClocks[i].Render();
	}
}

void CMovingThings::Render()
{
	int i;
	PUSH_RENDERGROUP("CMovingThings::Render");
	RenderScrollBarsAndTowerClocks();
	for (i = 0; i < ARRAY_SIZE(aDigitalClocks); ++i)
	{
		if (aDigitalClocks[i].IsVisible())
			aDigitalClocks[i].Render();
	}
	POP_RENDERGROUP();
}

static void
ShowMovingThing(CMovingThing *self)
{
	if (self->m_nHidden == 1) {
		self->AddToList(&CMovingThings::StartCloseList);
		self->m_nHidden = 0;
	}
}

// ---------- CMovingThing ----------
static void
HideMovingThing(CMovingThing *self)
{
	if (self->m_nHidden == 0) {
		self->RemoveFromList();
		self->m_nHidden = 1;
	}
}

void CMovingThing::Update()
{
	m_pEntity->GetMatrix().UpdateRW();
	m_pEntity->UpdateRwFrame();
	
	if (SQR(m_pEntity->GetPosition().x - TheCamera.GetPosition().x) + SQR(m_pEntity->GetPosition().y - TheCamera.GetPosition().y) < 40000.0f) {
		ShowMovingThing(this);
	} else {
		HideMovingThing(this);
	}
}

void CMovingThing::AddToList(CMovingThing *pThing)
{
	m_pNext = pThing->m_pNext;
	m_pPrev = pThing;
	pThing->m_pNext = this;
	m_pNext->m_pPrev = this;
}

void CMovingThing::RemoveFromList()
{
	m_pNext->m_pPrev = m_pPrev;
	m_pPrev->m_pNext = m_pNext;
}

int16 CMovingThing::SizeList()
{
	CMovingThing *next = m_pNext;
	int16 count = 0;

	while (next != nil) {
		next = next->m_pNext;
		count++;
	}

	return count;
}
