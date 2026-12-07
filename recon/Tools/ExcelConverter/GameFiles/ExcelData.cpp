// The file reads a game-data blob exported from spreadsheets: ExcelData -> Worksheet -> Column,
// where a Column is a list of (name hash, cell type, value) cells.
// FruitMachineChallengeInfo::Populate; it is reconstructed in GameDatabase.cpp)
// InitHashes() is inlined before every FixupData; the function the map called InitHashes is GameManager::StatsInit.
// Its cell type names ("float", "string", "int", "uint") give
// ExcelData::Hash_Float, Hash_String, Hash_Int and Hash_Uint.
// Identifiers that are not from the matched symbols are
// descriptive guesses: Hash, ColumnCell and its members, m_cellCount,
// m_nameHash, m_columnCount, m_base, m_worksheetCount, m_worksheets and the
// parameter names.
#include "SlMemory/Common/SlMemory.h"
#include "ExcelData.inl"
#include "Column.h"
#include "ExcelData.h"
#include "Worksheet.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"

// the four cell type ids: the hashes of the type names (InitHashes)
unsigned int ExcelData::Hash_Float;                  // 0x00BD0144
unsigned int ExcelData::Hash_String;                 // 0x00BD0148
unsigned int ExcelData::Hash_Int;                    // 0x00BD014C
unsigned int ExcelData::Hash_Uint;                   // 0x00BD0150

unsigned int Column::GetUint(unsigned int hash, unsigned int defaultValue)
{
	const ColumnCell* cell = FindColumnCell(this, hash);
	return cell != 0 ? cell->m_uint : defaultValue;
}

float Column::GetFloat(unsigned int hash, float defaultValue)
{
	const ColumnCell* cell = FindColumnCell(this, hash);
	return cell != 0 ? cell->m_float : defaultValue;
}

unsigned int Column::GetCellType(unsigned int hash)
{
	const ColumnCell* cell = FindColumnCell(this, hash);
	return cell != 0 ? cell->m_type : 0;
}

int Column::GetInt(const char* name, int defaultValue)
{
	const ColumnCell* cell = FindColumnCell(this, Hash(name));
	return cell != 0 ? cell->m_int : defaultValue;
}

const char* Column::GetString(const char* name, const char* defaultValue)
{
	const ColumnCell* cell = FindColumnCell(this, Hash(name));
	return cell != 0 ? cell->m_string : defaultValue;
}

float Column::GetFloat(const char* name, float defaultValue)
{
	const ColumnCell* cell = FindColumnCell(this, Hash(name));
	return cell != 0 ? cell->m_float : defaultValue;
}

Column* Worksheet::GetColumnByName(unsigned int hash)
{
	for (unsigned int i = 0; i < m_columnCount; ++i)
	{
		if (m_columns[i]->m_nameHash == hash)
		{
			return m_columns[i];
		}
	}
	return 0;
}

Column* Worksheet::GetColumnByName(const char* name)
{
	return GetColumnByName(Hash(name));
}

Column* Worksheet::GetColumnByIndex(unsigned int index)
{
	if (index < m_columnCount)
	{
		return m_columns[index];
	}
	return 0;
}

// nothing is freed: the data blob belongs to the resource that loaded it (out of line)
ExcelData::~ExcelData()
{
}

void ExcelData::FixupData()
{
	ExcelDataHeader* const header = m_base;
	if (header == 0)
	{
		return;
	}
	m_worksheetCount = header->m_worksheetCount;
	m_worksheets = header->m_worksheets;

	for (unsigned int s = 0; s < m_worksheetCount; ++s)
	{
		m_worksheets[s] = reinterpret_cast<Worksheet*>(reinterpret_cast<unsigned int>(m_worksheets[s]) + reinterpret_cast<unsigned int>(m_base));
		FixupWorksheet(m_base, m_worksheets[s]);
	}
}

Worksheet* ExcelData::GetWorksheet(unsigned int hash)
{
	for (unsigned int i = 0; i < m_worksheetCount; ++i)
	{
		if (m_worksheets[i]->m_nameHash == hash)
		{
			return m_worksheets[i];
		}
	}
	return 0;
}

Worksheet* ExcelData::GetWorksheet(const char* name)
{
	return GetWorksheet(Hash(name));
}

// the worksheet at an index, none past the end
Worksheet* ExcelData::GetWorksheetByIndex(unsigned int index)
{
	if (index < m_worksheetCount)
	{
		return m_worksheets[index];
	}
	return 0;
}

// the out-of-line copy of the loaders' inline: attach the data and fix up its pointers
void ExcelData::Load(void* data)
{
	InitHashes();
	m_base = static_cast<ExcelDataHeader*>(data);
	FixupData();
}

void ExcelData::FixupWorksheet(ExcelDataHeader* base, Worksheet* sheet)
{
	// the blob's offsets are relative to its start
	const unsigned int columnCount = sheet->m_columnCount;
	for (unsigned int c = 0; c < columnCount; ++c)
	{
		sheet->m_columns[c] = reinterpret_cast<Column*>(reinterpret_cast<unsigned int>(sheet->m_columns[c]) + reinterpret_cast<unsigned int>(base));
		Column* const column = sheet->m_columns[c];
		const unsigned int cellCount = column->m_cellCount;
		for (unsigned int i = 0; i < cellCount; ++i)
		{
			const int type = static_cast<int>(column->m_cells[i].m_type);
			if (type != Hash_Float && type != Hash_Int && type != Hash_Uint && type == Hash_String)
			{
				column->m_cells[i].m_uint += reinterpret_cast<unsigned int>(base);
			}
		}
	}
}
