#pragma once
// Types.h: include (Racer::HandleShunt and WeaponObject::ApplyWeaponEffect take them by value)
// Hand-written. The animation request word (RacerAnimParams::m_request): a shunt's direction (the low nibble) and
// severity (0..2: bits 9-10) are bitfields (the original stores the severity with the VC10 bitfield store
// `xor [m], eax` and reads the word back); the other bits are read and written through m_all.
// The type names are the original's; the enumerators are guessed from HandleShunt's crowd reactions (1 / 2 glance,
// 4 sudden stop, 8 another car).
union uAnimFlags
{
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
		unsigned int : 5;
		unsigned int m_shuntSeverity : 2;  // eShuntSeverity
		unsigned int : 21;
	};
	unsigned int m_all;
};
