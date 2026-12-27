#include "common.h"

#include "main.h"
#include "Camera.h"
#include "Timecycle.h"
#include "CutsceneMgr.h"
#include "Automobile.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "World.h"
#include "ModelIndices.h"
#ifdef FIX_BUGS
#include "Replay.h"
#endif
#include "PointLights.h"
#include "SpecialFX.h"
#include "Shadows.h"

void
CShadows::StoreShadowForCar(CAutomobile *pCar)
{
	ASSERT(pCar != NULL);

	if ( CTimeCycle::GetShadowStrength() == 0 )
		return;

	CVector CarPos = pCar->GetPosition();
	float fDistToCamSqr = (CarPos - TheCamera.GetPosition()).MagnitudeSqr2D();

	if ( CCutsceneMgr::IsRunning() )
		fDistToCamSqr /= SQR(TheCamera.LODDistMultiplier) * 4.0f;

	float fDrawDistance = 18.0f;

	if ( fDistToCamSqr < SQR(fDrawDistance) )
	{
		float fDistToCam = Sqrt(fDistToCamSqr);
		
		//fDistToCam == 0             -> 4
		//fDistToCam == fDrawDistance -> 0
		float fMult = 1.0f - (4.0f / fDrawDistance) * (fDistToCam - (fDrawDistance*(1.0f-(1.0f/4.0f))) );

		int32 nColorStrength;

		if ( fDistToCam >= (fDrawDistance*(1.0f-(1.0f/4.0f))) )
			nColorStrength = (int32)(CTimeCycle::GetShadowStrength() * fMult);
		else
			nColorStrength = CTimeCycle::GetShadowStrength();

		float fVehicleHeight  = pCar->GetColModel()->boundingBox.GetSize().y;
		float fVehicleWidth   = pCar->GetColModel()->boundingBox.GetSize().x;

		if ( pCar->GetModelIndex() == MI_DODO )
		{
			fVehicleHeight *= 0.9f;
			fVehicleWidth  *= 0.4f;
		}

		CarPos.x -= pCar->GetForward().x * ((fVehicleHeight / 2) - pCar->GetColModel()->boundingBox.max.y);
		CarPos.y -= pCar->GetForward().y * ((fVehicleHeight / 2) - pCar->GetColModel()->boundingBox.max.y);

		if ( pCar->GetUp().z > 0.0f )
		{
			StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowCarTex, &CarPos,
				pCar->GetForward().x * (fVehicleHeight / 2),
				pCar->GetForward().y * (fVehicleHeight / 2),
				pCar->GetRight().x   * (fVehicleWidth  / 2),
				pCar->GetRight().y   * (fVehicleWidth  / 2),
				nColorStrength, nColorStrength, nColorStrength, nColorStrength,
				4.5f, false, 1.0f);
		}
		else
		{
			StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowCarTex, &CarPos,
				pCar->GetForward().x * (fVehicleHeight / 2),
				pCar->GetForward().y * (fVehicleHeight / 2),
				-pCar->GetRight().x  * (fVehicleWidth  / 2),
				-pCar->GetRight().y  * (fVehicleWidth  / 2),
				nColorStrength, nColorStrength, nColorStrength, nColorStrength,
				4.5f, false, 1.0f);
		}
	}
}

static bool
IsSpecialCam(void)
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN
		|| TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED
		|| CCutsceneMgr::IsRunning();
}

void
CShadows::StoreCarLightShadow(CAutomobile *pCar, int32 nID, RwTexture *pTexture, CVector *pPosn,
							float fFrontX, float fFrontY, float fSideX, float fSideY, uint8 nRed, uint8 nGreen, uint8 nBlue,
							float fMaxViewAngle)
{
	ASSERT(pCar != NULL);
	ASSERT(pPosn != NULL);

	float fDistToCamSqr = (*pPosn - TheCamera.GetPosition()).MagnitudeSqr2D();

	bool bSpecialCam = IsSpecialCam();

	float fDrawDistance = 27.0f;

	if ( fDistToCamSqr < SQR(fDrawDistance) || bSpecialCam )
	{
		if ( bSpecialCam || DotProduct2D(CVector2D(TheCamera.CamFrontXNorm, TheCamera.CamFrontYNorm),
											*pPosn - TheCamera.GetPosition() ) > -fMaxViewAngle )
		{
			float fDistToCam = Sqrt(fDistToCamSqr);

			if ( fDistToCam >= (fDrawDistance*(1.0f-(1.0f/4.0f))) && !bSpecialCam ) // BUG? must be 3.0?
			{
				//fDistToCam == 0             -> 3
				//fDistToCam == fDrawDistance -> 0
				float fMult = 1.0f - (3.0f / fDrawDistance) * (fDistToCam - (fDrawDistance*(1.0f-(1.0f/3.0f))) );

				nRed   = (int32)(nRed   * fMult);
				nGreen = (int32)(nGreen * fMult);
				nBlue  = (int32)(nBlue  * fMult);
			}

			StoreShadowToBeRendered(SHADOWTYPE_ADDITIVE, pTexture, pPosn,
					fFrontX, fFrontY,
					fSideX, fSideY,
					128, nRed, nGreen, nBlue,
					6.0f, false, 1.0f);

		}
	}
}

static bool
IsPedOutsideVehicle(CPed *pPed)
{
	return  !(pPed->bInVehicle && pPed->m_nPedState != PED_DRAG_FROM_CAR && pPed->m_nPedState != PED_EXIT_CAR) ;
}

void
CShadows::StoreShadowForPed(CPed *pPed, const CShadowDisplacement &displacement, const CShadowAxes &axes)
{
	ASSERT(pPed != NULL);

	if ( pPed->bIsVisible )
	{
		if (IsPedOutsideVehicle(pPed))
		{
			if ( CTimeCycle::GetShadowStrength() != 0 )
				StoreShadowForPedObject(pPed,
					{ displacement.fDisplacementX, displacement.fDisplacementY },
					{ axes.fFrontX, axes.fFrontY,
					axes.fSideX, axes.fSideY });
		}
	}
}

void
CShadows::StoreShadowForPedObject(CEntity *pPedObject, const CShadowDisplacement &displacement, const CShadowAxes &axes)
{
	ASSERT(pPedObject != NULL);

	CVector PedPos = pPedObject->GetPosition();

	float fDistToCamSqr = (PedPos - TheCamera.GetPosition()).MagnitudeSqr2D();

	float fDrawDistance = 26.0f;

	if ( fDistToCamSqr < SQR(fDrawDistance*0.5f)/*?*/ )
	{
		if ( pPedObject == FindPlayerPed() || TheCamera.IsSphereVisible(PedPos, 2.0f) != false )
		{
			float fDistToCam = Sqrt(fDistToCamSqr);

			//fDistToCam == 0             ->  2
			//fDistToCam == fDrawDistance -> -2
			float fMult = 1.0f - (4.0f / fDrawDistance) * (fDistToCam - (fDrawDistance*(1.0f/4.0f))); // BUG ? negative
			int32 nColorStrength;

			if ( fDistToCam >= (fDrawDistance*(1.0f/4.0f)) ) // BUG ? negative
				nColorStrength = (int32)(CTimeCycle::GetShadowStrength() * fMult);
			else
				nColorStrength = CTimeCycle::GetShadowStrength();

			PedPos.x += displacement.fDisplacementX;
			PedPos.y += displacement.fDisplacementY;

			StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowPedTex, &PedPos,
					axes.fFrontX, axes.fFrontY,
					axes.fSideX, axes.fSideY,
					nColorStrength, nColorStrength, nColorStrength, nColorStrength,
					4.0f, false, 1.0f);
		}
	}
}

void
CShadows::StoreShadowForTree(CEntity *pTree)
{
	ASSERT(pTree != NULL);
}

void
CShadows::StoreShadowForPole(CEntity *pPole, const CPoleShadow &pole, uint32 nID)
{
	ASSERT(pPole != NULL);

	if ( CTimeCycle::GetShadowStrength() != 0 )
	{
		if ( pPole->GetUp().z < 0.5f )
			return;

		CVector PolePos = pPole->GetPosition();

		PolePos.x += pole.fOffsetX * pPole->GetRight().x + pole.fOffsetY * pPole->GetForward().x;
		PolePos.y += pole.fOffsetX * pPole->GetRight().y + pole.fOffsetY * pPole->GetForward().y;
		PolePos.z += pole.fOffsetZ;

		PolePos.x += -CTimeCycle::GetSunDirection().x * (pole.fPoleHeight / 2);
		PolePos.y += -CTimeCycle::GetSunDirection().y * (pole.fPoleHeight / 2);

		StoreStaticShadow((uintptr)pPole + nID + _TODOCONST(51), SHADOWTYPE_DARK, gpPostShadowTex, &PolePos,
				-CTimeCycle::GetSunDirection().x * (pole.fPoleHeight / 2),
				-CTimeCycle::GetSunDirection().y * (pole.fPoleHeight / 2),
				CTimeCycle::GetShadowSideX()    * pole.fPoleWidth,
				CTimeCycle::GetShadowSideY()    * pole.fPoleWidth,
				2 * (int32)((pPole->GetUp().z - 0.5f) * CTimeCycle::GetShadowStrength() * 2.0f) / 3,
				0, 0, 0,
				15.0f, 1.0f, 40.0f, false, 0.0f);
	}
}

void
CShadows::CalcPedShadowValues(CVector vecLightDir, const CPedShadowValues &values)
{
	ASSERT(values.pfFrontX != nil);
	ASSERT(values.pfFrontY != nil);
	ASSERT(values.pfSideX != nil);
	ASSERT(values.pfSideY != nil);
	ASSERT(values.pfDisplacementX != nil);
	ASSERT(values.pfDisplacementY != nil);

	*values.pfFrontX = -vecLightDir.x;
	*values.pfFrontY = -vecLightDir.y;

	float fDist = Sqrt(*values.pfFrontY * *values.pfFrontY + *values.pfFrontX * *values.pfFrontX);
	float fMult = (fDist + 1.0f) / fDist;

	*values.pfFrontX *= fMult;
	*values.pfFrontY *= fMult;

	*values.pfSideX = -vecLightDir.y / fDist;
	*values.pfSideY =  vecLightDir.x / fDist;

	*values.pfDisplacementX = -vecLightDir.x;
	*values.pfDisplacementY = -vecLightDir.y;

	*values.pfFrontX /= 2;
	*values.pfFrontY /= 2;

	*values.pfSideX /= 2;
	*values.pfSideY /= 2;

	*values.pfDisplacementX /= 2;
	*values.pfDisplacementY /= 2;
	
}

static bool
IsPointLightLit(int32 i)
{
	return 0.0f != CPointLights::aLights[i].red
	       || 0.0f != CPointLights::aLights[i].green
	       || 0.0f != CPointLights::aLights[i].blue;
}

static void
StorePlayerCarShadowFromLight(CVehicle *pCar, int32 i)
{
	CVector vecLight = CPointLights::aLights[i].coors - FindPlayerCoors();
	float fLightDist = vecLight.Magnitude();
	float fRadius = CPointLights::aLights[i].radius;

	if ( fLightDist < fRadius )
	{
		// fLightDist == 0       -> 2.0f
		// fLightDist == fRadius -> 0.0f
		float fMult = (1.0f - (2.0f * fLightDist - fRadius) / fRadius);

		int32 nColorStrength;
		if ( fLightDist < fRadius*0.5f )
			nColorStrength = (5*CTimeCycle::GetLightShadowStrength()/8);
		else
			nColorStrength = int32((5*CTimeCycle::GetLightShadowStrength()/8) * fMult);

		float fInv = 1.0f / fLightDist;
		vecLight.x *= fInv;
		vecLight.y *= fInv;
		vecLight.z *= fInv;

		CVector shadowPos = pCar->GetPosition();

		shadowPos.x -= vecLight.x * 1.2f;
		shadowPos.y -= vecLight.y * 1.2f;

		float fVehicleWidth   = pCar->GetColModel()->boundingBox.GetSize().x;
		float fVehicleHeight  = pCar->GetColModel()->boundingBox.GetSize().y;

		shadowPos.x -= ((fVehicleHeight/2) - pCar->GetColModel()->boundingBox.max.y)
						* pCar->GetForward().x;

		shadowPos.y -= ((fVehicleHeight/2) - pCar->GetColModel()->boundingBox.max.y)
						* pCar->GetForward().y;

		if ( pCar->GetUp().z > 0.0f )
		{
			CShadows::StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowCarTex, &shadowPos,
				pCar->GetForward().x * (fVehicleHeight/2),
				pCar->GetForward().y * (fVehicleHeight/2),
				pCar->GetRight().x   * (fVehicleWidth/3),
				pCar->GetRight().y   * (fVehicleWidth/3),
				nColorStrength, 0, 0, 0,
				4.5f, false, 1.0f);
		}
		else
		{
			CShadows::StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowCarTex, &shadowPos,
				pCar->GetForward().x * (fVehicleHeight/2),
				pCar->GetForward().y * (fVehicleHeight/2),
				-pCar->GetRight().x  * (fVehicleWidth/2),
				-pCar->GetRight().y  * (fVehicleWidth/2),
				nColorStrength, 0, 0, 0,
				4.5f, false, 1.0f);
		}
	}
}

static void
StorePlayerPedShadowFromLight(int32 i)
{
	CVector vecLight = CPointLights::aLights[i].coors - FindPlayerCoors();
	float fLightDist = vecLight.Magnitude();
	float fRadius = CPointLights::aLights[i].radius;

	if ( fLightDist < fRadius )
	{
		// fLightDist == fRadius -> 2.0f
		// fLightDist == 0       -> 0.0f
		float fMult = (1.0f - (2.0f * fLightDist - fRadius) / fRadius);

		int32 nColorStrength;
		if ( fLightDist < fRadius*0.5f )
			nColorStrength = (5*CTimeCycle::GetLightShadowStrength()/8);
		else
			nColorStrength = int32((5*CTimeCycle::GetLightShadowStrength()/8) * fMult);

		float fInv = 1.0f / fLightDist;
		vecLight.x *= fInv;
		vecLight.y *= fInv;
		vecLight.z *= fInv;

		float fFrontX, fFrontY, fSideX, fSideY, fDisplacementX, fDisplacementY;

		CShadows::CalcPedShadowValues(vecLight,
							{ &fFrontX, &fFrontY,
							&fSideX, &fSideY,
							&fDisplacementX, &fDisplacementY });

		CVector shadowPos = FindPlayerCoors();

		shadowPos.x += fDisplacementX;
		shadowPos.y += fDisplacementY;


		CShadows::StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowPedTex, &shadowPos,
				fFrontX, fFrontY,
				fSideX, fSideY,
				nColorStrength, 0, 0, 0,
				4.0f, false, 1.0f);
	}
}

static void
StorePlayerPedShadows(void)
{
	for ( int32 i = 0; i < CPointLights::NumLights; i++ )
	{
		if ( IsPointLightLit(i) )
		{
			if ( CPointLights::aLights[i].castExtraShadows )
			{
				StorePlayerPedShadowFromLight(i);
			}
		}
	}
}

static bool
IsLightCastingExtraShadows(int32 i)
{
	return CPointLights::aLights[i].type == CPointLights::LIGHT_POINT
		&& CPointLights::aLights[i].castExtraShadows;
}

static void
StorePlayerCarShadows(CVehicle *pCar)
{
	for ( int32 i = 0; i < CPointLights::NumLights; i++ )
	{
		if (  IsLightCastingExtraShadows(i)
			&& IsPointLightLit(i) )
		{
			StorePlayerCarShadowFromLight(pCar, i);
		}
	}
}

void
CShadows::RenderExtraPlayerShadows(void)
{
#ifdef FIX_BUGS
	if (CReplay::IsPlayingBack())
		return;
#endif
	if ( CTimeCycle::GetLightShadowStrength() == 0 )
		return;

	CVehicle *pCar = FindPlayerVehicle();

	if ( pCar == NULL )
	{
		StorePlayerPedShadows();
	}
	else
	{
		if ( pCar->GetModelIndex() != MI_RCBANDIT )
		{
			StorePlayerCarShadows(pCar);
		}
	}
}

void
CShadows::RenderIndicatorShadow(uint32 nID, uint8 ShadowType, RwTexture *pTexture,  CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity)
{
	ASSERT(pPosn != NULL);

	C3dMarkers::PlaceMarkerSet(CMarkerName(nID, MARKERTYPE_CYLINDER), *pPosn, Max(fFrontX, -fSideY),
			{ 0, 128, 255, 128,
			2048, 0.2f, 0 });
}
