// Parameter lists and every local name are descriptive
// guesses.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriUtfRtv.h"
#include <string.h>

extern "C"
{
	const char* g_criUtfRtv_VersionString;                          // 0x00CDCA08
}

extern "C"
{
	// a retriever set up over a UTF table: its IFF header ('@UTF' and its size), the table header
	// (the rows, strings and data, the fields, a row's size, the records), then each field with its
	// offset in a row (the sizes of the per-record fields before it); no index tables
	CriUtfRtv* criUtfRtv_SetupMembers(CriUtfRtv* utf, void* allocation, unsigned int, CriUtfField* fields, void* tableAllocation, const unsigned char* data, unsigned int size, const CriUtfHeap* heap, int type)
	{
		g_criUtfRtv_VersionString = "\nCRI UTF Retriever/PCx86 Ver.0.95.01 Build:Mar 12 2009 21:35:29\n\0Append: MSC1400\n";
		memset(utf, 0, 0x60);
		utf->m_allocation = allocation;
		utf->m_tableAllocation = tableAllocation;
		utf->m_heapCopy = *heap;
		utf->m_heap = &utf->m_heapCopy;
		utf->m_type = type;
		unsigned int iff[2];
		const unsigned char* at = data + criUtf_GetIffHeader(data, iff);
		const char* message;
		if (iff[0] == 0x40555446)
		{
			if (iff[1] + 8 <= size)
			{
				utf->m_tableSize = iff[1];
				utf->m_table = at;
				CriUtfHeader header;
				at += criUtf_GetHeader(at, &header);
				const unsigned char* const table = utf->m_table;
				utf->m_data = table + header.m_dataOffset;
				utf->m_strings = reinterpret_cast<const char*>(table + header.m_stringsOffset);
				utf->m_rowSize = header.m_rowSize;
				utf->m_recordCount = header.m_recordCount;
				utf->m_name = reinterpret_cast<const char*>(table + header.m_stringsOffset + header.m_nameOffset);
				utf->m_rows = table + header.m_rowsOffset;
				const short count = static_cast<short>(header.m_fieldCount);
				utf->m_fieldCount = count;
				utf->m_fields = fields;
				if (fields == 0)
				{
					criErr_NotifyGeneric(0, "E06100302", -3);
					return 0;
				}
				unsigned int number = 0;
				if (count != 0)
				{
					do
					{
						at += criUtfRtv_GetField(utf, at, &utf->m_fields[number]);
						const CriUtfField* field = utf->m_fields;
						short position = 0;
						for (unsigned int i = number; i != 0; --i)
						{
							if (field->m_perRecord != 0)
							{
								position = static_cast<short>(position + criUtf_GetTypeSize(field->m_type));
							}
							++field;
						}
						utf->m_fields[number].m_rowOffset = position;
						++number;
					} while (number < utf->m_fieldCount);
				}
				for (int i = 0; i < 4; ++i)
				{
					utf->m_indexes[i].m_field = -1;
					utf->m_indexes[i].m_table = 0;
				}
				return utf;
			}
			message = "E06100301:Size error.";
		}
		else
		{
			message = "E06100301:Invalid IFF header (mismatched four_cc).";
		}
		criErr_Notify(0, message);
		return 0;
	}
}  // extern "C"
