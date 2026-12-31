#include "common.h"
#include "Phones.h"
#include "Pools.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "Pad.h"
#include "Messages.h"
#include "Camera.h"
#include "World.h"
#include "General.h"
#include "AudioScriptObject.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "soundlist.h"
#include "SaveBuf.h"
#include "Replay.h"

struct tPhoneMessages
{
	wchar *msg1;
	wchar *msg2;
	wchar *msg3;
	wchar *msg4;
	wchar *msg5;
	wchar *msg6;
};

bool
CPhoneInfo::HasMessageBeenDisplayed(int phoneId)
{
	if (bDisplayingPhoneMessage)
		return false;

	int state = m_aPhones[phoneId].m_nState;

	return state == PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE ||
		state == PHONE_STATE_ONETIME_MESSAGE_STARTED ||
		state == PHONE_STATE_REPEATED_MESSAGE_STARTED;
}

bool
CPhoneInfo::IsMessageBeingDisplayed(int phoneId)
{
	return pPhoneDisplayingMessages == &m_aPhones[phoneId];
}

static void
SetMessagesOfPhone(CPhoneInfo *phoneInfo, int phoneId, const tPhoneMessages &messages, PhoneState state)
{
	// If there is at least one message, it should be msg1.
	if (messages.msg1) {
		phoneInfo->m_aPhones[phoneId].m_apMessages[0] = messages.msg1;
		phoneInfo->m_aPhones[phoneId].m_apMessages[1] = messages.msg2;
		phoneInfo->m_aPhones[phoneId].m_apMessages[2] = messages.msg3;
		phoneInfo->m_aPhones[phoneId].m_apMessages[3] = messages.msg4;
		phoneInfo->m_aPhones[phoneId].m_apMessages[4] = messages.msg5;
		phoneInfo->m_aPhones[phoneId].m_apMessages[5] = messages.msg6;
		phoneInfo->m_aPhones[phoneId].m_nState = state;
	} else {
		phoneInfo->m_aPhones[phoneId].m_nState = PHONE_STATE_MESSAGE_REMOVED;
	}
}

void
CPhoneInfo::SetPhoneMessage_JustOnce(int phoneId, const CPhoneMessages &messages)
{
	SetMessagesOfPhone(this, phoneId, { messages.msg1, messages.msg2, messages.msg3, messages.msg4, messages.msg5, messages.msg6 }, PHONE_STATE_ONETIME_MESSAGE_SET);
}

void
CPhoneInfo::SetPhoneMessage_Repeatedly(int phoneId, const CPhoneMessages &messages)
{
	// If there is at least one message, it should be msg1.
	if (messages.msg1) {
		m_aPhones[phoneId].m_apMessages[0] = messages.msg1;
		m_aPhones[phoneId].m_apMessages[1] = messages.msg2;
		m_aPhones[phoneId].m_apMessages[2] = messages.msg3;
		m_aPhones[phoneId].m_apMessages[3] = messages.msg4;
		m_aPhones[phoneId].m_apMessages[4] = messages.msg5;
		m_aPhones[phoneId].m_apMessages[5] = messages.msg6;
		m_aPhones[phoneId].m_nState = PHONE_STATE_REPEATED_MESSAGE_SET;
	} else {
		m_aPhones[phoneId].m_nState = PHONE_STATE_MESSAGE_REMOVED;
	}
}
