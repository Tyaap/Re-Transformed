#pragma once
// The CRI Movie sample file reader for the PC (hand header, docs/Overrides.csv): Win32 file calls
// made on a thread of its own, asked for by events; each request's status is 1 busy, 2 done or 3
// failed.
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriAllocator.h"
#include "CriSmpMvFileReaderWin32fs.h"
#include <stddef.h>
#include <windows.h>

class _criheap_struct;

// base CriAllocator at +0x4
class CriSmpMvFileReaderWin32fsLoc : public CriSmpMvFileReaderWin32fs, public CriAllocator
{
public:
	// the thread's requests (its events, in the order it waits for them)
	enum Request
	{
		kRequestOpen,
		kRequestClose,
		kRequestRead,
		kRequestStop,
		kRequests
	};
	// a request's status
	enum Status
	{
		kStatusIdle,
		kStatusBusy,
		kStatusDone,
		kStatusFailed
	};

	virtual void Open(char*) override; // 0x004DDB30
	virtual void Close() override; // 0x004DDB50
	virtual void Read(unsigned char*, long long) override; // 0x004DDB70
	virtual int GetOpenStatus() override; // 0x004DDBA0
	virtual int GetCloseStatus() override; // 0x00819780
	virtual int GetReadStatus() override; // 0x008FF170
	virtual long long GetReadSize() override; // 0x004DDBB0
	virtual long long Seek(long long, int) override; // 0x004DDBC0
	virtual long long GetFileSize() override; // 0x004DDC20
	virtual ~CriSmpMvFileReaderWin32fsLoc(); // 0x004DDAB0
	virtual void Destroy(); // 0x004DDAE0

	_criheap_struct* m_heap;                  // +0x4
	HANDLE m_file;                              // +0x8
	char m_pad0C[4];                            // +0xC
	int m_unknown10;                           // +0x10
	int m_unknown14;                           // +0x14
	DWORD m_readTotal;                          // +0x18  the bytes read in all
	DWORD m_lastRead;                           // +0x1C  the bytes the last read gave
	int m_openStatus;                           // +0x20
	int m_closeStatus;                          // +0x24
	int m_readStatus;                           // +0x28
	const char* m_path;                         // +0x2C
	unsigned char* m_readBuffer;                // +0x30
	long long m_readSize;                       // +0x38
	HANDLE m_events[kRequests];                 // +0x40
	HANDLE m_thread;                            // +0x50
};

CriSmpMvFileReaderWin32fsLoc* criSmpMvFileReaderWin32fsLoc_Create(_criheap_struct* heap);   // 0x004DDA20
