#pragma once

namespace Siff { namespace Font { class Header; }}
namespace Siff { namespace Font { struct FontData; }}
// Hand-written. A SumoTool font pack chunk (FontLoader::Link/Unlink, FontManager): the pack is a
// node of the font manager's list of packs (g_font_manager), then a two-level
// hash of its fonts (FontManager::FindFont). A font's glyphs name their page's texture by hash and
// give pixel rectangles until FontManager::RegisterFontPack turns them into the atlas texture and
// texel coordinates (flag 0x80).
// Guessed: the names.

class ST_EmTextureEntry;

namespace Siff
{
	namespace Font
	{
		// a glyph (0x24 bytes apart)
		struct Glyph
		{
			union
			{
				unsigned int m_pageHash;            // +0x00 its page's texture name hash
				ST_EmTextureEntry* m_pTexture;    // +0x00 once registered
			};
			union { int m_x; float m_u0; };         // +0x04 pixels, then texels
			union { int m_y; float m_v0; };         // +0x08
			union { int m_width; float m_u1; };     // +0x0C
			union { int m_height; float m_v1; };    // +0x10
			short m_quadWidth;                      // +0x14 the drawn quad's size
			short m_quadHeight;                     // +0x16
			unsigned short m_code;                  // +0x18 the character
			short m_bearingX;                       // +0x1A from the pen to the quad's left
			short m_advance;                        // +0x1C pixels to the next character
			short m_bearingY;                       // +0x1E from the baseline up to the quad's top
			unsigned short m_flags;                 // +0x20 0: no page; 0x80: registered
			unsigned short m_pad22;
		};

		struct FontData
		{
			unsigned int m_hash;            // +0x00 the font's name hash
			unsigned short m_glyphCount;    // +0x04
			unsigned short m_kerningCount;  // +0x06 the kerning hash's size
			const unsigned int* m_pDisplacements;   // +0x08 the glyph hash's first-level table
			const unsigned int* m_pKerningDisplacements;   // +0x0C the kerning hash's first-level table
			Glyph* m_pGlyphs;               // +0x10
			const unsigned int* m_pKerningPairs;           // +0x14 key and value pairs
			unsigned int m_unknown18;
			int m_lineHeight;               // +0x1C pixels from one line to the next
			float m_scaleX;                 // +0x20 pixels to screen units
			float m_scaleY;                 // +0x24

			// a glyph by its character, 0 when the font has none
			const Glyph* FindGlyph(unsigned short code) const
			{
				const unsigned int count = m_glyphCount;
				const unsigned int key = code;
				const Glyph* const glyph = &m_pGlyphs[(m_pDisplacements[static_cast<int>(key) % static_cast<int>(count)] ^ key) % count];
				return glyph->m_code == code ? glyph : 0;
			}
			// the adjustment between two characters
			int GetKerning(unsigned short previous, unsigned short code) const
			{
				const unsigned int count = m_kerningCount;
				if (count == 0)
				{
					return 0;
				}
				const unsigned int key = static_cast<unsigned int>(code) << 16 | previous;
				const unsigned int* const pair = &m_pKerningPairs[((m_pKerningDisplacements[key % count] ^ key) % count) * 2];
				return pair[0] == key ? pair[1] : 0;
			}
			// what a character adds to a line's width, with the previous character kept up to date;
			// an unknown character shows as a question mark
			int AddWidth(unsigned short code, unsigned short& previous) const
			{
				const Glyph* glyph = FindGlyph(code);
				if (glyph == 0)
				{
					glyph = FindGlyph('?');
					if (glyph == 0)
					{
						return 0;
					}
				}
				int width = 0;
				if (previous != 0xFFFF)
				{
					width = GetKerning(previous, code);
				}
				previous = code;
				return width + glyph->m_advance;
			}
			int GetStringWidth(const unsigned short* text) const;   // 0x00499C10 (this in ESI)
			int GetStringWidth(const unsigned short* text, unsigned int maxLength) const;   // 0x00499D40 (this in ESI)
		};

		class Header
		{
		public:
			// the font manager's list links
			struct listHook
			{
				static Header*& GetNext(Header* node) { return node->m_pNext; }
				static Header*& GetPrevious(Header* node) { return node->m_pPrevious; }
			};

			Header* m_pNext;                        // +0x00
			Header* m_pPrevious;                    // +0x04
			unsigned int m_fontCount;               // +0x08
			const unsigned int* m_pDisplacements;   // +0x0C the hash's first-level table
			FontData** m_ppFonts;                   // +0x10
		};
	}
}
