#pragma once
// Hand-written (docs/Overrides.csv: hand). The decompress library's decompressors: the base (0x38 bytes with the copy
// decompressor's members), the copy decompressor and the deflate one (0x78 bytes: zlib's inflate).
// Known: the vtables (base: four _purecall functions and the deleting destructor; copy; deflate), the sizes (Allocate), the
// members the constructors, Begin / ProcessInput / End and the demux's Dispatch use, the reference count the demux releases
// them by. Assumed: every member name and the name of one function (both decompressors return their bytes written there).
#include "SlMemory/Common/SlMemory.h"
#include "SlDecompressAllocator.h"
#include "zlib.h"
#include <windows.h>

class SlDecompressor_Base
{
public:
	// writes a piece of output (to the context's memory); none: a plain copy
	typedef int (*WriterFn)(void* context, unsigned char* to, const unsigned char* from, unsigned int size);
	// takes a full output buffer (last: the limit is reached)
	typedef int (*FlushFn)(void* context, SlDecompressor_Base* decompressor, unsigned int size, bool last);

	SlDecompressor_Base()
	{
		InterlockedExchange(&m_refCount, 0);
		m_pWriter = 0;
		m_pFlush = 0;
		m_pBuffer = 0;
		m_pContext = 0;
		m_bufferSize = 0;
		m_baseOffset = 0;
		m_limit = 0;
		m_unknown24 = 0;
		m_singlePiece = 1;
		m_alignmentLog2 = 5;
		InterlockedExchange(&m_refCount, 1);
	}
	virtual int Begin() = 0;
	virtual int ProcessInput(const unsigned char* input, unsigned int size, bool last) = 0;
	virtual int End(bool cutShort) = 0;
	virtual unsigned int GetBytesWritten() const = 0;
	virtual ~SlDecompressor_Base();                                 // 0x0041A3E0 (deleting 0x0041A3F0)

	// the deleting destructor frees through the global allocator
	static void operator delete(void* memory)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(memory, 0);
	}

	static SlDecompressor_Base* Allocate(unsigned char kind);    // 0x0041A480
	// the memory back to the library's allocator (no PC copy: in line in the demux)
	static void Delete(SlDecompressor_Base* decompressor)
	{
		g_SlDecompressAllocator.m_pFree(decompressor);
	}

	WriterFn m_pWriter;                     // +0x04
	FlushFn m_pFlush;                       // +0x08
	void* m_pContext;                       // +0x0C the writer's and the flush's context
	unsigned char* m_pBuffer;               // +0x10 the output buffer
	unsigned int m_bufferSize;              // +0x14
	unsigned int m_baseOffset;              // +0x18 where the output starts in its file
	unsigned int m_limit;                   // +0x1C the most it may write in all
	unsigned int m_alignmentLog2;           // +0x20 its buffers' alignment (5)
	unsigned char m_unknown24;                // +0x24
	unsigned char m_singlePiece;            // +0x25 the output is one piece (no flush mid-way)
	unsigned char m_pad26[2];               // +0x26
	long volatile m_refCount;               // +0x28
};

// copies its input straight through
class SlDecompressor_Copy : public SlDecompressor_Base
{
public:
	SlDecompressor_Copy();                                          // 0x0041A430
	virtual int Begin();                                            // 0x0041A9E0
	virtual int ProcessInput(const unsigned char* input, unsigned int size, bool last);   // 0x0041AA00
	virtual int End(bool cutShort);                                 // 0x0041AAC0
	virtual unsigned int GetBytesWritten() const { return m_written; }

	unsigned char* m_pWrite;                // +0x2C
	unsigned int m_room;                    // +0x30 left in the output buffer
	unsigned int m_written;                 // +0x34
};

// zlib's inflate; with a writer the output goes through a 16 KB window of its own
class SlDecompressor_Deflate : public SlDecompressor_Base
{
public:
	SlDecompressor_Deflate();                                       // 0x0041A510
	virtual int Begin();                                            // 0x0041A630
	virtual int ProcessInput(const unsigned char* input, unsigned int size, bool last);   // 0x0041A710
	virtual int End(bool cutShort);                                 // 0x0041A980
	virtual unsigned int GetBytesWritten() const { return m_written; }
	virtual ~SlDecompressor_Deflate();   // deleting destructor

	// Guessed: the names (the member comment). The inflate, in m_state.
	enum
	{
		kState_Idle = 0,
		kState_Running = 1,
		kState_Done = 2,
		kState_Failed = 3
	};

	unsigned int m_written;                 // +0x2C the bytes out in all
	unsigned int m_fill;                    // +0x30 in the output buffer (through the window)
	unsigned int m_pad34;                   // +0x34
	int m_state;                            // +0x38 kState_*
	z_stream m_stream;                      // +0x3C
	unsigned char* m_pWindow;               // +0x74
};
