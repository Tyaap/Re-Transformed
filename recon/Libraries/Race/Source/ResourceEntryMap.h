#pragma once
#include <map>
class ResourceDataBaseEntry;

// the resource entries by the hash of their path (+0x0 the comparator and allocator byte, +0x4 the
// head node, +0x8 the count; its std::_Tree bodies are shared with the other <unsigned int, T*> trees)
typedef std::map<unsigned int, ResourceDataBaseEntry*> ResourceEntryMap;
