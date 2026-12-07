// A file system of pack files (0x5C bytes): the table of contents
// "<name>.toc" (SlPackFileTOCEntry.h) and the packs "<name>.M00", "<name>.M01", ... it names,
// under a mount path. IsReady loads them step by step (state 8 is ready); the second constructor
// takes a table and pack handles already in memory (ready at once). A name is looked up below the
// mount path by its parts' hashes; names above it list the mount path's next part as a directory.
// The original's names (MaybeUnmungeTOCData, IsHandleJustOpened, GetThingNamesInDirectory,
// Construct) are the original build's; the three character/unmunge helpers are named here.
#include "SlFile.h"
#include "SlFileHandle.h"
#include "SlFileHandlePackFile.h"
#include "SlFileSystemPackFile.h"
#include "SlFileDevice.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPackFileTOCEntry.h"
#include "SlCore/Common/SlStringT.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <vector>

char SlPackFile_NormalisePathChar(char c);
bool SlPackFile_PathCharsEqual(char a, char b);
void SlPackFile_UnmungeData(unsigned char* data, unsigned int size);

extern const unsigned char g_CriMovie_ScrambledSignature[16] = { 136, 186, 0, 126, 105, 70, 218, 208, 254, 151, 1, 166, 150, 187, 91, 26 }; // 0x00A5AE40 (the munged signature)
extern const unsigned char g_CriMovie_ScrambleKey[1024] = { 176, 17, 11, 112, 74, 37, 156, 216, 240, 218, 158, 68, 128, 189, 11, 156, 140, 124, 148, 198, 9, 243, 34, 40, 130, 115, 207, 133, 147, 13, 214, 79, 123, 175, 19, 37, 91, 7, 93, 249, 18, 232, 28, 45, 138, 174, 152, 254, 3, 77, 238, 95, 97, 194, 50, 196, 179, 146, 128, 254, 76, 104, 196, 97, 81, 190, 127, 73, 183, 203, 212, 238, 9, 34, 172, 176, 42, 170, 118, 188, 149, 133, 223, 184, 156, 95, 185, 13, 167, 9, 66, 137, 234, 24, 200, 19, 18, 131, 155, 6, 253, 38, 114, 115, 200, 27, 171, 234, 56, 64, 82, 118, 161, 211, 88, 53, 145, 110, 124, 236, 136, 242, 100, 115, 171, 183, 149, 120, 118, 46, 58, 190, 12, 231, 25, 48, 145, 20, 170, 64, 220, 248, 215, 70, 110, 78, 220, 27, 138, 136, 125, 30, 215, 250, 208, 199, 212, 24, 254, 129, 102, 14, 165, 185, 68, 93, 45, 180, 113, 116, 204, 27, 250, 162, 201, 110, 184, 76, 202, 142, 68, 124, 149, 239, 18, 167, 110, 116, 92, 125, 25, 73, 125, 71, 41, 190, 171, 162, 68, 235, 153, 47, 46, 70, 147, 73, 32, 202, 165, 173, 9, 214, 149, 14, 15, 159, 239, 218, 198, 16, 75, 86, 9, 55, 158, 255, 10, 212, 222, 86, 169, 65, 230, 59, 175, 37, 146, 77, 205, 203, 86, 50, 210, 123, 88, 16, 141, 90, 241, 158, 162, 179, 148, 105, 134, 81, 73, 64, 189, 73, 83, 57, 99, 145, 69, 2, 134, 172, 143, 71, 224, 123, 149, 168, 171, 89, 167, 112, 172, 113, 172, 191, 81, 186, 156, 143, 76, 24, 251, 136, 134, 95, 29, 73, 87, 127, 209, 77, 168, 25, 34, 61, 76, 120, 164, 159, 136, 141, 120, 20, 27, 250, 20, 6, 105, 237, 163, 216, 144, 224, 95, 109, 133, 184, 5, 128, 66, 177, 39, 229, 15, 235, 26, 111, 223, 40, 163, 9, 48, 150, 70, 255, 48, 129, 147, 61, 147, 41, 50, 57, 222, 156, 116, 197, 95, 5, 137, 179, 101, 139, 178, 118, 72, 51, 161, 0, 30, 200, 198, 220, 186, 124, 97, 13, 21, 223, 39, 253, 121, 56, 218, 88, 234, 124, 135, 124, 15, 211, 140, 38, 124, 162, 149, 181, 14, 55, 86, 12, 112, 43, 26, 143, 15, 169, 34, 126, 204, 187, 194, 176, 214, 231, 4, 184, 161, 189, 101, 163, 251, 66, 37, 5, 87, 200, 103, 91, 31, 158, 189, 108, 224, 86, 251, 240, 9, 142, 224, 62, 59, 167, 95, 194, 157, 188, 146, 23, 222, 98, 182, 122, 4, 248, 42, 187, 139, 139, 46, 202, 94, 224, 238, 137, 33, 152, 5, 40, 27, 86, 192, 190, 182, 219, 82, 105, 196, 92, 243, 48, 203, 215, 225, 167, 87, 148, 86, 227, 128, 231, 2, 126, 247, 123, 79, 182, 253, 45, 157, 240, 2, 72, 53, 126, 114, 178, 6, 237, 141, 109, 179, 87, 122, 124, 248, 28, 4, 219, 240, 84, 255, 190, 105, 178, 206, 222, 108, 162, 102, 23, 42, 19, 135, 84, 181, 136, 180, 143, 246, 134, 199, 40, 131, 140, 76, 156, 67, 66, 4, 95, 215, 78, 104, 242, 139, 125, 15, 134, 165, 191, 190, 232, 109, 81, 34, 184, 56, 174, 171, 89, 205, 223, 138, 204, 125, 113, 65, 111, 34, 57, 210, 162, 45, 179, 238, 131, 205, 3, 150, 8, 157, 186, 227, 191, 159, 123, 247, 8, 30, 200, 89, 28, 21, 149, 7, 208, 161, 210, 184, 211, 79, 71, 124, 69, 223, 162, 52, 23, 22, 190, 100, 171, 68, 91, 239, 132, 148, 251, 143, 42, 169, 181, 221, 96, 209, 230, 26, 34, 229, 180, 79, 115, 223, 202, 191, 64, 123, 160, 227, 95, 26, 149, 214, 156, 215, 62, 66, 163, 233, 217, 102, 191, 67, 156, 59, 105, 251, 130, 223, 73, 41, 168, 214, 95, 167, 52, 220, 243, 156, 115, 128, 83, 187, 23, 243, 41, 107, 39, 11, 58, 133, 153, 112, 8, 59, 158, 176, 185, 115, 47, 135, 249, 101, 2, 196, 67, 50, 121, 2, 177, 72, 39, 5, 107, 55, 17, 197, 81, 141, 139, 46, 242, 80, 244, 169, 88, 214, 31, 168, 154, 222, 92, 42, 241, 117, 154, 87, 162, 64, 61, 173, 7, 193, 97, 27, 253, 153, 115, 106, 197, 200, 107, 144, 121, 182, 118, 64, 30, 161, 14, 109, 213, 251, 243, 7, 142, 26, 230, 114, 59, 99, 244, 211, 144, 140, 11, 155, 127, 103, 155, 59, 37, 174, 126, 123, 152, 186, 156, 18, 121, 54, 186, 154, 14, 134, 70, 110, 219, 88, 6, 129, 228, 249, 47, 27, 139, 12, 145, 210, 202, 87, 166, 92, 152, 240, 63, 105, 200, 148, 111, 217, 60, 80, 81, 207, 82, 16, 170, 94, 125, 154, 19, 229, 140, 70, 65, 112, 204, 109, 119, 14, 48, 120, 223, 222, 102, 2, 199, 198, 82, 111, 33, 108, 187, 107, 40, 219, 60, 138, 68, 37, 70, 9, 35, 66, 83, 27, 135, 92, 136, 125, 102, 245, 119, 34, 231, 184, 80, 22, 20, 131, 193, 138, 194, 171, 108, 234, 127, 182, 127, 5, 245, 99, 106, 39, 118, 192, 222, 232, 9, 19, 168, 206, 192, 66, 249, 212, 142, 77, 183, 147, 101, 207, 12, 54, 246, 198, 68, 99, 40, 49, 17, 52, 177, 103, 114, 24, 84, 159, 101, 188, 210, 231, 172, 227, 163, 3, 37, 10, 102, 203, 148, 45, 253, 77, 35, 77, 32, 239, 20, 49, 90, 213, 196, 96, 164, 96, 250, 38, 245, 110, 254, 152, 68, 139, 114, 171, 55, 78, 127, 198, 222, 71, 91, 128, 31, 163, 186, 31, 5, 98, 55, 8, 148, 224, 129, 95, 84, 90, 108, 103, 26, 91, 13, 137, 252, 158, 201, 131, 226, 106, 234, 0, 225, 177, 64, 126, 77, 39, 141, 231, 75, 49, 213, 170, 174, 120, 165, 237, 188, 67, 144, 17, 206, 178, 219 }; // 0x00A5AE50 (the unmunge key)

namespace
{
	const unsigned int kOpenFlags = SlFileHandle::kFlag_Read;          // SlFile::OpenBinary's flags for the table and the packs
	const unsigned int kJobPriority = 2;
	// the load steps (m_state, one a call of IsReady); Guessed: the names, from each step's work
	enum
	{
		kState_OpenTOC,
		kState_WaitTOCOpen,
		kState_ReadTOC,
		kState_WaitTOCRead,
		kState_WaitTOCClose,
		kState_UnmungeTOC,
		kState_OpenPacks,
		kState_WaitPacksOpen,
		kState_Ready
	};
}

// SlPackFilePathCharIsSeparator (no PC copy: in line at every use)
static bool SlPackFilePathCharIsSeparator(char c)
{
	return c == '\\' || c == '/';
}

// the handle's last operation was its open (1) and it went well
bool IsHandleJustOpened(SlFileHandle* handle)
{
	return handle->GetLastOperation() == 1 && handle->GetLastStatus() == 0;
}

// Construction: the names and nothing loaded; the second constructor copies the table (unmunged)
// and the pack handles it is given.
void SlFileSystemPackFile::Construct(const SlStringT<char>& name, const SlStringT<char>& mountPath)
{
	m_state = kState_OpenTOC;
	m_name = name;
	m_pTOCHandle = 0;
	m_pTOC = 0;
	m_tocSize = 0;
	m_ppPackHandles = 0;
	m_mountPath = mountPath;
	m_ownsPackHandles = true;
}

SlFileSystemPackFile::SlFileSystemPackFile(const SlStringT<char>& name, const SlStringT<char>& mountPath, bool ownsPackHandles)
{
	Construct(name, mountPath);
	m_ownsPackHandles = ownsPackHandles;
}

SlFileSystemPackFile::SlFileSystemPackFile(const SlStringT<char>& name, const SlStringT<char>& mountPath, const void* toc, unsigned int tocSize,
	SlFileHandle** packHandles, bool ownsPackHandles)
{
	Construct(name, mountPath);
	m_state = kState_Ready;
	m_tocSize = tocSize;
	m_pTOC = static_cast<SlPackFileTOC*>(operator new[](tocSize));
	memcpy(m_pTOC, toc, tocSize);
	MaybeUnmungeTOCData(m_pTOC, m_tocSize);
	m_ppPackHandles = new SlFileHandle * [m_pTOC->m_numPackFiles];
	memcpy(m_ppPackHandles, packHandles, m_pTOC->m_numPackFiles * sizeof(SlFileHandle*));
	m_ownsPackHandles = ownsPackHandles;
}

// a table that starts with the munged signature (16 bytes) is unmunged in place
void SlFileSystemPackFile::MaybeUnmungeTOCData(void* data, unsigned int size)
{
	if (memcmp(data, g_CriMovie_ScrambledSignature, sizeof(g_CriMovie_ScrambledSignature)) != 0)
	{
		return;
	}
	SlPackFile_UnmungeData(static_cast<unsigned char*>(data), size);
}

// the packs are closed and deleted when they are this file system's
SlFileSystemPackFile::~SlFileSystemPackFile()
{
	if (m_pTOC != 0)
	{
		if (m_ownsPackHandles)
		{
			for (unsigned int i = 0; i < m_pTOC->m_numPackFiles; ++i)
			{
				if (m_ppPackHandles[i] != 0)
				{
					m_ppPackHandles[i]->Close(0, 0);
					SlFile::DeleteHandle(m_ppPackHandles[i]);
				}
			}
		}
		operator delete[](m_pTOC);
	}
	delete[] m_ppPackHandles;
}

const char* SlFileSystemPackFile::GetName() const
{
	return m_name.AsChar();
}

// Loading, one step a call: open the table, read it once open, close and delete its handle once
// the read and the close are done, unmunge it, open every pack, wait for them all to be open.
bool SlFileSystemPackFile::IsReady()
{
	switch (m_state)
	{
	case kState_OpenTOC:
	{
		SlStringT<char> tocName(m_name);
		tocName += ".toc";
		SlFileDevice device = SlFileDevice_Disk;
		m_pTOCHandle = SlFile::OpenBinary(tocName, kOpenFlags, device, kJobPriority, 0);
		m_state = kState_WaitTOCOpen;
		break;
	}
	case kState_WaitTOCOpen:
		if (IsHandleJustOpened(m_pTOCHandle))
		{
			m_state = kState_ReadTOC;
		}
		break;
	case kState_ReadTOC:
		m_tocSize = m_pTOCHandle->GetSize();
		m_pTOC = static_cast<SlPackFileTOC*>(operator new[](m_tocSize));
		m_pTOCHandle->Read(m_pTOC, m_tocSize, 0, 0, 0);
		m_state = kState_WaitTOCRead;
		break;
	case kState_WaitTOCRead:
		if (m_pTOCHandle->GetNumJobs() == 0)
		{
			m_pTOCHandle->Close(0, 0);
			m_state = kState_WaitTOCClose;
		}
		break;
	case kState_WaitTOCClose:
		if (m_pTOCHandle->GetNumJobs() == 0)
		{
			SlFile::DeleteHandle(m_pTOCHandle);
			m_pTOCHandle = 0;
			m_state = kState_UnmungeTOC;
		}
		break;
	case kState_UnmungeTOC:
		MaybeUnmungeTOCData(m_pTOC, m_tocSize);
		m_state = kState_OpenPacks;
		break;
	case kState_OpenPacks:
		m_ppPackHandles = new SlFileHandle * [m_pTOC->m_numPackFiles];
		for (unsigned int i = 0; i < m_pTOC->m_numPackFiles; ++i)
		{
			char packName[100];
			sprintf_s(packName, 100, "%s.M%02u", m_name.AsChar(), i);
			SlFileDevice device = SlFileDevice_Disk;
			m_ppPackHandles[i] = SlFile::OpenBinary(SlStringT<char>(packName), kOpenFlags, device, kJobPriority, 0);
		}
		m_state = kState_WaitPacksOpen;
		break;
	case kState_WaitPacksOpen:
		for (unsigned int i = 0; i < m_pTOC->m_numPackFiles; ++i)
		{
			SlFileHandle* const pack = m_ppPackHandles[i];
			if (pack->GetLastOperation() != 1 || pack->GetLastStatus() != 0)
			{
				return false;
			}
		}
		m_state = kState_Ready;
		break;
	case kState_Ready:
		return true;
	}
	return false;
}

// The entry of a name: the name must start with the mount path; the rest is looked up part by
// part from the root (0 when a part is missing or a file has parts below it). A name that is a
// shorter part of the mount path has no entry, but (when asked) the mount path's next part is
// listed as a directory name.
const SlPackFileTOCEntry* SlFileSystemPackFile::FindTOCEntryByName(const SlStringT<char>& name, bool listMountPart,
	::std::vector<SlStringT<char> >* names) const
{
	unsigned int i = 0;
	for (; i < m_mountPath.GetLength() && i < name.GetLength(); ++i)
	{
		if (!SlPackFile_PathCharsEqual(name.AsChar()[i], m_mountPath.AsChar()[i]))
		{
			return 0;
		}
	}
	const unsigned int mountLength = m_mountPath.GetLength();
	if (i == mountLength)
	{
		const char* part = name.AsChar() + i;
		const SlPackFileTOCEntry* entry = m_pTOC->GetTOCEntryByIndex(0);
		for (;;)
		{
			while (SlPackFilePathCharIsSeparator(*part))
			{
				++part;
			}
			if (*part == '\0')
			{
				return entry;
			}
			if ((entry->m_flags & 1) == 0)
			{
				return 0;
			}
			const char* end = part;
			while (*end != '\0' && !SlPackFilePathCharIsSeparator(*end))
			{
				++end;
			}
			unsigned int hash = kFnvOffsetBasis;
			for (; part != end; ++part)
			{
				hash = hash * 0x01000193 ^ SlPackFile_NormalisePathChar(*part);
			}
			const unsigned int count = entry->m_childCount;
			if (count == 0)
			{
				return 0;
			}
			const SlPackFileTOCEntry* child = m_pTOC->GetTOCEntryByIndex(entry->m_firstChild);
			unsigned int k = 0;
			while (child->m_hash != hash)
			{
				++k;
				++child;
				if (k >= count)
				{
					return 0;
				}
			}
			entry = child;
		}
	}
	if (i == 0 || (i < mountLength && SlPackFilePathCharIsSeparator(m_mountPath.AsChar()[i])))
	{
		unsigned int end = i != 0 ? i + 1 : 0;
		while (end < mountLength && !SlPackFilePathCharIsSeparator(m_mountPath.AsChar()[end]))
		{
			++end;
		}
		if (listMountPart && names != 0)
		{
			names->push_back(m_mountPath.SubString(0, end));
		}
	}
	return 0;
}

// a handle of a file in one of the packs
SlFileHandle* SlFileSystemPackFile::CreateFileHandle(const SlStringT<char>& name, unsigned int)
{
	const SlPackFileTOCEntry* const entry = FindTOCEntryByName(name, false, 0);
	if (entry != 0 && (entry->m_flags & 1) == 0)
	{
		return new SlFileHandlePackFile(entry, m_ppPackHandles[entry->m_packIndex], name);
	}
	return 0;
}

bool SlFileSystemPackFile::GetFileSize(unsigned int& size, const SlStringT<char>& name) const
{
	const SlPackFileTOCEntry* const entry = FindTOCEntryByName(name, false, 0);
	if (entry != 0)
	{
		if ((entry->m_flags & 1) == 0)
		{
			size = entry->m_size;
			return true;
		}
		size = 0;
	}
	return false;
}

// the directory's subdirectories (or files) as paths: the directory, a '/' and the name (or
// "#<hash>" in a table without names)
void SlFileSystemPackFile::GetThingNamesInDirectory(::std::vector<SlStringT<char> >* names, const SlStringT<char>& path, bool directories) const
{
	const SlPackFileTOCEntry* const directory = FindTOCEntryByName(path, directories, names);
	if (directory == 0 || (directory->m_flags & 1) == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < directory->m_childCount; ++i)
	{
		const SlPackFileTOCEntry* const child = m_pTOC->GetTOCEntryByIndex(directory->m_firstChild + i);
		if (((child->m_flags & 1) != 0) != directories)
		{
			continue;
		}
		SlStringT<char> entry(path);
		SlStringT<char>& text = entry;
		if (text.m_pData != 0 && text.m_pData[0] != '\0' && !SlPackFilePathCharIsSeparator(text.AsChar()[text.GetLength() - 1]))
		{
			text += "/";
		}
		if (m_pTOC->m_namesOffset == 0)
		{
			char hashName[50];
			sprintf_s(hashName, 50, "#%u", child->m_hash);
			text += hashName;
		}
		else
		{
			text += m_pTOC->GetName(*child);
		}
		names->push_back(entry);
	}
}

void SlFileSystemPackFile::GetDirectoryNamesInDirectory(::std::vector<SlStringT<char> >* names, const SlStringT<char>& path) const
{
	GetThingNamesInDirectory(names, path, true);
}

void SlFileSystemPackFile::GetFileNamesInDirectory(::std::vector<SlStringT<char> >* names, const SlStringT<char>& path) const
{
	GetThingNamesInDirectory(names, path, false);
}

bool SlFileSystemPackFile::DoesDirectoryExist(const SlStringT<char>& path) const
{
	const SlPackFileTOCEntry* const entry = FindTOCEntryByName(path, false, 0);
	if (entry == 0)
	{
		return false;
	}
	return (entry->m_flags & 1) == 1;
}

bool SlFileSystemPackFile::DoesFileExist(const SlStringT<char>& name) const
{
	const SlPackFileTOCEntry* const entry = FindTOCEntryByName(name, false, 0);
	if (entry == 0)
	{
		return false;
	}
	return (entry->m_flags & 1) == 0;
}

// a path character as the table hashes it: '/' for '\', else lower case
char SlPackFile_NormalisePathChar(char c)
{
	if (c == '\\')
	{
		return '/';
	}
	return tolower(c);
}

// two path characters equal as the table compares them ('\' as '/', any case)
bool SlPackFile_PathCharsEqual(char a, char b)
{
	const char left = a == '\\' ? '/' : static_cast<char>(tolower(a));
	if (b == '\\')
	{
		return left == '/';
	}
	return left == static_cast<char>(tolower(b));
}

// munged data restored: each byte XORed with the key byte, its nibbles swapped
void SlPackFile_UnmungeData(unsigned char* data, unsigned int size)
{
	for (unsigned int i = 0; i < size; ++i)
	{
		const unsigned char key = g_CriMovie_ScrambleKey[i & 0x3FF];
		data[i] ^= static_cast<unsigned char>(key << 4 | key >> 4);
	}
}
