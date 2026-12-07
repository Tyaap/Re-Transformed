#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlFileDevice.h"
#include <vector>

class SlFileSystemEntry
{
public:
    unsigned int GetSize() const;  // 0x00609E30 folded into SumoNet::NetMatch::GetErrorCode on PC
    const SlStringT<char>& GetPathAndFilename() const;  // 0x0060C9E0
    SlFileDevice GetDevice() const;  // 0x0060C9F0
    ~SlFileSystemEntry();  // 0x0060CA00
    SlFileSystemEntry(unsigned int, unsigned int, const SlStringT<char>&, const SlStringT<char>&, const SlFileDevice&);  // 0x0060CAA0

    unsigned int m_isDirectory; // +0x0
    unsigned int m_size; // +0x4
    SlStringT<char> m_filename; // +0x8
    SlStringT<char> m_pathAndFilename; // +0x28
    SlFileDevice m_device; // +0x48
};

// Base class given by hand (docs/Overrides.csv).
class SlFileDirectory : public SlFileSystemEntry
{
public:
    unsigned int GetNumDirectories() const;  // 0x0060CA60
    SlFileDirectory* GetDirectory(unsigned int) const;  // 0x0060CA70
    unsigned int GetNumFiles() const;  // 0x0060CA80
    SlFileSystemEntry* GetFile(unsigned int) const;  // 0x0060CA90
    static SlFileSystemEntry* FindFileInternal(const SlStringT<char>&, SlFileDirectory*);  // 0x0060CB50
    static SlFileDirectory* FindDirectoryInternal(const SlStringT<char>&, SlFileDirectory*);  // 0x0060CDB0
    static SlFileSystemEntry* FindFile(const SlStringT<char>&, SlFileDirectory*);  // 0x0060D010
    static SlFileDirectory* FindDirectory(const SlStringT<char>&, SlFileDirectory*);  // 0x0060D0E0
    SlFileDirectory(const SlStringT<char>&, const SlStringT<char>&, const SlFileDevice&);  // 0x0060D1B0
    void AddSubDirectory(SlFileDirectory*);  // 0x0060D1F0
    void AddFile(SlFileSystemEntry*);  // 0x0060D200
    ~SlFileDirectory();  // 0x0060D210

    ::std::vector<SlFileSystemEntry *> m_files; // +0x4C
    ::std::vector<SlFileDirectory *> m_directories; // +0x5C
};
