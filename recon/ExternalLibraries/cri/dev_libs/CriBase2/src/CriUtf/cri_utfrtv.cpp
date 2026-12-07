// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists. criutfrtv_ReadValue takes its arguments in registers in
// the original (whole-program optimisation); here they are ordinary parameters.
//
// A retriever (0x60 bytes): the heap, the table (+0x14 / +0x18), its rows (+0x24), strings
// (+0x1C), data (+0x20), the fields (+0x2C count, +0x34 0x20 bytes each), a row's size (+0x2E),
// the records (+0x30). A field: its type, its name, a constant value (+0x8), stored per record
// (+0x9), its offset in a row (+0xA), the constant value (+0x10: type, value at +0x18).
// The table is big-endian.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriUtfRtv.h"
#include <string.h>

extern "C"
{
	void criutfrtv_ReadValue(unsigned int type, const unsigned char* data, const CriUtfRtv* utf, CriUtfValue* value);
}

extern "C"
{
	// the number of the field of the name given, or -1
	int criUtfRtv_ConvFieldNameToNo(const CriUtfRtv* utf, const char* name)
	{
		int field;
		for (field = 0; field < utf->m_fieldCount; ++field)
		{
			if (strcmp(name, utf->m_fields[field].m_name) == 0)
			{
				break;
			}
		}
		if (field == utf->m_fieldCount)
		{
			field = -1;
		}
		return field;
	}

	int criUtfRtv_GetNumRecord(const CriUtfRtv* utf)
	{
		return static_cast<int>(utf->m_recordCount);
	}

	// a field of a record as an unsigned 32-bit value (8, 16 or 32-bit types): from the record, else
	// the field's constant
	unsigned int criUtfRtv_GetDataUint32(const CriUtfRtv* utf, unsigned int record, int number)
	{
		const CriUtfField* const field = &utf->m_fields[number];
		const int type = static_cast<int>(field->m_type);
		if (field->m_perRecord == 0 || utf->m_recordCount <= record)
		{
			if (field->m_hasConstant != 0 && type >= 0)
			{
				if (type <= 1)
				{
					return field->m_constant.m_u8;
				}
				if (type <= 3)
				{
					return field->m_constant.m_u16;
				}
				if (type <= 5)
				{
					return field->m_constant.m_u32;
				}
			}
		}
		else
		{
			const unsigned char* const data = utf->m_rows + utf->m_rowSize * record + field->m_rowOffset;
			if (type >= 0)
			{
				if (type <= 1)
				{
					return data[0];
				}
				if (type <= 3)
				{
					return data[0] << 8 | data[1];
				}
				if (type <= 5)
				{
					return ((data[0] << 8 | data[1]) << 8 | data[2]) << 8 | data[3];
				}
			}
		}
		return 0;
	}

	// a field of a record as an unsigned 64-bit value
	unsigned __int64 criUtfRtv_GetDataUint64(const CriUtfRtv* utf, unsigned int record, int number)
	{
		const CriUtfField* const field = &utf->m_fields[number];
		if (field->m_perRecord != 0 && record < utf->m_recordCount)
		{
			const unsigned char* const data = utf->m_rows + utf->m_rowSize * record + field->m_rowOffset;
			return static_cast<unsigned __int64>(static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3])) << 32 | static_cast<unsigned int>(data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]);
		}
		if (field->m_hasConstant != 0)
		{
			return field->m_constant.m_u64;
		}
		return 0;
	}

	unsigned int criUtfRtv_GetDataUint32Fn(const CriUtfRtv* utf, unsigned int record, const char* name)
	{
		const int field = criUtfRtv_ConvFieldNameToNo(utf, name);
		if (field < 0)
		{
			return 0;
		}
		return criUtfRtv_GetDataUint32(utf, record, field);
	}

	// a value of the type read from the table (strings and data as pointers into the table)
	void criutfrtv_ReadValue(unsigned int type, const unsigned char* data, const CriUtfRtv* utf, CriUtfValue* value)
	{
		value->m_type = static_cast<unsigned char>(type);
		switch (type)
		{
		case 0:
		case 1:
			value->m_u8 = data[0];
			break;
		case 2:
		case 3:
			value->m_u16 = static_cast<unsigned short>(data[0] << 8 | data[1]);
			break;
		case 4:
		case 5:
			value->m_u32 = static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]);
			break;
		case 6:
		case 7:
			value->m_low = static_cast<unsigned int>(data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]);
			value->m_high = static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]);
			break;
		case 8:
			value->m_u32 = static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]);
			break;
		case 9:
			value->m_u64 = static_cast<unsigned __int64>(static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3])) << 32 | static_cast<unsigned int>(data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]);
			break;
		case 10:
		{
			const int offset = static_cast<int>(static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]));
			if (offset == 0)
			{
				value->m_string = 0;
			}
			else
			{
				value->m_string = utf->m_strings + offset;
			}
			break;
		}
		case 0xB:
			value->m_bytes = utf->m_data + static_cast<int>(static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]));
			value->m_byteCount = static_cast<unsigned int>(data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]);
			break;
		}
	}

	// a field of a record as a value (16 bytes): from the record, else the field's constant
	int criUtfRtv_GetData(const CriUtfRtv* utf, unsigned int record, int number, CriUtfValue* value)
	{
		const CriUtfField* const field = &utf->m_fields[number];
		if (field->m_perRecord == 0 || utf->m_recordCount <= record)
		{
			*value = field->m_constant;
		}
		else
		{
			criutfrtv_ReadValue(field->m_type, utf->m_rows + utf->m_rowSize * record + field->m_rowOffset, utf, value);
		}
		return 1;
	}

	// a field's description from the table's header: its type and flags, its name, its constant;
	// the bytes read
	int criUtfRtv_GetField(const CriUtfRtv* utf, const unsigned char* data, CriUtfField* field)
	{
		const unsigned char flags = data[0];
		field->m_type = flags & 0xF;
		const unsigned char* at = data + 1;
		field->m_hasConstant = flags >> 5 & 1;
		if ((flags & 0x10) == 0)
		{
			field->m_name = 0;
		}
		else
		{
			const int offset = static_cast<int>(static_cast<unsigned int>(at[0] << 24 | at[1] << 16 | at[2] << 8 | at[3]));
			const char* name;
			if (offset == 0)
			{
				name = 0;
			}
			else
			{
				name = utf->m_strings + offset;
			}
			field->m_name = name;
			at += criUtf_GetTypeSize(10);
		}
		if ((flags >> 5 & 1) == 0)
		{
			field->m_constant.m_low = 0;
			field->m_constant.m_high = 0;
			field->m_constant.m_type = 0xFF;
		}
		else
		{
			criutfrtv_ReadValue(field->m_type, at, utf, &field->m_constant);
			at += criUtf_GetTypeSize(field->m_type);
		}
		field->m_perRecord = flags >> 6 & 1;
		return static_cast<int>(at - data);
	}
}  // extern "C"
