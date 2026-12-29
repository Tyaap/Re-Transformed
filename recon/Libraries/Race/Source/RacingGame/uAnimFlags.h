#pragma once
// The animation request word (RacerAnimParams::m_request): a shunt's direction (the low nibble) and
// severity (0..2: bits 9-10) are bitfields; the other bits are read and written through m_all.
// The type names are the original's; the enumerators are guessed from HandleShunt's crowd reactions (1 / 2 glance,
// 4 sudden stop, 8 another car).
// where an explosion throws the vehicle (uAnimFlags::m_blastDirection). Guessed: the names.
enum eBlastDirection
{
	eBlastDirection_Left = 1,
	eBlastDirection_Right = 2,
	eBlastDirection_Front = 4,
	eBlastDirection_Rear = 8,
	eBlastDirection_Up = 0x10
};

union uAnimFlags
{
	// the bits of m_all. Guessed: the names (after the animation states they ask for).
	enum
	{
		kRequest_ShuntLeft = 1,
		kRequest_ShuntRight = 2,
		kRequest_ShuntFront = 4,
		kRequest_ShuntRear = 8,
		kRequest_Shunt = 0xF,
		kRequest_BlastLeft = 0x10,
		kRequest_BlastRight = 0x20,
		kRequest_BlastFront = 0x40,
		kRequest_BlastRear = 0x80,
		kRequest_BlastUp = 0x100,
		kRequest_BlastDirection = 0x1F0,
		kRequest_SeverityMedium = 0x200,
		kRequest_SeverityHeavy = 0x400,
		kRequest_ReactionShift = 11,
		kRequest_ReactionMask = 0x3800,
		kRequest_UnknownBits14 = 0xC000,  // cleared with the reaction
		kRequest_SpinOutLow = 0x10000,
		kRequest_SpinOutHigh = 0x20000,
		kRequest_SpinOut = 0x30000,
		kRequest_TwoWheelsLow = 0x40000,
		kRequest_TwoWheelsHigh = 0x80000,
		kRequest_TwoWheels = 0xC0000,
		kRequest_Squash = 0x100000,
		kRequest_PreRace = 0x200000,
		kRequest_Grid = 0x400000,
		kRequest_Racing = 0x800000,
		kRequest_Reversing = 0x1000000,
		kRequest_Explosion = 0x2000000,
		kRequest_Boosting = 0x8000000
	};

	enum eShuntDirection
	{
		eShuntDirection_Left = 1,
		eShuntDirection_Right = 2,
		eShuntDirection_Front = 4,
		eShuntDirection_Rear = 8
	};

	enum eShuntSeverity
	{
		eShuntSeverity_Light = 0,
		eShuntSeverity_Medium = 1,
		eShuntSeverity_Heavy = 2
	};
	enum sStatusEffects { sStatusEffects_ForceInt = 0x7FFFFFFF };  // kind guessed: only ever passed by value; defined (VC++ 2010 has no opaque enum declarations), 32-bit

	struct
	{
		unsigned int m_shuntDirection : 4;  // eShuntDirection
		unsigned int m_blastDirection : 5;  // eBlastDirection
		unsigned int m_shuntSeverity : 2;  // eShuntSeverity
		unsigned int m_reaction : 3;  // kReaction_*
		unsigned int : 2;
		unsigned int m_spinOut : 2;
		unsigned int m_twoWheels : 2;
		unsigned int : 12;
	};
	unsigned int m_all;
};
