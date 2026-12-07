#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlFileSystem.h"

class SlFileDirectory;
class SlFileHandle;

class SlFileSystemDefault : public SlFileSystem
{
public:
    // Guessed: the names. m_state: the directory cache not started, being built (its thread), ready (IsReady).
    enum
    {
        kState_None = 0,
        kState_Building = 1,
        kState_Ready = 2
    };

    virtual ~SlFileSystemDefault(); // 0x0060BA50
    virtual const char* GetName() const override; // 0x0060B780
    virtual void OnAddFileSystem() override; // 0x0060B9E0
    virtual bool IsReady() override; // 0x0060B790
    virtual bool CanRemoveWithHandlesLive() const override; // 0x005FE060
    virtual SlFileHandle* CreateFileHandle(const SlStringT<char>&, unsigned int) override; // 0x0060B7B0
    virtual void GetDirectoryNamesInDirectory(::std::vector<SlStringT<char>> *, const SlStringT<char> &) const override; // 0x0060BA90
    virtual void GetFileNamesInDirectory(::std::vector<SlStringT<char>> *, const SlStringT<char> &) const override; // 0x0060BBC0
    virtual bool DoesDirectoryExist(const SlStringT<char>&) const override; // 0x0060B850
    virtual bool DoesFileExist(const SlStringT<char>&) const override; // 0x0060B880
    virtual bool GetFileSize(unsigned int&, const SlStringT<char>&) const override; // 0x0060B8B0

    static unsigned int BuildDirectoryCacheThread(void *);

    SlFileSystemDefault(SlFileDevice);  // 0x0060B8F0
    // BuildDirectoryCacheThread(void*) static;  // 0x0060B930
    // ~SlFileSystemDefault();  // 0x0060B950

    int m_state; // +0x4
    SlFileDevice m_device; // +0x8
    SlThread_Platform m_thread; // +0xC
    SlFileDirectory * m_pCache; // +0x24
};
