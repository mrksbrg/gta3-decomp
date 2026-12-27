#ifndef __GTA_LINES_H__
#define __GTA_LINES_H__

struct CLineEnd
{
	float x;
	float y;
	float z;
};

class CLines
{
public:
	static void RenderLineWithClipping(const CLineEnd &start, const CLineEnd &end, uint32 c1, uint32 c2);
};

#endif // __GTA_LINES_H__
