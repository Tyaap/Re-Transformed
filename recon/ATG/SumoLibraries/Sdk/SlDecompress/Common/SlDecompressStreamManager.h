#pragma once
// Hand-written. The decompression stream manager (ATG/SumoLibraries/
// SlDecompress/SlDecompressStream.cpp): its one instance (the original's ms_Instance, 0x40 bytes)
// keeps every stream in a list, a list of free read blocks and the gate the streams' users wait on, all
// under its lock.
// Known: the layout (the constructor clears every member, after the SlMutex constructor; Kill /
// Retire / RemoveStream read the same members), the original's names (constructor/destructor, Kill, Retire,
// RemoveStream, AddStream, GrabFree, Init, InitBlocks: members, not static); callers go through ms_Instance.
// The destructor (the instance's atexit) is Kill
// then the lock's destructor.
// Assumed: the member names. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"

class SlDecompressStream;
class SlDecompressStreamBlock;
class SlThreadGateSlow;

class SlDecompressStreamManager
{
public:
	SlDecompressStreamManager();  // 0x004198B0
	~SlDecompressStreamManager()
	{
		Kill();
	}
	void Kill();  // 0x00419910
	void Retire(SlDecompressStreamBlock* block);  // 0x00419BB0
	void RemoveStream(SlDecompressStream* stream);  // 0x00419CD0

	static SlDecompressStreamManager ms_Instance;  // 0x00EBEDF8

	SlMutex m_lock;                          // +0x00
	unsigned char m_enabled;                   // +0x1C
	unsigned char m_shuttingDown;              // +0x1D
	int m_blocksMade;                          // +0x20
	int m_blocksToKeep;                        // +0x24
	int m_blockSize;                           // +0x28
	int m_blocksInUse;                         // +0x2C
	SlThreadGateSlow* m_pGate;               // +0x30 woken when a block or stream changes
	SlDecompressStreamBlock* m_pFreeBlocks;  // +0x34 linked by the block's m_pNext
	SlDecompressStream* m_pFirstStream;      // +0x38 linked by the stream's m_pNewer / m_pOlder
	SlDecompressStream* m_pLastStream;       // +0x3C
};
