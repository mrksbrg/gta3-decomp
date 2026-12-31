#include "common.h"
#include "Phones.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "Pad.h"
#include "Messages.h"
#include "Camera.h"
#include "World.h"
#include "General.h"
#include "AudioScriptObject.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "soundlist.h"
#ifdef FIX_BUGS
#include "Replay.h"
#endif

static void
RingPhone(CPhone &phone, bool scratchTheCabinet, bool phoneRings)
{
	if (scratchTheCabinet) {
		phone.m_pEntity->GetUp().z = (CGeneral::GetRandomNumber() % 1024) / 16000.0f + 1.0f;
		if (!phoneRings)
		    PlayOneShotScriptObject(SCRIPT_SOUND_PAYPHONE_RINGING, phone.m_pEntity->GetPosition());
	} else {
		phone.m_pEntity->GetUp().z = 1.0f;
	}
	phone.m_pEntity->GetMatrix().UpdateRW();
	phone.m_pEntity->UpdateRwFrame();
}

static void
TimePhone(bool &scratchTheCabinet, bool &phoneRings)
{
	if (CPhoneInfo::bPickingUpPhone) {
		scratchTheCabinet = false;
		phoneRings = false;
	} else {
		scratchTheCabinet = (CTimer::GetTimeInMilliseconds() / 1880) % 2 == 1;
		phoneRings = (CTimer::GetPreviousTimeInMilliseconds() / 1880) % 2 == 1;
	}
}

static void
PickUpPhone(CPlayerPed *player, CPlayerInfo *playerInfo, const CVector &playerPos, CPhone &phone)
{
	CVector2D distToPhoneObj = playerPos - phone.m_pEntity->GetPosition();
	float angleToFace = CGeneral::GetATanOfXY(distToPhoneObj.x, distToPhoneObj.y) + HALFPI;
	if (angleToFace > TWOPI)
		angleToFace = angleToFace - TWOPI;
	player->m_fRotationCur = angleToFace;
	player->m_fRotationDest = angleToFace;
	player->SetHeading(angleToFace);
	player->SetPedState(PED_MAKE_CALL);
	CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_PHONE);
	TheCamera.SetWideScreenOn();
	playerInfo->MakePlayerSafe(true);
	CAnimBlendAssociation *phonePickAssoc = CAnimManager::BlendAnimation(player->GetClump(), ASSOCGRP_STD, ANIM_STD_PHONE_IN, 4.0f);
	phonePickAssoc->SetFinishCallback(PhonePickUpCB, &phone);
	CPhoneInfo::bPickingUpPhone = true;
	CPhoneInfo::pCallBackPed = player;
}

static void
PickUpPhoneInFront(CPlayerPed *player, CPlayerInfo *playerInfo, const CVector &playerPos, CPhone &phone)
{
	CVector2D distToPhone = playerPos - phone.m_vecPos;
	if (!(Abs(distToPhone.x) < 1.0f && Abs(distToPhone.y) < 1.0f))
		return;
	if (DotProduct2D(distToPhone, phone.m_pEntity->GetForward()) / distToPhone.Magnitude() < -0.85f) {
		PickUpPhone(player, playerInfo, playerPos, phone);
	}
}

static bool
CanPickUpPhone(bool notInCar, CPlayerPed *player)
{
	return notInCar && !CPhoneInfo::bPickingUpPhone && player->IsPedInControl();
}

static void
LetPhoneRingAgain(CPhone &phone)
{
	if (CTimer::GetTimeInMilliseconds() - phone.m_repeatedMessagePickupStart > 60000)
		phone.m_nState = PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE;
}

static void
HangUpPhone(CPlayerPed *player, CPlayerInfo *playerInfo)
{
	playerInfo->MakePlayerSafe(false);
	TheCamera.SetWideScreenOff();
	CPhoneInfo::pPhoneDisplayingMessages = nil;
	CPhoneInfo::bDisplayingPhoneMessage = false;
	CAnimBlendAssociation *talkAssoc = RpAnimBlendClumpGetAssociation(player->GetClump(), ANIM_STD_PHONE_TALK);
	if (talkAssoc && talkAssoc->blendAmount > 0.5f) {
		CAnimBlendAssociation *endAssoc = CAnimManager::BlendAnimation(player->GetClump(), ASSOCGRP_STD, ANIM_STD_PHONE_OUT, 8.0f);
		endAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
		endAssoc->SetFinishCallback(PhonePutDownCB, player);
	} else {
		CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_PHONE);
		if (player->m_nPedState == PED_MAKE_CALL)
			player->SetPedState(PED_IDLE);
	}
}

static void
ShowPhoneIfNear(CPhone &phone)
{
	if (CVector2D(TheCamera.GetPosition() - phone.m_vecPos).MagnitudeSqr() < sq(60.0f))
		phone.m_visibleToCam = true;
}

static void
LookForPhoneNowAndThen(CPhone &phone)
{
	if (!((CTimer::GetFrameCounter() + phone.m_pEntity->m_randomSeed) % 16)) {
		ShowPhoneIfNear(phone);
	}
}

static void
HidePhoneIfFar(CPhone &phone)
{
	if (CVector2D(TheCamera.GetPosition() - phone.m_vecPos).MagnitudeSqr() > sq(100.0f))
		phone.m_visibleToCam = false;
}

static void
FindPlayerPlace(CPlayerPed *player, bool &notInCar, CVector &playerPos)
{
	if (FindPlayerVehicle()) {
		notInCar = false;
		playerPos = FindPlayerVehicle()->GetPosition();
	} else {
		notInCar = true;
		playerPos = player->GetPosition();
	}
}

static bool
IsPhoneMessageOver(void)
{
	return CPhoneInfo::bDisplayingPhoneMessage && CTimer::GetTimeInMilliseconds() > CPhoneInfo::PhoneEnableControlsTimer;
}

struct PhoneUser
{
	CPlayerPed *player;
	CPlayerInfo *playerInfo;
	bool notInCar;
	CVector playerPos;
};

static void
UpdateVisiblePhone(CPhone &phone, const PhoneUser &user, bool &scratchTheCabinet, bool &phoneRings)
{
	switch (phone.m_nState) {
		case PHONE_STATE_ONETIME_MESSAGE_SET:
		case PHONE_STATE_REPEATED_MESSAGE_SET:
		case PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE:
			TimePhone(scratchTheCabinet, phoneRings);
			RingPhone(phone, scratchTheCabinet, phoneRings);
			if (CanPickUpPhone(user.notInCar, user.player)) {
				PickUpPhoneInFront(user.player, user.playerInfo, user.playerPos, phone);
			}
			break;
		case PHONE_STATE_REPEATED_MESSAGE_STARTED:
			LetPhoneRingAgain(phone);
			break;
		case PHONE_STATE_9:
			scratchTheCabinet = (CTimer::GetTimeInMilliseconds() / 1880) % 2 == 1;
			phoneRings = (CTimer::GetPreviousTimeInMilliseconds() / 1880) % 2 == 1;
			RingPhone(phone, scratchTheCabinet, phoneRings);
			break;
		default:
			break;
	}
	HidePhoneIfFar(phone);
}

void
CPhoneInfo::Update(void)
{
#ifdef FIX_BUGS
	if (CReplay::IsPlayingBack())
		return;
#endif
	CPlayerPed *player = FindPlayerPed();
	CPlayerInfo *playerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	if (IsPhoneMessageOver()) {
		HangUpPhone(player, playerInfo);
	}
	bool notInCar;
	CVector playerPos;
	FindPlayerPlace(player, notInCar, playerPos);
	bool phoneRings = false;
	bool scratchTheCabinet;
	for(int phoneId = 0; phoneId < m_nScriptPhonesMax; phoneId++) {
		if (!m_aPhones[phoneId].m_visibleToCam) {
			LookForPhoneNowAndThen(m_aPhones[phoneId]);
			continue;
		}
		UpdateVisiblePhone(m_aPhones[phoneId], { player, playerInfo, notInCar, playerPos }, scratchTheCabinet, phoneRings);
	}
}

void
PhonePutDownCB(CAnimBlendAssociation *assoc, void *arg)
{
	assoc->flags |= ASSOC_DELETEFADEDOUT;
	assoc->blendDelta = -1000.0f;
	CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_PHONE);
	CPed *ped = (CPed*)arg;

	if (assoc->blendAmount > 0.5f)
		ped->bUpdateAnimHeading = true;

	if (ped->m_nPedState == PED_MAKE_CALL)
		ped->SetPedState(PED_IDLE);
}

void
PhonePickUpCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPhone *phone = (CPhone*)arg;
	int messagesDisplayTime = 0;

	for(int i=0; i < 6; i++) {
		wchar *msg = phone->m_apMessages[i];
		if (msg) {
			CMessages::AddMessage(msg, 3000, 0);
			messagesDisplayTime += 3000;
		}
	}

	CPhoneInfo::bPickingUpPhone = false;
	CPhoneInfo::bDisplayingPhoneMessage = true;
	CPhoneInfo::pPhoneDisplayingMessages = phone;
	CPhoneInfo::PhoneEnableControlsTimer = CTimer::GetTimeInMilliseconds() + messagesDisplayTime;

	if (phone->m_nState == PHONE_STATE_ONETIME_MESSAGE_SET) {
		phone->m_nState = PHONE_STATE_ONETIME_MESSAGE_STARTED;
	} else {
		phone->m_nState = PHONE_STATE_REPEATED_MESSAGE_STARTED;
		phone->m_repeatedMessagePickupStart = CTimer::GetTimeInMilliseconds();
	}

	CPed *ped = CPhoneInfo::pCallBackPed;
	ped->m_nMoveState = PEDMOVE_STILL;
	CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE, 8.0f);

	if (assoc->blendAmount > 0.5f && ped)
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 8.0f);

	CPhoneInfo::pCallBackPed = nil;
}
