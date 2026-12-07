#include "ResourceList.h"
#include "ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include <vector>
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include <algorithm>
#include <string.h>

// A list of resources to load together: the object holds a pointer to a vector (allocated on the first AddResource) of 0x28-byte entries:
// the resource type, its name (an SlStringT) and a flag passed to the loader. The resources themselves live in the resource manager; a
// resource record starts with a pointer to its data. The entry layout beyond the three fields is unknown; the entry and member names are
// descriptive.
// Adding, releasing and unloading. A name is added once (compared ignoring case), with the type to load it as (0: by its extension) and
// the loader flag; the vector (0x10 bytes) is made on the first add. ReleaseFileHandles closes each resource's open file; unloading tells
// the resource manager to drop each resource, last first, then frees the vector. The vector's own helpers (push_back, destroy, ...) are
// library code.

namespace
{
	typedef ::std::vector<ResourceListEntry> EntryVector;

	struct ResourceEntryNameLess
	{
		// kept: the std::sort predicate (the library helpers 0x0072A8D0 .. 0x0072B4F0 are instantiated with it)
		bool operator()(const ResourceListEntry& a, const ResourceListEntry& b) const
		{
			return _stricmp(a.m_name.AsChar(), b.m_name.AsChar()) < 0;
		}
	};
}

// The entries sorted by name, ignoring case (std::sort; its helpers are the library's, instantiated here).

ResourceList::ResourceList()
{
	m_pEntries = 0;
}

void* ResourceList::GetResourceData(const SlStringT<char>& name)
{
	const ResourceData* const resource = g_pResourceManager->GetResource(name);
	if (resource == 0)
	{
		return 0;
	}
	return resource->m_data;
}

ResourceData* ResourceList::GetResource(const SlStringT<char>& name)
{
	return g_pResourceManager->GetResource(name);
}

void ResourceList::StartLoadResources()
{
	if (m_pEntries == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_pEntries->size(); ++i)
	{
		g_pResourceManager->LoadResource((*m_pEntries)[i].m_name, (*m_pEntries)[i].m_type, (*m_pEntries)[i].m_flag);
	}
}

void ResourceList::ReleaseFileHandles()
{
	const EntryVector* const entries = m_pEntries;
	if (entries == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < static_cast<unsigned int>(m_pEntries->size()); ++i)
	{
		g_pResourceManager->DeleteFileHandle((*m_pEntries)[i].m_name);
	}
}

bool ResourceList::IsLoaded()
{
	if (m_pEntries == 0)
	{
		return false;
	}
	for (unsigned int i = 0; i < m_pEntries->size(); ++i)
	{
		if (g_pResourceManager->IsLoading((*m_pEntries)[i].m_name) != 0)
		{
			return false;
		}
	}
	return true;
}

bool ResourceList::IsLoading()
{
	if (m_pEntries == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < m_pEntries->size(); ++i)
	{
		if (g_pResourceManager->IsLoading((*m_pEntries)[i].m_name) != 0)
		{
			return 1;
		}
	}
	return 0;
}

int ResourceList::GetSize()
{
	const EntryVector* const entries = m_pEntries;
	if (entries == 0)
	{
		return 0;
	}
	return static_cast<int>(static_cast<unsigned int>(entries->size()));
}

ResourceData* ResourceList::GetResource(unsigned int index)
{
	const EntryVector* const entries = m_pEntries;
	if (index < static_cast<unsigned int>(entries->size()))
	{
		return g_pResourceManager->GetResource((*entries)[index].m_name);
	}
	return 0;
}

void ResourceList::AddResource(const SlStringT<char>& name)
{
	AddResource(name, ::eResourceType_None, false);
}

void ResourceList::AddResource(const SlStringT<char>& name, ::eResourceType type, bool flag)
{
	ResourceListEntry entry;
	entry.m_name = name;
	entry.m_type = type;
	entry.m_flag = flag;
	if (m_pEntries == 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		void* const memory = g_pGlobalAllocator->Alloc(0x10, 4, 0, 0);
		m_pEntries = new (memory) EntryVector();
	}
	for (unsigned int i = 0; i < static_cast<unsigned int>(m_pEntries->size()); ++i)
	{
		if (m_pEntries->at(i).m_name.CompareCaseInsensitive(name.AsChar()))
		{
			return;
		}
	}
	m_pEntries->push_back(entry);
}

void ResourceList::Sort()
{
	EntryVector* const entries = m_pEntries;
	::std::sort(entries->begin(), entries->end(), ResourceEntryNameLess());
}

void ResourceList::ClearResourceList()
{
	delete m_pEntries;
	m_pEntries = 0;
}

void ResourceList::UnloadResources()
{
	EntryVector* const entries = m_pEntries;
	if (entries == 0)
	{
		return;
	}
	for (unsigned int i = static_cast<unsigned int>(entries->size()); i != 0; --i)
	{
		g_pResourceManager->UnloadResource((*m_pEntries)[i - 1].m_name);
	}
	ClearResourceList();
}

// the entry with the name (compared with case): the resource manager drops the resource and the
// entry is erased; the vector is freed when it empties
void ResourceList::UnloadResource(const char* name)
{
	if (m_pEntries == 0)
	{
		return;
	}
	for (EntryVector::iterator it = m_pEntries->begin(); it != m_pEntries->end(); ++it)
	{
		if (it->m_name == name)
		{
			g_pResourceManager->UnloadResource(it->m_name);
			m_pEntries->erase(it);
			if (m_pEntries->size() == 0)
			{
				ClearResourceList();
			}
			return;
		}
	}
}

// the list's resources unloaded (the destructor is a jump to UnloadResources)
ResourceList::~ResourceList()
{
	UnloadResources();
}
