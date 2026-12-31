#pragma once
// Value types of the all-stars mechanic mode (Race_GameTypeAllStarsMechanic).
// The event and stage records are laid out from SetupLoadInit, which reads them from the
// "AllStarMechanic_Events" sheet of GameData\AllStarMechanic_Tuning.dat: the names follow its
// column keys ("Fuel_size", "Stage_<n>_steering_breaks", ...). The fault records are laid out
// from ASMMechanic::Reset / PickFault and the mode's DamageRacer.

#include "SlMaths/Common/SlVector4.h"

// one stage of an event (0x18 bytes); the breaks are the weights of the four faults
struct AllStarMechanicStage
{
	float m_breaksDuration; // +0x00 read as an int
	int m_positionWeighting; // +0x04
	int m_steeringBreaks; // +0x08 fault 2
	int m_visionBreaks; // +0x0C fault 1
	int m_weaponBreaks; // +0x10 fault 3
	int m_driftBreaks; // +0x14 fault 0
};

// one column of the events sheet (0x6C bytes)
struct AllStarMechanicEvent
{
	int m_fuelSize; // +0x00
	int m_fuelDrain; // +0x04
	int m_weaponDropRate; // +0x08
	AllStarMechanicStage m_stages[4]; // +0x0C
};

// a score shown where it was won: two seconds (its time runs down to zero)
class ASMPopupScore
{
public:
	ASMPopupScore() : m_score(0), m_time(0.0f) {}

	unsigned int m_score; // +0x00
	float m_time; // +0x04 shown while above zero
	char m_unknown8[0x8]; // +0x08
	SlSimdMath::SlVector4 m_position; // +0x10
};

// the order racers are picked in; Reset stores the four bytes as one word
union AllStarMechanicFaultOrder
{
	unsigned int m_packed;
	signed char m_racers[4];
};

// a racer's faults (8 bytes): a bit per fault given and per fault the tries counted towards it
struct AllStarMechanicRacerFaults
{
	unsigned int m_given; // +0x00
	union
	{
		unsigned int m_allTries; // +0x04 cleared as one word
		unsigned char m_tries[4];
	};
};
