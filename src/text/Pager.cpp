#include "common.h"

#include "Pager.h"
#include "Timer.h"
#include "Messages.h"
#include "Hud.h"
#include "Camera.h"

void
CPager::Init()
{
	ClearMessages();
	m_nNumDisplayLetters = 8;
}

static bool
IsPagerHidden()
{
	return TheCamera.m_WideScreenOn || !CHud::m_Wants_To_Draw_Hud || CHud::m_BigMessage[0][0] || CHud::m_BigMessage[2][0];
}

static void
AddToBriefs(PagerMessage &message)
{
	CMessages::AddToPreviousBriefArray(
		message.m_pText,
		{ message.m_nNumber[0],
		message.m_nNumber[1],
		message.m_nNumber[2],
		message.m_nNumber[3],
		message.m_nNumber[4],
		message.m_nNumber[5] },
		0);
}

static void
ScrollFirstMessage(PagerMessage *messages)
{
	if (CTimer::GetTimeInMilliseconds() > messages[0].m_nTimeToChangePosition) {
		messages[0].m_nCurrentPosition++;
		messages[0].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + messages[0].m_nSpeedMs;
	}
}

void
CPager::Process()
{
	if (m_messages[0].m_pText != nil && m_messages[0].m_nCurrentPosition >= (int32)m_messages[0].m_nStringLength) {
		m_messages[0].m_pText = nil;
		uint16 i = 0;
		while (i < NUMPAGERMESSAGES-1) {
			if (m_messages[i + 1].m_pText == nil) break;
			m_messages[i] = m_messages[i + 1];
			i++;
		}
		m_messages[i].m_pText = nil;
		if (m_messages[0].m_pText != nil)
			AddToBriefs(m_messages[0]);
	}
	Display();
	if (m_messages[0].m_pText == nil)
		return;

	if (IsPagerHidden()) {
		RestartCurrentMessage();
	} else {
		ScrollFirstMessage(m_messages);
	}
}

void
CPager::Display()
{
	wchar outstr1[256];
	wchar outstr2[260];

	wchar *pText = m_messages[0].m_pText;
	uint16 i = 0;
	if (pText != nil) {
		CMessages::InsertNumberInString(
			pText,
			m_messages[0].m_nNumber[0],
			m_messages[0].m_nNumber[1],
			m_messages[0].m_nNumber[2],
			m_messages[0].m_nNumber[3],
			m_messages[0].m_nNumber[4],
			m_messages[0].m_nNumber[5],
			outstr1);
		for (; i < m_nNumDisplayLetters; i++) {
			int pos = m_messages[0].m_nCurrentPosition + i;
			if (pos < 0) {
				outstr2[i] = ' ';
				continue;
			}
			if (!outstr1[pos]) break;

			outstr2[i] = outstr1[pos];
		}
	}
	outstr2[i] = '\0';
	CHud::SetPagerMessage(outstr2);
}

static void
ClearNumbers(PagerMessage &message)
{
	message.m_nNumber[0] = -1;
	message.m_nNumber[1] = -1;
	message.m_nNumber[2] = -1;
	message.m_nNumber[3] = -1;
	message.m_nNumber[4] = -1;
	message.m_nNumber[5] = -1;
}

void
CPager::AddMessage(wchar *str, uint16 speed, uint16 priority, uint16 a5)
{
	uint16 size = CMessages::GetWideStringLength(str);
	for (int32 i = 0; i < NUMPAGERMESSAGES; i++) {
		if (m_messages[i].m_pText) {
			if (m_messages[i].m_nPriority >= priority)
				continue;

			for (int j = NUMPAGERMESSAGES-1; j > i; j--)
				m_messages[j] = m_messages[j-1];

		}
		m_messages[i].m_pText = str;
		m_messages[i].m_nSpeedMs = speed;
		m_messages[i].m_nPriority = priority;
		m_messages[i].unused = a5;
		m_messages[i].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
		m_messages[i].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + speed;
		m_messages[i].m_nStringLength = size;
		ClearNumbers(m_messages[i]);

		if (i == 0)
			CMessages::AddToPreviousBriefArray(
				m_messages[0].m_pText,
				{ m_messages[0].m_nNumber[0],
				m_messages[0].m_nNumber[1],
				m_messages[0].m_nNumber[2],
				m_messages[0].m_nNumber[3],
				m_messages[0].m_nNumber[4],
				m_messages[0].m_nNumber[5] },
				nil);
			return;
	}
}

void
CPager::AddMessageWithNumber(wchar *str, const CPagerNumbers &numbers, const CPagerTiming &timing)
{
	wchar nstr[520];

	CMessages::InsertNumberInString(str, numbers.n1, numbers.n2, numbers.n3, numbers.n4, numbers.n5, numbers.n6, nstr);
	uint16 size = CMessages::GetWideStringLength(nstr);
	for (int32 i = 0; i < NUMPAGERMESSAGES; i++) {
		if (m_messages[i].m_pText) {
			if (m_messages[i].m_nPriority >= timing.priority)
				continue;

			for (int j = NUMPAGERMESSAGES-1; j > i; j--)
				m_messages[j] = m_messages[j - 1];

		}
		m_messages[i].m_pText = str;
		m_messages[i].m_nSpeedMs = timing.speed;
		m_messages[i].m_nPriority = timing.priority;
		m_messages[i].unused = timing.a11;
		m_messages[i].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
		m_messages[i].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + timing.speed;
		m_messages[i].m_nStringLength = size;
		m_messages[i].m_nNumber[0] = numbers.n1;
		m_messages[i].m_nNumber[1] = numbers.n2;
		m_messages[i].m_nNumber[2] = numbers.n3;
		m_messages[i].m_nNumber[3] = numbers.n4;
		m_messages[i].m_nNumber[4] = numbers.n5;
		m_messages[i].m_nNumber[5] = numbers.n6;

		if (i == 0)
			CMessages::AddToPreviousBriefArray(
				m_messages[0].m_pText,
				{ m_messages[0].m_nNumber[0],
				m_messages[0].m_nNumber[1],
				m_messages[0].m_nNumber[2],
				m_messages[0].m_nNumber[3],
				m_messages[0].m_nNumber[4],
				m_messages[0].m_nNumber[5] },
				nil);
		return;
	}
}

void
CPager::ClearMessages()
{
	for (int32 i = 0; i < NUMPAGERMESSAGES; i++)
		m_messages[i].m_pText = nil;
}

void
CPager::RestartCurrentMessage()
{
	if (m_messages[0].m_pText != nil) {
		m_messages[0].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
		m_messages[0].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + m_messages[0].m_nSpeedMs;
	}
}
