#pragma once
#include "ColumnCell.h"

class Column
{
public:
	const char* GetString(const char* name, const char* defaultValue);
	unsigned int GetUint(const char* name, unsigned int defaultValue);  // 0x006D48A0 (one function with GetInt and GetString)
	int GetInt(const char* name, int defaultValue);
	const unsigned int* FindCellByHash(unsigned int hash);  // 0x00682880
	unsigned int GetUint(unsigned int hash, unsigned int defaultValue);  // 0x006D47E0
	float GetFloat(unsigned int hash, float defaultValue);  // 0x006D4820
	unsigned int GetCellType(unsigned int hash);  // 0x006D4860
	float GetFloat(const char* name, float defaultValue);  // 0x006D48F0

	unsigned int m_cellCount; // +0x0
	unsigned int m_nameHash; // +0x4
	char m_name[64]; // +0x8
	ColumnCell m_cells[1]; // +0x48
};
