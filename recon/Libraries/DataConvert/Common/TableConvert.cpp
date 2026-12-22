// Converts a data table (ExcelData): worksheets of columns of cells, each found by its offset from the table's start. Only the
// lists of offsets and the cells' values (a number or a text's offset) are wider in a 64-bit build.
#include "DataConvert.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include <malloc.h>
#include <stddef.h>
#include <string.h>
#include <vector>

namespace
{
	// the file's structures
	struct FileCell
	{
		unsigned int m_hash;
		unsigned int m_type;
		unsigned int m_value;
	};

	struct FileColumn
	{
		unsigned int m_cellCount;
		unsigned int m_nameHash;
		char m_name[64];
		FileCell m_cells[1];
	};

	struct FileWorksheet
	{
		unsigned int m_nameHash;
		char m_name[64];
		unsigned int m_columnCount;
		unsigned int m_columns[1];
	};

	struct FileHeader
	{
		unsigned int m_version;
		unsigned int m_worksheetCount;
		unsigned int m_worksheets[1];
	};

	// the converted table as it grows; places in it are offsets, as it moves
	class Block
	{
	public:
		size_t Add(size_t size)
		{
			const size_t start = (m_bytes.size() + 7) & ~static_cast<size_t>(7);
			m_bytes.resize(start + size, 0);
			return start;
		}
		template <class T> T* At(size_t offset) { return static_cast<T*>(static_cast<void*>(&m_bytes[offset])); }

		std::vector<unsigned char> m_bytes;
	};

	template <class T>
	T* AsPointer(size_t offset)
	{
		return reinterpret_cast<T*>(offset);
	}
}

void* DataConvert::ConvertTable(const void* data, unsigned int stringType)
{
	const char* const base = static_cast<const char*>(data);
	const FileHeader* const header = static_cast<const FileHeader*>(data);
	Block block;
	const size_t newHeader = block.Add(offsetof(ExcelDataHeader, m_worksheets) + header->m_worksheetCount * sizeof(Worksheet*));
	block.At<ExcelDataHeader>(newHeader)->m_version = header->m_version;
	block.At<ExcelDataHeader>(newHeader)->m_worksheetCount = header->m_worksheetCount;
	for (unsigned int s = 0; s < header->m_worksheetCount; ++s)
	{
		const FileWorksheet* const sheet = reinterpret_cast<const FileWorksheet*>(base + header->m_worksheets[s]);
		const size_t newSheet = block.Add(offsetof(Worksheet, m_columns) + sheet->m_columnCount * sizeof(Column*));
		block.At<ExcelDataHeader>(newHeader)->m_worksheets[s] = AsPointer<Worksheet>(newSheet);
		memcpy(block.At<Worksheet>(newSheet), sheet, offsetof(FileWorksheet, m_columns));
		static_assert(offsetof(Worksheet, m_columnCount) == offsetof(FileWorksheet, m_columnCount), "the same up to the offsets");
		for (unsigned int c = 0; c < sheet->m_columnCount; ++c)
		{
			const FileColumn* const column = reinterpret_cast<const FileColumn*>(base + sheet->m_columns[c]);
			const size_t newColumn = block.Add(offsetof(Column, m_cells) + column->m_cellCount * sizeof(ColumnCell));
			block.At<Worksheet>(newSheet)->m_columns[c] = AsPointer<Column>(newColumn);
			memcpy(block.At<Column>(newColumn), column, offsetof(FileColumn, m_cells));
			static_assert(offsetof(Column, m_cells) == offsetof(FileColumn, m_cells), "the same up to the cells");
			for (unsigned int i = 0; i < column->m_cellCount; ++i)
			{
				const FileCell& cell = column->m_cells[i];
				unsigned int value = cell.m_value;
				if (cell.m_type == stringType)
				{
					const size_t length = strlen(base + cell.m_value) + 1;
					value = static_cast<unsigned int>(block.Add(length));
					memcpy(block.At<char>(value), base + cell.m_value, length);
				}
				ColumnCell& newCell = block.At<Column>(newColumn)->m_cells[i];
				newCell.m_hash = cell.m_hash;
				newCell.m_type = cell.m_type;
				newCell.m_uint = value;
			}
		}
	}
	void* const table = _aligned_malloc(block.m_bytes.size(), 16);
	if (table != 0)
	{
		memcpy(table, &block.m_bytes[0], block.m_bytes.size());
	}
	return table;
}
