#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlPackFileTOCEntry.h"
#include "SlFileSystem.h"

class SlFileHandle;

class SlFileSystemPackFile : public SlFileSystem
{
public:
    virtual ~SlFileSystemPackFile(); // 0x008F49C0
    virtual const char* GetName() const override; // 0x008F49B0
    virtual bool IsReady() override; // 0x008F4C60
    virtual bool CanRemoveWithHandlesLive() const { return false; } // 0x005D77E0
    virtual SlFileHandle* CreateFileHandle(const SlStringT<char>&, unsigned int) override; // 0x008F5160
    virtual void GetDirectoryNamesInDirectory(::std::vector<SlStringT<char>> *, const SlStringT<char> &) const override; // 0x008F5420
    virtual void GetFileNamesInDirectory(::std::vector<SlStringT<char>> *, const SlStringT<char> &) const override; // 0x008F5440
    virtual bool DoesDirectoryExist(const SlStringT<char>&) const override; // 0x008F5460
    virtual bool DoesFileExist(const SlStringT<char>&) const override; // 0x008F5490
    virtual bool GetFileSize(unsigned int&, const SlStringT<char>&) const override; // 0x008F5200

    static void MaybeUnmungeTOCData(void *, unsigned int);
    void Construct(const SlStringT<char> &, const SlStringT<char> &);
    const SlPackFileTOCEntry *FindTOCEntryByName(const SlStringT<char> &, bool, ::std::vector<SlStringT<char>> *) const;
    void GetThingNamesInDirectory(::std::vector<SlStringT<char>> *, const SlStringT<char> &, bool) const;

    // MaybeUnmungeTOCData(void*, unsigned int) static;  // 0x008F4870
    // ~SlFileSystemPackFile();  // 0x008F48B0
    SlFileSystemPackFile(const SlStringT<char>&, const SlStringT<char>&, bool);  // 0x008F4A00
    SlFileSystemPackFile(const SlStringT<char>&, const SlStringT<char>&, const void*, unsigned int, SlFileHandle**, bool);  // 0x008F4AD0
    // FindTOCEntryByName(const SlStringT<char>&, bool, std::vector<SlStringT<char>>*) const;  // 0x008F4F60
    // GetThingNamesInDirectory(std::vector<SlStringT<char>>*, const SlStringT<char>&, bool) const;  // 0x008F5240

    int m_state; // +0x4
    SlStringT<char> m_name; // +0x8
    SlFileHandle * m_pTOCHandle; // +0x28
    SlPackFileTOC * m_pTOC; // +0x2C
    unsigned int m_tocSize; // +0x30
    SlFileHandle ** m_ppPackHandles; // +0x34
    SlStringT<char> m_mountPath; // +0x38
    bool m_ownsPackHandles; // +0x58
};
