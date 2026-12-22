#pragma once
// The four cell type ids are the hashes of the type names. Files that load spreadsheets include this.
#include "Column.h"
#include "ExcelData.h"
#include "Libraries/DataConvert/Common/DataConvert.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"

inline void ExcelData::InitHashes()
{
	Hash_Float = Hash("float");
	Hash_String = Hash("string");
	Hash_Int = Hash("int");
	Hash_Uint = Hash("uint");
}

// an empty spreadsheet
inline ExcelData::ExcelData()
{
	m_base = 0;
	m_unknown4 = 0;
	m_worksheetCount = 0;
	m_worksheets = 0;
	InitHashes();
}

// attach the data blob and fix up its pointers
inline void ExcelData::Load(void* data)
{
	InitHashes();
	DataConvert::FreeTable(m_base);
	m_base = static_cast<ExcelDataHeader*>(DataConvert::OpenTable(data, Hash_String));
	FixupData();
}

// the cell of a column whose name hash is the one given (0 when none)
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
