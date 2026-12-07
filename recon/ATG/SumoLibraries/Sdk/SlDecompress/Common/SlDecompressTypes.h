#pragma once
// Hand-written (docs/Overrides.csv: hand / include). The plain records of the decompress library: a mux file's
// types (what a file of each type is decompressed into and how), the buffer set's elements (one per file), and
// the demux's tables (the files, the chunks they are cut into, the decompressor slots and the block records with
// their fragments).
// Known: the sizes and the offsets the PC functions use (SlDecompBufferSet::AllocateBuffer, FreeSet, the default
// allocate function, SlDemux's ProcessHeader, ProcessBuffer, Dispatch). Assumed: every name.

class SlDecompBufferSetEl;
class SlDecompressStreamBlock;
class SlMuxFileTypeDef;

typedef int (*SlMuxAllocateFn)(SlDecompBufferSetEl& element, unsigned int type, unsigned int size, bool temporary, const SlMuxFileTypeDef* def);
typedef void (*SlMuxFreeFn)(SlDecompBufferSetEl* element);
typedef int (*SlMuxWriteFn)(SlDecompBufferSetEl* element, unsigned int offset, const unsigned char* from, unsigned int size);

// a file type: its number (0xFF ends a group's list), the alignment of its memory (a power of two)
// and its functions (none: the library's)
class SlMuxFileTypeDef
{
public:
	unsigned char m_type;                   // +0x0
	unsigned char m_alignmentLog2;          // +0x1
	unsigned char m_pad[2];                 // +0x2
	SlMuxAllocateFn m_pAllocate;          // +0x4
	SlMuxFreeFn m_pFree;                  // +0x8
	SlMuxWriteFn m_pWrite;                // +0xC writes a piece itself (none: the decompressor copies)
};

class SlDecompBatch_MuxFile;
class SlDecompBufferSet;

// a group of file types (the groups are chained), with the batch's install callback (run once
// every file is in) and the one told the install finished
class SlMuxFileTypeGroup
{
public:
	typedef int (*InstallFn)(SlDecompBatch_MuxFile* batch, SlDecompBufferSet* set);
	typedef void (*DoneFn)(SlDecompBatch_MuxFile* batch, int result);

	unsigned int m_unknown0;                // +0x0
	InstallFn m_pInstall;                   // +0x4
	unsigned int m_unknown8;                // +0x8
	DoneFn m_pDone;                         // +0xC
	SlMuxFileTypeGroup* m_pNext;          // +0x10
	SlMuxFileTypeDef* m_pTypes;           // +0x14
};

// a buffer set's element: the file's type, its memory and size, its index and type (0xFF while
// the element is free)
class SlDecompBufferSetEl
{
public:
	const SlMuxFileTypeDef* m_pType;      // +0x0
	unsigned char* m_pMemory;               // +0x4
	unsigned int m_size;                    // +0x8
	unsigned char m_index;                  // +0xC
	unsigned char m_type;                   // +0xD
	unsigned char m_unknownE;                 // +0xE
	unsigned char m_padF;                   // +0xF
};

// a file of the mux: its size, the size of each of its pieces (chunks), its file type, its number
// of chunks and its first one
class SlDemuxFile
{
public:
	unsigned int m_unknown0;                // +0x0
	unsigned int m_size;                    // +0x4
	unsigned int m_pieceSize;               // +0x8
	unsigned char m_type;                   // +0xC the file type (its buffer set element's)
	unsigned char m_layoutByte2;            // +0xD the layout word's third byte
	unsigned char m_pieces;                 // +0xE
	unsigned char m_firstChunk;             // +0xF
	unsigned char m_unknown10;                // +0x10
	unsigned char m_pad[3];                 // +0x11
};

// a chunk: its size and its file
class SlDemuxChunk
{
public:
	unsigned int m_size;                    // +0x0
	unsigned char m_file;                   // +0x4
	unsigned char m_pad[3];                 // +0x5
};

// a decompressor slot: its decompressor, the chunk it is on (-1: none), how much of the chunk it
// has had and the chunk's size, its fragments in the current block, whether it is in the middle of
// a file and the kind its decompressor was made for (-1: none)
class SlDecompressor_Base;
class SlDemuxSlot
{
public:
	SlDecompressor_Base* m_pDecompressor; // +0x0
	int m_chunk;                            // +0x4
	unsigned int m_read;                    // +0x8
	unsigned int m_chunkSize;               // +0xC
	int m_fragments;                        // +0x10
	unsigned char m_busy;                   // +0x14
	unsigned char m_pad[3];                 // +0x15
	int m_kind;                             // +0x18
	unsigned int m_pad1C;                   // +0x1C
};

// a piece of a block for one decompressor: where it is in the block and its size, its chunk, its
// flags (1 the first piece of a file, 2 the last), its decompressor slot and compression kind
class SlDemuxFragment
{
public:
	unsigned int m_offset;                  // +0x0
	unsigned int m_size;                    // +0x4
	unsigned char m_chunk;                  // +0x8
	unsigned char m_flags;                  // +0x9
	unsigned char m_slot;                   // +0xA
	unsigned char m_kind;                   // +0xB
};

// a block of the stream: its fragments (the room for them and their number), each decompressor's
// first fragment, the data and its size, and the decompressors it keeps busy (one bit each)
class SlDemuxBuffer
{
public:
	unsigned int m_capacity;                // +0x0
	unsigned int m_count;                   // +0x4
	SlDemuxFragment* m_pFragments;        // +0x8
	int* m_pFirstFragment;                  // +0xC
	const unsigned char* m_pData;           // +0x10
	unsigned int m_dataSize;                // +0x14
	SlDecompressStreamBlock* m_pBlock;    // +0x18 the stream block the data is in
	unsigned int m_working;                 // +0x1C
};
