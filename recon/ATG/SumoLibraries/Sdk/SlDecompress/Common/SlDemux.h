#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlDecompress/Common/SlDecompressTypes.h"

class SlDecompBufferSetEl;
class SlMuxFileTypeDef;

class SlDemux
{
public:
    SlDemux();
    ~SlDemux();
    void Reset(SlDecompBufferSet *set, bool temporary, unsigned int records);
    static void *operator new(unsigned int size);
    static void operator delete(void *memory);
    void CleanUp();  // 0x00418E30
    int ProcessHeader(const unsigned char*, unsigned int);  // 0x00418F00 [const]
    int ProcessBuffer(SlDemuxBuffer**, const unsigned char*, unsigned int, unsigned int);  // 0x00419250
    SlDecompBufferSetEl * GetBufferForFragment(unsigned char, unsigned char*&, unsigned int&, unsigned int*);  // 0x00419610
    int Dispatch(SlDemuxBuffer*, unsigned int);  // 0x00419690
    static int CustomFlushFunc(void*, unsigned char*, const unsigned char*, unsigned int);  // 0x004197F0

    unsigned int m_skip; // +0x0
    unsigned int m_interleave; // +0x4
    unsigned int m_decompressors; // +0x8
    unsigned int m_files; // +0xC
    unsigned int m_chunks; // +0x10
    int m_typeGroup; // +0x14
    unsigned int m_current; // +0x18
    unsigned int m_nextChunk; // +0x1C
    unsigned int m_chunksDone; // +0x20
    unsigned int m_intoInterleave; // +0x24
    int m_headerRead; // +0x28
    int m_allocationSize; // +0x2C
    SlDecompBufferSet * m_pSet; // +0x30
    bool m_temporary; // +0x34
    void * m_pAllocation; // +0x38
    unsigned int m_recordCount; // +0x3C
    SlDemuxBuffer * m_pRecords; // +0x40
    SlDemuxFile * m_pFileTable; // +0x44
    SlDemuxChunk * m_pChunkTable; // +0x48
    SlDemuxSlot * m_pSlots; // +0x4C
    int * m_positions; // +0x50
    unsigned int m_fragmentCapacity; // +0x54
};

int SlDecomp_Default_AllocateFunc(SlDecompBufferSetEl& element, unsigned int, unsigned int size, bool temporary, const SlMuxFileTypeDef* type);  // 0x00419810
