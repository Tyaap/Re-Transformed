#pragma once
#include "SlCore/Common/SlStringT.h"
#include <vector>
#include "ResourceListEntry.h"
#include "ResourceData.h"

class ResourceList
{
public:
    ~ResourceList();  // 0x0072BB70 (a jump to UnloadResources)
    void *GetResourceData(const SlStringT<char>&);
    ResourceList();  // 0x00404320
    // GetResourceData(const SlStringT<char>&);  // 0x0072A2C0 [callgraph3]
    ResourceData * GetResource(const SlStringT<char>&);  // 0x0072A2E0
    void StartLoadResources();  // 0x0072A2F0
    void ReleaseFileHandles();  // 0x0072A370
    bool IsLoaded();  // 0x0072A3E0 [callgraph3]
    bool IsLoading();  // 0x0072A450
    int GetSize();  // 0x0072A4C0 [callgraph2]
    ResourceData * GetResource(unsigned int);  // 0x0072A4E0 [file-fp]
    void Sort();  // 0x0072B570
    void ClearResourceList();  // 0x0072B6D0 [callgraph2]
    void AddResource(const SlStringT<char>&);  // 0x0072B710 [callgraph3]
    void AddResource(const SlStringT<char>&, ::eResourceType, bool);  // 0x0072B890 [callgraph3]
    void UnloadResources();  // 0x0072BA10 [callgraph3]
    void UnloadResource(const char*);  // 0x0072BA90

    ::std::vector<ResourceListEntry > * m_pEntries; // +0x0
};
