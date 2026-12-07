// The copy decompressor: its input copied straight through into the output buffer.
#include "SlDecompressorClasses.h"
#include "SlDecompressAllocator.h"
#include <string.h>

// Starting a copy points the write at the output buffer with all of it free; ending one that was
// cut short fails (0xD), else the part of the buffer written is flushed as the last piece, and
// anything other than exactly the limit written fails (0x59).
int SlDecompressor_Copy::Begin()
{
	m_pWrite = m_pBuffer;
	m_room = m_bufferSize;
	m_written = 0;
	return 0;
}

// copying input through: as much as fits in the current output buffer at a time (written with the
// writer when there is one), a full buffer flushed (the flush is told whether the limit was
// reached) and the next one started; more than the limit allows fails (0x58)
int SlDecompressor_Copy::ProcessInput(const unsigned char* input, unsigned int size, bool)
{
	for (;;)
	{
		if (size == 0)
		{
			return 0;
		}
		unsigned int piece = size;
		if (m_room < piece)
		{
			piece = m_room;
		}
		if (piece != 0)
		{
			if (m_limit < m_written + piece)
			{
				return 0x58;
			}
			const WriterFn writer = m_pWriter;
			if (writer == 0)
			{
				memcpy(m_pWrite, input, piece);
			}
			else
			{
				const int error = writer(m_pContext, m_pWrite, input, piece);
				if (error != 0)
				{
					return error;
				}
			}
			m_written += piece;
			m_pWrite += piece;
			m_room -= piece;
			input += piece;
			size -= piece;
			if (m_room != 0)
			{
				continue;
			}
		}
		const FlushFn flush = m_pFlush;
		if (flush == 0)
		{
			if (piece == 0)
			{
				return 0x58;
			}
			continue;
		}
		const int error = flush(m_pContext, this, m_bufferSize, m_limit <= m_written);
		if (error != 0)
		{
			return error;
		}
		m_pWrite = m_pBuffer;
		m_room = m_bufferSize;
	}
}

int SlDecompressor_Copy::End(bool cutShort)
{
	if (cutShort)
	{
		return 0xD;
	}
	const FlushFn flush = m_pFlush;
	if (m_room != m_bufferSize && flush != 0)
	{
		const int error = flush(m_pContext, this, m_bufferSize - m_room, true);
		if (error != 0)
		{
			return error;
		}
		m_pWrite = m_pBuffer;
		m_room = m_bufferSize;
	}
	return m_limit != m_written ? 0x59 : 0;
}
