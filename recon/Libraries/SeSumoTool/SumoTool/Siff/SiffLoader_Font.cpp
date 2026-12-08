// Link registers a font pack chunk with the font manager when the load set exists; Unlink takes it
// out of the font manager's list of packs again.
#include "SlMemory/Common/SlMemory.h"
#include "FontLoader.h"
#include "FontManager.h"
#include "SiffFont.h"

class SiffLoadSet;

namespace Siff { namespace Font { class Header; }}

void FontLoader::Link(char* data, unsigned int size, bool flag, void* loadSet, const char* name) const
{
	if (loadSet != 0)
	{
		g_font_manager.RegisterFontPack(reinterpret_cast<Siff::Font::Header*>(data), static_cast<SiffLoadSet*>(loadSet));
	}
}

void FontLoader::Unlink(char* data, unsigned int size, void* loadSet) const
{
	g_font_manager.UnregisterFontPack(reinterpret_cast<Siff::Font::Header*>(data));
}
