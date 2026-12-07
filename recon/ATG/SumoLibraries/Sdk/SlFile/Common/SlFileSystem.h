#pragma once
#include <vector>
#include "SlCore/Common/SlStringT.h"
#include "SlFileDevice.h"

class SlFileHandle;

class SlFileSystem /* public  */
{
public:
    virtual ~SlFileSystem(); // 0x008F3524
    virtual const char *GetName() const = 0;
    virtual void OnAddFileSystem() {} // 0x0075B850
    virtual bool IsReady() { return true; } // 0x005FE060
    virtual bool CanRemoveWithHandlesLive() const = 0;
    virtual bool CanRemove() const { return true; } // 0x005FE060
    virtual SlFileHandle *CreateFileHandle(const SlStringT<char> &, unsigned int) = 0;
    virtual void GetDirectoryNamesInDirectory(::std::vector<SlStringT<char>> *, const SlStringT<char> &) const = 0;
    virtual void GetFileNamesInDirectory(::std::vector<SlStringT<char>> *, const SlStringT<char> &) const = 0;
    virtual bool DoesDirectoryExist(const SlStringT<char> &) const = 0;
    virtual bool DoesFileExist(const SlStringT<char> &) const = 0;
    virtual bool GetFileSize(unsigned int &, const SlStringT<char> &) const = 0;

    SlFileSystem();  // 0x0060D430
    // ~SlFileSystem();  // 0x0060D440
};
