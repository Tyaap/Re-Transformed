#pragma once
// Hand-written. What SlClock::GetSystemTime returns by value: the fraction of the second as a float, then
// integer seconds, minutes, hours, month, year, day of the week and day. The name is a guess. It has a
// constructor of its own (non-POD); its callers build the result in place (SeNodeBase::AppendTimeStamp).

struct SlSystemTimeFields
{
	SlSystemTimeFields() {}

	float m_fraction;                       // +0x00
	unsigned int m_seconds;                 // +0x04
	int m_minutes;                          // +0x08
	int m_hours;                            // +0x0C
	int m_month;                            // +0x10
	int m_year;                             // +0x14
	int m_dayOfWeek;                        // +0x18
	int m_day;                              // +0x1C
};
