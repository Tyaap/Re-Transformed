#include "SlMemory/Common/SlMemory.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile_Platform.h"
#include "SlCore/Common/SlStringT.h"
#include "SlFile/Common/SlFileDevice.h"

#include "SlFile/Common/SlFileHandle_Platform.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlFile/Common/SlFileSystemEntry.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include <new>
#include <stdio.h>
#include <windows.h>

// The PC layer of the file library: the files' root ("." from Init) and, at shutdown,
// a wait (10 ms steps) until no job is left before the root goes; the Win32 file of a handle
// (SlFileHandle_Platform: the HANDLE, -1 when closed; opening maps the job flags to the access
// (4 read, 8 write) and creation (0x20 / 0x40 create, else open existing; 0x40 does not take an
// existing file) of CreateFileA on the device root + "\" + path; reads, writes and seeks report
// a failure when they did not do all they were asked), and the walk (FindFirstFileEx from the
// device's root, recursively) that builds the default file system's directory cache.

SlStringT<char> g_SlFile_platformRoot;     // 0x00BC5E3C

// the Win32 file of a handle (each call reports a failure)

SlFileHandle_Platform::SlFileHandle_Platform()
{
	m_hFile = INVALID_HANDLE_VALUE;
}

SlFileHandle_Platform::~SlFileHandle_Platform()
{
	if (m_hFile != INVALID_HANDLE_VALUE)
	{
		CloseHandle(m_hFile);
	}
}

bool SlFileHandle_Platform::IsFileOpen()
{
	if (m_hFile != INVALID_HANDLE_VALUE)
	{
		return true;
	}
	return false;
}

unsigned int SlFileHandle_Platform::Read(void* buffer, unsigned int size, const char*)
{
	DWORD read;
	if (!ReadFile(m_hFile, buffer, size, &read, 0))
	{
		return SlFileHandle::kResult_Failed;
	}
	return read != size;
}

unsigned int SlFileHandle_Platform::Write(const void* buffer, unsigned int size, const char*)
{
	DWORD written;
	if (!WriteFile(m_hFile, buffer, size, &written, 0))
	{
		return SlFileHandle::kResult_Failed;
	}
	return written != size;
}

unsigned int SlFileHandle_Platform::Seek(unsigned int position, const char*)
{
	LARGE_INTEGER distance;
	distance.QuadPart = position;
	LARGE_INTEGER reached;
	reached.QuadPart = 0;
	if (!SetFilePointerEx(m_hFile, distance, &reached, FILE_BEGIN))
	{
		return SlFileHandle::kResult_Failed;
	}
	return reached.LowPart != position || reached.HighPart != 0;
}

unsigned int SlFileHandle_Platform::Close(const char*)
{
	const BOOL closed = CloseHandle(m_hFile);
	m_hFile = INVALID_HANDLE_VALUE;
	return closed == 0;
}

void SlFile_Platform::Init()
{
	g_SlFile_platformRoot = ".";
}

void SlFile_Platform::Shutdown()
{
	while (SlFile::GetJobsToProcess() != 0)
	{
		Sleep(10);
	}
	g_SlFile_platformRoot.~SlStringT();
}

// the root of a device: the files' root for device 1; any other device stops in the debugger
SlStringT<char> SlFile_Platform::GetDeviceString(SlFileDevice device)
{
	if (device == 1)
	{
		return SlStringT<char>(g_SlFile_platformRoot);
	}
	if (IsDebuggerPresent())
	{
		__debugbreak();
	}
	return SlStringT<char>("INVALID_DEVICE");
}

// a directory's files and subdirectories added from the device (subdirectories walked too when
// asked): "." and ".." and hidden or system entries are left out
void TraverseDirectories(SlFileDirectory* directory, const char* path, SlFileDevice& device, unsigned int recurse)
{
	const SlStringT<char> root = SlFile_Platform::GetDeviceString(device);
	char pattern[1024];
	if (*path == '\0')
	{
		sprintf_s(pattern, sizeof(pattern), "%s/*.*", root.AsChar());
	}
	else
	{
		sprintf_s(pattern, sizeof(pattern), "%s/%s/*.*", root.AsChar(), path);
	}
	WIN32_FIND_DATAA found;
	const HANDLE find = FindFirstFileExA(pattern, FindExInfoStandard, &found, FindExSearchNameMatch, 0, 1);
	if (find != INVALID_HANDLE_VALUE)
	{
		do
		{
			if ((found.dwFileAttributes & (FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_DIRECTORY)) == 0)
			{
				SlStringT<char> name(found.cFileName);
				SlStringT<char> fullPath(path);
				if (*path != '\0')
				{
					fullPath += "/";
				}
				fullPath += name;
				name.SetToLower();
				fullPath.SetToLower();
				directory->AddFile(new SlFileSystemEntry(0, found.nFileSizeLow, name, fullPath, directory->GetDevice()));
			}
			else if ((found.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) == 0)
			{
				SlStringT<char> name(found.cFileName);
				if (!(name == ".") && !(name == ".."))
				{
					SlStringT<char> fullPath(path);
					if (*path != '\0')
					{
						fullPath += "/";
					}
					fullPath += name;
					fullPath.SetToLower();
					name.SetToLower();
					if (recurse != 0)
					{
						SlFileDirectory* const subdirectory = new SlFileDirectory(name, fullPath, directory->GetDevice());
						directory->AddSubDirectory(subdirectory);
						TraverseDirectories(subdirectory, fullPath.AsChar(), device, 1);
					}
				}
			}
		} while (FindNextFileA(find, &found));
	}
	if (find != INVALID_HANDLE_VALUE)
	{
		FindClose(find);
	}
}

// the device's tree under a "DummyRoot" directory made in the file library's heap
void SlFile_Platform::BuildDirectoryCache(SlFileDirectory** cache, SlFileDevice device)
{
	// (the platform's directory-cache defaults are adjusted here: an empty function on the PC)
	void* const memory = g_SlFile_allocator.m_pAllocLow(0x6C, 4);
	// the name temporaries live only on the constructed path (flagged, 0x0060C4DE)
	SlFileDirectory* const root = new (memory) SlFileDirectory(SlStringT<char>("DummyRoot"), SlStringT<char>("DummyRoot"), device);
	TraverseDirectories(root, "", device, 1);
	*cache = root;
}

unsigned int SlFileHandle_Platform::Open(const SlFileSystemEntry& entry, unsigned int flags)
{
	DWORD access = 0;
	if ((flags & SlFileHandle::kFlag_Read) != 0)
	{
		access = GENERIC_READ;
	}
	if ((flags & SlFileHandle::kFlag_Write) != 0)
	{
		access |= GENERIC_WRITE;
	}
	DWORD creation = 0;
	if ((flags & SlFileHandle::kFlag_Create) != 0 || (flags & SlFileHandle::kFlag_CreateNew) != 0)
	{
		creation = OPEN_ALWAYS;
	}
	if ((flags & SlFileHandle::kFlag_Create) == 0 && (flags & SlFileHandle::kFlag_CreateNew) == 0)
	{
		creation |= OPEN_EXISTING;
	}
	SlStringT<char> path = SlFile_Platform::GetDeviceString(entry.GetDevice());
	path += "\\";
	path += entry.GetPathAndFilename();
	m_hFile = CreateFileA(path.AsChar(), access, FILE_SHARE_READ, 0, creation, 0, 0);
	if (GetLastError() == ERROR_ALREADY_EXISTS && (flags & SlFileHandle::kFlag_CreateNew) != 0)
	{
		CloseHandle(m_hFile);
		m_hFile = INVALID_HANDLE_VALUE;
	}
	if (m_hFile == INVALID_HANDLE_VALUE)
	{
		return SlFileHandle::kResult_Failed;
	}
	return SlFileHandle::kResult_Ok;
}

// the file thread's defaults adjusted for the platform: nothing on the PC.
void SlFile_Platform::AdjustThreadDefaults(SlThreadCreationParams&)
{
}

// the traversal thread's defaults adjusted for the platform: nothing on the PC.
void SlFile_Platform::AdjustThreadDefaults_Traverse(SlThreadCreationParams&)
{
}
