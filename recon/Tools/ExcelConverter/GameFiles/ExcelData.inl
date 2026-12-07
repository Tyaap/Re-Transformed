#pragma once
// Hand-written. ExcelData::InitHashes is inlined everywhere on the PC (no out-of-line copy: 0x00675550,
// which the map once named so, is GameManager::StatsInit): the four cell type ids are the hashes of
// the type names. Files that load spreadsheets include this.
#include "Column.h"
#include "ExcelData.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"

inline void ExcelData::InitHashes()
{
	Hash_Float = Hash("float");
	Hash_String = Hash("string");
	Hash_Int = Hash("int");
	Hash_Uint = Hash("uint");
}

// an empty spreadsheet (inlined where one is made; the out-of-line copy 0x00682B30 is what the
// workbook arrays' vector constructors call); nothing is freed
inline ExcelData::ExcelData()
{
	m_base = 0;
	m_unknown4 = 0;
	m_worksheetCount = 0;
	m_worksheets = 0;
	InitHashes();
}

// ExcelData::~ExcelData is out of line (ExcelData.cpp): the workbooks' atexit destructors call it
// (0x0075B850, the folded empty function)

// the cell of a column whose name hash is the one given (0 when none); inlined into the column
// getters and the loaders that walk a column's numbered cells (DatabaseGroup::Populate 0x006D4B40)
inline ColumnCell* FindColumnCell(Column* column, unsigned int hash)
{
	ColumnCell* const cells = column->m_cells;
	for (unsigned int i = 0; i < column->m_cellCount; ++i)
	{
		if (cells[i].m_hash == hash)
		{
			return &cells[i];
		}
	}
	return 0;
}
