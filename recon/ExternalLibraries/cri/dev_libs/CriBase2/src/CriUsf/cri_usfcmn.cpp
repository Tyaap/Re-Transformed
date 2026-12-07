// Parameter lists are descriptive guesses.
//
// A USF chunk (big-endian): its ID, its size (after these 8 bytes), +0x9 the header's size,
// +0xA the padding at its end, +0xC the channel, +0xF the type (low 2 bits), then four words.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriUsfHeader.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriUtf/CriUtfRtv.h"

extern "C"
{
	int criUsfCmn_GetChunkIdAndSIze(const unsigned char* data, unsigned int len, unsigned int* id, unsigned int* size)
	{
		if (len < 0x10)
		{
			*id = 0;
			*size = 0;
			return 0;
		}
		*id = static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]);
		*size = static_cast<unsigned int>(data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]);
		return 1;
	}

	int criUsfCmn_GetHeaderSize(const unsigned char* data, unsigned int len, unsigned char* size)
	{
		if (len < 0x10)
		{
			return 0;
		}
		*size = data[9];
		return 1;
	}

	int criUsfCmn_GetPaddingSize(const unsigned char* data, unsigned int len, unsigned short* size)
	{
		if (len < 0x10)
		{
			return 0;
		}
		*size = static_cast<unsigned short>(data[10] << 8 | data[0xB]);
		return 1;
	}

	// a chunk's header read (when the chunk holds it); the header's size
	unsigned int criUsfCmn_ParseUsfHeaderStd(const unsigned char* data, unsigned int len, CriUsfHeader* header)
	{
		unsigned char size;
		criUsfCmn_GetHeaderSize(data, len, &size);
		unsigned int result;
		if (size == 0 || (result = size, len < result))
		{
			result = 0;
		}
		else
		{
			// the fields read in turn, big endian
			const unsigned char* cursor = data;
			header->m_id = static_cast<unsigned int>(cursor[0] << 24 | cursor[1] << 16 | cursor[2] << 8 | cursor[3]);
			cursor += 4;
			header->m_size = static_cast<unsigned int>(cursor[0] << 24 | cursor[1] << 16 | cursor[2] << 8 | cursor[3]);
			cursor += 4;
			header->m_unknown8 = *cursor;
			++cursor;
			header->m_headerSize = *cursor;
			++cursor;
			header->m_padding = static_cast<unsigned short>(cursor[0] << 8 | cursor[1]);
			cursor += 2;
			header->m_channel = *cursor;
			++cursor;
			header->m_unknownD = *cursor;
			++cursor;
			header->m_unknownE = *cursor;
			++cursor;
			header->m_type = *cursor & 3;
			header->m_unknown10 = *cursor >> 4;
			++cursor;
			header->m_time = static_cast<unsigned int>(cursor[0] << 24 | cursor[1] << 16 | cursor[2] << 8 | cursor[3]);
			cursor += 4;
			header->m_timeUnit = static_cast<unsigned int>(cursor[0] << 24 | cursor[1] << 16 | cursor[2] << 8 | cursor[3]);
			cursor += 4;
			header->m_unknown1C = static_cast<unsigned int>(cursor[0] << 24 | cursor[1] << 16 | cursor[2] << 8 | cursor[3]);
			cursor += 4;
			header->m_unknown20 = static_cast<unsigned int>(cursor[0] << 24 | cursor[1] << 16 | cursor[2] << 8 | cursor[3]);
		}
		return result;
	}

	// a chunk's contents (after its header) and their size (less the padding)
	unsigned char* criUsfCmn_GetContents(unsigned char* data, unsigned int len, int* size)
	{
		*size = 0;
		unsigned int id;
		unsigned int chunk;
		unsigned char header;
		unsigned short padding;
		if (criUsfCmn_GetChunkIdAndSIze(data, len, &id, &chunk) != 0 && criUsfCmn_GetHeaderSize(data, len, &header) != 0 && criUsfCmn_GetPaddingSize(data, len, &padding) != 0)
		{
			*size = static_cast<int>(chunk - padding - header);
			return data + header + 8;
		}
		return 0;
	}

	// a UTF table's IFF header: its four-character code and size
	int criUtf_GetIffHeader(const unsigned char* data, unsigned int* header)
	{
		header[0] = static_cast<unsigned int>(data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]);
		header[1] = static_cast<unsigned int>(data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]);
		return 8;
	}

	// a UTF table's header (0x18 bytes)
	int criUtf_GetHeader(const unsigned char* data, CriUtfHeader* header)
	{
		header->m_unknown0 = data[0];
		header->m_unknown1 = data[1];
		header->m_rowsOffset = static_cast<unsigned short>(data[2] << 8 | data[3]);
		header->m_stringsOffset = static_cast<unsigned int>(data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]);
		header->m_dataOffset = static_cast<unsigned int>(data[8] << 24 | data[9] << 16 | data[10] << 8 | data[0xB]);
		header->m_nameOffset = static_cast<unsigned int>(data[0xC] << 24 | data[0xD] << 16 | data[0xE] << 8 | data[0xF]);
		header->m_fieldCount = static_cast<unsigned short>(data[0x10] << 8 | data[0x11]);
		header->m_rowSize = static_cast<unsigned short>(data[0x12] << 8 | data[0x13]);
		header->m_recordCount = static_cast<unsigned int>(data[0x14] << 24 | data[0x15] << 16 | data[0x16] << 8 | data[0x17]);
		return 0x18;
	}
}  // extern "C"
