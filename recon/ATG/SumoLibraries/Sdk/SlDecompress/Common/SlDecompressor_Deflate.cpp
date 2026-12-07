// The deflate decompressor: zlib's inflate into the output buffer, or through a 16 KB window of
// its own when the output is written piecewise.
#include "SlDecompressorClasses.h"
#include "SlDecompressAllocator.h"
#include "zlib.h"
#include <string.h>

namespace
{
	const unsigned int kWindowSize = 0x4000;
}

// zlib's allocation hooks: the decompressor's allocator at its alignment
voidpf SlDecompressor_ZlibAlloc(voidpf opaque, uInt items, uInt size)
{
	return g_SlDecompressAllocator.m_pAllocHigh(items * size, 1u << static_cast<SlDecompressor_Base*>(opaque)->m_alignmentLog2);
}

void SlDecompressor_ZlibFree(voidpf, voidpf address)
{
	g_SlDecompressAllocator.m_pFree(address);
}

SlDecompressor_Deflate::SlDecompressor_Deflate()
{
	m_state = kState_Idle;
	m_pWindow = 0;
}

// Ending an inflate: cut short (0x16) or not finished (state 2) with the whole limit out (0x14)
// fail; a running inflate is ended (0x15 when that fails first).

int SlDecompressor_Deflate::End(bool cutShort)
{
	int result = 0;
	if (cutShort)
	{
		result = 0x16;
	}
	else if (m_state != kState_Done || m_written != m_limit)
	{
		result = 0x14;
	}
	if (m_state != kState_Idle)
	{
		if (inflateEnd(&m_stream) != Z_OK && result == 0)
		{
			result = 0x15;
		}
		m_state = kState_Idle;
	}
	return result;
}

// an inflate still running is ended, the window freed
SlDecompressor_Deflate::~SlDecompressor_Deflate()
{
	if (m_state != kState_Idle)
	{
		inflateEnd(&m_stream);
		m_state = kState_Idle;
	}
	if (m_pWindow != 0)
	{
		g_SlDecompressAllocator.m_pFree(m_pWindow);
	}
}

// starting an inflate: once only (a second start fails, state 3, error 10); with a writer the
// output goes through a 16 KB window of its own, otherwise straight into the output buffer;
// a window that cannot be had (0xE9) or an inflate that will not start (0xB) fail the decompressor
int SlDecompressor_Deflate::Begin()
{
	if (m_state != kState_Idle)
	{
		m_state = kState_Failed;
		return 10;
	}
	m_stream.next_in = 0;
	m_stream.avail_in = 0;
	m_stream.zalloc = SlDecompressor_ZlibAlloc;
	m_stream.zfree = SlDecompressor_ZlibFree;
	m_stream.opaque = this;
	if (m_pWriter == 0)
	{
		if (m_pWindow != 0)
		{
			g_SlDecompressAllocator.m_pFree(m_pWindow);
			m_pWindow = 0;
		}
	}
	else if (m_pWindow == 0)
	{
		m_pWindow = static_cast<unsigned char*>(g_SlDecompressAllocator.m_pAllocHigh(kWindowSize, 1u << m_alignmentLog2));
		if (m_pWindow == 0)
		{
			m_state = kState_Failed;
			return 0xE9;
		}
	}
	const int error = inflateInit(&m_stream);
	if (m_pWindow == 0)
	{
		m_stream.next_out = m_pBuffer;
		m_stream.avail_out = m_bufferSize;
	}
	else
	{
		m_stream.next_out = m_pWindow;
		m_stream.avail_out = kWindowSize;
		m_fill = 0;
	}
	if (error != Z_OK)
	{
		m_state = kState_Failed;
		return 0xB;
	}
	m_written = 0;
	m_state = kState_Running;
	return 0;
}

int SlDecompressor_Deflate::ProcessInput(const unsigned char* input, unsigned int size, bool last)
{
	if (m_state != kState_Running)
	{
		m_state = kState_Failed;
		return 0xC;
	}
	m_stream.next_in = const_cast<Bytef*>(input);
	m_stream.avail_in = size;
	int idleRounds = 0;
	for (;;)
	{
		const int status = inflate(&m_stream, Z_NO_FLUSH);
		if (m_stream.avail_out == 0 || status == Z_STREAM_END)
		{
			unsigned int produced = m_bufferSize - m_stream.avail_out;
			const unsigned char* from = m_pWindow;
			bool flushProduced = true;
			if (from != 0)
			{
				unsigned char* to = m_pBuffer + m_fill;
				unsigned int left = kWindowSize - m_stream.avail_out;
				m_stream.next_out = m_pWindow;
				m_stream.avail_out = kWindowSize;
				while (left != 0)
				{
					unsigned int piece = m_bufferSize - m_fill;
					if (left < piece)
					{
						piece = left;
					}
					if (piece == 0)
					{
						if (m_singlePiece != 0)
						{
							m_state = kState_Failed;
							return 0xE6;
						}
						if (m_pFlush == 0)
						{
							m_state = kState_Failed;
							return 0xF;
						}
						m_written += m_fill;
						const int error = m_pFlush(m_pContext, this, m_bufferSize, m_limit <= m_written);
						if (m_bufferSize == 0)
						{
							m_state = kState_Failed;
							return error == 0 ? 0xE7 : error;
						}
						if (error != 0)
						{
							m_state = kState_Failed;
							return error;
						}
						to = m_pBuffer;
						m_fill = 0;
						continue;
					}
					const WriterFn writer = m_pWriter;
					if (writer == 0)
					{
						memcpy(to, from, piece);
					}
					else
					{
						const int error = writer(m_pContext, to, from, piece);
						if (error != 0)
						{
							m_state = kState_Failed;
							return error;
						}
					}
					m_fill += piece;
					left -= piece;
					to += piece;
					from += piece;
				}
				flushProduced = status == Z_STREAM_END;
				produced = m_fill;
			}
			if (flushProduced)
			{
				if (produced != 0)
				{
					if (m_singlePiece == 0)
					{
						if (m_pFlush == 0)
						{
							m_state = kState_Failed;
							return 0xF;
						}
						m_written += produced;
						const int error = m_pFlush(m_pContext, this, produced, m_limit <= m_written);
						if (error != 0)
						{
							m_state = kState_Failed;
							return error;
						}
						if (m_pWindow == 0)
						{
							m_stream.next_out = m_pBuffer;
							m_stream.avail_out = m_bufferSize;
						}
					}
					else
					{
						if (m_limit <= m_written)
						{
							m_state = kState_Failed;
							return 0x10;
						}
						m_written += produced;
						if (m_pFlush != 0)
						{
							const int error = m_pFlush(m_pContext, this, produced, true);
							if (error != 0)
							{
								m_state = kState_Failed;
								return error;
							}
						}
						if (m_pWindow == 0)
						{
							m_stream.next_out = 0;
							m_stream.avail_out = 0;
						}
					}
				}
				if (status == Z_STREAM_END)
				{
					m_state = kState_Done;
					return 0;
				}
			}
		}
		if (status != Z_OK)
		{
			return 0x13;
		}
		if (m_stream.avail_in == 0)
		{
			if (!last)
			{
				return 0;
			}
			if (++idleRounds >= 3)
			{
				return 0x12;
			}
		}
	}
}
