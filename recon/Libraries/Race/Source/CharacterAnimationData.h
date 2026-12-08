#pragma once
// the character animation spreadsheet GameDatabase::m_pCharacterAnimationData points at.
// Guessed: the class and member names; nothing in the PC build touches the first eight bytes.
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"

class CharacterAnimationData
{
public:
	CharacterAnimationData();  // 0x006DA6E0

	unsigned int m_unknown0[2]; // +0x00 not known
	ExcelData m_sheet; // +0x08
};
