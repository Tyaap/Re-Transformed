// Link registers a quick lookup library chunk (a Siff::QuickLookup::Header) with the quick lookup
// manager; Unlink takes it out again.
#include "SlMemory/Common/SlMemory.h"
#include "QuickLookupLoader.h"
#include "QuickLookupManager.h"

void QuickLookupLoader::Link(char* data, unsigned int size, bool flag, void* loadSet, const char* name) const
{
	g_quicklook_manager.RegisterQuickLookupLibrary(reinterpret_cast<Siff::QuickLookup::Header*>(data));
}

void QuickLookupLoader::Unlink(char* data, unsigned int size, void* loadSet) const
{
	g_quicklook_manager.UnregisterQuickLookupLibrary(reinterpret_cast<Siff::QuickLookup::Header*>(data));
}
