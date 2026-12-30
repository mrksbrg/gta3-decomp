#include "common.h"

#include "main.h"
#include "Timer.h"
#include "Camera.h"
#include "Ped.h"
#include "World.h"
#include "Weather.h"
#include "RenderBuffer.h"
#include "Shadows.h"

extern RwImVertexIndex ShadowIndexList[24];

// The front and the side of a shadow on the ground
struct tShadowSides
{
	float fFrontX;
	float fFrontY;
	float fSideX;
	float fSideY;
};

static bool
IsStaticShadowUnchanged(Const CVector *pPosn, int32 nSlot, const tShadowSides &sides)
{
	return Abs(pPosn->x - CShadows::aStaticShadows[nSlot].m_vecPosn.x) < 0.05f
	       && Abs(pPosn->y - CShadows::aStaticShadows[nSlot].m_vecPosn.y) < 0.05f
	       && Abs(pPosn->z - CShadows::aStaticShadows[nSlot].m_vecPosn.z) < 2.0f
	       && sides.fFrontX == CShadows::aStaticShadows[nSlot].m_vecFront.x
	       && sides.fFrontY == CShadows::aStaticShadows[nSlot].m_vecFront.y
	       && sides.fSideX  == CShadows::aStaticShadows[nSlot].m_vecSide.x
	       && sides.fSideY  == CShadows::aStaticShadows[nSlot].m_vecSide.y;
}

// How far a shadow is from the camera, and where it is gone
struct tFadeDistance
{
	float fDistToCam;
	float fDrawDistance;
};

static bool
IsFadingWithDistance(const tFadeDistance &distance)
{
	return distance.fDistToCam >= (distance.fDrawDistance*(1.0f-(1.0f/4.0f)));
}

static float
FindFadeOfShadow(const tFadeDistance &distance)
{
	//fDistToCam == 0             -> 4
	//fDistToCam == fDrawDistance -> 0
	return 1.0f - (4.0f / distance.fDrawDistance) * (distance.fDistToCam - (distance.fDrawDistance*(1.0f-(1.0f/4.0f))));
}

static void
SetStaticShadowLook(CStaticShadow &shadow, uint8 ShadowType, RwTexture *pTexture, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, float fScale)
{
	shadow.m_nType = ShadowType;
	shadow.m_pTexture = pTexture;
	shadow.m_nIntensity = nIntensity;
	shadow.m_nRed = nRed;
	shadow.m_nGreen = nGreen;
	shadow.m_nBlue = nBlue;
	shadow.m_fZDistance = fZDistance;
	shadow.m_fScale = fScale;
}

static bool
IsShadowWithId(int32 nSlot, uint32 nID)
{
	return nID == CShadows::aStaticShadows[nSlot].m_nId && CShadows::aStaticShadows[nSlot].m_pPolyBunch != NULL;
}

static int32
FindStaticShadowSlot(uint32 nID)
{
	int32 nSlot;

	nSlot = 0;
	while ( nSlot < MAX_STATICSHADOWS && !(IsShadowWithId(nSlot, nID)) )
		nSlot++;
	return nSlot;
}

static int32
FindFreeStaticShadowSlot(void)
{
	int32 nSlot;

	nSlot = 0;
	while ( nSlot < MAX_STATICSHADOWS && CShadows::aStaticShadows[nSlot].m_pPolyBunch != NULL )
		nSlot++;
	return nSlot;
}

static void
SetStaticShadowPlace(CStaticShadow &shadow, const CVector *pPosn, const tShadowSides &sides)
{
	shadow.m_vecPosn          = *pPosn;
	shadow.m_vecFront.x       = sides.fFrontX;
	shadow.m_vecFront.y       = sides.fFrontY;
	shadow.m_vecSide.x        = sides.fSideX;
	shadow.m_vecSide.y        = sides.fSideY;
}

static void
MarkStaticShadowAsNew(CStaticShadow &shadow, bool bTempShadow)
{
	shadow.m_bJustCreated     = true;
	shadow.m_bTemp            = bTempShadow;
	shadow.m_nTimeCreated     = CTimer::GetTimeInMilliseconds();
}

void
CShadows::StoreStaticShadow(uint32 nID, uint8 ShadowType, RwTexture *pTexture, Const CVector *pPosn,
							float fFrontX, float fFrontY, float fSideX, float fSideY,
							int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
							float fZDistance, float fScale, float fDrawDistance, bool bTempShadow, float fUpDistance)
{
	ASSERT(pPosn != NULL);

	float fDistToCamSqr = (*pPosn - TheCamera.GetPosition()).MagnitudeSqr2D();

	if ( !( SQR(fDrawDistance) > fDistToCamSqr ) )
		return;

	float fDistToCam = Sqrt(fDistToCamSqr);

	if ( IsFadingWithDistance({ fDistToCam, fDrawDistance }) )
	{
		float fMult = FindFadeOfShadow({ fDistToCam, fDrawDistance });

		nIntensity = (int32)(nIntensity * fMult);
		nRed       = (int32)(nRed       * fMult);
		nGreen     = (int32)(nGreen     * fMult);
		nBlue      = (int32)(nBlue      * fMult);
	}

	int32 nSlot;

	nSlot = FindStaticShadowSlot(nID);

	if ( !( nSlot < MAX_STATICSHADOWS ) )
	{
		nSlot = FindFreeStaticShadowSlot();

		if ( nSlot != MAX_STATICSHADOWS )
		{
			aStaticShadows[nSlot].m_nId              = nID;
			SetStaticShadowLook(aStaticShadows[nSlot], ShadowType, pTexture, nIntensity, nRed, nGreen, nBlue, fZDistance, fScale);
			SetStaticShadowPlace(aStaticShadows[nSlot], pPosn, { fFrontX, fFrontY, fSideX, fSideY });
			MarkStaticShadowAsNew(aStaticShadows[nSlot], bTempShadow);

			GeneratePolysForStaticShadow(nSlot);
		}

		return;
	}

	if (   Abs(pPosn->x - aStaticShadows[nSlot].m_vecPosn.x) < fUpDistance
		&& Abs(pPosn->y - aStaticShadows[nSlot].m_vecPosn.y) < fUpDistance )
	{
		aStaticShadows[nSlot].m_bJustCreated     = true;
		aStaticShadows[nSlot].m_nType            = ShadowType;
		aStaticShadows[nSlot].m_pTexture         = pTexture;
		aStaticShadows[nSlot].m_nIntensity       = nIntensity;
		aStaticShadows[nSlot].m_nRed             = nRed;
		aStaticShadows[nSlot].m_nGreen           = nGreen;
		aStaticShadows[nSlot].m_nBlue            = nBlue;
		aStaticShadows[nSlot].m_fZDistance       = fZDistance;
		aStaticShadows[nSlot].m_fScale           = fScale;
		aStaticShadows[nSlot].m_bTemp            = bTempShadow;
		aStaticShadows[nSlot].m_nTimeCreated     = CTimer::GetTimeInMilliseconds();
	}
	else if ( IsStaticShadowUnchanged(pPosn, nSlot, { fFrontX, fFrontY, fSideX, fSideY }) )
	{
		aStaticShadows[nSlot].m_bJustCreated     = true;
		SetStaticShadowLook(aStaticShadows[nSlot], ShadowType, pTexture, nIntensity, nRed, nGreen, nBlue, fZDistance, fScale);
		aStaticShadows[nSlot].m_bTemp            = bTempShadow;
		aStaticShadows[nSlot].m_nTimeCreated     = CTimer::GetTimeInMilliseconds();
	}
	else
	{
		aStaticShadows[nSlot].Free();

		aStaticShadows[nSlot].m_nId              = nID;
		SetStaticShadowLook(aStaticShadows[nSlot], ShadowType, pTexture, nIntensity, nRed, nGreen, nBlue, fZDistance, fScale);
		SetStaticShadowPlace(aStaticShadows[nSlot], pPosn, { fFrontX, fFrontY, fSideX, fSideY });
		MarkStaticShadowAsNew(aStaticShadows[nSlot], bTempShadow);

		GeneratePolysForStaticShadow(nSlot);
	}
}

static void
DrawAndMarkStaticShadow(int32 j)
{
	for ( CPolyBunch *bunch = CShadows::aStaticShadows[j].m_pPolyBunch; bunch != NULL; bunch = bunch->m_pNext )
	{
		RwImVertexIndex *pIndexes;
		RwIm3DVertex *pVerts;

		RenderBuffer::StartStoring(3 * (bunch->m_nNumVerts - 2), bunch->m_nNumVerts, &pIndexes, &pVerts);

		ASSERT(pIndexes != NULL);
		ASSERT(pVerts != NULL);

		for ( int32 k = 0; k < bunch->m_nNumVerts; k++ )
		{
			RwIm3DVertexSetRGBA(&pVerts[k],
					CShadows::aStaticShadows[j].m_nRed,
					CShadows::aStaticShadows[j].m_nGreen,
					CShadows::aStaticShadows[j].m_nBlue,
					(int32)(CShadows::aStaticShadows[j].m_nIntensity * (1.0f - CWeather::Foggyness * 0.5f)));

			RwIm3DVertexSetU  (&pVerts[k], bunch->m_aU[k] / 200.0f);
			RwIm3DVertexSetV  (&pVerts[k], bunch->m_aV[k] / 200.0f);
			RwIm3DVertexSetPos(&pVerts[k], bunch->m_aVerts[k].x, bunch->m_aVerts[k].y,  bunch->m_aVerts[k].z + 0.03f);
		}

		for ( int32 k = 0; k < 3 * (bunch->m_nNumVerts - 2); k++ )
			pIndexes[k] = ShadowIndexList[k];

		RenderBuffer::StopStoring();
	}

	CShadows::aStaticShadows[j].m_bRendered = true;
}

static bool
CanDrawStaticShadowsTogether(int32 i, int32 j)
{
	return CShadows::aStaticShadows[j].m_pPolyBunch != NULL
	       && CShadows::aStaticShadows[i].m_nType    == CShadows::aStaticShadows[j].m_nType
	       && CShadows::aStaticShadows[i].m_pTexture == CShadows::aStaticShadows[j].m_pTexture;
}

static void
RenderStaticShadowsLike(int32 i)
{
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(CShadows::aStaticShadows[i].m_pTexture));

	// optimization trick, render all shadows with same renderstate and texture
	for ( int32 j = i; j < MAX_STATICSHADOWS; j++ )
	{
		if ( CanDrawStaticShadowsTogether(i, j) )
		{
			DrawAndMarkStaticShadow(j);
		}
	}

	RenderBuffer::RenderStuffInBuffer();
}

void
CShadows::RenderStaticShadows(void)
{
	PUSH_RENDERGROUP("CShadows::RenderStaticShadows");

	RenderBuffer::ClearRenderBuffer();

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE,         (void *)FALSE);

	SetAlphaTest(0);

	for ( int32 i = 0; i < MAX_STATICSHADOWS; i++ )
		aStaticShadows[i].m_bRendered = false;

	for ( int32 i = 0; i < MAX_STATICSHADOWS; i++ )
	{
		if ( !(aStaticShadows[i].m_pPolyBunch && !aStaticShadows[i].m_bRendered) )
			continue;

		SetRenderModeForShadowType(aStaticShadows[i].m_nType);
		RenderStaticShadowsLike(i);
	}
	RestoreAlphaTest();

	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void *)TRUE);

	POP_RENDERGROUP();
}

void
CShadows::GeneratePolysForStaticShadow(int16 nStaticShadowID)
{
	float fWidth  = Abs(aStaticShadows[nStaticShadowID].m_vecFront.x) + Abs(aStaticShadows[nStaticShadowID].m_vecSide.x);
	float fHeight = Abs(aStaticShadows[nStaticShadowID].m_vecFront.y) + Abs(aStaticShadows[nStaticShadowID].m_vecSide.y);

	CVector shadowPos = aStaticShadows[nStaticShadowID].m_vecPosn;

	float fStartX = shadowPos.x - fWidth;
	float fEndX   = shadowPos.x + fWidth;
	float fStartY = shadowPos.y - fHeight;
	float fEndY   = shadowPos.y + fHeight;

	int32 nStartX = Max(CWorld::GetSectorIndexX(fStartX), 0);
	int32 nStartY = Max(CWorld::GetSectorIndexY(fStartY), 0);
	int32 nEndX   = Min(CWorld::GetSectorIndexX(fEndX), NUMSECTORS_X-1);
	int32 nEndY   = Min(CWorld::GetSectorIndexY(fEndY), NUMSECTORS_Y-1);

	CWorld::AdvanceCurrentScanCode();

	for ( int32 y = nStartY; y <= nEndY; y++ )
	{
		for ( int32 x = nStartX; x <= nEndX; x++ )
		{
			CSector *pCurSector = CWorld::GetSector(x, y);

			ASSERT(pCurSector != NULL);

			CastShadowSectorList(pCurSector->m_lists[ENTITYLIST_BUILDINGS],
					{ fStartX, fStartY,
					fEndX, fEndY,
					&shadowPos,
					aStaticShadows[nStaticShadowID].m_vecFront.x,
					aStaticShadows[nStaticShadowID].m_vecFront.y,
					aStaticShadows[nStaticShadowID].m_vecSide.x,
					aStaticShadows[nStaticShadowID].m_vecSide.y,
					0, 0, 0, 0,
					aStaticShadows[nStaticShadowID].m_fZDistance,
					aStaticShadows[nStaticShadowID].m_fScale,
					&aStaticShadows[nStaticShadowID].m_pPolyBunch });

			CastShadowSectorList(pCurSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP],
					{ fStartX, fStartY,
					fEndX, fEndY,
					&shadowPos,
					aStaticShadows[nStaticShadowID].m_vecFront.x,
					aStaticShadows[nStaticShadowID].m_vecFront.y,
					aStaticShadows[nStaticShadowID].m_vecSide.x,
					aStaticShadows[nStaticShadowID].m_vecSide.y,
					0, 0, 0, 0,
					aStaticShadows[nStaticShadowID].m_fZDistance,
					aStaticShadows[nStaticShadowID].m_fScale,
					&aStaticShadows[nStaticShadowID].m_pPolyBunch });
		}
	}
}

static bool
IsStaticShadowUnused(int32 i)
{
	return CShadows::aStaticShadows[i].m_pPolyBunch != NULL && !CShadows::aStaticShadows[i].m_bJustCreated
	       && (!CShadows::aStaticShadows[i].m_bTemp || CTimer::GetTimeInMilliseconds() > CShadows::aStaticShadows[i].m_nTimeCreated + 5000);
}

void
CShadows::UpdateStaticShadows(void)
{
	for ( int32 i = 0; i < MAX_STATICSHADOWS; i++ )
	{
		if ( IsStaticShadowUnused(i) )
		{
			aStaticShadows[i].Free();
		}

		aStaticShadows[i].m_bJustCreated = false;
	}
}

static void
ReturnToEmptyBunchList(CPolyBunch *bunch)
{
	CPolyBunch *pFree = CShadows::pEmptyBunchList;
	CShadows::pEmptyBunchList = bunch;

	CPolyBunch *pUsed = bunch;
	while (pUsed->m_pNext != NULL)
		pUsed = pUsed->m_pNext;

	pUsed->m_pNext = pFree;
}

void
CStaticShadow::Free(void)
{
	if ( m_pPolyBunch != NULL )
	{
		ReturnToEmptyBunchList(m_pPolyBunch);
	}

	m_pPolyBunch = NULL;

	m_nId = 0;
}
