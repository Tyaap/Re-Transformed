#pragma once
#include "SlCore/Common/SlStringT.h"
#include "ResourceListEntry.h"
#include "ResourceData.h"
#include <vector>

class ResourceList
{
public:
	~ResourceList();  // 0x0072BB70
	void* GetResourceData(const SlStringT<char>& name);  // 0x0072A2C0
	ResourceList();  // 0x00404320
	ResourceData* GetResource(const SlStringT<char>& name);  // 0x0072A2E0
	void StartLoadResources();  // 0x0072A2F0
	void ReleaseFileHandles();  // 0x0072A370
	bool IsLoaded();  // 0x0072A3E0
	bool IsLoading();  // 0x0072A450
	int GetSize();  // 0x0072A4C0
	ResourceData* GetResource(unsigned int index);  // 0x0072A4E0
	void SortList();  // 0x0072B570
	void ClearResourceList();  // 0x0072B6D0
	void AddResource(const SlStringT<char>& name);  // 0x0072B710
	void AddResource(const SlStringT<char>& name, eResourceType type, bool flag);  // 0x0072B890
	void UnloadResources();  // 0x0072BA10
	void UnloadResource(const char* name);  // 0x0072BA90

	std::vector<ResourceListEntry>* m_pEntries; // +0x0
};
