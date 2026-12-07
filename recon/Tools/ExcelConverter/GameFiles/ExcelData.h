#pragma once
#include "ColumnCell.h"

class ExcelData
{
public:
    void InitHashes();
    void FixupWorksheet(ExcelDataHeader* base, Worksheet* sheet);
    ~ExcelData();
    ExcelData();
    static unsigned int Hash_Float; // 0x00BD0144
    static unsigned int Hash_String; // 0x00BD0148
    static unsigned int Hash_Int; // 0x00BD014C
    static unsigned int Hash_Uint; // 0x00BD0150
    // ExcelData();  // 0x00682B30
    void FixupData();  // 0x006D4A00 [callgraph3]
    Worksheet * GetWorksheet(unsigned int);  // 0x006D4AA0 [callgraph3]
    Worksheet * GetWorksheet(const char*);  // 0x006D4AE0 [callgraph3]
    Worksheet * GetWorksheetByIndex(unsigned int);  // 0x006D4B20
    void Load(void*);  // 0x006DA3D0

    ExcelDataHeader * m_base; // +0x0
    int m_unknown4; // +0x4
    unsigned int m_worksheetCount; // +0x8
    Worksheet ** m_worksheets; // +0xC
};
