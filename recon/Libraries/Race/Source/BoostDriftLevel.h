#pragma once
// Hand-written. One level of the drift boost (BoostTypeDataDrift +0x0C, three of them): the drift
// time it starts at and the boost level it gives ("StartTime_N" / "BoostLevel_N").
struct BoostDriftLevel
{
	float m_startTime;              // +0x0
	unsigned int m_boostLevel;      // +0x4
};
typedef char BoostDriftLevel_SizeCheck[sizeof(BoostDriftLevel) == 0x8 ? 1 : -1];
