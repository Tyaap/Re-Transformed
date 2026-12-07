#pragma once
// Hand-written (docs/Overrides.csv: hand). The decompression library's batches: the queued batch base (SlDecompBatch_Base,
// 0x2C bytes), the stream client interface (SlDecompressStreamClient, a vptr only) and the mux file batch built on both
// (0x9C bytes), and a stream block.
// Known: the vtables and their functions (the original's names SlDecompBatch_Base::Batch_RemovedFromQueue, Batch_WarmUpInput,
// Batch_Cancelling, the destructor; the PC base functions are shared empty bodies, `ret 4` and `return 0`), the constructor
// (the base's members, then the mux batch's), the destructors (the base's, and the deleting one), the offsets each function uses.
// Guessed: the member names. Not verified against the running game.
#include "SlFile/Common/SlFileDevice.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlStringT.h"
#include "SlDecompress/Common/SlDecompressAllocator.h"
#include <windows.h>

class SlDemux;
class SlDecompressStream;
class SlDecompBufferSet;
class SlThreadGateSlow;
class SlDecompBatch_MuxFile;

// a block of a stream's file: on the manager's free list while unused
class SlDecompressStreamBlock
{
public:
	void* m_unknown0;                           // +0x0
	SlDecompressStreamBlock* m_pNext;         // +0x4 the next free block
	unsigned char* m_pData;                     // +0x8
	unsigned int m_capacity;                    // +0xC
	unsigned int m_size;                        // +0x10 the bytes read into it
};

// told about a stream's blocks (reason 0 a block was read, 1 the file ended, 2 the stream failed,
// 3 it was cancelled); 0 when the block was taken
class SlDecompressStreamClient
{
public:
	// why StreamCallback is called (the Wii U type; guessed enumerator names)
	enum EReasonCode
	{
		Reason_Block,     // a block was read
		Reason_End,       // the file ended
		Reason_Failed,    // the stream failed
		Reason_Cancelled  // it was cancelled
	};

	virtual ~SlDecompressStreamClient()
	{
	}
	virtual int StreamCallback(SlDecompressStream* stream, SlDecompressStreamClient::EReasonCode reason, SlDecompressStreamBlock* block) = 0;
};

// SlJobProgress: how far a batch has got, shared with whoever watches it: reference counted (the first
// reference is the creator's), each total kept as a pair of counters, the upper one in units of 0x400.
// The name is descriptive.
// guessed name: a long that its constructor clears with InterlockedExchange.
struct SlAtomicLong
{
	SlAtomicLong() { InterlockedExchange(&m_value, 0); }

	long volatile m_value;
};

class SlJobProgress
{
public:
	SlJobProgress();                            // 0x00564970
	unsigned __int64 GetCompleted() const;      // 0x00418C10
	unsigned __int64 GetQueued() const;         // 0x00418C50

	SlAtomicLong m_refCount;                    // +0x00
	SlAtomicLong m_unknown4[2];               // +0x04
	mutable SlAtomicLong m_completed[2];        // +0x0C
	SlAtomicLong m_unknown14[2];               // +0x14
	mutable SlAtomicLong m_queued[2];           // +0x1C
};

// a batch on the decompression threads' queue (SlDecompress): reference counted (the last
// release deletes it), linked into the queue while queued, cancelled by the queue
class SlDecompBatch_Base
{
public:
	SlDecompBatch_Base()
	{
		InterlockedExchange(&m_refCount, 0);
		InterlockedExchange(&m_workers, 0);
		InterlockedExchange(&m_wakeMask, 0);
		InterlockedExchange(&m_unknown10, 0);
		InterlockedExchange(&m_refCount, 1);
		m_queued = 0;
		m_removed = 0;
		m_cancelled = 0;
		m_cancelResult = 0;
	}
	virtual int Batch_DoWork(int thread, SlMutex* mutex) = 0;
	virtual void Batch_RemovedFromQueue(unsigned int)
	{
	}
	virtual int Batch_WarmUpInput(SlMutex*)
	{
		return 0;
	}
	virtual void Batch_Cancelling(SlMutex*)
	{
	}
	virtual ~SlDecompBatch_Base()
	{
	}

	// the batch's reference: the last one deletes it (its virtual destructor) and frees it.
	// Guessed: the name (in line at every site).
	void Release()
	{
		if (InterlockedDecrement(&m_refCount) == 0)
		{
			this->~SlDecompBatch_Base();
			g_SlDecompressAllocator.m_pFree(this);
		}
	}

	long volatile m_refCount;                   // +0x04
	long volatile m_workers;                    // +0x08 the threads working on it
	long volatile m_wakeMask;                   // +0x0C the threads waiting for it
	long volatile m_unknown10;                 // +0x10
	int m_queued;                               // +0x14
	SlDecompBatch_Base* m_pPrevious;          // +0x18
	SlDecompBatch_Base* m_pNext;              // +0x1C
	int m_removed;                              // +0x20
	int m_cancelled;                            // +0x24
	int m_cancelResult;                         // +0x28
};

// streams one mux file and decompresses its streams into a buffer set (see
// SlDecompBatch_MuxFile.cpp)
class SlDecompBatch_MuxFile : public SlDecompBatch_Base, public SlDecompressStreamClient
{
public:
	typedef void (*CompletionFn)(SlDecompBatch_MuxFile* batch, int result);

	SlDecompBatch_MuxFile();                    // 0x00417C50
	virtual ~SlDecompBatch_MuxFile();           // 0x00417D80 (deleting 0x00417D40)
	void Wait();                                // 0x00417EA0
	void SetProgress(SlJobProgress* progress);    // empty on PC (folded, 0x0068CB30)
	void SetInstallCallback(bool run);               // 0x00417E60
	bool IsDone(bool dequeued) const;               // 0x00417E70
	int Start(bool immediately, SlDecompBufferSet* set, const SlStringT<char>& name, bool performInstall, SlFileDevice device, unsigned int priority);   // 0x00418080
	virtual int Batch_WarmUpInput(SlMutex* mutex);            // 0x00418120
	int InternalStart(int bits);                                // 0x00418160
	virtual int StreamCallback(SlDecompressStream* stream, SlDecompressStreamClient::EReasonCode reason, SlDecompressStreamBlock* block);   // 0x004182F0
	virtual void Batch_RemovedFromQueue(unsigned int reason);   // 0x00418530
	void Event(unsigned int bit);                               // 0x00418570
	static void __stdcall InstallProcessCompleted(SlDecompBatch_MuxFile* batch);   // 0x00418670
	void End();                                                 // 0x004187B0
	static int __stdcall Pick_FastThread(SlDecompBatch_MuxFile* batch, int& record);   // 0x00418870
	virtual int Batch_DoWork(int thread, SlMutex* mutex);     // 0x00418930

	SlStringT<char> m_name;                   // +0x30
	bool m_performInstall;                      // +0x50
	bool m_started;                             // +0x51
	bool m_installCallback;                     // +0x52 run the buffer set's install callback
	char m_pad53[0x1];                        // +0x53
	SlFileDevice m_device;                    // +0x54
	unsigned int m_priority;                    // +0x58
	int m_ringSize;                             // +0x5C
	int m_ringWrite;                            // +0x60
	long volatile m_result;                     // +0x64 the batch's (the first error wins)
	long volatile m_decompError;                // +0x68 the decompression's
	long volatile m_streamError;                // +0x6C the stream's
	SlDemux* m_pDemux;                        // +0x70
	SlDecompressStream* m_pStream;            // +0x74
	SlDecompBufferSet* m_pBufferSet;          // +0x78
	int m_unknown7C;                           // +0x7C
	int m_nextBlock;                            // +0x80
	long volatile m_blocksWaiting;              // +0x84
	unsigned int m_busyDecompressors;           // +0x88
	int m_reading;                              // +0x8C the read side is done
	long volatile m_flags;                      // +0x90
	SlThreadGateSlow* m_pWaitGate;            // +0x94
	CompletionFn m_pCompletion;                 // +0x98
};
