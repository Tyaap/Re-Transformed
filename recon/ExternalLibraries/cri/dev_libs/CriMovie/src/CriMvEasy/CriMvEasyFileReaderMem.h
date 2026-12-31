#pragma once
#include "CriMvFileReaderInterface.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriAllocator.h"

class _criheap_struct;

class CriMvEasyFileReaderMem : public CriMvFileReaderInterface, public CriAllocator
{
public:
	virtual void Open(char*) override; // 0x008FF380
	virtual void Close() override; // 0x008FF0D0
	virtual void Read(unsigned char*, long long) override; // 0x008FF100
	virtual int GetOpenStatus() override; // 0x008FF170
	virtual int GetCloseStatus() override; // 0x0041A620
	virtual int GetReadStatus() override; // 0x008FF180
	virtual long long GetReadSize() override; // 0x008FF190
	virtual long long Seek(long long, int) override; // 0x008FF1A0
	virtual long long GetFileSize() override; // 0x008FF1F0
	virtual ~CriMvEasyFileReaderMem(); // 0x008FF200
	virtual void Destroy(); // 0x008FF0C0

	CriMvEasyFileReaderMem(_criheap_struct* heap);
	char* m_pData; // +0x4
	long long m_fileSize; // +0x8
	_criheap_struct* m_pHeap; // +0x10
	long long m_position; // +0x18
	long long m_readSize; // +0x20
	int m_openStatus; // +0x28
	int m_closeStatus; // +0x2C
	int m_readStatus; // +0x30

	static void* Create(_criheap_struct* heap);  // 0x008FF230
	int parsePath(char* path, unsigned long* address, long long* size);  // 0x008FF280
};
