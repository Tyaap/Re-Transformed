#pragma once
#include <map>

class ResourceDataBaseEntry;

// the resource entries by the hash of their path
typedef std::map<unsigned int, ResourceDataBaseEntry*> ResourceEntryMap;
