#pragma once
#include "ColumnCell.h"

class Column
{
public:
	const char* GetString(const char*, const char*);
	unsigned int GetUint(const char*, unsigned int);  // 0x006D48A0 (one function with GetInt and GetString)
	int GetInt(const char*, int);
	const unsigned int* FindCellByHash(unsigned int);  // 0x00682880
	unsigned int GetUint(unsigned int, unsigned int);  // 0x006D47E0
	float GetFloat(unsigned int, float);  // 0x006D4820
	unsigned int GetCellType(unsigned int);  // 0x006D4860
	float GetFloat(const char*, float);  // 0x006D48F0

	unsigned int m_cellCount; // +0x0
	unsigned int m_nameHash; // +0x4
	char m_name[64]; // +0x8
	ColumnCell m_cells[1]; // +0x48
};
