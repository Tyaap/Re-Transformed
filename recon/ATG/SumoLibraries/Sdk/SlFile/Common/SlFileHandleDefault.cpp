#include "SlFileHandleDefault.h"
#include "SlFileHandle_Platform.h"
#include "SlFileSystemEntry.h"
#include "SlFileDevice.h"
#include "SlCore/Common/SlStringT.h"

unsigned int SlFileHandleDefault::GetSize() const
{
	return m_entry.GetSize();
}

SlFileDevice SlFileHandleDefault::GetDevice() const
{
	return m_entry.GetDevice();
}

const SlStringT<char>& SlFileHandleDefault::GetPathAndFilename() const
{
	return m_entry.GetPathAndFilename();
}

bool SlFileHandleDefault::FileThread_IsFileOpen()
{
	return m_file.IsFileOpen();
}

unsigned int SlFileHandleDefault::FileThread_Open()
{
	return m_file.Open(m_entry, m_flags);
}

unsigned int SlFileHandleDefault::FileThread_Read(void* buffer, unsigned int size)
{
	return m_file.Read(buffer, size, m_entry.GetPathAndFilename().AsChar());
}

unsigned int SlFileHandleDefault::FileThread_Write(const void* buffer, unsigned int size)
{
	return m_file.Write(buffer, size, m_entry.GetPathAndFilename().AsChar());
}

unsigned int SlFileHandleDefault::FileThread_Seek(unsigned int position)
{
	const unsigned int failed = m_file.Seek(position, m_entry.GetPathAndFilename().AsChar());
	if (failed == 0)
	{
		SetPositionInFile(position);
	}
	return failed;
}

unsigned int SlFileHandleDefault::FileThread_Close()
{
	return m_file.Close(m_entry.GetPathAndFilename().AsChar());
}

// a handle of a name: its entry takes the size and device of the cached file, or size 0 and the
// disk device when the file is not in the cache
SlFileHandleDefault::SlFileHandleDefault(const SlStringT<char>& name, SlFileSystemEntry* cached)
	: m_entry(0, cached != 0 ? cached->GetSize() : 0, name.GetFilename(), name, cached != 0 ? cached->GetDevice() : SlFileDevice_Disk)
{
}
