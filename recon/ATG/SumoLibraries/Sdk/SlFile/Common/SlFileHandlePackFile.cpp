// A file inside a pack: the pack's own handle, the file's table of contents entry (its offset and size) and its name. It is open
// while the pack is; opening only checks that (2 when the pack is closed, else the handle's mode bit 0x8). Reads seek the pack to
// the entry's offset plus the position and read through the pack's handle.
#include "SlFileHandlePackFile.h"
#include "SlPackFileTOCEntry.h"
#include "SlCore/Common/SlStringT.h"

unsigned int SlFileHandlePackFile::GetSize() const
{
	return m_pEntry->m_size;
}

const SlStringT<char>& SlFileHandlePackFile::GetPathAndFilename() const
{
	return m_path;
}

bool SlFileHandlePackFile::FileThread_IsFileOpen()
{
	return m_pPack->FileThread_IsFileOpen();
}

unsigned int SlFileHandlePackFile::FileThread_Open()
{
	if (!m_pPack->FileThread_IsFileOpen())
	{
		return kResult_Retry;
	}
	return (m_flags & 0xFF) >> 3 & 1;
}

unsigned int SlFileHandlePackFile::FileThread_Read(void* buffer, unsigned int size)
{
	const unsigned int position = GetPositionInFile();
	const unsigned int failed = m_pPack->FileThread_Seek(m_pEntry->m_offset + position);
	if (failed != 0)
	{
		return failed;
	}
	return m_pPack->FileThread_Read(buffer, size);
}

unsigned int SlFileHandlePackFile::FileThread_Seek(unsigned int position)
{
	if (position >= m_pEntry->m_size)
	{
		return kResult_Failed;
	}
	SetPositionInFile(position);
	return kResult_Ok;
}

SlFileHandlePackFile::SlFileHandlePackFile(const SlPackFileTOCEntry* entry, SlFileHandle* pack, const SlStringT<char>& path)
	: m_pPack(pack), m_pEntry(entry), m_path(path)
{
}

// a file inside a pack is on device 0 (the same code as the other "return 0" getters, folded at 0x0045FC10)
SlFileDevice SlFileHandlePackFile::GetDevice() const
{
	SlFileDevice device = SlFileDevice_Default;
	return device;
}

// writes are not supported; the body answers 1 (the same code as other "return 1" two-argument
// members).
unsigned int SlFileHandlePackFile::FileThread_Write(const void*, unsigned int)
{
	return kResult_Failed;
}

unsigned int SlFileHandlePackFile::FileThread_Close()
{
	return kResult_Ok;
}
