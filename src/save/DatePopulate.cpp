#include "common.h"
#include "Date.h"

void
CDate::PopulateDateFields(int8 &second, int8 &minute, int8 &hour, int8 &day, int8 &month, int16 year)
{
	m_nSecond = second;
	m_nMinute = minute;
	m_nHour = hour;
	m_nDay = day;
	m_nMonth = month;
	m_nYear = year;
}
