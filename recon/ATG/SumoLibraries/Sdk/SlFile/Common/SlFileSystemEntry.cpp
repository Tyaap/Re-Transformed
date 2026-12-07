
#include "SlFileSystemEntry.h"
#include "SlFileDevice.h"
#include "SlCore/Common/SlStringT.h"
#include <vector>

namespace
{
	typedef std::vector<SlFileSystemEntry*> EntryVector;
	typedef std::vector<SlFileDirectory*> DirectoryVector;
}

const SlStringT<char>& SlFileSystemEntry::GetPathAndFilename() const
{
	return m_pathAndFilename;
}

SlFileDevice SlFileSystemEntry::GetDevice() const
{
	return m_device;
}

SlFileSystemEntry::~SlFileSystemEntry()
{
}

// 0x00609E30 folded into SumoNet::NetMatch::GetErrorCode on PC (identical code)
unsigned int SlFileSystemEntry::GetSize() const
{
	return m_size;
}

unsigned int SlFileDirectory::GetNumDirectories() const
{
	return static_cast<unsigned int>(m_directories.size());
}

SlFileDirectory* SlFileDirectory::GetDirectory(unsigned int index) const
{
	return m_directories[index];
}

unsigned int SlFileDirectory::GetNumFiles() const
{
	return static_cast<unsigned int>(m_files.size());
}

SlFileSystemEntry* SlFileDirectory::GetFile(unsigned int index) const
{
	return m_files[index];
}

SlFileSystemEntry::SlFileSystemEntry(unsigned int isDirectory, unsigned int size, const SlStringT<char>& filename, const SlStringT<char>& pathAndFilename,
	const SlFileDevice& device)
	: m_isDirectory(isDirectory), m_size(size), m_filename(filename), m_pathAndFilename(pathAndFilename), m_device(device)
{
}

// a path's file: its first part names a subdirectory, the last one a file of the directory
SlFileSystemEntry* SlFileDirectory::FindFileInternal(const SlStringT<char>& pathIn, SlFileDirectory* directory)
{
	const SlStringT<char> path(pathIn);
	const int slash = path.FindFirst('/');
	if (slash == -1)
	{
		EntryVector& files = directory->m_files;
		for (unsigned int i = 0; i < files.size(); ++i)
		{
			if (files[i]->m_filename == path)
			{
				return files[i];
			}
		}
		return 0;
	}
	SlStringT<char> rest;
	SlStringT<char>::IntAssign(rest, path.AsChar() + slash + 1, path.GetLength() - slash);
	SlStringT<char> first;
	SlStringT<char>::IntAssign(first, path.AsChar(), slash);
	DirectoryVector& directories = directory->m_directories;
	for (unsigned int i = 0; i < directories.size(); ++i)
	{
		if (directories[i]->m_filename == first)
		{
			return FindFileInternal(rest, directories[i]);
		}
	}
	return 0;
}

SlFileDirectory* SlFileDirectory::FindDirectoryInternal(const SlStringT<char>& pathIn, SlFileDirectory* directory)
{
	const SlStringT<char> path(pathIn);
	const int slash = path.FindFirst('/');
	DirectoryVector& directories = directory->m_directories;
	if (slash == -1)
	{
		for (unsigned int i = 0; i < directories.size(); ++i)
		{
			if (directories[i]->m_filename == path)
			{
				return directories[i];
			}
		}
		return 0;
	}
	SlStringT<char> rest;
	SlStringT<char>::IntAssign(rest, path.AsChar() + slash + 1, path.GetLength() - slash);
	SlStringT<char> first;
	SlStringT<char>::IntAssign(first, path.AsChar(), slash);
	for (unsigned int i = 0; i < directories.size(); ++i)
	{
		if (directories[i]->m_filename == first)
		{
			return FindDirectoryInternal(rest, directories[i]);
		}
	}
	return 0;
}

SlFileSystemEntry* SlFileDirectory::FindFile(const SlStringT<char>& path, SlFileDirectory* directory)
{
	SlStringT<char> cachePath(path);  // as the cache keeps it: lower case, '/' separators
	cachePath.SetToLower();
	cachePath.Replace('\\', '/');
	return FindFileInternal(cachePath, directory);
}

// an empty path names no directory
SlFileDirectory* SlFileDirectory::FindDirectory(const SlStringT<char>& path, SlFileDirectory* directory)
{
	if (path.m_pData == 0 || path.m_pData[0] == '\0')
	{
		return directory;
	}
	SlStringT<char> cachePath(path);  // as the cache keeps it: lower case, '/' separators
	cachePath.SetToLower();
	cachePath.Replace('\\', '/');
	return FindDirectoryInternal(cachePath, directory);
}

SlFileDirectory::SlFileDirectory(const SlStringT<char>& name, const SlStringT<char>& path, const SlFileDevice& device)
	: SlFileSystemEntry(1, 0, name, path, device)
{
}

void SlFileDirectory::AddSubDirectory(SlFileDirectory* directory)
{
	m_directories.push_back(directory);
}

void SlFileDirectory::AddFile(SlFileSystemEntry* file)
{
	m_files.push_back(file);
}

// the files and subdirectories (recursively) deleted, then the lists and the entry
SlFileDirectory::~SlFileDirectory()
{
	EntryVector& files = m_files;
	for (unsigned int i = 0; i < files.size(); ++i)
	{
		if (files.at(i) != 0)
		{
			files.at(i)->~SlFileSystemEntry();
			operator delete(files.at(i));
		}
	}
	files.clear();
	DirectoryVector& directories = m_directories;
	for (unsigned int i = 0; i < directories.size(); ++i)
	{
		if (directories.at(i) != 0)
		{
			directories.at(i)->~SlFileDirectory();
			operator delete(directories.at(i));
		}
	}
	directories.clear();
}
