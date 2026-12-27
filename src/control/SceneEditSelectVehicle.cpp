#include "common.h"

#include "SceneEdit.h"
#include "Camera.h"
#include "Pad.h"
#include "Ped.h"
#include "Vehicle.h"
#include "WeaponInfo.h"

#ifdef GTA_SCENE_EDIT
static CVehicle *
SelectPreviousVehicle(void)
{
	CVehicle *pVehicle;
	do {
		if (--CSceneEdit::m_nVehicle < 0)
			CSceneEdit::m_nVehicle = CSceneEdit::NUM_VEHICLES_IN_MOVIE - 1;
		pVehicle = CSceneEdit::pVehicles[CSceneEdit::m_nVehicle];
	} while (pVehicle == nil);
	return pVehicle;
}
#endif

#ifdef GTA_SCENE_EDIT
static void
ChooseVehicleWithPad(void)
{
	if (CPad::GetPad(1)->GetLeftShoulder1JustDown()) {
		SelectPreviousVehicle();
	}
	else if (CPad::GetPad(1)->GetRightShoulder1JustDown()) {
		CVehicle* pVehicle;
		do {
			if (++CSceneEdit::m_nVehicle == CSceneEdit::NUM_VEHICLES_IN_MOVIE)
				CSceneEdit::m_nVehicle = 0;
			pVehicle = CSceneEdit::pVehicles[CSceneEdit::m_nVehicle];
		} while (pVehicle == nil);
	}
	CSceneEdit::m_vecCurrentPosition = CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]->GetPosition();
	TheCamera.Cams[TheCamera.ActiveCam].Source = CSceneEdit::pVehicles[CSceneEdit::m_nVehicle]->GetPosition() - CSceneEdit::m_vecCamHeading;
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		CSceneEdit::m_bVehicleSelected = true;
		CSceneEdit::m_bCommandActive = false;
	}
	else if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::m_nVehicle = -1;
	}
}
#endif

#ifdef GTA_SCENE_EDIT
void CSceneEdit::SelectVehicle(void)
{
	m_bVehicleSelected = false;
	if (m_nVehicle != -1) {
		ChooseVehicleWithPad();
	}
	else if (m_nNumVehicles != 0) {
		for (int i = 0; i < NUM_ACTORS_IN_MOVIE; i++) {
			if (pVehicles[i] != nil) {
				m_nVehicle = i;
				break;
			}
		}
	}
}
#endif
