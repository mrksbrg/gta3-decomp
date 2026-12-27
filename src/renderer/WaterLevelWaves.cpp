#include "common.h"

#include "main.h"
#include "Timer.h"
#include "Weather.h"
#include "Boat.h"
#include "Streaming.h"
#include "CdStream.h"
#include <rpworld.h>
#include "WaterLevel.h"
#include "MemoryHeap.h"

extern float TEXTURE_ADDU;
extern float TEXTURE_ADDV;
extern RwTexture *gpWaterTex;

const float fAdd1 = 180.0f;
const float fAdd2 = 80.0f;
const float fRedMult = 0.6f;
const float fGreenMult = 1.0f;
const float fBlueMult = 1.4f;

static void
InitWavyVertices(RpMorphTarget *wavyMorphTarget)
{
	RwV3d *wavyVert;
	ASSERT(wavyMorphTarget != nil);
	wavyVert = RpMorphTargetGetVertices(wavyMorphTarget);	
	ASSERT(wavyVert != nil);
	
	for ( int32 i = 0; i < 9; i++ )
	{
		for ( int32 j = 0; j < 9; j++ )
		{
			wavyVert[9*i+j].x = (float)i * 4.0f;
			wavyVert[9*i+j].y = (float)j * 4.0f;
			wavyVert[9*i+j].z = 0.0f;
		}
	}
}

void
CWaterLevel::CreateWavyAtomic()
{
	RpGeometry *wavyGeometry;
	RpMaterial *wavyMaterial;
	RpTriangle *wavyTriangles;
	RpMorphTarget *wavyMorphTarget;
	RwSphere boundingSphere;	

	RwFrame *wavyFrame;
	
	{
		wavyGeometry = RpGeometryCreate(9*9, 8*8*2, rpGEOMETRYTRISTRIP
													|rpGEOMETRYTEXTURED
													|rpGEOMETRYPRELIT
													|rpGEOMETRYMODULATEMATERIALCOLOR);
													
		ASSERT(wavyGeometry != nil);
	
	}
	
	{
		wavyMaterial = RpMaterialCreate();
		
		ASSERT(wavyMaterial != nil);
		ASSERT(gpWaterTex   != nil);
		
		RpMaterialSetTexture(wavyMaterial, gpWaterTex);
	}
	
	{
		wavyTriangles = RpGeometryGetTriangles(wavyGeometry);
		
		ASSERT(wavyTriangles != nil);
		/*  
			[B]       [C]
			 ***********
			 *       * *
			 *     *   *
			 *   *     *
			 * *       *
			 ***********
			[A]       [D]
		*/
		
		for ( int32 i = 0; i < 8; i++ )
		{
			for ( int32 j = 0; j < 8; j++ )
			{	
				RpGeometryTriangleSetVertexIndices(wavyGeometry, 
						&wavyTriangles[2 * 8*i + 2*j + 0], /*A*/9*i+j+0, /*B*/9*i+j+1,   /*C*/9*i+j+9+1);
                                                                  
				RpGeometryTriangleSetVertexIndices(wavyGeometry,  
						&wavyTriangles[2 * 8*i + 2*j + 1], /*A*/9*i+j+0, /*C*/9*i+j+9+1, /*D*/9*i+j+9  );
	
				RpGeometryTriangleSetMaterial(wavyGeometry, &wavyTriangles[2 * 8*i + 2*j + 0], wavyMaterial);
				RpGeometryTriangleSetMaterial(wavyGeometry, &wavyTriangles[2 * 8*i + 2*j + 1], wavyMaterial);
			}
		}
	}
	

	{
		wavyMorphTarget = RpGeometryGetMorphTarget(wavyGeometry, 0);
		InitWavyVertices(wavyMorphTarget);
		
		RpMorphTargetCalcBoundingSphere(wavyMorphTarget, &boundingSphere);
		RpMorphTargetSetBoundingSphere(wavyMorphTarget, &boundingSphere);
		RpGeometryUnlock(wavyGeometry);
	}
	
	
	{
		wavyFrame = RwFrameCreate();
		ASSERT( wavyFrame != nil );
		
		ms_pWavyAtomic = RpAtomicCreate();		
		ASSERT( ms_pWavyAtomic != nil );
		
		RpAtomicSetGeometry(ms_pWavyAtomic, wavyGeometry, 0);
		RpAtomicSetFrame(ms_pWavyAtomic, wavyFrame);
		RpMaterialDestroy(wavyMaterial);
		RpGeometryDestroy(wavyGeometry);
	}
}

void
CWaterLevel::DestroyWavyAtomic()
{
	RwFrame *frame;
	
	frame = RpAtomicGetFrame(ms_pWavyAtomic);
	
	RpAtomicDestroy(ms_pWavyAtomic);
	
	RwFrameDestroy(frame);	
}

struct CWavyArrays
{
	RwTexCoords *wavyTexCoords;
	RwRGBA *wavyPreLights;
	RwV3d *wavyVertices;
};

static void
UpdateWaves(const CWavyArrays &arrays, RwRGBA const &color, float fAngle)
{
	for ( int32 i = 0; i < 9; i++ )
	{
		for ( int32 j = 0; j < 9; j++ )
		{
			arrays.wavyTexCoords[9*i+j].u = float(i) / 8 + TEXTURE_ADDV;
			arrays.wavyTexCoords[9*i+j].v = float(j) / 8 + TEXTURE_ADDU;
			RwRGBAAssign(&arrays.wavyPreLights[9*i+j], &color);

			arrays.wavyVertices[9*i+j].z = ( CWeather::Wind * 0.7f + 0.3f )
									* ( Sin(float(i + j) * DEGTORAD(45.0f) + fAngle) )
									+ ( CWeather::Wind * 0.2f * Sin(float(j - i) * PI + (2.0f * fAngle)) );
		}
	}
}

static float
FindWakeEffect(float fVertexX, float fVertexY, CBoat **apBoatList)
{
	float fDistMult = 0.0f;

	for ( int32 k = 0; k < 4; k++ )
	{
		if ( apBoatList[k] != nil )
			fDistMult += CBoat::IsVertexAffectedByWake(CVector(fVertexX, fVertexY, 0.0f), apBoatList[k]);
	}

	return fDistMult;
}

static bool
IsBoatWakeFree(RpGeometry *geometry, int32 used)
{
	return geometry
		&& used < MAX_BOAT_WAKES;
}

struct CWakeVertex
{
	int32 i;
	int32 j;
};

struct CWakeStrength
{
	float fWakeColor;
	float fDistMult;
};

static void
SetWakeColour(RwRGBA *geomPreLights, const CWakeVertex &vertex, RwRGBA const &color, const CWakeStrength &wake)
{
	if ( wake.fDistMult > 0.0f )
	{
		RwRGBA wakeColor;
		
		RwRGBAAssign(&wakeColor, &color);
	
		wakeColor.red   = Min(color.red   + int32(wake.fWakeColor * fRedMult   * wake.fDistMult), 255);
		wakeColor.green = Min(color.green + int32(wake.fWakeColor * fGreenMult * wake.fDistMult), 255);
		wakeColor.blue  = Min(color.blue  + int32(wake.fWakeColor * fBlueMult  * wake.fDistMult), 255);
		
		RwRGBAAssign(&geomPreLights[9*vertex.i+vertex.j], &wakeColor);
	
	}
	else
		RwRGBAAssign(&geomPreLights[9*vertex.i+vertex.j], &color);
}

static void
RenderAndDestroyAtomic(RpAtomic *atomic, RwV3d &pos, RwFrame *frame)
{
	RwFrameTranslate(RpAtomicGetFrame(atomic), &pos, rwCOMBINEREPLACE);

	RpAtomicRender(atomic);
	
	RpAtomicDestroy(atomic);
	RwFrameDestroy(frame);
}

static void
CalculateWaves(RpGeometry *geometry, RwRGBA const &color, float fAngle)
{
	RwRGBA      *wavyPreLights = RpGeometryGetPreLightColors(geometry);
	RwTexCoords *wavyTexCoords = RpGeometryGetVertexTexCoords(geometry, rwTEXTURECOORDINATEINDEX0);
	RwV3d       *wavyVertices  = RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geometry, 0));
	
	ASSERT( wavyPreLights != nil );
	ASSERT( wavyTexCoords != nil );
	ASSERT( wavyVertices  != nil );

	RpGeometryLock(geometry, rpGEOMETRYLOCKVERTICES
							| rpGEOMETRYLOCKPRELIGHT
							| rpGEOMETRYLOCKTEXCOORDS);
	
	UpdateWaves({ wavyTexCoords, wavyPreLights, wavyVertices }, color, fAngle);
	
	RpGeometryUnlock(geometry);
}

void
CWaterLevel::CalculateWavesOfFrame(RwRGBA const &color, float fAngle)
{
	if ( !WavesCalculatedThisFrame )
	{
		nGeomUsed = 0;
		
		WavesCalculatedThisFrame = true;
		
		CBoat::FillBoatList();
		
		ASSERT( ms_pWavyAtomic != nil );

		RpGeometry *geometry = RpAtomicGetGeometry(ms_pWavyAtomic);
		
		ASSERT( geometry != nil );

		CalculateWaves(geometry, color, fAngle);
	}
}

void
CWaterLevel::RenderOneWavySector(const CSectorPosition &position, RwRGBA const &color, bool bUnk)
{
	float fAngle = (CTimer::GetTimeInMilliseconds() & 4095) * (TWOPI / 4096.0f);	
	
	CalculateWavesOfFrame(color, fAngle);
	
	static CBoat *apBoatList[4] = { nil };
	
	if ( IsBoatWakeFree(apGeomArray[0], nGeomUsed)
		&& CBoat::IsSectorAffectedByWake(
			CVector2D(position.fX + (SMALL_SECTOR_SIZE / 2), position.fY + (SMALL_SECTOR_SIZE / 2)),
			SMALL_SECTOR_SIZE / 2,
			apBoatList) )
	{
		float fWakeColor = fAdd1 - Max(255.0f - float(color.blue + color.red + color.green) / 3, fAdd2);
		
		RpGeometry *wavyGeometry = RpAtomicGetGeometry(ms_pWavyAtomic);	
		RpGeometry *geom  = apGeomArray[nGeomUsed++];
		
		ASSERT( wavyGeometry != nil );
		ASSERT( geom != nil );
		
		RpAtomic *atomic = RpAtomicCreate();
		ASSERT( atomic != nil );
		
		RpAtomicSetGeometry(atomic, geom, 0);
		
		RwFrame *frame = RwFrameCreate();
		ASSERT( frame != nil );
		
		RwMatrixCopy(RwFrameGetMatrix(frame), RwFrameGetMatrix(RpAtomicGetFrame(ms_pWavyAtomic)));
		RpAtomicSetFrame(atomic, frame);
		
		RwTexCoords *geomTexCoords  = RpGeometryGetVertexTexCoords(geom, rwTEXTURECOORDINATEINDEX0);
		RwTexCoords *wavyTexCoord   = RpGeometryGetVertexTexCoords(wavyGeometry, rwTEXTURECOORDINATEINDEX0);
		RwRGBA *geomPreLights       = RpGeometryGetPreLightColors(geom);
		RwV3d  *geomVertices        = RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geom, 0));
		RwV3d  *wavyVertices        = RpMorphTargetGetVertices(RpGeometryGetMorphTarget(wavyGeometry, 0));
		
		ASSERT( geomTexCoords != nil );
		ASSERT( wavyTexCoord  != nil );
		ASSERT( geomPreLights != nil );
		ASSERT( geomVertices  != nil );
		ASSERT( wavyVertices  != nil );

		RpGeometryLock(geom, rpGEOMETRYLOCKVERTICES | rpGEOMETRYLOCKPRELIGHT | rpGEOMETRYLOCKTEXCOORDS);
		
		for ( int32 i = 0; i < 9; i++ )
		{
			for ( int32 j = 0; j < 9; j++ )
			{
				geomTexCoords[9*i+j] = wavyTexCoord[9*i+j];

				float fVertexX = (float)i * 4.0f + position.fX;
				float fVertexY = (float)j * 4.0f + position.fY;

				float fDistMult = FindWakeEffect(fVertexX, fVertexY, apBoatList);
				
				SetWakeColour(geomPreLights, { i, j }, color, { fWakeColor, fDistMult });
				
				
				geomVertices[9*i+j].z = wavyVertices[9*i+j].z;
			}
		}
		
		RpGeometryUnlock(geom);
		
		
		RwV3d pos = {0.0f, 0.0f, 0.0f};

		pos.x = position.fX;
		pos.z = position.fZ;
		pos.y = position.fY;

		RenderAndDestroyAtomic(atomic, pos, frame);
	}
	else
	{
		RwV3d pos = { 0.0f, 0.0f, 0.0f };

		pos.x = position.fX;
		pos.y = position.fY;
		pos.z = position.fZ;
		
		ASSERT( ms_pWavyAtomic != nil );
		
		RwFrameTranslate(RpAtomicGetFrame(ms_pWavyAtomic), &pos, rwCOMBINEREPLACE);
		
		RpAtomicRender(ms_pWavyAtomic);
	}
}

static void
InitBoatWakeVertices(RwV3d *geomVertices)
{
	for ( int32 i = 0; i < 9; i++ )
	{
		for ( int32 j = 0; j < 9; j++ )
		{
			geomVertices[9*i+j].x = (float)i * 4.0f;
			geomVertices[9*i+j].y = (float)j * 4.0f;
			geomVertices[9*i+j].z = 0.0f;
		}
	}
}

static void
SetWakeTriangles(RpGeometry *&geometry, RpTriangle *geomTriangles, RpMaterial *wavyMaterial)
{
	for ( int32 i = 0; i < 8; i++ )
	{
		for ( int32 j = 0; j < 8; j++ )
		{
			
			/*  
				[B]       [C]
				 ***********
				 *       * *
				 *     *   *
				 *   *     *
				 * *       *
				 ***********
				[A]       [D]
			*/
			
			
			RpGeometryTriangleSetVertexIndices(geometry,
				&geomTriangles[2 * 8*i + 2*j + 0], /*A*/i*9+j+0, /*B*/i*9+j+1,   /*C*/i*9+j+9+1);
			
			RpGeometryTriangleSetVertexIndices(geometry,
				&geomTriangles[2 * 8*i + 2*j + 1], /*A*/i*9+j+0, /*C*/i*9+j+9+1, /*D*/i*9+j+9  );

			RpGeometryTriangleSetMaterial(geometry, &geomTriangles[2 * 8*i + 2*j + 0], wavyMaterial);
			
			RpGeometryTriangleSetMaterial(geometry, &geomTriangles[2 * 8*i + 2*j + 1], wavyMaterial);
		}
	}
}

void
CWaterLevel::AllocateBoatWakeArray()
{
	CStreaming::MakeSpaceFor(14 * CDSTREAM_SECTOR_SIZE); 

	PUSH_MEMID(MEMID_STREAM);

	ASSERT(ms_pWavyAtomic != nil );
	
	RpGeometry    *wavyGeometry    = RpAtomicGetGeometry(ms_pWavyAtomic);
	ASSERT(wavyGeometry    != nil );
	RpMorphTarget *wavyMorphTarget = RpGeometryGetMorphTarget(wavyGeometry, 0);
	RpMaterial    *wavyMaterial    = RpGeometryGetMaterial(wavyGeometry, 0);

	ASSERT(wavyMorphTarget != nil );
	ASSERT(wavyMaterial    != nil );

	for ( int32 geom = 0; geom < MAX_BOAT_WAKES; geom++ )
	{
		if ( !(apGeomArray[geom] == nil) )
			continue;

		apGeomArray[geom] = RpGeometryCreate(9*9, 8*8*2, rpGEOMETRYTRISTRIP
														| rpGEOMETRYPRELIT
														| rpGEOMETRYMODULATEMATERIALCOLOR
														| rpGEOMETRYTEXTURED);
		ASSERT(apGeomArray[geom] != nil);

		RpTriangle *geomTriangles = RpGeometryGetTriangles(apGeomArray[geom]);
		
		ASSERT( geomTriangles != nil );

		SetWakeTriangles(apGeomArray[geom], geomTriangles, wavyMaterial);

		RpMorphTarget *geomMorphTarget = RpGeometryGetMorphTarget(apGeomArray[geom], 0);
		RwV3d         *geomVertices    = RpMorphTargetGetVertices(geomMorphTarget);
		
		ASSERT( geomMorphTarget != nil );
		ASSERT( geomVertices != nil );

		InitBoatWakeVertices(geomVertices);

		RpMorphTargetSetBoundingSphere(geomMorphTarget, RpMorphTargetGetBoundingSphere(wavyMorphTarget));			
		RpGeometryUnlock(apGeomArray[geom]);
	}

	POP_MEMID();
}

void
CWaterLevel::FreeBoatWakeArray()
{
	for ( int32 i = 0; i < MAX_BOAT_WAKES; i++ )
	{
		if ( apGeomArray[i] != nil )
		{
			RpGeometryDestroy(apGeomArray[i]);
			apGeomArray[i] = nil;
		}
	}
	
	nGeomUsed = 0;  
}
