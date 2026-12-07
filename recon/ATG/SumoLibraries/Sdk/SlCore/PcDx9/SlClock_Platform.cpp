// The current time, returned by value: the fraction of the second
// as a float (milliseconds / 1000), then as integers seconds, minutes, hours, month, year, day of week
// and day. The bool selects UTC (true) or local time (false).
#include "SlMemory/Common/SlMemory.h"
#include "SlClock.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSystemTimeFields.h"
#include <windows.h>

SlSystemTimeFields SlClock::GetSystemTime(bool utc)
{
	SlSystemTimeFields fields;
	fields.m_fraction = 0.0f;
	fields.m_seconds = 0;
	fields.m_minutes = 0;
	fields.m_hours = 0;
	fields.m_month = 0;
	fields.m_year = 0;
	fields.m_dayOfWeek = 0;
	fields.m_day = 0;

	SYSTEMTIME time;
	if (!utc)
	{
		GetLocalTime(&time);
	}
	else
	{
		::GetSystemTime(&time);
	}

	const unsigned int milliseconds = time.wMilliseconds;
	fields.m_seconds = time.wSecond;
	fields.m_minutes = time.wMinute;
	fields.m_month = time.wMonth;
	fields.m_hours = time.wHour;
	fields.m_day = time.wDay;
	fields.m_year = time.wYear;
	fields.m_dayOfWeek = time.wDayOfWeek;
	fields.m_fraction = static_cast<float>(milliseconds) / 1000.0f;
	return fields;
}