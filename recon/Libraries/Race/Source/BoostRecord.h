#pragma once
// Hand-written (docs/Overrides.csv: include;BoostService;BoostRecord.h): one of a racer's ten boost
// records, BoostService::m_records. The PC build has no class for it.
// Known (PC): the 0x18-byte layout from BoostService::Reset, RequestBoost,
// GetBoostTimeRemaining and UpdateService (a free record has level 0; a
// running one counts its time down, and is cleared when it runs out).
// Guessed: the record and member names. Not verified against the running game.

struct BoostRecord
{
	unsigned int m_started;                         // +0x00 set the first update the boost runs
	float m_time;                                   // +0x04 left to run
	unsigned int m_level;                           // +0x08 0 when the record is free
	float m_scale;                                  // +0x0C 1.0 when idle
	unsigned int m_type;                            // +0x10 the BoostType that owns the record
	unsigned int m_cameraEffects;                   // +0x14 whether the camera shows the boost
};
