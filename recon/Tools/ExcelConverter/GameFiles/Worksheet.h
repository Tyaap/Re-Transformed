#pragma once

class Column;

class Worksheet
{
public:
    Column * GetColumnByName(unsigned int);  // 0x006D4950
    Column * GetColumnByName(const char*);  // 0x006D4990
    Column * GetColumnByIndex(unsigned int);  // 0x006D49E0 [callgraph3]

    unsigned int m_nameHash; // +0x0
    char m_name[64]; // +0x4
    unsigned int m_columnCount; // +0x44
    Column * m_columns[1]; // +0x48
};
