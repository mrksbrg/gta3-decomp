#include "common.h"
#include "Date.h"

CDate::CDate()
{
	m_nYear = 0;
	m_nSecond = 0;
	m_nMinute = 0;
	m_nHour = 0;
	m_nDay = 0;
	m_nMonth = 0;
}

static bool
IsLaterInDay(const CDate &left, const CDate &right)
{
	if (left.m_nHour > right.m_nHour)
		return true;
	if (left.m_nHour != right.m_nHour)
		return false;

	if (left.m_nMinute > right.m_nMinute)
		return true;
	if (left.m_nMinute != right.m_nMinute)
		return false;
	return left.m_nSecond > right.m_nSecond;
}

bool
CDate::operator>(const CDate &right)
{
	if (m_nYear > right.m_nYear)
		return true;
	if (m_nYear != right.m_nYear)
		return false;

	if (m_nMonth > right.m_nMonth)
		return true;
	if (m_nMonth != right.m_nMonth)
		return false;

	if (m_nDay > right.m_nDay)
		return true;
	if (m_nDay != right.m_nDay)
		return false;

	return IsLaterInDay(*this, right);
}

bool
CDate::operator<(const CDate &right)
{
	if (m_nYear < right.m_nYear)
		return true;
	if (m_nYear != right.m_nYear)
		return false;

	if (m_nMonth < right.m_nMonth)
		return true;
	if (m_nMonth != right.m_nMonth)
		return false;

	if (m_nDay < right.m_nDay)
		return true;
	if (m_nDay != right.m_nDay)
		return false;

	if (m_nHour < right.m_nHour)
		return true;
	if (m_nHour != right.m_nHour)
		return false;

	if (m_nMinute < right.m_nMinute)
		return true;
	if (m_nMinute != right.m_nMinute)
		return false;
	return m_nSecond < right.m_nSecond;
}

static bool
IsInAnotherMinute(const CDate &left, const CDate &right)
{
	return left.m_nYear != right.m_nYear || left.m_nMonth != right.m_nMonth || left.m_nDay != right.m_nDay || left.m_nHour != right.m_nHour || left.m_nMinute != right.m_nMinute;
}

bool
CDate::operator==(const CDate &right)
{
	if (IsInAnotherMinute(*this, right))
		return false;
	return m_nSecond == right.m_nSecond;
}

