#ifndef LIBRW

#define WITHD3D
#include "common.h"
#ifdef PS2_ALPHA_TEST
#include "rwcore.h"

extern "C" {
RwBool _rwD3D8RenderStateIsVertexAlphaEnable(void);
RwBool _rwD3D8RenderStateVertexAlphaEnable(RwBool enable);
RwRaster *_rwD3D8RWGetRasterStage(RwUInt32 stage);
}

extern bool gPS2alphaTest;

static void
SetEmissiveSource(RwUInt32 flags)
{
	if (flags & rxGEOMETRY_PRELIT) {
		/* Emmisive color from the vertex colors */
		RwD3D8SetRenderState(D3DRS_COLORVERTEX, TRUE);
		RwD3D8SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_COLOR1);
	} else {
		/* Emmisive color from material, set to black in the submit node */
		RwD3D8SetRenderState(D3DRS_COLORVERTEX, FALSE);
		RwD3D8SetRenderState(D3DRS_EMISSIVEMATERIALSOURCE, D3DMCS_MATERIAL);
	}
}

static void
SetClippingState(RwBool inside)
{
	if (inside) {
		RwD3D8SetRenderState(D3DRS_CLIPPING, FALSE);
	} else {
		RwD3D8SetRenderState(D3DRS_CLIPPING, TRUE);
	}
}

static void
SetClipping(void *object, RwUInt8 type)
{
	if (type == rpATOMIC) {
		RpAtomic *atomic;
		RwCamera *cam;

		atomic = (RpAtomic *)object;

		cam = RwCameraGetCurrentCamera();
		// RWASSERT(cam);

		SetClippingState(RwD3D8CameraIsSphereFullyInsideFrustum(cam, RpAtomicGetWorldBoundingSphere(atomic)));
	} else {
		RpWorldSector *worldSector;
		RwCamera *cam;

		worldSector = (RpWorldSector *)object;

		cam = RwCameraGetCurrentCamera();
		// RWASSERT(cam);

		SetClippingState(RwD3D8CameraIsBBoxFullyInsideFrustum(cam, RpWorldSectorGetTightBBox(worldSector)));
	}
}

static void
StartForceBlack(RwUInt32 &ditherEnable, RwUInt32 &shadeMode)
{
	RwD3D8GetRenderState(D3DRS_DITHERENABLE, &ditherEnable);
	RwD3D8GetRenderState(D3DRS_SHADEMODE, &shadeMode);

	RwD3D8SetRenderState(D3DRS_TEXTUREFACTOR, 0xff000000);
	RwD3D8SetRenderState(D3DRS_DITHERENABLE, FALSE);
	RwD3D8SetRenderState(D3DRS_SHADEMODE, D3DSHADE_FLAT);
}

static void
EndForceBlack(RwUInt32 ditherEnable, RwUInt32 shadeMode)
{
	RwD3D8SetRenderState(D3DRS_DITHERENABLE, ditherEnable);
	RwD3D8SetRenderState(D3DRS_SHADEMODE, shadeMode);

	if (_rwD3D8RWGetRasterStage(0)) {
		RwD3D8SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
		RwD3D8SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	} else {
		RwD3D8SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
		RwD3D8SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
	}
}

static void
DrawMesh(RxD3D8InstanceData *instancedData)
{
	if (instancedData->indexBuffer)
		RwD3D8DrawIndexedPrimitive(instancedData->primType, 0, instancedData->numVertices, 0, instancedData->numIndices);
	else
		RwD3D8DrawPrimitive(instancedData->primType, instancedData->baseIndex, instancedData->numVertices);
}

static void
DrawWithAlphaTest(RxD3D8InstanceData *instancedData)
{
	RwD3D8SetIndices(instancedData->indexBuffer, instancedData->baseIndex);

	int hasAlpha, alphafunc, alpharef, zwrite;
	RwD3D8GetRenderState(D3DRS_ALPHABLENDENABLE, &hasAlpha);
	RwD3D8GetRenderState(D3DRS_ZWRITEENABLE, &zwrite);
	if (hasAlpha && zwrite) {
		RwD3D8GetRenderState(D3DRS_ALPHAFUNC, &alphafunc);
		RwD3D8GetRenderState(D3DRS_ALPHAREF, &alpharef);

		RwD3D8SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
		RwD3D8SetRenderState(D3DRS_ALPHAREF, 128);

		DrawMesh(instancedData);

		RwD3D8SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_LESS);
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, FALSE);

		DrawMesh(instancedData);

		RwD3D8SetRenderState(D3DRS_ALPHAFUNC, alphafunc);
		RwD3D8SetRenderState(D3DRS_ALPHAREF, alpharef);
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
	} else {
		DrawMesh(instancedData);
	}
}

static void
DrawWithoutAlphaTest(RxD3D8InstanceData *instancedData)
{
	/* Set the Index buffer */
	if (instancedData->indexBuffer != NULL) {
		RwD3D8SetIndices(instancedData->indexBuffer, instancedData->baseIndex);

		/* Draw the indexed primitive */
		RwD3D8DrawIndexedPrimitive((D3DPRIMITIVETYPE)instancedData->primType, 0, instancedData->numVertices, 0, instancedData->numIndices);
	} else {
		RwD3D8DrawPrimitive((D3DPRIMITIVETYPE)instancedData->primType, instancedData->baseIndex, instancedData->numVertices);
	}
}

static void
SetVertexAlpha(RxD3D8InstanceData *instancedData, RwBool &vertexAlphaBlend)
{
	if (instancedData->vertexAlpha || (0xFF != instancedData->material->color.alpha)) {
		if (!vertexAlphaBlend) {
			vertexAlphaBlend = TRUE;

			_rwD3D8RenderStateVertexAlphaEnable(TRUE);
		}
	} else if (vertexAlphaBlend) {
		vertexAlphaBlend = FALSE;

		_rwD3D8RenderStateVertexAlphaEnable(FALSE);
	}
}

static void
SetMeshLighting(RxD3D8InstanceData *instancedData, RwUInt32 flags)
{
	if (instancedData->vertexAlpha) {
		RwD3D8SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
	} else {
		RwD3D8SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_MATERIAL);
	}

	RwD3D8SetSurfaceProperties(&instancedData->material->color, &instancedData->material->surfaceProps, (flags & rxGEOMETRY_MODULATE));
}

static void
SetMeshTexture(RxD3D8InstanceData *instancedData, RwUInt32 flags, RwBool forceBlack)
{
	if ((flags & (rxGEOMETRY_TEXTURED | rpGEOMETRYTEXTURED2))) {
		RwD3D8SetTexture(instancedData->material->texture, 0);

		if (forceBlack) {
			/* Only change the colorop, we need to use the texture alpha channel */
			RwD3D8SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
			RwD3D8SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
		}
	}
}

static void
SetNoTexture(RwBool forceBlack)
{
	RwD3D8SetTexture(NULL, 0);

	if (forceBlack) {
		RwD3D8SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
		RwD3D8SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);

		RwD3D8SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	}
}

static void
SetMeshStream(RxD3D8InstanceData *instancedData, void *&lastVertexBuffer)
{
	if (lastVertexBuffer != instancedData->vertexBuffer) {
		RwD3D8SetStreamSource(0, instancedData->vertexBuffer, instancedData->stride);

		lastVertexBuffer = instancedData->vertexBuffer;
	}
}

void
_rxD3D8DualPassRenderCallback(RwResEntry *repEntry, void *object, RwUInt8 type, RwUInt32 flags)
{
	RxD3D8ResEntryHeader *resEntryHeader;
	RxD3D8InstanceData *instancedData;
	RwInt32 numMeshes;
	RwBool lighting;
	RwBool vertexAlphaBlend;
	RwBool forceBlack;
	RwUInt32 ditherEnable;
	RwUInt32 shadeMode;
	void *lastVertexBuffer;

	/* Get lighting state */
	RwD3D8GetRenderState(D3DRS_LIGHTING, &lighting);

	forceBlack = FALSE;

	if (lighting) {
		SetEmissiveSource(flags);
	} else {
		if ((flags & rxGEOMETRY_PRELIT) == 0) {
			forceBlack = TRUE;

			StartForceBlack(ditherEnable, shadeMode);
		}
	}

	/* Enable clipping */
	SetClipping(object, type);

	/* Set texture to NULL if hasn't any texture flags */
	if ((flags & (rxGEOMETRY_TEXTURED | rpGEOMETRYTEXTURED2)) == 0) {
		SetNoTexture(forceBlack);
	}

	/* Get vertex alpha Blend state */
	vertexAlphaBlend = _rwD3D8RenderStateIsVertexAlphaEnable();

	/* Set Last vertex buffer to force the call */
	lastVertexBuffer = (void *)0xffffffff;

	/* Get the instanced data */
	resEntryHeader = (RxD3D8ResEntryHeader *)(repEntry + 1);
	instancedData = (RxD3D8InstanceData *)(resEntryHeader + 1);

	/*
	 * Data shared between meshes
	 */

	/*
	 * Set the Default Pixel shader
	 */
	RwD3D8SetPixelShader(0);

	/*
	 * Vertex shader
	 */
	RwD3D8SetVertexShader(instancedData->vertexShader);

	/* Get the number of meshes */
	numMeshes = resEntryHeader->numMeshes;
	while (numMeshes--) {
		// RWASSERT(instancedData->material != NULL);

		SetMeshTexture(instancedData, flags, forceBlack);

		SetVertexAlpha(instancedData, vertexAlphaBlend);

		if (lighting) {
			SetMeshLighting(instancedData, flags);
		}

		/*
		 * Render
		 */

		/* Set the stream source */
		SetMeshStream(instancedData, lastVertexBuffer);
		if (!gPS2alphaTest) {
			DrawWithoutAlphaTest(instancedData);
		} else {
			DrawWithAlphaTest(instancedData);
		}

		/* Move onto the next instancedData */
		instancedData++;
	}

	if (forceBlack) {
		EndForceBlack(ditherEnable, shadeMode);
	}
}

void
ReplaceAtomicPipeCallback()
{
	RxD3D8AllInOneSetRenderCallBack(RxPipelineFindNodeByName(RXPIPELINEGLOBAL(platformAtomicPipeline), RxNodeDefinitionGetD3D8AtomicAllInOne()->name, nil, nil),
	                                _rxD3D8DualPassRenderCallback);
}

#endif // PS2_ALPHA_TEST

#endif // !LIBRW
