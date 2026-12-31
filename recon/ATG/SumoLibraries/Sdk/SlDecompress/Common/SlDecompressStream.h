#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SlDecompBatchClasses.h"
#include "SlFile/Common/SlFileDevice.h"
#include "SlDecompressAllocator.h"
#include "SlFile/Common/SlFileEventHandler.h"

class SlAsyncFileJob;

class SlFileHandle;

// Guessed: the names (behaviour). The first error a stream met, in m_error.
enum SlDecompressStreamError
{
	SlDecompressStreamError_None,
	SlDecompressStreamError_OpenFailed,
	SlDecompressStreamError_UnexpectedEvent,
	SlDecompressStreamError_BlockRefused,
	SlDecompressStreamError_EndRefused,
	SlDecompressStreamError_ReadFailed
};

// Guessed: the names (behaviour). A decompress stream in m_state.
enum SlDecompressStreamState
{
	SlDecompressStreamState_Idle = 0,
	SlDecompressStreamState_Opening = 1,
	SlDecompressStreamState_Reading = 2,
	SlDecompressStreamState_InCallback = 3,
	SlDecompressStreamState_WaitingForBlock = 4,
	SlDecompressStreamState_Stopping = 5,
	SlDecompressStreamState_Closing = 6,
	SlDecompressStreamState_Closed = 7,
};

class SlDecompressStream : public SlFileEventHandler
{
public:
	virtual ~SlDecompressStream(); // 0x00419DE0
	virtual void OnEvent(SlAsyncFileJob*) override; // 0x0041A1A0

	static void operator delete(void* memory);
	void AddRef() { InterlockedIncrement(&m_refCount); }
	void Release()
	{
		if (InterlockedDecrement(&m_refCount) == 0)
		{
			this->~SlDecompressStream();
			g_SlDecompressAllocator.m_pFree(this);
		}
	}

	SlDecompressStream();  // 0x00419D50
	int OpenAndBegin(const SlStringT<char>& name, SlFileDevice device, unsigned int priority);  // 0x00419E30
	void SetError(SlDecompressStreamError error);  // 0x00419EB0
	void PerformTopUp();  // 0x00419EF0
	void Dispose(SlDecompressStreamBlock* block);  // 0x00419FF0
	void Cancel();  // 0x0041A070
	void CloseComplete();  // 0x0041A130

	SlDecompressStream* m_pNewer; // +0x4
	SlDecompressStream* m_pOlder; // +0x8
	SlFileHandle* m_pFile; // +0xC
	volatile long m_refCount; // +0x10
	int m_blocksOut; // +0x14
	int m_maxBlocks; // +0x18
	SlDecompressStreamState m_state; // +0x1C
	SlDecompressStreamError m_error; // +0x20
	unsigned int m_fileSize; // +0x24
	unsigned int m_position; // +0x28
	unsigned char m_cancelled; // +0x2C
	SlDecompressStreamClient* m_pClient; // +0x30
	SlDecompressStreamBlock* m_pBlock; // +0x34
};
