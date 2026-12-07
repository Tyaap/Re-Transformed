#pragma once
#include "SiffQuickLookup.h"
#include "SumoList.h"

class CObjectEntry;

class QuickLookupManager
{
public:
    QuickLookupManager() {}
    void RegisterQuickLookupLibrary(Siff::QuickLookup::Header* header);  // no address of its own (inlined into QuickLookupLoader::Link)
    void UnregisterQuickLookupLibrary(Siff::QuickLookup::Header* header);  // no address of its own (inlined into QuickLookupLoader::Unlink)
    ~QuickLookupManager() {}
    void LinkObjectToQuickList(CObjectEntry*);  // 0x0049AE50

    SumoList<Siff::QuickLookup::Header, Siff::QuickLookup::Header::listHook> m_libraries; // +0x0
};

extern QuickLookupManager g_quicklook_manager;                            // 0x00EC1F4C
