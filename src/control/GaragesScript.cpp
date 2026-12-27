#include "common.h"
#include "Garages.h"
#include "DMAudio.h"
#include "Vehicle.h"

extern int32 hGarages;

#define ROTATED_DOOR_OPEN_SPEED (0.015f)
#define ROTATED_DOOR_CLOSE_SPEED (0.02f)
#define DEFAULT_DOOR_OPEN_SPEED (0.035f)
#define DEFAULT_DOOR_CLOSE_SPEED (0.04f)

void CGarage::UpdateGarageToLeave()
{
	switch (m_eGarageState) {
	case GS_OPENED:
		if (IsGarageEmpty())
			m_eGarageState = GS_CLOSING;
		break;
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		if (!IsGarageEmpty())
			m_eGarageState = GS_OPENING;
		break;
	case GS_FULLYCLOSED:
		break;
	case GS_OPENING:
		m_fDoorPos = Min(m_fDoorHeight, m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

void CGarage::UpdateGarageOpenedByScript()
{
	switch (m_eGarageState) {
	case GS_OPENING:
		m_fDoorPos = Min(m_fDoorHeight, m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	//case GS_OPENED:
	//case GS_CLOSING:
	//case GS_FULLYCLOSED:
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}

void CGarage::UpdateGarageMovedByScript()
{
	switch (m_eGarageState) {
	case GS_CLOSING:
		m_fDoorPos = Max(0.0f, m_fDoorPos - (m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == 0.0f) {
			m_eGarageState = GS_FULLYCLOSED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	case GS_OPENING:
		m_fDoorPos = Min(m_fDoorHeight, m_fDoorPos + (m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep());
		if (m_fDoorPos == m_fDoorHeight) {
			m_eGarageState = GS_OPENED;
			DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
		}
		UpdateDoorsHeight();
		break;
	//case GS_OPENED:
	//case GS_FULLYCLOSED:
	//case GS_OPENEDCONTAINSCAR:
	//case GS_CLOSEDCONTAINSCAR:
	//case GS_AFTERDROPOFF:
	default:
		break;
	}
}
