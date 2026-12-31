#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlFileDevice.h"
#include <vector>

class SlFileSystemEntry
{
public:
	unsigned int GetSize() const;  // 0x00609E30 folded into SumoNet::NetMatch::GetError on PC
	const SlStringT<char>& GetPathAndFilename() const;  // 0x0060C9E0
	SlFileDevice GetDevice() const;  // 0x0060C9F0
	~SlFileSystemEntry();  // 0x0060CA00
	SlFileSystemEntry(unsigned int isDirectory, unsigned int size, const SlStringT<char>& filename, const SlStringT<char>& pathAndFilename,
		const SlFileDevice& device);  // 0x0060CAA0

	unsigned int m_isDirectory; // +0x0
	unsigned int m_size; // +0x4
	SlStringT<char> m_filename; // +0x8
	SlStringT<char> m_pathAndFilename; // +0x28
	SlFileDevice m_device; // +0x48
};

class SlFileDirectory : public SlFileSystemEntry
{
public:
	unsigned int GetNumDirectories() const;  // 0x0060CA60
	SlFileDirectory* GetDirectory(unsigned int index) const;  // 0x0060CA70
	unsigned int GetNumFiles() const;  // 0x0060CA80
	SlFileSystemEntry* GetFile(unsigned int index) const;  // 0x0060CA90
	static SlFileSystemEntry* FindFileInternal(const SlStringT<char>& pathIn, SlFileDirectory* directory);  // 0x0060CB50
	static SlFileDirectory* FindDirectoryInternal(const SlStringT<char>& pathIn, SlFileDirectory* directory);  // 0x0060CDB0
	static SlFileSystemEntry* FindFile(const SlStringT<char>& path, SlFileDirectory* directory);  // 0x0060D010
	static SlFileDirectory* FindDirectory(const SlStringT<char>& path, SlFileDirectory* directory);  // 0x0060D0E0
	SlFileDirectory(const SlStringT<char>& name, const SlStringT<char>& path, const SlFileDevice& device);  // 0x0060D1B0
	void AddSubDirectory(SlFileDirectory* directory);  // 0x0060D1F0
	void AddFile(SlFileSystemEntry* file);  // 0x0060D200
	~SlFileDirectory();  // 0x0060D210

	std::vector<SlFileSystemEntry*> m_files; // +0x4C
	std::vector<SlFileDirectory*> m_directories; // +0x5C
};
