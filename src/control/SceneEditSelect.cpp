#include "common.h"

#include "SceneEdit.h"
#include "Camera.h"
#include "Pad.h"
#include "Ped.h"
#include "Vehicle.h"
#include "WeaponInfo.h"

#ifdef GTA_SCENE_EDIT
static CPed *
SelectPreviousActor(void)
{
	CPed *pPed;
	do {
		if (--CSceneEdit::m_nActor < 0)
			CSceneEdit::m_nActor = CSceneEdit::NUM_ACTORS_IN_MOVIE - 1;
		pPed = CSceneEdit::pActors[CSceneEdit::m_nActor];
	} while (pPed == nil);
	return pPed;
}

static void
ChooseActorWithPad(void)
{
	if (CPad::GetPad(1)->GetLeftShoulder1JustDown()) {
		CPed* pPed = SelectPreviousActor();
		TheCamera.Cams[TheCamera.ActiveCam].Source = pPed->GetPosition() - CSceneEdit::m_vecCamHeading;
	}
	else if (CPad::GetPad(1)->GetRightShoulder1JustDown()) {
		CPed* pPed;
		do {
			if (++CSceneEdit::m_nActor == CSceneEdit::NUM_ACTORS_IN_MOVIE)
				CSceneEdit::m_nActor = 0;
			pPed = CSceneEdit::pActors[CSceneEdit::m_nActor];
		} while (pPed == nil);
		TheCamera.Cams[TheCamera.ActiveCam].Source = pPed->GetPosition() - CSceneEdit::m_vecCamHeading;
	}
	CSceneEdit::m_vecCurrentPosition = CSceneEdit::pActors[CSceneEdit::m_nActor]->GetPosition();
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		CSceneEdit::m_bActorSelected = true;
		CSceneEdit::m_bCommandActive = false;
	}
	else if (CPad::GetPad(1)->GetCircleJustDown()) {
		CSceneEdit::m_nActor = -1;
	}
}

void CSceneEdit::SelectActor(void)
{
	m_bActorSelected = false;
	if (m_nActor != -1) {
		ChooseActorWithPad();
	}
	else if (m_nNumActors != 0) {
		for (int i = 0; i < NUM_ACTORS_IN_MOVIE; i++) {
			if (pActors[i] != nil) {
				m_nActor = i;
				break;
			}
		}
		TheCamera.Cams[TheCamera.ActiveCam].Source = pActors[m_nActor]->GetPosition() - m_vecCamHeading;
		if (m_nNumActors == 1) {
			m_bActorSelected = true;
			m_bCommandActive = false;
		}
	}
	else {
		m_bCommandActive = false;
	}
}

static bool
CannotBeActor2(CPed *pPed)
{
	return pPed == nil || pPed == CSceneEdit::pActors[CSceneEdit::m_nActor];
}

static CPed *
SelectNextActor2(void)
{
	CPed *pPed;
	do {
		if (++CSceneEdit::m_nActor2 == CSceneEdit::NUM_ACTORS_IN_MOVIE)
			CSceneEdit::m_nActor2 = 0;
		pPed = CSceneEdit::pActors[CSceneEdit::m_nActor2];
	} while (CannotBeActor2(pPed));
	return pPed;
}

static void
ShowPreviousActor2(void)
{
	CPed* pPed;
	do {
		if (--CSceneEdit::m_nActor2 < 0)
			CSceneEdit::m_nActor2 = CSceneEdit::NUM_ACTORS_IN_MOVIE - 1;
		pPed = CSceneEdit::pActors[CSceneEdit::m_nActor2];
	} while (pPed == nil || pPed == CSceneEdit::pActors[CSceneEdit::m_nActor]);
	TheCamera.Cams[TheCamera.ActiveCam].Source = pPed->GetPosition() - CSceneEdit::m_vecCamHeading;
}

static void
SelectFirstActor2(void)
{
	for (int i = 0; i < CSceneEdit::NUM_ACTORS_IN_MOVIE; i++) {
		if (CSceneEdit::pActors[i] != nil && CSceneEdit::pActors[CSceneEdit::m_nActor] != CSceneEdit::pActors[i] ) {
			CSceneEdit::m_nActor2 = i;
			break;
		}
	}
}

static void
PointCameraAt(CPed *pPed)
{
	TheCamera.Cams[TheCamera.ActiveCam].Source = pPed->GetPosition() - CSceneEdit::m_vecCamHeading;
}

void CSceneEdit::SelectActor2(void)
{
	m_bActor2Selected = false;
	if (m_nNumActors <= 1) {
		m_bCommandActive = false;
		return;
	}
	if (m_nActor2 != -1) {
		if (CPad::GetPad(1)->GetLeftShoulder1JustDown()) {
			ShowPreviousActor2();
		}
		else if (CPad::GetPad(1)->GetRightShoulder1JustDown()) {
			CPed* pPed;
			pPed = SelectNextActor2();
			PointCameraAt(pPed);
		}
		m_vecCurrentPosition = pActors[m_nActor2]->GetPosition();
		if (CPad::GetPad(1)->GetTriangleJustDown()) {
			m_bActor2Selected = true;
			m_bCommandActive = false;
		}
		else if (CPad::GetPad(1)->GetCircleJustDown()) {
			m_nActor2 = -1;
		}
	}
	else {
		SelectFirstActor2();
		PointCameraAt(pActors[m_nActor2]);
	}
}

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

static void
SelectNextWeaponType(void)
{
	if (++CSceneEdit::m_nWeaponType >= WEAPONTYPE_DETONATOR)
		CSceneEdit::m_nWeaponType = WEAPONTYPE_BASEBALLBAT;
}

static void
SelectPreviousWeaponType(void)
{
	if (--CSceneEdit::m_nWeaponType <= WEAPONTYPE_UNARMED)
		CSceneEdit::m_nWeaponType = WEAPONTYPE_GRENADE;
}

static void
CancelWeaponSelection(void)
{
	CSceneEdit::pActors[CSceneEdit::m_nActor]->ClearWeapons();
	CSceneEdit::m_nWeaponType = WEAPONTYPE_UNARMED;
	CSceneEdit::m_bCommandActive = false;
}

bool CSceneEdit::SelectWeapon(void)
{
	if (m_nWeaponType == WEAPONTYPE_UNARMED) {
		m_nWeaponType = WEAPONTYPE_COLT45;
		return false;
	}
	if (CPad::GetPad(1)->GetLeftShoulder1JustDown()) {
		SelectNextWeaponType();
		pActors[m_nActor]->ClearWeapons();
		pActors[m_nActor]->GiveWeapon((eWeaponType)m_nWeaponType, 1000);
		pActors[m_nActor]->AddWeaponModel(CWeaponInfo::GetWeaponInfo(pActors[m_nActor]->GetWeapon()->m_eWeaponType)->m_nModelId);
		pActors[m_nActor]->SetCurrentWeapon(m_nWeaponType);
	}
	else if (CPad::GetPad(1)->GetRightShoulder1JustDown()){
		SelectPreviousWeaponType();
		pActors[m_nActor]->ClearWeapons();
		pActors[m_nActor]->GiveWeapon((eWeaponType)m_nWeaponType, 1000);
		pActors[m_nActor]->AddWeaponModel(CWeaponInfo::GetWeaponInfo(pActors[m_nActor]->GetWeapon()->m_eWeaponType)->m_nModelId);
		pActors[m_nActor]->SetCurrentWeapon(m_nWeaponType);
	}
	if (CPad::GetPad(1)->GetTriangleJustDown()) {
		m_bCommandActive = false;
		return true;
	}
	if (CPad::GetPad(1)->GetCircleJustDown()) {
		CancelWeaponSelection();
		return false;
	}
	return false;
}
#endif
