// The demux splits a mux file's blocks into fragments for its decompressors. A block record
// (SlDemuxBuffer) keeps its data and its fragments (0xC bytes each: the offset
// and size in the block, the flags (1 the first fragment of a file, 2 the last), the
// decompressor and the compression kind). Each decompressor slot (0x20 bytes of the demux) holds its decompressor, whether it is in the middle of a file and
// the kind it was made for. A file goes into the buffer set element for its file type (the
// type table: 8 bytes, its element; the elements, 0x14 bytes: the piece size, the size, the pieces, the first piece; the set's buffers, 0x10 bytes, their data).
// The PC passes the fragment index in EAX to Dispatch and
// the file type in CL / the demux in EDX to GetBufferForFragment (whole-program optimisation).
#include "SlDecompress/Common/SlDemux.h"
#include "SlDecompBufferSet.h"
#include "SlDecompressorClasses.h"
#include "ATG/SumoLibraries/Sdk/SlDecompress/Common/SlDecompressTypes.h"
#include <windows.h>

#include "SlDecompressAllocator.h"
#include <string.h>
#include "SlCore/Common/SlDebug.h"

// where a chunk's piece goes: the element of its file (returned), the piece's start and size (the
// last piece gets what is left) and the chunk's size
SlDecompBufferSetEl* SlDemux::GetBufferForFragment(unsigned char chunk, unsigned char*& out, unsigned int& size, unsigned int* base)
{
	const SlDemuxChunk* const entry = &m_pChunkTable[chunk];
	const unsigned int index = entry->m_file;
	const SlDemuxFile* const file = &m_pFileTable[index];
	SlDecompBufferSetEl* const buffer = index == 0xFFFFFFFF ? 0 : &m_pSet->m_pElement[index];
	if (base != 0)
	{
		*base = entry->m_size;
	}
	const unsigned int pieceSize = file->m_pieceSize;
	const int piece = static_cast<int>(chunk) - file->m_firstChunk;
	const unsigned int offset = pieceSize * piece;
	out = buffer->m_pMemory + offset;
	if (static_cast<unsigned int>(piece + 1) == file->m_pieces)
	{
		size = file->m_size - offset;
	}
	else
	{
		size = pieceSize;
	}
	return buffer;
}

// one fragment through its decompressor: a file's first fragment (re)makes the decompressor for its
// kind (0x14 when none can be made) and starts it on the file's buffer (0xF2 without one); the last
// fragment ends it
int SlDemux::Dispatch(SlDemuxBuffer* record, unsigned int index)
{
	const SlDemuxFragment* const fragment = &record->m_pFragments[index];
	SlDemuxSlot* const slot = &m_pSlots[fragment->m_slot];
	SlDecompressor_Base* decompressor = slot->m_pDecompressor;
	const unsigned char flags = fragment->m_flags;
	if ((flags & 1) != 0)
	{
		const unsigned int kind = fragment->m_kind;
		if (static_cast<unsigned int>(slot->m_kind) != kind)
		{
			if (decompressor != 0)
			{
				slot->m_pDecompressor = 0;
				if (InterlockedDecrement(&decompressor->m_refCount) == 0)
				{
					decompressor->~SlDecompressor_Base();
					SlDecompressor_Base::Delete(decompressor);
				}
			}
			slot->m_kind = -1;
			decompressor = SlDecompressor_Base::Allocate(static_cast<unsigned char>(kind));
			if (decompressor == 0)
			{
				return 0x14;
			}
			slot->m_pDecompressor = decompressor;
			slot->m_kind = static_cast<int>(kind);
		}
		unsigned char* out = 0;
		unsigned int size = 0;
		unsigned int base;
		SlDecompBufferSetEl* const element = GetBufferForFragment(fragment->m_chunk, out, size, &base);
		if (element == 0)
		{
			return 0xF2;
		}
		decompressor->m_pWriter = 0;
		if (element->m_pType != 0 && element->m_pType->m_pWrite != 0)
		{
			decompressor->m_pWriter = &CustomFlushFunc;
		}
		decompressor->m_pContext = element;
		decompressor->m_bufferSize = size;
		decompressor->m_limit = size;
		decompressor->m_pBuffer = out;
		decompressor->m_baseOffset = base;
		decompressor->m_pFlush = 0;
		decompressor->m_unknown24 = 0;
		decompressor->m_singlePiece = 1;
		const int error = decompressor->Begin();
		if (error != 0)
		{
			return error;
		}
		slot->m_busy = 1;
	}
	const bool last = (flags & 2) != 0;
	int error = decompressor->ProcessInput(record->m_pData + fragment->m_offset, fragment->m_size, last);
	if (error == 0 && last)
	{
		error = decompressor->End(false);
		slot->m_busy = 0;
	}
	return error;
}

// the decompressor's writer when the buffer set element's type writes for itself: the type's
// write function at the offset into the element's memory
int SlDemux::CustomFlushFunc(void* context, unsigned char* to, const unsigned char* from, unsigned int size)
{
	SlDecompBufferSetEl* const element = static_cast<SlDecompBufferSetEl*>(context);
	return element->m_pType->m_pWrite(element, static_cast<unsigned int>(to - element->m_pMemory), from, size);
}

// a buffer set element's memory by default: nothing for an empty file; a temporary buffer from the
// decompress allocator, or the file's own, at its type's alignment (1 << the type's alignment) and
// rounded up to it; -99 when none can be had
int SlDecomp_Default_AllocateFunc(SlDecompBufferSetEl& element, unsigned int, unsigned int size, bool temporary, const SlMuxFileTypeDef* type)
{
	if (size == 0)
	{
		return 0;
	}
	const unsigned int alignment = 1u << type->m_alignmentLog2;
	const unsigned int rounded = (size + alignment - 1) & ~(alignment - 1);
	void* memory;
	if (temporary)
	{
		memory = g_SlDecompressAllocator.m_pAllocHigh(rounded, alignment);
	}
	else
	{
		memory = g_SlDecompressAllocator.m_pAllocLow(rounded, alignment);
	}
	element.m_pMemory = static_cast<unsigned char*>(memory);
	return memory != 0 ? 0 : -99;
}

// The demux's layout: the bytes still to skip, the interleave size, the decompressor, file and
// chunk counts, the type group, the current decompressor, the next chunk, the chunks done, the
// bytes into the current interleave, whether the header was read, the buffer set, temporary
// buffers, the one allocation all tables share, the block records, the files, the chunks, the
// decompressor slots, the position arrays and the default fragment capacity (SlDecompressTypes.h).
namespace
{
	const unsigned int kMuxMagic0 = 0x4678754D;     // "MuxF"
	const unsigned int kMuxMagic1 = 0x01524D44;     // "DMR\1"

	// the mux file's header as it is stored, a record per file after it, then a size per chunk
	struct SlDemuxFileHeader
	{
		unsigned int m_magic0;
		unsigned int m_magic1;
		unsigned int m_skip;
		unsigned int m_sizes;   // interleave KB (low 16 bits), type group (top byte)
		unsigned int m_counts;  // decompressors, files, chunks (bytes 0, 1, 2)
	};

	struct SlDemuxFileRecord
	{
		unsigned int m_size;
		unsigned int m_layout;  // pieces, type, byte 2, piece alignment bits (bytes 0 .. 3)
	};
}

// the demux takes its memory from the decompression allocator (inlined on the PC)
void* SlDemux::operator new(unsigned int size)
{
	return g_SlDecompressAllocator.m_pAllocHigh(size, 4);
}

void SlDemux::operator delete(void* memory)
{
	g_SlDecompressAllocator.m_pFree(memory);
}

SlDemux::SlDemux()
{
	m_pAllocation = 0;
	m_allocationSize = 0;
	Reset(0, false, 0);
}

SlDemux::~SlDemux()
{
	CleanUp();
}

// readies the demux for a new mux file onto the buffer set: the header is read again
void SlDemux::Reset(SlDecompBufferSet* set, bool temporary, unsigned int records)
{
	CleanUp();
	m_headerRead = 0;
	m_decompressors = 0;
	m_pSet = set;
	m_temporary = temporary;
	m_fragmentCapacity = 0;
	m_recordCount = records;
}

// everything the header made is let go: the decompressors still in a file are ended first
void SlDemux::CleanUp()
{
	if (m_pAllocation != 0)
	{
		for (unsigned int i = 0; i < m_decompressors; ++i)
		{
			SlDemuxSlot* const slot = &m_pSlots[i];
			SlDecompressor_Base* const decompressor = slot->m_pDecompressor;
			if (decompressor == 0)
			{
				continue;
			}
			if (slot->m_busy != 0)
			{
				decompressor->End(true);
			}
			slot->m_busy = 0;
			slot->m_pDecompressor = 0;
			if (InterlockedDecrement(&decompressor->m_refCount) == 0)
			{
				decompressor->~SlDecompressor_Base();
				SlDecompressor_Base::Delete(decompressor);
			}
		}
		for (unsigned int i = 0; i < m_recordCount; ++i)
		{
			SlDemuxFragment* const fragments = m_pRecords[i].m_pFragments;
			if (fragments != 0)
			{
				g_SlDecompressAllocator.m_pFree(fragments);
			}
		}
		g_SlDecompressAllocator.m_pFree(m_pAllocation);
		m_pAllocation = 0;
	}
	m_files = 0;
	m_pSet = 0;
	m_recordCount = 0;
}

// the mux file's header: the magic words, the interleave size (KB), the decompressor, file and
// chunk counts, then a record per file and the chunk sizes. One allocation (32-byte aligned) holds
// the decompressor slots, the files, the chunks, the block records and their position arrays.
// The buffer set gets an element per file (empty files are allocated at once).

int SlDemux::ProcessHeader(const unsigned char* data, unsigned int)
{
	const SlDemuxFileHeader header = *reinterpret_cast<const SlDemuxFileHeader*>(data);
	data += sizeof(SlDemuxFileHeader);
	if (header.m_magic0 != kMuxMagic0 || header.m_magic1 != kMuxMagic1)
	{
		SlDebugPrintf(SlDebugLevel_Error, "Mux file has an unrecognised format - cannot decode");
		CleanUp();
		return 1;
	}
	const unsigned int sizes = header.m_sizes;
	const unsigned int counts = header.m_counts;
	m_interleave = (sizes & 0xFFFF) << 10;
	m_skip = header.m_skip;
	m_chunks = (counts >> 16) & 0xFF;
	m_decompressors = counts & 0xFF;
	m_typeGroup = sizes >> 24;
	m_files = (counts >> 8) & 0xFF;
	const SlDemuxFileRecord* records = reinterpret_cast<const SlDemuxFileRecord*>(data);

	const unsigned int decompressors = m_decompressors;
	const unsigned int slotsSize = (decompressors * sizeof(SlDemuxSlot) + 0x1F) & ~0x1Fu;
	const unsigned int filesSize = m_files * sizeof(SlDemuxFile);
	const unsigned int chunksSize = m_chunks * sizeof(SlDemuxChunk);
	const unsigned int recordsSize = m_recordCount * sizeof(SlDemuxBuffer);
	char* const memory = static_cast<char*>(g_SlDecompressAllocator.m_pAllocHigh(m_recordCount * decompressors * 4 + recordsSize + slotsSize + chunksSize + filesSize, 0x20));
	m_pFileTable = reinterpret_cast<SlDemuxFile*>(memory + slotsSize);
	m_pRecords = reinterpret_cast<SlDemuxBuffer*>(memory + slotsSize + chunksSize + filesSize);
	m_pAllocation = memory;
	m_pSlots = reinterpret_cast<SlDemuxSlot*>(memory);
	m_pChunkTable = reinterpret_cast<SlDemuxChunk*>(memory + slotsSize + filesSize);
	m_positions = reinterpret_cast<int*>(memory + recordsSize + slotsSize + chunksSize + filesSize);
	if (memory == 0)
	{
		CleanUp();
		return 1;
	}
	for (unsigned int i = 0; i < decompressors; ++i)
	{
		m_pSlots[i].m_pDecompressor = 0;
	}
	int* positions = m_positions;
	for (unsigned int i = 0; i < m_recordCount; ++i)
	{
		SlDemuxBuffer* const record = &m_pRecords[i];
		record->m_pData = 0;
		record->m_dataSize = 0;
		record->m_pBlock = 0;
		record->m_pFragments = 0;
		record->m_capacity = 0;
		record->m_count = 0;
		record->m_pFirstFragment = positions;
		positions += m_decompressors;
	}
	unsigned int firstChunk = 0;
	bool emptyFiles = false;
	for (unsigned int i = 0; i < m_files; ++i)
	{
		const unsigned int size = records->m_size;
		const unsigned int layout = records->m_layout;
		++records;
		SlDemuxFile* const file = &m_pFileTable[i];
		const unsigned int pieces = layout & 0xFF;
		file->m_firstChunk = static_cast<unsigned char>(firstChunk);
		file->m_type = static_cast<unsigned char>(layout >> 8);
		firstChunk += pieces;
		file->m_pieces = static_cast<unsigned char>(layout);
		file->m_size = size;
		file->m_layoutByte2 = static_cast<unsigned char>(layout >> 16);
		file->m_unknown10 = 0;
		if (size == 0)
		{
			emptyFiles = true;
		}
		if (pieces < 2)
		{
			file->m_pieceSize = 0;
		}
		else
		{
			const unsigned int mask = (1u << (layout >> 24)) - 1;
			file->m_pieceSize = (size / pieces + mask) & ~mask;
		}
		SlDemuxChunk* chunk = &m_pChunkTable[file->m_firstChunk];
		for (unsigned int p = pieces; p != 0; --p)
		{
			chunk->m_file = static_cast<unsigned char>(i);
			++chunk;
		}
	}
	const unsigned int* chunkSizes = reinterpret_cast<const unsigned int*>(records);
	for (unsigned int i = 0; i < m_chunks; ++i)
	{
		m_pChunkTable[i].m_size = *chunkSizes++;
	}
	for (unsigned int i = 0; i < m_decompressors; ++i)
	{
		SlDemuxSlot* const slot = &m_pSlots[i];
		slot->m_chunk = -1;
		slot->m_busy = 0;
		slot->m_kind = -1;
	}
	SlDecompBufferSet* const set = m_pSet;
	const int files = static_cast<int>(m_files);
	m_current = 0;
	m_nextChunk = 0;
	m_chunksDone = 0;
	m_intoInterleave = 0;
	m_fragmentCapacity = 8;
	const unsigned int setFlag = set->m_elementsAndFlag & 1;
	set->m_elementsAndFlag = setFlag | files * 2;
	if (files > 0)
	{
		set->m_pElement = static_cast<SlDecompBufferSetEl*>(setFlag == 0 ? g_SlDecompressAllocator.m_pAllocLow(files << 4, 0x10) : g_SlDecompressAllocator.m_pAllocHigh(files << 4, 4));
	}
	SlDecompBufferSetEl* element = set->m_pElement;
	for (int i = 0; i < files; ++i, ++element)
	{
		element->m_index = static_cast<unsigned char>(i);
		element->m_pType = 0;
		element->m_pMemory = 0;
		element->m_size = 0;
		element->m_type = 0xFF;
		element->m_unknownE = 0;
	}
	if (emptyFiles)
	{
		for (unsigned int i = 0; i < m_files; ++i)
		{
			const SlDemuxFile* const file = &m_pFileTable[i];
			if (file->m_size != 0)
			{
				continue;
			}
			const int error = set->AllocateBuffer(m_typeGroup, file->m_type, i, 0, m_temporary);
			if (error != 0)
			{
				CleanUp();
				return error;
			}
		}
	}
	return 0;
}

// a block of the stream: the header first (once); bytes still to skip are skipped; then the block
// is cut into fragments, an interleave's worth for each decompressor in turn, each decompressor
// taking the next chunk when its current one is done (its file's buffer allocated when it starts
// a file). Fragments that continue the previous one for the same decompressor and file are merged.
// Answers the record through out; 7 for a record index past the ring, 2 when all chunks are done,
// 0x5E when the fragment table cannot grow, or an allocation error.
int SlDemux::ProcessBuffer(SlDemuxBuffer** out, const unsigned char* data, unsigned int size, unsigned int index)
{
	*out = 0;
	if (m_headerRead == 0)
	{
		const int error = ProcessHeader(data, size);
		if (error != 0)
		{
			return error;
		}
		m_headerRead = 1;
	}
	unsigned int start = 0;
	const unsigned int skip = m_skip;
	if (skip != 0)
	{
		if (size <= skip)
		{
			m_skip = skip - size;
			return 0;
		}
		m_skip = 0;
		start = skip;
	}
	if (m_recordCount <= index)
	{
		return 7;
	}
	SlDemuxBuffer* const record = &m_pRecords[index];
	int* const positions = record->m_pFirstFragment;
	record->m_pData = data;
	record->m_count = 0;
	record->m_dataSize = size;
	*out = record;
	for (unsigned int d = 0; d < m_decompressors; ++d)
	{
		m_pSlots[d].m_fragments = 0;
		positions[d] = -1;
	}
	unsigned int capacity = record->m_capacity;
	SlDemuxFragment* fragments = record->m_pFragments;
	unsigned int into = m_intoInterleave;
	unsigned int count = 0;
	unsigned int working = 0;
	unsigned int at = start;
	while (at < size)
	{
		SlDemuxSlot* const slot = &m_pSlots[m_current];
		unsigned char first = 0;
		if (slot->m_chunk < 0)
		{
			if (m_nextChunk >= m_chunks)
			{
				if (++m_current >= m_decompressors)
				{
					m_current = 0;
				}
				if (m_chunksDone >= m_chunks)
				{
					return 2;
				}
				continue;
			}
			const unsigned int chunk = m_nextChunk;
			slot->m_chunk = static_cast<int>(chunk);
			slot->m_read = 0;
			slot->m_chunkSize = m_pChunkTable[chunk].m_size;
			m_nextChunk = chunk + 1;
			first = 1;
			if (slot->m_chunkSize == 0)
			{
				slot->m_chunk = -1;
				++m_chunksDone;
				continue;
			}
			const unsigned int file = m_pChunkTable[chunk].m_file;
			const SlDecompBufferSetEl* const element = &m_pSet->m_pElement[file];
			if (element->m_pMemory == 0)
			{
				const SlDemuxFile* const fileRecord = &m_pFileTable[file];
				const int error = m_pSet->AllocateBuffer(m_typeGroup, fileRecord->m_type, file, fileRecord->m_size, m_temporary);
				if (error != 0)
				{
					return error;
				}
			}
		}
		unsigned int piece = slot->m_chunkSize - slot->m_read;
		if (m_interleave - into < piece)
		{
			piece = m_interleave - into;
		}
		if (size - at < piece)
		{
			piece = size - at;
		}
		if (count >= capacity || fragments == 0)
		{
			capacity = m_fragmentCapacity;
			if (capacity < count + 8)
			{
				capacity = count + 8;
				m_fragmentCapacity = capacity;
			}
			SlDemuxFragment* const grown = static_cast<SlDemuxFragment*>(g_SlDecompressAllocator.m_pAllocHigh(capacity * sizeof(SlDemuxFragment), 4));
			if (grown == 0)
			{
				return 0x5E;
			}
			if (count != 0)
			{
				memcpy(grown, record->m_pFragments, count * sizeof(SlDemuxFragment));
			}
			if (record->m_pFragments != 0)
			{
				g_SlDecompressAllocator.m_pFree(record->m_pFragments);
			}
			record->m_pFragments = grown;
			record->m_capacity = capacity;
			fragments = grown;
		}
		SlDemuxFragment* const fragment = &fragments[count];
		fragment->m_flags = first;
		fragment->m_offset = at;
		fragment->m_chunk = static_cast<unsigned char>(slot->m_chunk);
		fragment->m_size = piece;
		fragment->m_slot = static_cast<unsigned char>(m_current);
		fragment->m_kind = 1;
		const unsigned int current = m_current;
		working |= 1u << current;
		if (positions[current] == -1)
		{
			positions[current] = static_cast<int>(count);
		}
		slot->m_read += piece;
		if (slot->m_read >= slot->m_chunkSize)
		{
			fragment->m_flags |= 2;
			slot->m_chunk = -1;
			++m_chunksDone;
		}
		SlDemuxFragment* const previous = fragment - 1;
		if (count == 0 || previous->m_slot != fragment->m_slot || previous->m_chunk != fragment->m_chunk || previous->m_offset + previous->m_size != fragment->m_offset)
		{
			++slot->m_fragments;
			++count;
		}
		else
		{
			previous->m_size = fragment->m_size + previous->m_size;
			previous->m_flags |= fragment->m_flags;
		}
		at += piece;
		into += piece;
		if (into >= m_interleave || slot->m_chunk < 0)
		{
			into = 0;
			if (++m_current >= m_decompressors)
			{
				m_current = 0;
			}
		}
	}
	m_intoInterleave = into;
	record->m_count = count;
	record->m_working = working;
	return 0;
}
