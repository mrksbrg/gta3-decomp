#include "common.h"
#include "Camera.h"
#include "DMAudio.h"
#include "Clock.h"
#include "Darkel.h"
#include "Hud.h"
#include "Messages.h"
#include "Frontend.h"
#include "Font.h"
#include "Pad.h"
#include "Radar.h"
#include "Replay.h"
#include "Wanted.h"
#include "Sprite.h"
#include "Sprite2d.h"
#include "Text.h"
#include "Timer.h"
#include "Script.h"
#include "TxdStore.h"
#include "User.h"
#include "World.h"

extern wchar LastBigMessage[6][128];
extern float BigMessageInUse[6];
extern int16 OddJob2On;
extern float OddJob2OffTimer;

void CHud::GetRidOfAllHudMessages()
{
	m_ZoneState = 0;
	m_pLastZoneName = nil;
	m_ZoneNameTimer = 0;
	m_pZoneName = nil;

	for (int i = 0; i < HELP_MSG_LENGTH; i++) {
		m_HelpMessage[i] = 0;
		m_LastHelpMessage[i] = 0;
		m_HelpMessageToPrint[i] = 0;
	}

	m_HelpMessageTimer = 0;
	m_HelpMessageFadeTimer = 0;
	m_HelpMessageState = 0;
	m_HelpMessageQuick = 0;
	m_HelpMessageDisplayTime = 1.0f;
	m_pVehicleName = nil;
	m_pLastVehicleName = nil;
	m_pVehicleNameToPrint = nil;
	m_VehicleNameTimer = 0;
	m_VehicleFadeTimer = 0;
	m_VehicleState = 0;

	for (int i = 0; i < ARRAY_SIZE(m_Message); i++)
		m_Message[i] = 0;

	for (int i = 0; i < 6; i++) {
		BigMessageInUse[i] = 0.0f;

		for (int j = 0; j < 128; j++)
			m_BigMessage[i][j] = 0;
	}
}

void CHud::SetZoneName(wchar *name)
{
	m_pZoneName = name;
}

void CHud::SetHelpMessage(wchar *message, bool quick)
{
	if (!CReplay::IsPlayingBack()) {
		CMessages::WideStringCopy(m_HelpMessage, message, HELP_MSG_LENGTH);
		CMessages::InsertPlayerControlKeysInString(m_HelpMessage);

		for (int i = 0; i < HELP_MSG_LENGTH; i++) {
			m_LastHelpMessage[i] = 0;
		}

		m_HelpMessageState = 0;
		m_HelpMessageQuick = quick;
	}
}

void CHud::SetVehicleName(wchar *name)
{
	m_pVehicleName = name;
}

static void
CopyMessage(wchar *message, int &i)
{
	for (i = 0; i < ARRAY_SIZE(CHud::m_Message); i++) {
		if (message[i] == 0)
			break;

		CHud::m_Message[i] = message[i];
	}
}

void CHud::SetMessage(wchar *message)
{
	int i = 0;
	CopyMessage(message, i);
	m_Message[i] = 0;
}

static void
CopyOddJobMessage(wchar *message, int &i)
{
	for (i = 0; i < 128; i++) {
		if (message[i] == 0)
			break;

		if (message[i] != LastBigMessage[5][i]) {
			OddJob2On = 0;
			OddJob2OffTimer = 0.0f;
		}

		CHud::m_BigMessage[5][i] = message[i];
		LastBigMessage[5][i] = message[i];
	}
}

void CHud::SetBigMessage(wchar *message, uint16 style)
{
	int i = 0;

	if (style == 5) {
		CopyOddJobMessage(message, i);
	} else {
		for (i = 0; i < 128; i++) {
			if (message[i] == 0)
				break;
			m_BigMessage[style][i] = message[i];
		}
	}
	LastBigMessage[style][i] = 0;
	m_BigMessage[style][i] = 0;
#ifndef FIX_BUGS
	m_BigMessage[style][i] = 0;
#endif
}

void CHud::SetPagerMessage(wchar *message)
{
	int i = 0;
	for (i = 0; i < ARRAY_SIZE(m_PagerMessage); i++) {
		if (message[i] == 0)
			break;

		m_PagerMessage[i] = message[i];
	}
	m_PagerMessage[i] = 0;
}
