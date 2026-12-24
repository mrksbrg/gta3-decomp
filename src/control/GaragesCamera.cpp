#include "common.h"

#include "Garages.h"
#include "main.h"

// Camera stuff
#define MARGIN_FOR_CAMERA_COLLECTCARS (1.3f)
#define MARGIN_FOR_CAMERA_DEFAULT (4.0f)

void CGarages::SetLeaveCameraForThisGarage(int16 garage)
{
	aGarages[garage].m_bCameraFollowsPlayer = true;
}

static bool
IsInCollectCarsCameraZone(int i, const CVector &point)
{
	return CGarages::aGarages[i].m_fX1 - MARGIN_FOR_CAMERA_COLLECTCARS <= point.x &&
		CGarages::aGarages[i].m_fX2 + MARGIN_FOR_CAMERA_COLLECTCARS >= point.x &&
		CGarages::aGarages[i].m_fY1 - MARGIN_FOR_CAMERA_COLLECTCARS <= point.y &&
		CGarages::aGarages[i].m_fY2 + MARGIN_FOR_CAMERA_COLLECTCARS >= point.y;
}

static bool
IsInDefaultCameraZone(int i, const CVector &point)
{
	return CGarages::aGarages[i].m_fX1 - MARGIN_FOR_CAMERA_DEFAULT <= point.x &&
		CGarages::aGarages[i].m_fX2 + MARGIN_FOR_CAMERA_DEFAULT >= point.x &&
		CGarages::aGarages[i].m_fY1 - MARGIN_FOR_CAMERA_DEFAULT <= point.y &&
		CGarages::aGarages[i].m_fY2 + MARGIN_FOR_CAMERA_DEFAULT >= point.y;
}

static bool
IsInCameraZoneOfGarage(int i, const CVector &point)
{
	switch (CGarages::aGarages[i].m_eGarageType) {
	case GARAGE_NONE:
		break;
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
		if (IsInCollectCarsCameraZone(i, point))
			return true;
		break;
	default:
		if (IsInDefaultCameraZone(i, point))
			return true;
		break;
	}
	return false;
}

bool CGarages::IsPointInAGarageCameraZone(CVector point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (IsInCameraZoneOfGarage(i, point))
			return true;
	}
	return false;
}

bool CGarages::CameraShouldBeOutside()
{
	return bCamShouldBeOutisde;
}
