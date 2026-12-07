#pragma once
// Hand-written. The SumoNet clock (SumoNetTime.cpp: ClearNetTime, ResetNetTime,
// GetNetTime, GetNetUtcTime, GetNetUtcTimeDiff, g_uNetStartTime). The start time is a FILETIME count;
// GetNetTime is the milliseconds since it (the low word of the 64-bit difference).
// ResetNetTime is a call. Known: the names (the original's symbols), the bodies.
#include <windows.h>

namespace SumoNet
{
	extern unsigned long long g_uNetStartTime;                                  // 0x00E9A960

	inline unsigned long long GetNetUtcTime()
	{
		FILETIME now;
		GetSystemTimeAsFileTime(&now);
		return (static_cast<unsigned long long>(now.dwHighDateTime) << 32) + now.dwLowDateTime;
	}

	inline unsigned long long GetNetUtcTimeDiff(unsigned long long now, unsigned long long start)
	{
		return (now - start) / 10000;
	}

	inline void ClearNetTime()
	{
		g_uNetStartTime = 0;
	}

	void ResetNetTime();                                                        // 0x0047E400

	inline unsigned int GetNetTime()
	{
		return static_cast<unsigned int>(GetNetUtcTimeDiff(GetNetUtcTime(), g_uNetStartTime));
	}
}
