#include "common.h"
#include "Placeable.h"


CPlaceable::CPlaceable(void)
{
	m_matrix.SetScale(1.0f);
}

CPlaceable::~CPlaceable(void)
{
}

void
CPlaceable::SetHeading(float angle)
{
	CVector pos = GetMatrix().GetPosition();
	m_matrix.SetRotateZ(angle);
	GetMatrix().Translate(pos);
}

static void
SortPair(float &low, float &high)
{
	float tmp;

	if(low > high){
		tmp = low;
		low = high;
		high = tmp;
	}
}

bool
CPlaceable::IsWithinArea(float x1, float y1, float x2, float y2)
{
	SortPair(x1, x2);
	SortPair(y1, y2);

	return x1 <= GetPosition().x && GetPosition().x <= x2 &&
	       y1 <= GetPosition().y && GetPosition().y <= y2;
}

bool
CPlaceable::IsWithinArea(PlaceableArea area)
{
	SortPair(area.x1, area.x2);
	SortPair(area.y1, area.y2);
	SortPair(area.z1, area.z2);

	return area.x1 <= GetPosition().x && GetPosition().x <= area.x2 &&
	       area.y1 <= GetPosition().y && GetPosition().y <= area.y2 &&
	       area.z1 <= GetPosition().z && GetPosition().z <= area.z2;
}
