// The PC's directory file system (SlFileSystemDefault, 0x28 bytes, with the functions deleting destructor, GetName "Default",
// OnAddFileSystem, IsReady, may be removed (always), CreateFileHandle, GetDirectoryNamesInDirectory, GetFileNamesInDirectory,
// DoesDirectoryExist, DoesFileExist, GetFileSize) caches the device's directory tree: when it is added, a thread
// ("BuildDirectoryCache") walks the device (FindFirstFileEx from the device's root, recursively) into a tree of directories
// (SlFileDirectory, 0x6C: an entry, its files and its subdirectories as std::vectors of pointers) and files (SlFileSystemEntry,
// 0x4C: a directory flag, size, name, path, device), names in lower case with '/' separators. Its state is 0 idle, 1 building,
// 2 ready; the thread (with its entry and argument) and the tree are kept as well. Lookups lower-case the path, turn '\' into
// '/' and walk the tree a path part at a time.

#include "SlFileHandleDefault.h"
#include "SlFileSystem.h"
#include "SlFileSystemDefault.h"
#include "SlFileSystemEntry.h"
#include "SlFile/PcDx9/SlFile_Platform.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlFileDevice.h"
#include "SlCore/Common/SlStringT.h"
#include <vector>

namespace
{
	typedef std::vector<SlStringT<char> > NameVector;
}

const char* SlFileSystemDefault::GetName() const
{
	return "Default";
}

bool SlFileSystemDefault::IsReady()
{
	return m_state == kState_Ready;
}

// a handle of a cached file (any name when the flags create the file)
SlFileHandle* SlFileSystemDefault::CreateFileHandle(const SlStringT<char>& name, unsigned int flags)
{
	if (m_pCache == 0)
	{
		return 0;
	}
	SlFileSystemEntry* const entry = SlFileDirectory::FindFile(name, m_pCache);
	if ((flags & (SlFileHandle::kFlag_Create | SlFileHandle::kFlag_CreateNew)) == 0 && entry == 0)
	{
		return 0;
	}
	return new SlFileHandleDefault(name, entry);
}

bool SlFileSystemDefault::DoesDirectoryExist(const SlStringT<char>& name) const
{
	return m_pCache != 0 && SlFileDirectory::FindDirectory(name, m_pCache) != 0;
}

bool SlFileSystemDefault::DoesFileExist(const SlStringT<char>& name) const
{
	return m_pCache != 0 && SlFileDirectory::FindFile(name, m_pCache) != 0;
}

bool SlFileSystemDefault::GetFileSize(unsigned int& size, const SlStringT<char>& name) const
{
	size = 0;
	if (m_pCache != 0)
	{
		SlFileSystemEntry* const entry = SlFileDirectory::FindFile(name, m_pCache);
		if (entry != 0)
		{
			size = entry->GetSize();
			return true;
		}
	}
	return false;
}

SlFileSystemDefault::SlFileSystemDefault(SlFileDevice device)
	: m_state(kState_None), m_device(device), m_pCache(0)
{
}

unsigned int SlFileSystemDefault::BuildDirectoryCacheThread(void* data)
{
	SlFileSystemDefault* const fileSystem = static_cast<SlFileSystemDefault*>(data);
	SlFile_Platform::BuildDirectoryCache(&fileSystem->m_pCache, fileSystem->m_device);
	fileSystem->m_state = kState_Ready;
	return 0;
}

SlFileSystemDefault::~SlFileSystemDefault()
{
	m_thread.Wait(-1);
	delete m_pCache;
}

// the cache is built by its own thread when the file system is added
void SlFileSystemDefault::OnAddFileSystem()
{
	if (m_state != kState_None)
	{
		return;
	}
	SlThreadCreationParams creation = { &BuildDirectoryCacheThread, this, 0, "BuildDirectoryCache", -99999, 0x80000000 };
	SlFile_Platform::AdjustThreadDefaults_Traverse(creation);
	m_state = kState_Building;
	m_thread.Start(creation);
}

void SlFileSystemDefault::GetDirectoryNamesInDirectory(NameVector* names, const SlStringT<char>& directory) const
{
	if (m_pCache == 0)
	{
		return;
	}
	SlFileDirectory* const found = SlFileDirectory::FindDirectory(directory, m_pCache);
	if (found != 0)
	{
		for (unsigned int i = 0; i < found->GetNumDirectories(); ++i)
		{
			names->push_back(found->GetDirectory(i)->GetPathAndFilename());
		}
	}
}

void SlFileSystemDefault::GetFileNamesInDirectory(NameVector* names, const SlStringT<char>& directory) const
{
	if (m_pCache == 0)
	{
		return;
	}
	SlFileDirectory* const found = SlFileDirectory::FindDirectory(directory, m_pCache);
	if (found != 0)
	{
		for (unsigned int i = 0; i < found->GetNumFiles(); ++i)
		{
			names->push_back(found->GetFile(i)->GetPathAndFilename());
		}
	}
}

// The body below is the class's own.
bool SlFileSystemDefault::CanRemoveWithHandlesLive() const
{
	return true;
}
