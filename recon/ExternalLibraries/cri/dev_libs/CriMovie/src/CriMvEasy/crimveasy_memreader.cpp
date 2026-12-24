// A file "opened" by this reader is a block of memory. The path given to Open is text of the
// form "MFS:<address in hex>.<size in hex>".
#include "CriMvEasyFileReaderMem.h"
#include <stdlib.h>
#include <string.h>

class _criheap_struct;

namespace
{
	// values of the three status members (CRI's asynchronous status)
	const int kStatus_Stop = 0;
	const int kStatus_Busy = 1;
	const int kStatus_Complete = 2;
	const int kStatus_Error = 3;

	// origin argument of Seek
	const int kSeek_Begin = 0;
	const int kSeek_Current = 1;

	// fourth argument of CriAllocator::operator new
	const unsigned int kCreateNewArgument = 4;
}

CriMvEasyFileReaderMem::CriMvEasyFileReaderMem(_criheap_struct* heap)
{
	m_pHeap = heap;
	m_pData = 0;
	m_fileSize = -1;
	m_position = 0;
	m_readSize = 0;
	m_openStatus = kStatus_Stop;
	m_readStatus = kStatus_Stop;
	m_closeStatus = kStatus_Stop;
}

void CriMvEasyFileReaderMem::Destroy()
{
	delete this;
}

void CriMvEasyFileReaderMem::Close()
{
	m_fileSize = -1;
	m_pData = 0;
	m_position = 0;
	m_readSize = 0;
	m_closeStatus = kStatus_Complete;
}

void CriMvEasyFileReaderMem::Read(unsigned char* buffer, long long requestSize)
{
	m_readStatus = kStatus_Busy;
	if (m_position + requestSize > m_fileSize)
	{
		requestSize = m_fileSize - m_position;
	}
	memcpy(buffer, m_pData + static_cast<unsigned int>(m_position), static_cast<unsigned int>(requestSize));
	m_position += requestSize;
	m_readSize = requestSize;
	m_readStatus = kStatus_Complete;
}

int CriMvEasyFileReaderMem::GetOpenStatus()
{
	return m_openStatus;
}

int CriMvEasyFileReaderMem::GetCloseStatus()
{
	return m_closeStatus;
}

int CriMvEasyFileReaderMem::GetReadStatus()
{
	return m_readStatus;
}

long long CriMvEasyFileReaderMem::GetReadSize()
{
	return m_readSize;
}

long long CriMvEasyFileReaderMem::Seek(long long offset, int origin)
{
	switch (origin)
	{
	case kSeek_Begin:
		m_position = 0;
		break;
	case kSeek_Current:
		m_position += offset;
		break;
	default:
		m_position = m_fileSize;
		break;
	}
	// the original returns the origin argument (sign-extended), not the new position
	return origin;
}

long long CriMvEasyFileReaderMem::GetFileSize()
{
	return m_fileSize;
}

CriMvEasyFileReaderMem::~CriMvEasyFileReaderMem()
{
}

void* CriMvEasyFileReaderMem::Create(_criheap_struct* heap)
{
	return new (heap, "CriMvEasyFileReaderMem", kCreateNewArgument) CriMvEasyFileReaderMem(heap);
}

int CriMvEasyFileReaderMem::parsePath(char* path, size_t* address, long long* size)
{
	const char prefix[] = "MFS:";
	char number[32];
	unsigned int index;

	for (index = 0; index < 4; index++)
	{
		if (path[index] == '\0' || path[index] != prefix[index])
		{
			return 0;
		}
	}

	// the address: everything up to the '.' (not in the original: the buffer cleared, so that the digits end, and the
	// test of its size)
	memset(number, 0, sizeof(number));
	char* out = number;
	while (path[index] != '.')
	{
		if (path[index] == '\0' || out == number + sizeof(number) - 1)
		{
			return 0;
		}
		*out = path[index];
		index++;
		out++;
	}
	*address = static_cast<size_t>(_strtoui64(number, 0, 16));

	// the size: the rest of the string
	index++;
	const char* in = path + index;
	memset(number, 0, sizeof(number));
	out = number;
	while (*in != '\0')
	{
		*out = *in;
		in++;
		out++;
	}
	*size = strtoul(number, 0, 16);
	return 1;
}

void CriMvEasyFileReaderMem::Open(char* path)
{
	size_t address;
	long long size;

	m_openStatus = kStatus_Busy;
	if (parsePath(path, &address, &size) == 1)
	{
		m_pData = reinterpret_cast<char*>(address);
		m_fileSize = size;
		m_openStatus = kStatus_Complete;
	}
	else
	{
		m_openStatus = kStatus_Error;
	}
}
