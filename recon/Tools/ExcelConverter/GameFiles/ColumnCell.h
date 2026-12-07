#pragma once
// Hand-written. One cell of a game-data spreadsheet column (Column, 12 bytes each;
// Tools/ExcelConverter/GameFiles/ExcelData.cpp): the hash of its row name, the hash of its type
// name ("float", "string", "int" or "uint", ExcelData::Hash_*) and its value. A string cell holds
// an offset from the data blob's start until ExcelData::FixupData adds the blob's
// address. The generated header of Column includes this one (docs/Overrides.csv: include).
// Layout from Column::GetUint and FixupData. Names guessed. Not verified against
// the running game.

struct ColumnCell
{
	unsigned int m_hash;            // +0x00
	unsigned int m_type;            // +0x04
	union                           // +0x08
	{
		unsigned int m_uint;
		int m_int;
		float m_float;
		const char* m_string;       // a text cell (an offset fixed up to a pointer)
	};
};

// the start of an ExcelData blob: the worksheet count and the offsets (pointers once fixed up)
// of the worksheets
class Worksheet;

struct ExcelDataHeader
{
	unsigned int m_version;         // +0x00 not read
	unsigned int m_worksheetCount;  // +0x04
	Worksheet* m_worksheets[1];   // +0x08 m_worksheetCount of them
};
