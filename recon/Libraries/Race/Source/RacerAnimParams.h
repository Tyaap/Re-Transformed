#pragma once
#include "Libraries/Race/Source/RacingGame/RacerAnimInputs.h"
#include "Libraries/Race/Source/RacingGame/uAnimFlags.h"

class Racer;

class RacerAnimParams
{
public:
	// m_flags / m_previousFlags. Guessed: the names.
	enum
	{
		kFlag_InAir = 1,
		kFlag_Transforming = 2,
		kFlag_AllStarIntro = 8,
		kFlag_AllStarAttack = 0x10,
		kFlag_SuperSonic = 0x20,

		// the last two as one field
		kAllStar_Shift = 4,
		kAllStar_Mask = 3,
		kAllStar_Attack = 1,
		kAllStar_SuperSonic = 2
	};

	void Reset();  // 0x007B03A0
	RacerAnimParams();  // 0x007B0660

	unsigned int m_previousRequest; // +0x0
	unsigned int m_previousFlags; // +0x4
	RacerAnimInputs m_previous; // +0x8
	char m_unknown44[0x4];
	uAnimFlags m_request; // +0x48
	unsigned int m_flags; // +0x4C
	RacerAnimInputs m_current; // +0x50
	unsigned int m_random; // +0x8C
	Racer* m_pRacer; // +0x90
	char m_unknown94[0x4]; // up to the class size 0x98
};
