#pragma once
#include "SiffQuickLookup.h"
#include "SumoList.h"

class CObjectEntry;

class QuickLookupManager
{
public:
	QuickLookupManager() {}
	void RegisterQuickLookupLibrary(Siff::QuickLookup::Header* header);
	void UnregisterQuickLookupLibrary(Siff::QuickLookup::Header* header);
	~QuickLookupManager() {}
	void LinkObjectToQuickList(CObjectEntry* object);  // 0x0049AE50

	SumoList<Siff::QuickLookup::Header, Siff::QuickLookup::Header::listHook> m_libraries; // +0x0
};

extern QuickLookupManager g_quicklook_manager;  // 0x00EC1F4C
