#pragma once
#include "SiffFont.h"
#include "SumoList.h"

namespace Siff { namespace Font { class Header; }}

class SiffLoadSet;

class FontManager
{
public:
    FontManager() {}
    void UnregisterFontPack(Siff::Font::Header* header);  // no address of its own (inlined into FontLoader::Unlink)
    ~FontManager() {}
    void RegisterFontPack(Siff::Font::Header*, SiffLoadSet*);  // 0x00499950
    Siff::Font::FontData * FindFont(unsigned int);  // 0x00499B00

    SumoList<Siff::Font::Header, Siff::Font::Header::listHook> m_fontPacks; // +0x0
};

Siff::Font::Glyph* FontData_FindGlyph(const Siff::Font::FontData* font, unsigned short code);  // 0x00499B50
int FontData_GetKerning(const Siff::Font::FontData* font, unsigned short high, unsigned short low);  // 0x00499BC0
int __stdcall FontData_GetTextWidth(const Siff::Font::FontData* font, const unsigned short* text);  // 0x00499E80
void FontData_WrapText(unsigned short* dest, const unsigned short* text, const Siff::Font::FontData* font, float maxWidth);  // 0x00499F20

extern FontManager g_font_manager;                                        // 0x00EC1F44
