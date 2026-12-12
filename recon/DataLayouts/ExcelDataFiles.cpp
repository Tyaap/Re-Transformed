// ExcelDataFiles.cpp: the data tables (.dat, .zat): ExcelData uses a table where it was loaded and turns its offsets into pointers.
// Changing one of these sizes or member offsets breaks reading that data.

#include <stddef.h>

#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ColumnCell.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"

// Tools/ExcelConverter/GameFiles/Column.h
static_assert(sizeof(Column) == 0x54, "layout of Column");
static_assert(offsetof(Column, m_cellCount) == 0x0, "layout of Column");
static_assert(offsetof(Column, m_nameHash) == 0x4, "layout of Column");
static_assert(offsetof(Column, m_name) == 0x8, "layout of Column");
static_assert(offsetof(Column, m_cells) == 0x48, "layout of Column");

// Tools/ExcelConverter/GameFiles/ColumnCell.h
static_assert(sizeof(ColumnCell) == 0xC, "layout of ColumnCell");
static_assert(offsetof(ColumnCell, m_hash) == 0x0, "layout of ColumnCell");
static_assert(offsetof(ColumnCell, m_type) == 0x4, "layout of ColumnCell");
static_assert(offsetof(ColumnCell, m_uint) == 0x8, "layout of ColumnCell");
static_assert(offsetof(ColumnCell, m_int) == 0x8, "layout of ColumnCell");
static_assert(offsetof(ColumnCell, m_float) == 0x8, "layout of ColumnCell");
static_assert(offsetof(ColumnCell, m_string) == 0x8, "layout of ColumnCell");
static_assert(sizeof(ExcelDataHeader) == 0xC, "layout of ExcelDataHeader");
static_assert(offsetof(ExcelDataHeader, m_version) == 0x0, "layout of ExcelDataHeader");
static_assert(offsetof(ExcelDataHeader, m_worksheetCount) == 0x4, "layout of ExcelDataHeader");
static_assert(offsetof(ExcelDataHeader, m_worksheets) == 0x8, "layout of ExcelDataHeader");

// Tools/ExcelConverter/GameFiles/Worksheet.h
static_assert(sizeof(Worksheet) == 0x4C, "layout of Worksheet");
static_assert(offsetof(Worksheet, m_nameHash) == 0x0, "layout of Worksheet");
static_assert(offsetof(Worksheet, m_name) == 0x4, "layout of Worksheet");
static_assert(offsetof(Worksheet, m_columnCount) == 0x44, "layout of Worksheet");
static_assert(offsetof(Worksheet, m_columns) == 0x48, "layout of Worksheet");
