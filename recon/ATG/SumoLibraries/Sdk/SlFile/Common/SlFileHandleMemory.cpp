// A file handle over a block of memory: its name, the data
// and its size. Reading copies from the current position (a read past the end fails
// with 1), seeking moves the position (1 past the end). The other slots (device, is-open, open,
// write, close) are the shared trivial functions.
#include "SlFileHandleMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <string.h>

unsigned int SlFileHandleMemory::GetSize() const
{
	return m_size;
}

const SlStringT<char>& SlFileHandleMemory::GetPathAndFilename() const
{
	return m_path;
}

unsigned int SlFileHandleMemory::FileThread_Read(void* buffer, unsigned int size)
{
	const unsigned int position = GetPositionInFile();
	if (position + size > m_size)
	{
		return kResult_Failed;
	}
	memmove(buffer, m_pData + position, size);
	return kResult_Ok;
}

unsigned int SlFileHandleMemory::FileThread_Seek(unsigned int position)
{
	if (position >= m_size)
	{
		return kResult_Failed;
	}
	SetPositionInFile(position);
	return kResult_Ok;
}

SlFileHandleMemory::SlFileHandleMemory(const SlStringT<char>& path, const void* data, unsigned int size)
	: m_path(path), m_pData(static_cast<const char*>(data)), m_size(size)
{
}

// a file in memory is on device 0 (the same code as the other "return 0" getters, folded at 0x0045FC10)
SlFileDevice SlFileHandleMemory::GetDevice() const
{
	SlFileDevice device = SlFileDevice_Default;
	return device;
}

// writes are not supported; the body answers 1 (the same code as other "return 1" two-argument
// members).
unsigned int SlFileHandleMemory::FileThread_Write(const void*, unsigned int)
{
	return kResult_Failed;
}

unsigned int SlFileHandleMemory::FileThread_Close()
{
	return kResult_Ok;
}

unsigned int SlFileHandleMemory::FileThread_Open()
{
	return kResult_Ok;
}

bool SlFileHandleMemory::FileThread_IsFileOpen()
{
	return true;
}
