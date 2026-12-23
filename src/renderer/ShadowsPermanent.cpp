#include "common.h"

#include "main.h"
#include "Timer.h"
#include "Shadows.h"

void
CShadows::AddPermanentShadow(uint8 ShadowType, RwTexture *pTexture, CVector *pPosn,
							float fFrontX, float fFrontY, float fSideX, float fSideY,
							int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
							float fZDistance, uint32 nTime, float fScale)
{
	ASSERT(pTexture != NULL);
	ASSERT(pPosn != NULL);


	// find free slot
	int32 nSlot = 0;
	while ( nSlot < MAX_PERMAMENTSHADOWS && aPermanentShadows[nSlot].m_nType != SHADOWTYPE_NONE )
		nSlot++;

	if ( nSlot < MAX_PERMAMENTSHADOWS )
	{
		aPermanentShadows[nSlot].m_nType        = ShadowType;
		aPermanentShadows[nSlot].m_pTexture     = pTexture;
		aPermanentShadows[nSlot].m_vecPos       = *pPosn;
		aPermanentShadows[nSlot].m_vecFront.x   = fFrontX;
		aPermanentShadows[nSlot].m_vecFront.y   = fFrontY;
		aPermanentShadows[nSlot].m_vecSide.x    = fSideX;
		aPermanentShadows[nSlot].m_vecSide.y    = fSideY;
		aPermanentShadows[nSlot].m_nIntensity   = nIntensity;
		aPermanentShadows[nSlot].m_nRed         = nRed;
		aPermanentShadows[nSlot].m_nGreen       = nGreen;
		aPermanentShadows[nSlot].m_nBlue        = nBlue;
		aPermanentShadows[nSlot].m_fZDistance   = fZDistance;
		aPermanentShadows[nSlot].m_nLifeTime    = nTime;
		aPermanentShadows[nSlot].m_nTimeCreated = CTimer::GetTimeInMilliseconds();
	}
}

static void
StorePermanentShadow(int32 i, uint32 timePassed)
{
	if ( timePassed >= (CShadows::aPermanentShadows[i].m_nLifeTime * 3 / 4) )
	{
		// timePassed == 0                                -> 4
		// timePassed == CShadows::aPermanentShadows[i].m_nLifeTime -> 0
		float fMult = 1.0f - float(timePassed - (CShadows::aPermanentShadows[i].m_nLifeTime * 3 / 4)) / (CShadows::aPermanentShadows[i].m_nLifeTime / 4);

		CShadows::StoreStaticShadow((uintptr)&CShadows::aPermanentShadows[i],
			CShadows::aPermanentShadows[i].m_nType,
			CShadows::aPermanentShadows[i].m_pTexture,
			&CShadows::aPermanentShadows[i].m_vecPos,
			CShadows::aPermanentShadows[i].m_vecFront.x,
			CShadows::aPermanentShadows[i].m_vecFront.y,
			CShadows::aPermanentShadows[i].m_vecSide.x,
			CShadows::aPermanentShadows[i].m_vecSide.y,
			(int32)(CShadows::aPermanentShadows[i].m_nIntensity * fMult),
			(int32)(CShadows::aPermanentShadows[i].m_nRed       * fMult),
			(int32)(CShadows::aPermanentShadows[i].m_nGreen     * fMult),
			(int32)(CShadows::aPermanentShadows[i].m_nBlue      * fMult),
			CShadows::aPermanentShadows[i].m_fZDistance,
			1.0f, 40.0f, false, 0.0f);
	}
	else
	{
		CShadows::StoreStaticShadow((uintptr)&CShadows::aPermanentShadows[i],
			CShadows::aPermanentShadows[i].m_nType,
			CShadows::aPermanentShadows[i].m_pTexture,
			&CShadows::aPermanentShadows[i].m_vecPos,
			CShadows::aPermanentShadows[i].m_vecFront.x,
			CShadows::aPermanentShadows[i].m_vecFront.y,
			CShadows::aPermanentShadows[i].m_vecSide.x,
			CShadows::aPermanentShadows[i].m_vecSide.y,
			CShadows::aPermanentShadows[i].m_nIntensity,
			CShadows::aPermanentShadows[i].m_nRed,
			CShadows::aPermanentShadows[i].m_nGreen,
			CShadows::aPermanentShadows[i].m_nBlue,
			CShadows::aPermanentShadows[i].m_fZDistance,
			1.0f, 40.0f, false, 0.0f);
	}
}

void
CShadows::UpdatePermanentShadows(void)
{
	for ( int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++ )
	{
		if ( aPermanentShadows[i].m_nType != SHADOWTYPE_NONE )
		{
			uint32 timePassed = CTimer::GetTimeInMilliseconds() - aPermanentShadows[i].m_nTimeCreated;

			if ( timePassed >= aPermanentShadows[i].m_nLifeTime )
				aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
			else
			{
				StorePermanentShadow(i, timePassed);
			}
		}
	}
}

void
CShadows::TidyUpShadows(void)
{
	for ( int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++ )
		aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
}
