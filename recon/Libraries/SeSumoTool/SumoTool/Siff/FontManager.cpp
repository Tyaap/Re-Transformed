// The font manager keeps its packs in a list (the newest first, the oldest last); a pack links to
// the next and back. Registering a pack puts it at the head after turning each glyph of the pack's fonts
// (0x24 bytes each) that has a page (not 0 and not negative) from its page's texture name into
// the texture (the load set's texture lookup: its place in the atlas and size) with its texel
// coordinates moved into the atlas half a texel in, marked done (0x80).
#include "FontManager.h"
#include "SiffLoader.h"
#include "SiffFont.h"
#include "SceneManager.h"

FontManager g_font_manager;  // 0x00EC1F44

namespace Siff { namespace Font { class Header; }}

void FontManager::RegisterFontPack(Siff::Font::Header* header, SiffLoadSet* loadSet)
{
	float atlasTop = 0.0f;
	float atlasLeft = 0.0f;
	unsigned int page = 0;
	ST_EmTextureEntry* texture = 0;
	float atlasBottom = 0.0f;
	float atlasRight = 0.0f;
	int width = 0;
	int height = 0;
	float halfX = 0.0f;
	float halfY = 0.0f;
	for (unsigned int f = 0; f < header->m_fontCount; ++f)
	{
		const Siff::Font::FontData* const font = header->m_ppFonts[f];
		for (int g = 0; g < static_cast<int>(font->m_glyphCount); ++g)
		{
			Siff::Font::Glyph& glyph = font->m_pGlyphs[g];
			const unsigned short flags = glyph.m_flags;
			if (flags == 0 || static_cast<signed char>(flags) < 0)
			{
				continue;
			}
			const unsigned int name = glyph.m_pageHash;
			if (page != name)
			{
				texture = loadSet->m_textures.GetTexture(name, atlasTop, atlasLeft, atlasBottom, atlasRight, width, height);
				halfX = (1.0f / static_cast<float>(width)) * 0.5f;
				halfY = (1.0f / static_cast<float>(height)) * 0.5f;
				page = name;
			}
			glyph.m_pTexture = texture;
			glyph.m_v0 = halfY + atlasTop + static_cast<float>(glyph.m_y) / static_cast<float>(height);
			glyph.m_u0 = halfX + atlasLeft + static_cast<float>(glyph.m_x) / static_cast<float>(width);
			glyph.m_v1 = (glyph.m_v0 - halfY) + static_cast<float>(glyph.m_height) / static_cast<float>(height);
			glyph.m_flags |= Siff::Font::Glyph::kGlyph_Registered;
			glyph.m_u1 = (glyph.m_u0 - halfX) + static_cast<float>(glyph.m_width) / static_cast<float>(width);
		}
	}
	// (the original listed the pack first, so the main thread could find a font whose glyphs still had texture names
	// in place of textures)
	SlMutexLock lock(g_SiffRegistryLock);
	m_fontPacks.InsertStart(header);
}

void FontManager::UnregisterFontPack(Siff::Font::Header* header)
{
	SlMutexLock lock(g_SiffRegistryLock);
	m_fontPacks.Remove(header);
}

// The font with that name hash, or null: each pack (newest first) looks it up with its two-level
// hash (the pack's font count, displacement table and fonts; a font starts with its hash).
Siff::Font::FontData* FontManager::FindFont(unsigned int hash)
{
	SlMutexLock lock(g_SiffRegistryLock);
	Siff::Font::FontData* found = 0;
	const Siff::Font::Header* node = m_fontPacks.m_pHead;
	while (node != 0 && found == 0)
	{
		const Siff::Font::Header* const pack = node;
		const unsigned int count = pack->m_fontCount;
		node = pack->m_pNext;
		Siff::Font::FontData* const font = pack->m_ppFonts[(pack->m_pDisplacements[hash % count] ^ hash) % count];
		found = font->m_hash == hash ? font : 0;
	}
	return found;
}

// The font's glyph for a character by its two-level hash, or for '?' when it has none.
Siff::Font::Glyph* FontData_FindGlyph(const Siff::Font::FontData* font, unsigned short code)
{
	Siff::Font::Glyph* found = 0;
	if (font != 0)
	{
		const int count = font->m_glyphCount;
		Siff::Font::Glyph* const glyphs = font->m_pGlyphs;
		const unsigned int* const displacements = font->m_pDisplacements;
		const int character = code;
		Siff::Font::Glyph* glyph = &glyphs[(displacements[character % count] ^ character) % static_cast<unsigned int>(count)];
		found = glyph->m_code == code ? glyph : 0;
		if (found == 0)
		{
			glyph = &glyphs[(displacements['?' % count] ^ '?') % static_cast<unsigned int>(count)];
			found = glyph->m_code == '?' ? glyph : 0;
		}
	}
	return found;
}

// The kerning between two characters, 0 when none is set: a two-level hash of their pair.
int FontData_GetKerning(const Siff::Font::FontData* font, unsigned short high, unsigned short low)
{
	const unsigned int buckets = font->m_kerningCount;
	if (buckets != 0)
	{
		const unsigned int key = static_cast<unsigned int>(high) << 16 | low;
		const unsigned int slot = (font->m_pKerningDisplacements[key % buckets] ^ key) % buckets;
		const unsigned int* const pair = font->m_pKerningPairs + slot * 2;
		if (pair[0] == key)
		{
			return static_cast<int>(pair[1]);
		}
	}
	return 0;
}

// The width of the text's longest line in pixels. Characters up to 7 have no glyph.
int __stdcall FontData_GetTextWidth(const Siff::Font::FontData* font, const unsigned short* text)
{
	int widest = 0;
	int width = 0;
	unsigned int previous = 0xFFFFFFFF;
	if (font != 0 && text != 0)
	{
		for (unsigned short code = *text; code != 0; code = *++text)
		{
			if (code == '\n')
			{
				if (widest < width)
				{
					widest = width;
				}
				width = 0;
			}
			else if (code > 7)
			{
				const Siff::Font::Glyph* const glyph = FontData_FindGlyph(font, code);
				if (glyph != 0)
				{
					if (static_cast<short>(previous) != -1)
					{
						width += FontData_GetKerning(font, code, static_cast<unsigned short>(previous));
					}
					width += glyph->m_advance;
					previous = code;
				}
			}
		}
		if (widest < width)
		{
			widest = width;
		}
	}
	return widest;
}

// The text copied with its line ends moved to fit the width: a character past the width turns the
// last white space before it, or else the next one after it, into a line end. Characters the font
// lacks count as question marks, and without a font nothing moves.
void FontData_WrapText(unsigned short* dest, const unsigned short* text, const Siff::Font::FontData* font, float maxWidth)
{
	int length = 0;
	for (unsigned short code = text[0]; code != 0; code = text[length])
	{
		dest[length++] = code;
	}
	dest[length] = 0;

	int sinceLineStart = 0;
	const int limit = static_cast<int>(maxWidth);
	int x = 0;
	int breakX = 0;
	unsigned short* cursor = dest;
	unsigned short* breakAt = dest;
	while (*cursor != 0)
	{
		const unsigned int code = *cursor;
		if (code == '\n')
		{
			x = 0;
		}
		if (code <= ' ' && code != '\t')
		{
			breakX = x;
			breakAt = cursor;
		}
		const Siff::Font::Glyph* glyph = 0;
		if (font != 0)
		{
			glyph = font->FindGlyph(static_cast<unsigned short>(code));
			if (glyph == 0)
			{
				glyph = font->FindGlyph('?');
			}
		}
		if (glyph != 0)
		{
			if (sinceLineStart > 0)
			{
				x += font->GetKerning(cursor[-1], static_cast<unsigned short>(code));
			}
			if (glyph->m_quadWidth + glyph->m_bearingX + x > limit)
			{
				if (breakX == 0)
				{
					while (*cursor > ' ' || *cursor == '\t')
					{
						++cursor;
					}
					breakAt = cursor;
				}
				if (*breakAt != 0)
				{
					*breakAt = '\n';
					cursor = breakAt + 1;
					breakX = 0;
					x = 0;
					sinceLineStart = 0;
				}
				continue;
			}
			x += glyph->m_advance;
		}
		++cursor;
		++sinceLineStart;
	}
}
