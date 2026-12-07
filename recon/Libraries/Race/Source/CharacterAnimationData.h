#pragma once
// Hand-written (docs/Overrides.csv: hand;CharacterAnimationData;CharacterAnimationData.h): the
// character animation spreadsheet GameDatabase::m_pCharacterAnimationData points at.
// Known (PC): 0x18 bytes from LoadGameDatabases (the allocation), the constructor (only the spreadsheet is set),
// GameDatabase::CleanUp (the spreadsheet's destructor, then the memory) and the loads/racer animation setup reading it.
// Known from the original: only the member name m_pCharacterAnimationData.
// Guessed: the class and member names; nothing in the PC build touches the first eight bytes.
// Not verified against the running game.
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"

class CharacterAnimationData
{
public:
	CharacterAnimationData();                       // 0x006DA6E0

	unsigned int m_unknown0[2];                    // +0x00 not known
	ExcelData m_sheet;                            // +0x08
};
