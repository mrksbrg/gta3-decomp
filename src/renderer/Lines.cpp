#include "common.h"

#include "main.h"
#include "Lines.h"

// This is super inefficient, why split the line into segments at all?
void
CLines::RenderLineWithClipping(const CLineEnd &start, const CLineEnd &end, uint32 c1, uint32 c2)
{
	static RwIm3DVertex v[2];
#ifdef THIS_IS_STUPID
	int i;
	float f1, f2;
	float len = sqrt(sq(start.x-end.x) + sq(start.y-end.y) + sq(start.z-end.z));
	int numsegs = len/1.5f + 1.0f;

	RwRGBA col1;
	col1.red = c1>>24;
	col1.green = c1>>16;
	col1.blue = c1>>8;
	col1.alpha = c1;
	RwRGBA col2;
	col2.red = c2>>24;
	col2.green = c2>>16;
	col2.blue = c2>>8;
	col2.alpha = c2;

	float dx = end.x - start.x;
	float dy = end.y - start.y;
	float dz = end.z - start.z;
	for(i = 0; i < numsegs; i++){
		f1 = (float)i/numsegs;
		f2 = (float)(i+1)/numsegs;

		RwIm3DVertexSetRGBA(&v[0], (int)(col1.red + (col2.red-col1.red)*f1),
			(int)(col1.green + (col2.green-col1.green)*f1),
			(int)(col1.blue + (col2.blue-col1.blue)*f1),
			(int)(col1.alpha + (col2.alpha-col1.alpha)*f1));
		RwIm3DVertexSetRGBA(&v[1], (int)(col1.red + (col2.red-col1.red)*f2),
			(int)(col1.green + (col2.green-col1.green)*f2),
			(int)(col1.blue + (col2.blue-col1.blue)*f2),
			(int)(col1.alpha + (col2.alpha-col1.alpha)*f2));
		RwIm3DVertexSetPos(&v[0], start.x + dx*f1, start.y + dy*f1, start.z + dz*f1);
		RwIm3DVertexSetPos(&v[1], start.x + dx*f2, start.y + dy*f2, start.z + dz*f2);

		LittleTest();
		if(RwIm3DTransform(v, 2, nil, 0)){
			RwIm3DRenderLine(0, 1);
			RwIm3DEnd();
		}
	}
#else
	RwRGBA col1;
	col1.red = c1>>24;
	col1.green = c1>>16;
	col1.blue = c1>>8;
	col1.alpha = c1;
	RwRGBA col2;
	col2.red = c2>>24;
	col2.green = c2>>16;
	col2.blue = c2>>8;
	col2.alpha = c2;

	RwIm3DVertexSetRGBA(&v[0], col1.red, col1.green, col1.blue, col1.alpha);
	RwIm3DVertexSetRGBA(&v[1], col2.red, col2.green, col2.blue, col2.alpha);
	RwIm3DVertexSetPos(&v[0], start.x, start.y, start.z);
	RwIm3DVertexSetPos(&v[1], end.x, end.y, end.z);
	LittleTest();
	if(RwIm3DTransform(v, 2, nil, 0)){
		RwIm3DRenderLine(0, 1);
		RwIm3DEnd();
	}
#endif
}
