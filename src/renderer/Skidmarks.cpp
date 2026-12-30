#include "common.h"

#include "main.h"
#include "TxdStore.h"
#include "Timer.h"
#include "Replay.h"
#include "Skidmarks.h"

CSkidmark CSkidmarks::aSkidmarks[NUMSKIDMARKS];

RwImVertexIndex SkidmarkIndexList[SKIDMARK_LENGTH * 6];
RwIm3DVertex SkidmarkVertices[SKIDMARK_LENGTH * 2];
RwTexture *gpSkidTex;
RwTexture *gpSkidBloodTex;
RwTexture *gpSkidMudTex;

static void
FillSkidmarkIndexList(void)
{
	int ix = 0;
	for(int i = 0; i < SKIDMARK_LENGTH; i++){
		SkidmarkIndexList[i*6+0] = ix+0;
		SkidmarkIndexList[i*6+1] = ix+2;
		SkidmarkIndexList[i*6+2] = ix+1;
		SkidmarkIndexList[i*6+3] = ix+1;
		SkidmarkIndexList[i*6+4] = ix+2;
		SkidmarkIndexList[i*6+5] = ix+3;
		ix += 2;
	}
}

static void
SetSkidmarkTextureCoords(void)
{
	for(int i = 0; i < SKIDMARK_LENGTH; i++){
		RwIm3DVertexSetU(&SkidmarkVertices[i*2 + 0], 0.0f);
		RwIm3DVertexSetV(&SkidmarkVertices[i*2 + 0], i*5.01f);
		RwIm3DVertexSetU(&SkidmarkVertices[i*2 + 1], 1.0f);
		RwIm3DVertexSetV(&SkidmarkVertices[i*2 + 1], i*5.01f);
	}
}

void
CSkidmarks::Init(void)
{
	int i, slot;
	CTxdStore::PushCurrentTxd();
	slot = CTxdStore::FindTxdSlot("particle");
	CTxdStore::SetCurrentTxd(slot);
	gpSkidTex = RwTextureRead("particleskid", nil);
	gpSkidBloodTex = RwTextureRead("particleskidblood", nil);
	gpSkidMudTex = RwTextureRead("particleskidmud", nil);
	CTxdStore::PopCurrentTxd();

	for(i = 0; i < NUMSKIDMARKS; i++){
		aSkidmarks[i].m_state = 0;
		aSkidmarks[i].m_wasUpdated = false;
	}

	FillSkidmarkIndexList();

	SetSkidmarkTextureCoords();
}

void
CSkidmarks::Shutdown(void)
{
	RwTextureDestroy(gpSkidTex);
#if GTA_VERSION >= GTA3_PC_11
	gpSkidTex = nil;
#endif
	RwTextureDestroy(gpSkidBloodTex);
#if GTA_VERSION >= GTA3_PC_11
	gpSkidBloodTex = nil;
#endif
	RwTextureDestroy(gpSkidMudTex);
#if GTA_VERSION >= GTA3_PC_11
	gpSkidMudTex = nil;
#endif
}

void
CSkidmarks::Clear(void)
{
	int i;
	for(i = 0; i < NUMSKIDMARKS; i++){
		aSkidmarks[i].m_state = 0;
		aSkidmarks[i].m_wasUpdated = false;
	}
}

void
CSkidmarks::Update(void)
{
	int i;
	uint32 t1 = CTimer::GetTimeInMilliseconds() + 2500;
	uint32 t2 = CTimer::GetTimeInMilliseconds() + 5000;
	uint32 t3 = CTimer::GetTimeInMilliseconds() + 10000;
	uint32 t4 = CTimer::GetTimeInMilliseconds() + 20000;
	for(i = 0; i < NUMSKIDMARKS; i++){
		switch(aSkidmarks[i].m_state){
		case 1:
			if(aSkidmarks[i].m_wasUpdated)
				break;
			// Didn't continue this one last time, so finish it and set fade times
			aSkidmarks[i].m_state = 2;
			if(aSkidmarks[i].m_last < 4){
				aSkidmarks[i].m_fadeStart = t1;
				aSkidmarks[i].m_fadeEnd = t2;
			}else if(aSkidmarks[i].m_last < 9){
				aSkidmarks[i].m_fadeStart = t2;
				aSkidmarks[i].m_fadeEnd = t3;
			}else{
				aSkidmarks[i].m_fadeStart = t3;
				aSkidmarks[i].m_fadeEnd = t4;
			}
			break;
		case 2:
			if(CTimer::GetTimeInMilliseconds() > aSkidmarks[i].m_fadeEnd)
				aSkidmarks[i].m_state = 0;
			break;
		}
		aSkidmarks[i].m_wasUpdated = false;
	}
}

static void
SetSkidTexture(RwTexture *const &tex, RwTexture *&lastTex)
{
	if(lastTex != tex){
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(tex));
		lastTex = tex;
	}
}

static void
DrawSkidmarkVertices(const CSkidmark &skidmark)
{
	LittleTest();
	if(RwIm3DTransform(SkidmarkVertices, 2*(skidmark.m_last+1), nil, rwIM3D_VERTEXUV)){
		RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, SkidmarkIndexList, 6*skidmark.m_last);
		RwIm3DEnd();
	}
}

static void
SetSkidmarkVertices(const CSkidmark &skidmark, int j, uint32 alpha)
{
	CVector p1 = skidmark.m_pos[j] + skidmark.m_side[j];
	CVector p2 = skidmark.m_pos[j] - skidmark.m_side[j];
	RwIm3DVertexSetRGBA(&SkidmarkVertices[j*2+0], 255, 255, 255, alpha);
	RwIm3DVertexSetPos(&SkidmarkVertices[j*2+0], p1.x, p1.y, p1.z+0.1f);
	RwIm3DVertexSetRGBA(&SkidmarkVertices[j*2+1], 255, 255, 255, alpha);
	RwIm3DVertexSetPos(&SkidmarkVertices[j*2+1], p2.x, p2.y, p2.z+0.1f);
}

static bool
IsEndOfSkidmark(CSkidmark &mark, int j)
{
	return j == 0 || j == mark.m_last && mark.m_state == 2;
}

static bool
IsNothingToRender(CSkidmark &mark)
{
	return mark.m_state == 0 || mark.m_last < 1;
}

static void
SetVerticesOfSkidmark(CSkidmark &mark, uint32 fade)
{
	uint32 alpha;
	int j;

	for(j = 0; j <= mark.m_last; j++){
		alpha = 128;
		if(IsEndOfSkidmark(mark, j))
			alpha = 0;
		alpha = alpha*fade/256;

		SetSkidmarkVertices(mark, j, alpha);
	}
}

void
CSkidmarks::Render(void)
{
	int i;
	RwTexture *lastTex = nil;

	PUSH_RENDERGROUP("CSkidmarks::Render");

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

	for(i = 0; i < NUMSKIDMARKS; i++){
		if(IsNothingToRender(aSkidmarks[i]))
			continue;

		if(aSkidmarks[i].m_isBloody){
			SetSkidTexture(gpSkidBloodTex, lastTex);
		}else if(aSkidmarks[i].m_isMuddy){
			SetSkidTexture(gpSkidMudTex, lastTex);
		}else{
			SetSkidTexture(gpSkidTex, lastTex);
		}

		uint32 fade;
		if(aSkidmarks[i].m_state == 1 || CTimer::GetTimeInMilliseconds() < aSkidmarks[i].m_fadeStart)
			fade = 255;
		else
			fade = 255*(aSkidmarks[i].m_fadeEnd - CTimer::GetTimeInMilliseconds()) / (aSkidmarks[i].m_fadeEnd - aSkidmarks[i].m_fadeStart);

		SetVerticesOfSkidmark(aSkidmarks[i], fade);

		DrawSkidmarkVertices(aSkidmarks[i]);
	}

	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);

	POP_RENDERGROUP();
}

static void
StartSkidmark(CSkidmark &skidmark, uintptr id, const CVector &pos)
{
	skidmark.m_state = 1;
	skidmark.m_id = id;
	skidmark.m_pos[0] = pos;
	skidmark.m_side[0] = CVector(0.0f, 0.0f, 0.0f);
	skidmark.m_wasUpdated = true;
	skidmark.m_last = 0;
	skidmark.m_lastUpdate = CTimer::GetTimeInMilliseconds() - 1000;
}

static bool
IsActiveSkidmarkOf(const CSkidmark &skidmark, uintptr id)
{
	return skidmark.m_state == 1 && skidmark.m_id == id;
}

static void
SetSideOfLastPoint(CSkidmark &mark, CVector2D &fwd)
{
	CVector2D right(mark.m_pos[mark.m_last].y - mark.m_pos[mark.m_last - 1].y,
	                mark.m_pos[mark.m_last - 1].x - mark.m_pos[mark.m_last].x);

	right.NormaliseSafe();
	fwd.NormaliseSafe();
	float turn = DotProduct2D(fwd, right);
	turn = Abs(turn) + 1.0f;
	mark.m_side[mark.m_last] = CVector(right.x, right.y, 0.0f) * turn * 0.125f;
	if(mark.m_last == 1)
		mark.m_side[0] = mark.m_side[1];
}

static int
FindActiveSkidmark(CSkidmark *skidmarks, uintptr id)
{
	int i;

	for(i = 0; i < NUMSKIDMARKS; i++)
		if(IsActiveSkidmarkOf(skidmarks[i], id))
			break;
	return i;
}

static int
FindFreeSkidmark(CSkidmark *skidmarks)
{
	int i;

	for(i = 0; i < NUMSKIDMARKS; i++)
		if(skidmarks[i].m_state == 0)
			break;
	return i;
}

void
CSkidmarks::RegisterOne(uintptr id, CVector pos, const CVector2D &dir, const CSkidmarkDirt &dirt)
{
	int i;
	CVector2D fwd(dir.x, dir.y);

	if(CReplay::IsPlayingBack())
		return;

	// Find a skidmark to continue
	i = FindActiveSkidmark(aSkidmarks, id);

	if(i < NUMSKIDMARKS){
		// Continue this one

		if(aSkidmarks[i].m_isBloody != *dirt.isBloody){
			// Blood-status changed, end this one
			aSkidmarks[i].m_state = 2;
			aSkidmarks[i].m_fadeStart = CTimer::GetTimeInMilliseconds() + 10000;
			aSkidmarks[i].m_fadeEnd = CTimer::GetTimeInMilliseconds() + 20000;
			return;
		}

		aSkidmarks[i].m_wasUpdated = true;

		if(CTimer::GetTimeInMilliseconds() - aSkidmarks[i].m_lastUpdate <= 100){
			// Last update was recently, just change last coords
			aSkidmarks[i].m_pos[aSkidmarks[i].m_last] = pos;
			return;
		}
		aSkidmarks[i].m_lastUpdate = CTimer::GetTimeInMilliseconds();

		if(aSkidmarks[i].m_last >= SKIDMARK_LENGTH-1){
			// No space to continue, end it
			aSkidmarks[i].m_state = 2;
			aSkidmarks[i].m_fadeStart = CTimer::GetTimeInMilliseconds() + 10000;
			aSkidmarks[i].m_fadeEnd = CTimer::GetTimeInMilliseconds() + 20000;
			*dirt.isBloody = false;	// stpo blood marks at end
			return;
		}
		aSkidmarks[i].m_last++;

		aSkidmarks[i].m_pos[aSkidmarks[i].m_last] = pos;

		SetSideOfLastPoint(aSkidmarks[i], fwd);

		if(aSkidmarks[i].m_last > 8)
			*dirt.isBloody = false;	// stop blood marks after 8
		return;
	}

	// Start a new one
	i = FindFreeSkidmark(aSkidmarks);
	if(i < NUMSKIDMARKS){
		// Found a free slot
		StartSkidmark(aSkidmarks[i], id, pos);
		aSkidmarks[i].m_isBloody = *dirt.isBloody;
		aSkidmarks[i].m_isMuddy = *dirt.isMuddy;
	}else
		*dirt.isBloody = false;	// stop blood marks if no space
}
