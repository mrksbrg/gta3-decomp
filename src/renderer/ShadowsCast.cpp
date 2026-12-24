#include "common.h"

#include "main.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "World.h"
#include "RenderBuffer.h"
#include "Shadows.h"

extern RwImVertexIndex ShadowIndexList[24];

static bool
IsShadowOverBound(float fStartX, float fStartY, float fEndX, float fEndY, const CRect &Bound)
{
	return fStartX < Bound.right
	       && fEndX > Bound.left
	       && fStartY < Bound.bottom
	       && fEndY > Bound.top;
}

void
CShadows::CastShadowSectorList(CPtrList &PtrList, float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
								float fZDistance, float fScale, CPolyBunch **ppPolyBunch)
{
	ASSERT(pPosn != NULL);

	CPtrNode *pNode = PtrList.first;

	CRect Bound;

	while ( pNode != NULL )
	{
		CEntity *pEntity = (CEntity *)pNode->item;
		uint16 nScanCode = pEntity->m_scanCode;
		pNode = pNode->next;

		ASSERT( pEntity != NULL );

		if ( nScanCode != CWorld::GetCurrentScanCode() )
		{
			if ( pEntity->bUsesCollision && pEntity->IsBuilding() )
			{
				pEntity->m_scanCode = CWorld::GetCurrentScanCode();

				Bound = pEntity->GetBoundRect();

				if ( IsShadowOverBound(fStartX, fStartY, fEndX, fEndY, Bound) )
				{
					if ( pPosn->z - fZDistance < pEntity->GetPosition().z + pEntity->GetColModel()->boundingBox.max.z
						&& pEntity->GetPosition().z + pEntity->GetColModel()->boundingBox.min.z < pPosn->z )
					{
						CastShadowEntity(pEntity,
							fStartX, fStartY,
							fEndX, fEndY,
							pPosn,
							fFrontX, fFrontY,
							fSideX, fSideY,
							nIntensity, nRed, nGreen, nBlue,
							fZDistance, fScale, ppPolyBunch);
					}
				}
			}
		}
	}
}

static bool
IsTriangleInShadowBox(const CVector &PointA, const CVector &PointB, const CVector &PointC, float MinX, float MaxX, float MinY, float MaxY, float MinZ, float MaxZ)
{
	return (PointA.x > MinX || PointB.x > MinX || PointC.x > MinX)
	       && (PointA.x < MaxX || PointB.x < MaxX || PointC.x < MaxX)
	       && (PointA.y > MinY || PointB.y > MinY || PointC.y > MinY)
	       && (PointA.y < MaxY || PointB.y < MaxY || PointC.y < MaxY)
	       && (PointA.z < MaxZ || PointB.z < MaxZ || PointC.z < MaxZ)
	       && (PointA.z > MinZ || PointB.z > MinZ || PointC.z > MinZ);
}

static bool
DoesClosingEdgeCross(float cp1, int16 vertType)
{
	return cp1 > 0.0f && vertType == 2 || cp1 <= 0.0f && vertType == 1;
}

static void
StoreShadowPolyBunch(CPolyBunch **ppPolyBunch, int32 numVerts3, CVector *List, CVector *Texture)
{
	if ( CShadows::pEmptyBunchList != NULL )
	{
		CPolyBunch *pBunch = CShadows::pEmptyBunchList;
		ASSERT(pBunch != NULL);
		CShadows::pEmptyBunchList = CShadows::pEmptyBunchList->m_pNext;
		pBunch->m_pNext = *ppPolyBunch;
		*ppPolyBunch = pBunch;

		pBunch->m_nNumVerts = numVerts3;

		for ( int32 j = 0; j < numVerts3; j++ )
		{
			int32 in = j + 10;

			pBunch->m_aVerts[j] = List[in];

			pBunch->m_aU[j] = (int32)(Texture[in].x * 200.0f);
			pBunch->m_aV[j] = (int32)(Texture[in].y * 200.0f);
		}
	}
}

static void
CopyShadowVertex(CVector *List, CVector *Texture, int32 out, int32 in)
{
	Texture[out].x = Texture[in].x;
	Texture[out].y = Texture[in].y;
	List[out].x    = List[in].x;
	List[out].y    = List[in].y;
}

static void
PlaceShadowPolyOnTriangle(CEntity *pEntity, CColTrianglePlane *pColTriPlanes, int32 i, const CVector &PointA, int32 numVerts3, CVector *List)
{
	CVector norm;

	pColTriPlanes[i].GetNormal(norm);

	float dot = DotProduct(norm, PointA);

	for ( int32 j = 0; j < numVerts3; j++ )
	{
		int32 idx = j + 10;

		List[idx].z = -(DotProduct2D(norm, List[idx]) - dot) / norm.z;
	}

	for ( int32 j = 0; j < numVerts3; j++ )
	{
		int32 idx = j + 10;

		CVector p = List[idx];
		
		List[idx].x = p.y * pEntity->GetForward().x + p.x * pEntity->GetRight().x + pEntity->GetPosition().x;
		List[idx].y = p.y * pEntity->GetForward().y + p.x * pEntity->GetRight().y + pEntity->GetPosition().y;
		List[idx].z = p.z + pEntity->GetPosition().z;
	}
}

static void
MixShadowVertices(CVector *List, CVector *Texture, int32 out, int32 in, float Compl, float Scale)
{
	Texture[out].x = Compl*Texture[in-1].x + Scale*Texture[in].x;
	Texture[out].y = Compl*Texture[in-1].y + Scale*Texture[in].y;
	List[out].x    = Compl*List[in-1].x    + Scale*List[in].x;
	List[out].y    = Compl*List[in-1].y    + Scale*List[in].y;
}

static void
AddShadowPolyToBuffer(int32 numVerts3, CVector *List, CVector *Texture, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fScale)
{
	RwImVertexIndex *pIndexes;
	RwIm3DVertex *pVerts;

	RenderBuffer::StartStoring(3 * (numVerts3 - 2), numVerts3, &pIndexes, &pVerts);

	ASSERT(pIndexes != NULL);
	ASSERT(pVerts != NULL);


	for ( int32 j = 0; j < numVerts3; j++ )
	{
		int32 in = j + 10;

		RwIm3DVertexSetRGBA(&pVerts[j], nRed, nGreen, nBlue, nIntensity);
		RwIm3DVertexSetU   (&pVerts[j], Texture[in].x*fScale);
		RwIm3DVertexSetV   (&pVerts[j], Texture[in].y*fScale);
		RwIm3DVertexSetPos (&pVerts[j], List[in].x, List[in].y, List[in].z + 0.03f);
	}

	for ( int32 j = 0; j < 3*(numVerts3 - 2); j++ )
		pIndexes[j] = ShadowIndexList[j];

	RenderBuffer::StopStoring();
}

static void
SetShadowCorners(CVector *List, const CVector *Points)
{
	List[0].x = Points[0].x;
	List[0].y = Points[0].y;

	List[1].x = Points[1].x;
	List[1].y = Points[1].y;

	List[2].x = Points[2].x;
	List[2].y = Points[2].y;

	List[3].x = Points[3].x;
	List[3].y = Points[3].y;
}

static void
SetTextureCorners(CVector *Texture)
{
	Texture[0].x = 0.0f;
	Texture[0].y = 0.0f;

	Texture[1].x = 1.0f;
	Texture[1].y = 0.0f;

	Texture[2].x = 1.0f;
	Texture[2].y = 1.0f;

	Texture[3].x = 0.0f;
	Texture[3].y = 1.0f;
}

static int32
ClipShadowAtEdgeCA(CVector *List, CVector *Texture, const CVector &PointC, const CVector &PointA, int32 numVerts2)
{
	const CVector2D start = PointC;
	const CVector2D dist  = PointA - PointC;

	int32 numVerts3 = 0;
	int16 vertType3 = 0;
	for ( int32 j = 0; j < numVerts2; j++ )
	{
		int32 in = j;
		float cp = CrossProduct2D(CVector2D(List[in]) - start, dist);

		if ( cp > 0.0f )
		{
			switch ( vertType3 )
			{
				case 0:
				{
					int32 out = numVerts3++ + 10;

					CopyShadowVertex(List, Texture, out, in);
					
					break;
				}

				case 1:
				{
					int32 out = numVerts3++ + 10;

					CopyShadowVertex(List, Texture, out, in);
					
					break;
				}

				case 2:
				{
					float prevcp = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

					float Scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp));
					float Compl = 1.0f - Scale;

					int32 out1 = numVerts3++ + 10;
					int32 out2 = numVerts3++ + 10;

					MixShadowVertices(List, Texture, out1, in, Compl, Scale);

					CopyShadowVertex(List, Texture, out2, in);
					
					break;
				}
			}

			vertType3 = 1;
		}
		else
		{
			switch ( vertType3 )
			{
				case 1:
				{
					float prevcp = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

					float Scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp));
					float Compl = 1.0f - Scale;

					int32 out = numVerts3++ + 10;

					MixShadowVertices(List, Texture, out, in, Compl, Scale);
					
					break;
				}
			}

			vertType3 = 2;
		}
	}

	float cp1 = CrossProduct2D(CVector2D(List[0]) - start, dist);
	if ( DoesClosingEdgeCross(cp1, vertType3) )
	{
		int32 in = numVerts2;

		float cp2 = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

		float Scale = Abs(cp2) / (Abs(cp2) + Abs(cp1));
		float Compl = 1.0f - Scale;

		int32 out = numVerts3++ + 10;

		Texture[out].x = Compl*Texture[in-1].x + Scale*Texture[0].x;
		Texture[out].y = Compl*Texture[in-1].y + Scale*Texture[0].y;
		List[out].x    = Compl*List[in-1].x    + Scale*List[0].x;
		List[out].y    = Compl*List[in-1].y    + Scale*List[0].y;
	}
	return numVerts3;
}

static int32
ClipShadowAtEdgeBC(CVector *List, CVector *Texture, const CVector &PointB, const CVector &PointC, int32 numVerts1)
{
	const CVector2D start = PointB;
	const CVector2D dist  = PointC - PointB;

	int32 numVerts2 = 0;
	int16 vertType2 = 0;
	for ( int32 j = 0; j < numVerts1; j++ )
	{
		int32 in = j + 10;
		float cp = CrossProduct2D(CVector2D(List[in]) - start, dist);

		if ( cp > 0.0f )
		{
			switch ( vertType2 )
			{
				case 0:
				{
					int32 out = numVerts2++;

					CopyShadowVertex(List, Texture, out, in);
					
					break;
				}

				case 1:
				{
					int32 out = numVerts2++;

					CopyShadowVertex(List, Texture, out, in);
					
					break;
				}

				case 2:
				{
					float prevcp = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

					float Scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp));
					float Compl = 1.0f - Scale;

					int32 out1 = numVerts2++;
					int32 out2 = numVerts2++;

					MixShadowVertices(List, Texture, out1, in, Compl, Scale);

					CopyShadowVertex(List, Texture, out2, in);
					
					break;
				}
			}

			vertType2 = 1;
		}
		else
		{
			switch ( vertType2 )
			{
				case 1:
				{
					float prevcp = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

					float Scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp));
					float Compl = 1.0f - Scale;

					int32 out = numVerts2++;

					MixShadowVertices(List, Texture, out, in, Compl, Scale);
					
					break;
				}
			}

			vertType2 = 2;
		}
	}

	float cp1 = CrossProduct2D(CVector2D(List[10]) - start, dist);
	if ( DoesClosingEdgeCross(cp1, vertType2) )
	{
		int32 in = numVerts1 + 10;

		float cp2 = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

		float Scale = Abs(cp2) / (Abs(cp2) + Abs(cp1));
		float Compl = 1.0f - Scale;

		int32 out = numVerts2++;

		Texture[out].x = Compl*Texture[in-1].x + Scale*Texture[10].x;
		Texture[out].y = Compl*Texture[in-1].y + Scale*Texture[10].y;
		List[out].x    = Compl*List[in-1].x    + Scale*List[10].x;
		List[out].y    = Compl*List[in-1].y    + Scale*List[10].y;
	}
	return numVerts2;
}

void
CShadows::CastShadowEntity(CEntity *pEntity,  float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn,
							float fFrontX, float fFrontY, float fSideX, float fSideY,
							int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
							float fZDistance, float fScale, CPolyBunch **ppPolyBunch)
{	
	ASSERT(pEntity != NULL);
	ASSERT(pPosn != NULL);

	static CVector List   [20];
	static CVector Texture[20];
	static CVector Points [4];

	CColModel *pCol = pEntity->GetColModel();
	ASSERT(pCol != NULL);

#ifndef MASTER
	if ( gbPrintShite )
		printf("MI:%d Triangles:%d Coors:%f %f BBoxXY:%f %f\n",
			pEntity->GetModelIndex(),
			pCol->numTriangles,
			pEntity->GetPosition().x,
			pEntity->GetPosition().y,
			pCol->boundingBox.GetSize().x,
			pCol->boundingBox.GetSize().y);
#endif
	
	CCollision::CalculateTrianglePlanes(pCol);

	float fFrontRight    = DotProduct2D(CVector2D(fFrontX, fFrontY),     pEntity->GetRight());
	float fFrontForward  = DotProduct2D(CVector2D(fFrontX, fFrontY),     pEntity->GetForward());
	float fSideRight     = DotProduct2D(CVector2D(fSideX, fSideY),       pEntity->GetRight());
	float fSideForward   = DotProduct2D(CVector2D(fSideX, fSideY),       pEntity->GetForward());
	float fLengthRight   = DotProduct2D(*pPosn - pEntity->GetPosition(), pEntity->GetRight());
	float fLengthForward = DotProduct2D(*pPosn - pEntity->GetPosition(), pEntity->GetForward());

	Points[0].x = (fLengthRight   + fFrontRight  )  - fSideRight;
	Points[0].y = (fLengthForward + fFrontForward)  - fSideForward;

	Points[1].x = fSideRight      + (fLengthRight   + fFrontRight);
	Points[1].y = fSideForward    + (fLengthForward + fFrontForward);
                                  
	Points[2].x = fSideRight      + (fLengthRight   - fFrontRight);
	Points[2].y = fSideForward    + (fLengthForward - fFrontForward);

	Points[3].x = (fLengthRight   - fFrontRight)    - fSideRight;
	Points[3].y = (fLengthForward - fFrontForward)  - fSideForward;

	float MinX = Min(Min(Points[0].x, Points[1].x), Min(Points[2].x, Points[3].x));
	float MaxX = Max(Max(Points[0].x, Points[1].x), Max(Points[2].x, Points[3].x));

	float MinY = Min(Min(Points[0].y, Points[1].y), Min(Points[2].y, Points[3].y));
	float MaxY = Max(Max(Points[0].y, Points[1].y), Max(Points[2].y, Points[3].y));

	float MaxZ = pPosn->z - pEntity->GetPosition().z;
	float MinZ = MaxZ - fZDistance;

	for ( int32 i = 0; i < pCol->numTriangles; i++ )
	{
		CColTrianglePlane *pColTriPlanes = pCol->trianglePlanes;
		ASSERT(pColTriPlanes != NULL);

		CVector normal;
		pColTriPlanes[i].GetNormal(normal);
		if ( !(Abs(normal.z) > 0.1f) )
			continue;

		CColTriangle *pColTri = pCol->triangles;
		ASSERT(pColTri != NULL);

		CVector PointA, PointB, PointC;

		pCol->GetTrianglePoint(PointA, pColTri[i].a);
		pCol->GetTrianglePoint(PointB, pColTri[i].b);
		pCol->GetTrianglePoint(PointC, pColTri[i].c);

		if ( IsTriangleInShadowBox(PointA, PointB, PointC, MinX, MaxX, MinY, MaxY, MinZ, MaxZ) )

		{
			SetShadowCorners(List, Points);

			SetTextureCorners(Texture);


			CVector2D start;
			CVector2D dist;

			int32 numVerts1 = 0;
			int16 vertType1 = 0;
			{						
				for ( int32 j = 0; j < 4; j++ )
				{
					start = PointA;
					dist  = PointB - PointA;
					
					int32 in = j;
					
					float cp = CrossProduct2D(CVector2D(List[in]) - start, dist);

					if ( cp > 0.0f )
					{
						switch ( vertType1 )
						{
							case 0:
							{
								int32 out = numVerts1++ + 10;

								CopyShadowVertex(List, Texture, out, in);

								break;
							}

							case 1:
							{
								int32 out = numVerts1++ + 10;

								CopyShadowVertex(List, Texture, out, in);

								break;
							}

							case 2:
							{
								float prevcp = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

								float Scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp));
								float Compl = 1.0f - Scale;

								int32 out1 = numVerts1++ + 10;
								int32 out2 = numVerts1++ + 10;

								MixShadowVertices(List, Texture, out1, in, Compl, Scale);

								CopyShadowVertex(List, Texture, out2, in);

								break;
							}
						}

						vertType1 = 1;
					}
					else
					{
						switch ( vertType1 )
						{
							case 1:
							{
								float prevcp = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

								float Scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp));
								float Compl = 1.0f - Scale;

								int32 out = numVerts1++ + 10;

								MixShadowVertices(List, Texture, out, in, Compl, Scale);
								
								break;
							}
						}

						vertType1 = 2;
					}
				}

				float cp1 = CrossProduct2D(CVector2D(List[0]) - start, dist);
				if ( DoesClosingEdgeCross(cp1, vertType1) )
				{
					float cp2 = CrossProduct2D(CVector2D(List[3]) - start, dist);

					float Scale = Abs(cp2) / (Abs(cp2) + Abs(cp1));
					float Compl = 1.0f - Scale;

					int32 out = numVerts1++ + 10;

					Texture[out].x = Compl*Texture[3].x + Scale*Texture[0].x;
					Texture[out].y = Compl*Texture[3].y + Scale*Texture[0].y;
					List[out].x    = Compl*List[3].x    + Scale*List[0].x;
					List[out].y    = Compl*List[3].y    + Scale*List[0].y;
				}
			}

			int32 numVerts2 = ClipShadowAtEdgeBC(List, Texture, PointB, PointC, numVerts1);

			int32 numVerts3 = ClipShadowAtEdgeCA(List, Texture, PointC, PointA, numVerts2);
				
			if ( numVerts3 >= 3 )
			{
				PlaceShadowPolyOnTriangle(pEntity, pColTriPlanes, i, PointA, numVerts3, List);

				
				if ( ppPolyBunch != NULL )
				{
					StoreShadowPolyBunch(ppPolyBunch, numVerts3, List, Texture);
				}
				else
				{
					AddShadowPolyToBuffer(numVerts3, List, Texture, nIntensity, nRed, nGreen, nBlue, fScale);
				}
			}
		}
	}
}
