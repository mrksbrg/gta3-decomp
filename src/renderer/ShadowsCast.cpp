#include "common.h"

#include "main.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "World.h"
#include "RenderBuffer.h"
#include "Shadows.h"

extern RwImVertexIndex ShadowIndexList[24];

struct ShadowReach
{
	float fStartX;
	float fStartY;
	float fEndX;
	float fEndY;
};

static bool
IsShadowOverBound(const ShadowReach &reach, const CRect &Bound)
{
	return reach.fStartX < Bound.right
	       && reach.fEndX > Bound.left
	       && reach.fStartY < Bound.bottom
	       && reach.fEndY > Bound.top;
}

static bool
IsBuildingWithCollision(CEntity *pEntity)
{
	return pEntity->bUsesCollision && pEntity->IsBuilding();
}

static bool
IsShadowAtHeightOf(CEntity *pEntity, CVector *pPosn, float fZDistance)
{
	return pPosn->z - fZDistance < pEntity->GetPosition().z + pEntity->GetColModel()->boundingBox.max.z
	       && pEntity->GetPosition().z + pEntity->GetColModel()->boundingBox.min.z < pPosn->z;
}

static void
CastShadowIfAtHeightOf(CEntity *pEntity, const CShadowToCast &shadow)
{
	if ( IsShadowAtHeightOf(pEntity, shadow.pPosn, shadow.fZDistance) )
	{
		CShadows::CastShadowEntity(pEntity, { shadow.fStartX, shadow.fStartY, shadow.fEndX, shadow.fEndY, shadow.pPosn, shadow.fFrontX, shadow.fFrontY, shadow.fSideX, shadow.fSideY, shadow.nIntensity, shadow.nRed, shadow.nGreen, shadow.nBlue, shadow.fZDistance, shadow.fScale, shadow.ppPolyBunch });
	}
}

void
CShadows::CastShadowSectorList(CPtrList &PtrList, const CShadowToCast &shadow)
{
	ASSERT(shadow.pPosn != NULL);

	CPtrNode *pNode = PtrList.first;

	CRect Bound;

	while ( pNode != NULL )
	{
		CEntity *pEntity = (CEntity *)pNode->item;
		uint16 nScanCode = pEntity->m_scanCode;
		pNode = pNode->next;

		ASSERT( pEntity != NULL );

		if ( nScanCode == CWorld::GetCurrentScanCode() )
			continue;

		if ( !IsBuildingWithCollision(pEntity) )
			continue;

		pEntity->m_scanCode = CWorld::GetCurrentScanCode();

		Bound = pEntity->GetBoundRect();

		if ( !IsShadowOverBound({ shadow.fStartX, shadow.fStartY, shadow.fEndX, shadow.fEndY }, Bound) )
			continue;

		CastShadowIfAtHeightOf(pEntity, shadow);
	}
}

static bool
IsAnyAbove(float a, float b, float c, float min)
{
	return a > min || b > min || c > min;
}

static bool
IsAnyBelow(float a, float b, float c, float max)
{
	return a < max || b < max || c < max;
}

struct ShadowBox
{
	float MinX;
	float MaxX;
	float MinY;
	float MaxY;
	float MinZ;
	float MaxZ;
};

static bool
IsTriangleInShadowBox(const CVector &PointA, const CVector &PointB, const CVector &PointC, const ShadowBox &box)
{
	return IsAnyAbove(PointA.x, PointB.x, PointC.x, box.MinX)
	       && IsAnyBelow(PointA.x, PointB.x, PointC.x, box.MaxX)
	       && IsAnyAbove(PointA.y, PointB.y, PointC.y, box.MinY)
	       && IsAnyBelow(PointA.y, PointB.y, PointC.y, box.MaxY)
	       && IsAnyBelow(PointA.z, PointB.z, PointC.z, box.MaxZ)
	       && IsAnyAbove(PointA.z, PointB.z, PointC.z, box.MinZ);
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

struct ShadowTriangle
{
	CColTrianglePlane *pColTriPlanes;
	int32 i;
};

struct ShadowPolyPoints
{
	int32 numVerts3;
	CVector *List;
};

static void
PlaceShadowPolyOnTriangle(CEntity *pEntity, const ShadowTriangle &triangle, const CVector &PointA, const ShadowPolyPoints &points)
{
	CVector norm;

	triangle.pColTriPlanes[triangle.i].GetNormal(norm);

	float dot = DotProduct(norm, PointA);

	for ( int32 j = 0; j < points.numVerts3; j++ )
	{
		int32 idx = j + 10;

		points.List[idx].z = -(DotProduct2D(norm, points.List[idx]) - dot) / norm.z;
	}

	for ( int32 j = 0; j < points.numVerts3; j++ )
	{
		int32 idx = j + 10;

		CVector p = points.List[idx];
		
		points.List[idx].x = p.y * pEntity->GetForward().x + p.x * pEntity->GetRight().x + pEntity->GetPosition().x;
		points.List[idx].y = p.y * pEntity->GetForward().y + p.x * pEntity->GetRight().y + pEntity->GetPosition().y;
		points.List[idx].z = p.z + pEntity->GetPosition().z;
	}
}

struct ShadowMix
{
	int32 out;
	int32 in;
	float Compl;
	float Scale;
};

static void
MixShadowVertices(CVector *List, CVector *Texture, const ShadowMix &mix)
{
	Texture[mix.out].x = mix.Compl*Texture[mix.in-1].x + mix.Scale*Texture[mix.in].x;
	Texture[mix.out].y = mix.Compl*Texture[mix.in-1].y + mix.Scale*Texture[mix.in].y;
	List[mix.out].x    = mix.Compl*List[mix.in-1].x    + mix.Scale*List[mix.in].x;
	List[mix.out].y    = mix.Compl*List[mix.in-1].y    + mix.Scale*List[mix.in].y;
}

struct ShadowLook
{
	int16 nIntensity;
	uint8 nRed;
	uint8 nGreen;
	uint8 nBlue;
	float fScale;
};

static void
AddShadowPolyToBuffer(int32 numVerts3, CVector *List, CVector *Texture, const ShadowLook &look)
{
	RwImVertexIndex *pIndexes;
	RwIm3DVertex *pVerts;

	RenderBuffer::StartStoring(3 * (numVerts3 - 2), numVerts3, &pIndexes, &pVerts);

	ASSERT(pIndexes != NULL);
	ASSERT(pVerts != NULL);


	for ( int32 j = 0; j < numVerts3; j++ )
	{
		int32 in = j + 10;

		RwIm3DVertexSetRGBA(&pVerts[j], look.nRed, look.nGreen, look.nBlue, look.nIntensity);
		RwIm3DVertexSetU   (&pVerts[j], Texture[in].x*look.fScale);
		RwIm3DVertexSetV   (&pVerts[j], Texture[in].y*look.fScale);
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

struct ShadowEdge
{
	CVector from;
	CVector to;
	int32 firstIn;
	int32 firstOut;
};

// A corner of the shadow on its way past an edge
struct ShadowCorner
{
	int32 in;
	float cp;
	int16 vertType3;
	CVector2D start;
	CVector2D dist;
	int32 firstOut;
};

static void
AddInnerCorner(CVector *List, CVector *Texture, const ShadowCorner &corner, int32 &numVerts)
{
	switch ( corner.vertType3 )
	{
		case 0:
		case 1:
		{
			int32 out = numVerts++ + corner.firstOut;

			CopyShadowVertex(List, Texture, out, corner.in);
			
			break;
		}

		case 2:
		{
			float prevcp = CrossProduct2D(CVector2D(List[corner.in-1]) - corner.start, corner.dist);

			float Scale = Abs(prevcp) / (Abs(prevcp) + Abs(corner.cp));
			float Compl = 1.0f - Scale;

			int32 out1 = numVerts++ + corner.firstOut;
			int32 out2 = numVerts++ + corner.firstOut;

			MixShadowVertices(List, Texture, { out1, corner.in, Compl, Scale });

			CopyShadowVertex(List, Texture, out2, corner.in);
			
			break;
		}
	}
}

static void
AddCornerOnWayOut(CVector *List, CVector *Texture, const ShadowCorner &corner, int32 &numVerts)
{
	switch ( corner.vertType3 )
	{
		case 1:
		{
			float prevcp = CrossProduct2D(CVector2D(List[corner.in-1]) - corner.start, corner.dist);

			float Scale = Abs(prevcp) / (Abs(prevcp) + Abs(corner.cp));
			float Compl = 1.0f - Scale;

			int32 out = numVerts++ + corner.firstOut;

			MixShadowVertices(List, Texture, { out, corner.in, Compl, Scale });
			
			break;
		}
	}
}

// Keeps the part of the shadow on the inner side of an edge of the triangle
static int32
ClipShadowAtEdge(CVector *List, CVector *Texture, const ShadowEdge &edge, int32 numVertsIn)
{
	const CVector2D start = edge.from;
	const CVector2D dist  = edge.to - edge.from;

	int32 numVerts = 0;
	int16 vertType3 = 0;
	for ( int32 j = 0; j < numVertsIn; j++ )
	{
		int32 in = j + edge.firstIn;
		float cp = CrossProduct2D(CVector2D(List[in]) - start, dist);

		if ( cp > 0.0f )
		{
			AddInnerCorner(List, Texture, { in, cp, vertType3, start, dist, edge.firstOut }, numVerts);

			vertType3 = 1;
		}
		else
		{
			AddCornerOnWayOut(List, Texture, { in, cp, vertType3, start, dist, edge.firstOut }, numVerts);

			vertType3 = 2;
		}
	}

	float cp1 = CrossProduct2D(CVector2D(List[edge.firstIn]) - start, dist);
	if ( DoesClosingEdgeCross(cp1, vertType3) )
	{
		int32 in = numVertsIn + edge.firstIn;

		float cp2 = CrossProduct2D(CVector2D(List[in-1]) - start, dist);

		float Scale = Abs(cp2) / (Abs(cp2) + Abs(cp1));
		float Compl = 1.0f - Scale;

		int32 out = numVerts++ + edge.firstOut;

		Texture[out].x = Compl*Texture[in-1].x + Scale*Texture[edge.firstIn].x;
		Texture[out].y = Compl*Texture[in-1].y + Scale*Texture[edge.firstIn].y;
		List[out].x    = Compl*List[in-1].x    + Scale*List[edge.firstIn].x;
		List[out].y    = Compl*List[in-1].y    + Scale*List[edge.firstIn].y;
	}
	return numVerts;
}

struct ShadowPlace
{
	CVector *pPosn;
	float fFrontX;
	float fFrontY;
	float fSideX;
	float fSideY;
};

static void
SetShadowPoints(CVector *Points, CEntity *pEntity, const ShadowPlace &place)
{
	float fFrontRight    = DotProduct2D(CVector2D(place.fFrontX, place.fFrontY),     pEntity->GetRight());
	float fFrontForward  = DotProduct2D(CVector2D(place.fFrontX, place.fFrontY),     pEntity->GetForward());
	float fSideRight     = DotProduct2D(CVector2D(place.fSideX, place.fSideY),       pEntity->GetRight());
	float fSideForward   = DotProduct2D(CVector2D(place.fSideX, place.fSideY),       pEntity->GetForward());
	float fLengthRight   = DotProduct2D(*place.pPosn - pEntity->GetPosition(), pEntity->GetRight());
	float fLengthForward = DotProduct2D(*place.pPosn - pEntity->GetPosition(), pEntity->GetForward());

	Points[0].x = (fLengthRight   + fFrontRight  )  - fSideRight;
	Points[0].y = (fLengthForward + fFrontForward)  - fSideForward;

	Points[1].x = fSideRight      + (fLengthRight   + fFrontRight);
	Points[1].y = fSideForward    + (fLengthForward + fFrontForward);
                                  
	Points[2].x = fSideRight      + (fLengthRight   - fFrontRight);
	Points[2].y = fSideForward    + (fLengthForward - fFrontForward);

	Points[3].x = (fLengthRight   - fFrontRight)    - fSideRight;
	Points[3].y = (fLengthForward - fFrontForward)  - fSideForward;
}

#ifndef MASTER
static void
PrintShadowEntity(CEntity *pEntity, CColModel *pCol)
{
	if ( gbPrintShite )
		printf("MI:%d Triangles:%d Coors:%f %f BBoxXY:%f %f\n",
			pEntity->GetModelIndex(),
			pCol->numTriangles,
			pEntity->GetPosition().x,
			pEntity->GetPosition().y,
			pCol->boundingBox.GetSize().x,
			pCol->boundingBox.GetSize().y);
}
#endif

static void
KeepOrDrawShadowPoly(const CShadowToCast &shadow, int32 numVerts, CVector *List, CVector *Texture)
{
	if ( shadow.ppPolyBunch != NULL )
	{
		StoreShadowPolyBunch(shadow.ppPolyBunch, numVerts, List, Texture);
	}
	else
	{
		AddShadowPolyToBuffer(numVerts, List, Texture, { shadow.nIntensity, shadow.nRed, shadow.nGreen, shadow.nBlue, shadow.fScale });
	}
}

void
CShadows::CastShadowEntity(CEntity *pEntity, const CShadowToCast &shadow)
{	
	ASSERT(pEntity != NULL);
	ASSERT(shadow.pPosn != NULL);

	static CVector List   [20];
	static CVector Texture[20];
	static CVector Points [4];

	CColModel *pCol = pEntity->GetColModel();
	ASSERT(pCol != NULL);

#ifndef MASTER
	PrintShadowEntity(pEntity, pCol);
#endif
	
	CCollision::CalculateTrianglePlanes(pCol);

	SetShadowPoints(Points, pEntity, { shadow.pPosn, shadow.fFrontX, shadow.fFrontY, shadow.fSideX, shadow.fSideY });

	float MinX = Min(Min(Points[0].x, Points[1].x), Min(Points[2].x, Points[3].x));
	float MaxX = Max(Max(Points[0].x, Points[1].x), Max(Points[2].x, Points[3].x));

	float MinY = Min(Min(Points[0].y, Points[1].y), Min(Points[2].y, Points[3].y));
	float MaxY = Max(Max(Points[0].y, Points[1].y), Max(Points[2].y, Points[3].y));

	float MaxZ = shadow.pPosn->z - pEntity->GetPosition().z;
	float MinZ = MaxZ - shadow.fZDistance;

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

		if ( !IsTriangleInShadowBox(PointA, PointB, PointC, { MinX, MaxX, MinY, MaxY, MinZ, MaxZ }) )
			continue;

		SetShadowCorners(List, Points);

		SetTextureCorners(Texture);


		const ShadowEdge edgeAB = { PointA, PointB, 0, 10 };
		const ShadowEdge edgeBC = { PointB, PointC, 10, 0 };
		const ShadowEdge edgeCA = { PointC, PointA, 0, 10 };

		int32 numVerts1 = ClipShadowAtEdge(List, Texture, edgeAB, 4);
		int32 numVerts2 = ClipShadowAtEdge(List, Texture, edgeBC, numVerts1);
		int32 numVerts3 = ClipShadowAtEdge(List, Texture, edgeCA, numVerts2);
			
		if ( !(numVerts3 >= 3) )
			continue;

		PlaceShadowPolyOnTriangle(pEntity, { pColTriPlanes, i }, PointA, { numVerts3, List });

		
		KeepOrDrawShadowPoly(shadow, numVerts3, List, Texture);
	}
}
