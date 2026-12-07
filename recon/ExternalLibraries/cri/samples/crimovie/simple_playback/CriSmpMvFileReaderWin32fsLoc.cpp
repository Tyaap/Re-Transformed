// its creation and thread beside it in the image (decomp/_unsorted/sub_004D0000.cpp).
// The CRI Movie sample file reader for the PC: Win32 file calls made on a thread of its own.
//
// Names other than the class's are descriptive guesses.
// The class (ExternalLibraries/cri/samples/crimovie/simple_playback/CriSmpMvFileReaderWin32fsLoc.h) holds the heap, the file, the bytes
// read, the open / close / read status, the path, the read's buffer and size, the events that ask
// the thread to open, close, read and stop, and the thread.
#include "CriSmpMvFileReaderWin32fsLoc.h"
#include <windows.h>

class _criheap_struct;

// the reader's thread: each request waited for and carried out
DWORD __stdcall criSmpMvFileReaderWin32fsLoc_Thread(void* argument)
{
	CriSmpMvFileReaderWin32fsLoc* const self = static_cast<CriSmpMvFileReaderWin32fsLoc*>(argument);
	for (;;)
	{
		const DWORD event = WaitForMultipleObjects(CriSmpMvFileReaderWin32fsLoc::kRequests, self->m_events, FALSE, INFINITE);
		if (CriSmpMvFileReaderWin32fsLoc::kRequestStop < event)
		{
			continue;
		}
		switch (event)
		{
		case CriSmpMvFileReaderWin32fsLoc::kRequestOpen:
		{
			const HANDLE file = CreateFileA(self->m_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, 0);
			self->m_file = file;
			self->m_openStatus = (file == INVALID_HANDLE_VALUE ? 1 : 0) + CriSmpMvFileReaderWin32fsLoc::kStatusDone;
			break;
		}
		case CriSmpMvFileReaderWin32fsLoc::kRequestClose:
			self->m_closeStatus = CloseHandle(self->m_file) != 0 ? CriSmpMvFileReaderWin32fsLoc::kStatusDone : CriSmpMvFileReaderWin32fsLoc::kStatusFailed;
			break;
		case CriSmpMvFileReaderWin32fsLoc::kRequestRead:
			if (ReadFile(self->m_file, self->m_readBuffer, static_cast<DWORD>(self->m_readSize), &self->m_lastRead, 0) != 0)
			{
				self->m_readTotal += self->m_lastRead;
				self->m_readStatus = CriSmpMvFileReaderWin32fsLoc::kStatusDone;
			}
			else
			{
				self->m_readStatus = CriSmpMvFileReaderWin32fsLoc::kStatusFailed;
			}
			break;
		case CriSmpMvFileReaderWin32fsLoc::kRequestStop:
			return 0;
		}
	}
}

// a reader on the heap given with its four events and its thread
CriSmpMvFileReaderWin32fsLoc* criSmpMvFileReaderWin32fsLoc_Create(_criheap_struct* heap)
{
	CriSmpMvFileReaderWin32fsLoc* const reader = new (heap, "CriSmpMvFileReaderWin32fsLoc", 4) CriSmpMvFileReaderWin32fsLoc;
	reader->m_heap = heap;
	reader->m_unknown10 = -1;
	reader->m_unknown14 = -1;
	reader->m_readTotal = 0;
	reader->m_path = 0;
	reader->m_openStatus = CriSmpMvFileReaderWin32fsLoc::kStatusIdle;
	reader->m_readStatus = CriSmpMvFileReaderWin32fsLoc::kStatusIdle;
	reader->m_closeStatus = CriSmpMvFileReaderWin32fsLoc::kStatusIdle;
	for (int i = 0; i < CriSmpMvFileReaderWin32fsLoc::kRequests; ++i)
	{
		reader->m_events[i] = CreateEventA(0, FALSE, FALSE, 0);
	}
	const HANDLE thread = CreateThread(0, 0, criSmpMvFileReaderWin32fsLoc_Thread, reader, 0, 0);
	reader->m_thread = thread;
	SetThreadPriority(thread, THREAD_PRIORITY_HIGHEST);
	return reader;
}

CriSmpMvFileReaderWin32fsLoc::~CriSmpMvFileReaderWin32fsLoc()
{
}

// the thread stopped and the reader deleted
void CriSmpMvFileReaderWin32fsLoc::Destroy()
{
	if (m_events[kRequestStop] != 0)
	{
		SetEvent(m_events[kRequestStop]);
		WaitForSingleObject(m_thread, INFINITE);
	}
	if (m_thread != 0)
	{
		CloseHandle(m_thread);
		m_thread = 0;
	}
	m_heap = 0;
	delete this;
}

void CriSmpMvFileReaderWin32fsLoc::Open(char* path)
{
	m_openStatus = kStatusBusy;
	m_path = path;
	SetEvent(m_events[kRequestOpen]);
}

void CriSmpMvFileReaderWin32fsLoc::Close()
{
	m_closeStatus = kStatusBusy;
	SetEvent(m_events[kRequestClose]);
}

void CriSmpMvFileReaderWin32fsLoc::Read(unsigned char* buffer, long long size)
{
	m_readBuffer = buffer;
	m_readStatus = kStatusBusy;
	m_readSize = size;
	SetEvent(m_events[kRequestRead]);
}

long long CriSmpMvFileReaderWin32fsLoc::GetReadSize()
{
	return m_lastRead;
}

// the file moved (from its start, here or its end); how far it moved
long long CriSmpMvFileReaderWin32fsLoc::Seek(long long offset, int origin)
{
	DWORD method;
	switch (origin)
	{
	case 1:
		method = FILE_CURRENT;
		break;
	case 2:
		method = FILE_END;
		break;
	default:
		method = FILE_BEGIN;
		break;
	}
	const DWORD before = SetFilePointer(m_file, 0, 0, FILE_CURRENT);
	const DWORD after = SetFilePointer(m_file, static_cast<LONG>(offset), 0, method);
	if (after == INVALID_SET_FILE_POINTER)
	{
		return 0;
	}
	return after - before;
}

long long CriSmpMvFileReaderWin32fsLoc::GetFileSize()
{
	LARGE_INTEGER size;
	GetFileSizeEx(m_file, &size);
	return size.QuadPart;
}

// 0x004DDBA0 folded into RacerNetworkService::GetUIntTime on PC (identical code)
int CriSmpMvFileReaderWin32fsLoc::GetOpenStatus()
{
	return m_openStatus;
}

// 0x00819780 folded into SlAsyncFileJob::GetOwnerPtr on PC (identical code)
int CriSmpMvFileReaderWin32fsLoc::GetCloseStatus()
{
	return m_closeStatus;
}

// 0x008FF170 folded into CriMvEasyFileReaderMem::GetOpenStatus on PC (identical code)
int CriSmpMvFileReaderWin32fsLoc::GetReadStatus()
{
	return m_readStatus;
}
