// The layouts of the SumoTool files' chunks (menus, HUD, texts, fonts).
#include "DataLayout.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffFont.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffKeyFrame.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffStringTable.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_TexturePack.h"

namespace
{
	using namespace Siff::Object;
	using namespace Siff::EMTexture;
	using Siff::Font::FontData;
	using Siff::Font::Glyph;
	typedef Siff::Font::Header FontHeader;
	typedef Siff::Object::Header ObjectHeader;
	typedef Siff::Text::Header TextHeader;

	// SumoToolEm/ST_TexturePack.h
	DC_MEMBERS(Texture)
	{
		DC_POINTER(Texture, m_pDds, 0x0),
		DC_PLAIN(Texture, m_ddsSize, 0x4),
	};
	DC_LAYOUT(Texture, 0x8);

	DC_MEMBERS(TextureEntry)
	{
		DC_PLAIN(TextureEntry, m_hash, 0x0),
		DC_PLAIN(TextureEntry, m_uv, 0x4),
		DC_PLAIN(TextureEntry, m_package, 0x24),
	};
	DC_LAYOUT(TextureEntry, 0x28);

	DC_MEMBERS(TexturePack)
	{
		DC_PLAIN(TexturePack, m_numTextures, 0x0),
		DC_PLAIN(TexturePack, m_numPackages, 0x4),
		DC_ARRAY(TexturePack, m_pPackages, 0x8, Texture, m_numPackages),
		DC_TRAILING(TexturePack, m_textures, 0xC, TextureEntry, m_numTextures),
	};
	DC_LAYOUT(TexturePack, 0x34);

	// Siff/SiffStringTable.h
	DC_MEMBERS(SiffStringEntry)
	{
		DC_PLAIN(SiffStringEntry, m_hash, 0x0),
		DC_POINTER(SiffStringEntry, m_pString, 0x4),
	};
	DC_LAYOUT(SiffStringEntry, 0x8);

	DC_MEMBERS(TextHeader)
	{
		DC_POINTER(TextHeader, m_pNext, 0x0),
		DC_POINTER(TextHeader, m_pPrevious, 0x4),
		DC_PLAIN(TextHeader, m_buckets, 0x8),
		DC_POINTER(TextHeader, m_pStarts, 0xC),
		DC_ARRAY(TextHeader, m_pEntries, 0x10, SiffStringEntry, m_buckets),
	};
	DC_LAYOUT(TextHeader, 0x14);

	// Siff/SiffFont.h
	DC_MEMBERS(Glyph)
	{
		DC_PLAIN(Glyph, m_pageHash, 0x0),   // the texture's pointer takes its place once registered
		DC_PLAIN(Glyph, m_x, 0x4),
		DC_PLAIN(Glyph, m_y, 0x8),
		DC_PLAIN(Glyph, m_width, 0xC),
		DC_PLAIN(Glyph, m_height, 0x10),
		DC_PLAIN(Glyph, m_quadWidth, 0x14),
		DC_PLAIN(Glyph, m_quadHeight, 0x16),
		DC_PLAIN(Glyph, m_code, 0x18),
		DC_PLAIN(Glyph, m_bearingX, 0x1A),
		DC_PLAIN(Glyph, m_advance, 0x1C),
		DC_PLAIN(Glyph, m_bearingY, 0x1E),
		DC_PLAIN(Glyph, m_flags, 0x20),
		DC_PLAIN(Glyph, m_pad22, 0x22),
	};
	DC_LAYOUT(Glyph, 0x24);

	DC_MEMBERS(FontData)
	{
		DC_PLAIN(FontData, m_hash, 0x0),
		DC_PLAIN(FontData, m_glyphCount, 0x4),
		DC_PLAIN(FontData, m_kerningCount, 0x6),
		DC_POINTER(FontData, m_pDisplacements, 0x8),
		DC_POINTER(FontData, m_pKerningDisplacements, 0xC),
		DC_ARRAY(FontData, m_pGlyphs, 0x10, Glyph, m_glyphCount),
		DC_POINTER(FontData, m_pKerningPairs, 0x14),
		DC_PLAIN(FontData, m_unknown18, 0x18),
		DC_PLAIN(FontData, m_lineHeight, 0x1C),
		DC_PLAIN(FontData, m_scaleX, 0x20),
		DC_PLAIN(FontData, m_scaleY, 0x24),
	};
	DC_LAYOUT(FontData, 0x28);

	struct FontPointer
	{
		FontData* m_pFont;
	};
	DC_MEMBERS(FontPointer)
	{
		DataConvert::MakePointer<FontData*, 0, 0>(&kFontData, DataConvert::kCount_One, 0),
	};
	DC_LAYOUT(FontPointer, 0x4);

	DC_MEMBERS(FontHeader)
	{
		DC_POINTER(FontHeader, m_pNext, 0x0),
		DC_POINTER(FontHeader, m_pPrevious, 0x4),
		DC_PLAIN(FontHeader, m_fontCount, 0x8),
		DC_POINTER(FontHeader, m_pDisplacements, 0xC),
		DC_ARRAY(FontHeader, m_ppFonts, 0x10, FontPointer, m_fontCount),
	};
	DC_LAYOUT(FontHeader, 0x14);

	// Siff/SiffKeyFrame.h: the key frames themselves are plain data
	DC_MEMBERS(CKeyFrameEntry)
	{
		DC_PLAIN(CKeyFrameEntry, m_hash, 0x0),
		DC_POINTER(CKeyFrameEntry, m_pFrames, 0x4),   // or m_pGouraudFrames
		DC_PLAIN(CKeyFrameEntry, m_count, 0x8),
		DC_PLAIN(CKeyFrameEntry, m_pad0A, 0xA),
		DC_PLAIN(CKeyFrameEntry, m_width, 0xC),
		DC_PLAIN(CKeyFrameEntry, m_height, 0x10),
	};
	DC_LAYOUT(CKeyFrameEntry, 0x14);

	DC_MEMBERS(CKeyFrameChunk)
	{
		DC_PLAIN(CKeyFrameChunk, m_count, 0x0),
		DC_TRAILING(CKeyFrameChunk, m_entries, 0x4, CKeyFrameEntry, m_count),
	};
	DC_LAYOUT(CKeyFrameChunk, 0x18);

	DC_MEMBERS(SceneDefinition)
	{
		DC_PLAIN(SceneDefinition, m_hash, 0x0),
		DC_PLAIN(SceneDefinition, m_objectCount, 0x4),
		DC_PLAIN(SceneDefinition, m_fitMode, 0x8),
		DC_POINTER(SceneDefinition, m_pObjects, 0xC),
		DC_PLAIN(SceneDefinition, m_width, 0x10),
		DC_PLAIN(SceneDefinition, m_height, 0x14),
	};
	DC_LAYOUT(SceneDefinition, 0x18);

	DC_MEMBERS(SceneLibrary)
	{
		DC_PLAIN(SceneLibrary, m_sceneCount, 0x0),
		DC_TRAILING(SceneLibrary, m_scenes, 0x4, SceneDefinition, m_sceneCount),
	};
	DC_LAYOUT(SceneLibrary, 0x1C);

	// the scene objects' data, by kind
	DC_MEMBERS(MessageBoxObject)
	{
		DC_PLAIN(MessageBoxObject, m_keyFrameHash, 0x0),
		DC_PLAIN(MessageBoxObject, m_parentId, 0x4),
		DC_POINTER(MessageBoxObject, m_pKeyFrames, 0x8),
		DC_POINTER(MessageBoxObject, m_pParent, 0xC),
		DC_PLAIN(MessageBoxObject, m_unknown10, 0x10),
		DC_PLAIN(MessageBoxObject, m_linkedId, 0x3C),
		DC_PLAIN(MessageBoxObject, m_unknown40, 0x40),
		DC_POINTER(MessageBoxObject, m_pLinked, 0x64),
		DC_PLAIN(MessageBoxObject, m_layer, 0x68),
	};
	DC_LAYOUT(MessageBoxObject, 0x6C);

	DC_MEMBERS(ScissorObject)
	{
		DC_PLAIN(ScissorObject, m_keyFrameHash, 0x0),
		DC_POINTER(ScissorObject, m_pKeyFrames, 0x4),
		DC_PLAIN(ScissorObject, m_originX, 0x8),
		DC_PLAIN(ScissorObject, m_originY, 0xC),
	};
	DC_LAYOUT(ScissorObject, 0x10);

	DC_MEMBERS(MarkerObject)
	{
		DC_PLAIN(MarkerObject, m_keyFrameHash, 0x0),
		DC_PLAIN(MarkerObject, m_targetId, 0x4),
		DC_POINTER(MarkerObject, m_pKeyFrames, 0x8),
		DC_POINTER(MarkerObject, m_pTarget, 0xC),
		DC_PLAIN(MarkerObject, m_layer, 0x10),
	};
	DC_LAYOUT(MarkerObject, 0x14);

	DC_MEMBERS(GroupObject)
	{
		DC_PLAIN(GroupObject, m_keyFrameHash, 0x0),
		DC_PLAIN(GroupObject, m_parentId, 0x4),
		DC_POINTER(GroupObject, m_pKeyFrames, 0x8),
		DC_POINTER(GroupObject, m_pParent, 0xC),
		DC_PLAIN(GroupObject, m_layer, 0x10),
		DC_PLAIN(GroupObject, m_originX, 0x14),
		DC_PLAIN(GroupObject, m_originY, 0x18),
		DC_PLAIN(GroupObject, m_childCount, 0x1C),
		DC_POINTER(GroupObject, m_childIds, 0x20),
	};
	DC_LAYOUT(GroupObject, 0x24);

	DC_MEMBERS(TextObject)
	{
		DC_PLAIN(TextObject, m_fontHash, 0x0),
		DC_PLAIN(TextObject, m_stringHash, 0x4),
		DC_PLAIN(TextObject, m_keyFrameHash, 0x8),
		DC_PLAIN(TextObject, m_parentId, 0xC),
		DC_PLAIN(TextObject, m_targetId, 0x10),
		DC_POINTER(TextObject, m_pFont, 0x14),
		DC_POINTER(TextObject, m_pString, 0x18),
		DC_POINTER(TextObject, m_pKeyFrames, 0x1C),
		DC_POINTER(TextObject, m_pParent, 0x20),
		DC_POINTER(TextObject, m_pTarget, 0x24),
		DC_PLAIN(TextObject, m_alignment, 0x28),
		DC_PLAIN(TextObject, m_wrap, 0x2A),
		DC_PLAIN(TextObject, m_shrinkToFit, 0x2B),
		DC_PLAIN(TextObject, m_fitWidth, 0x2C),
		DC_PLAIN(TextObject, m_unknown30, 0x30),
		DC_PLAIN(TextObject, m_style, 0x34),
		DC_PLAIN(TextObject, m_layer, 0x38),
		DC_PLAIN(TextObject, m_originX, 0x3C),
		DC_PLAIN(TextObject, m_originY, 0x40),
	};
	DC_LAYOUT(TextObject, 0x44);

	DC_MEMBERS(TextureObject)
	{
		DC_PLAIN(TextureObject, m_textureHash, 0x0),
		DC_PLAIN(TextureObject, m_secondTextureHash, 0x4),
		DC_PLAIN(TextureObject, m_keyFrameHash, 0x8),
		DC_PLAIN(TextureObject, m_parentId, 0xC),
		DC_PLAIN(TextureObject, m_targetId, 0x10),
		DC_POINTER(TextureObject, m_pTexture, 0x14),
		DC_POINTER(TextureObject, m_pSecondTexture, 0x18),
		DC_POINTER(TextureObject, m_pKeyFrames, 0x1C),
		DC_POINTER(TextureObject, m_pParent, 0x20),
		DC_POINTER(TextureObject, m_pTarget, 0x24),
		DC_PLAIN(TextureObject, m_unknown28, 0x28),
		DC_PLAIN(TextureObject, m_style, 0x2C),
		DC_PLAIN(TextureObject, m_layer, 0x30),
		DC_PLAIN(TextureObject, m_originX, 0x34),
		DC_PLAIN(TextureObject, m_originY, 0x38),
	};
	DC_LAYOUT(TextureObject, 0x3C);

	DC_MEMBERS(PointerAreaObject)
	{
		DC_PLAIN(PointerAreaObject, m_keyFrameHash, 0x0),
		DC_POINTER(PointerAreaObject, m_pKeyFrames, 0x4),
		DC_PLAIN(PointerAreaObject, m_layer, 0x8),
		DC_PLAIN(PointerAreaObject, m_originX, 0xC),
		DC_PLAIN(PointerAreaObject, m_originY, 0x10),
	};
	DC_LAYOUT(PointerAreaObject, 0x14);

	DC_MEMBERS(GouraudObject)
	{
		DC_PLAIN(GouraudObject, m_keyFrameHash, 0x0),
		DC_PLAIN(GouraudObject, m_parentId, 0x4),
		DC_PLAIN(GouraudObject, m_targetId, 0x8),
		DC_POINTER(GouraudObject, m_pKeyFrames, 0xC),
		DC_POINTER(GouraudObject, m_pParent, 0x10),
		DC_POINTER(GouraudObject, m_pTarget, 0x14),
		DC_PLAIN(GouraudObject, m_style, 0x18),
		DC_PLAIN(GouraudObject, m_layer, 0x1C),
		DC_PLAIN(GouraudObject, m_originX, 0x20),
		DC_PLAIN(GouraudObject, m_originY, 0x24),
	};
	DC_LAYOUT(GouraudObject, 0x28);

	DC_MEMBERS(CallbackObject)
	{
		DC_PLAIN(CallbackObject, m_keyFrameHash, 0x0),
		DC_PLAIN(CallbackObject, m_parentId, 0x4),
		DC_PLAIN(CallbackObject, m_targetId, 0x8),
		DC_POINTER(CallbackObject, m_pKeyFrames, 0xC),
		DC_POINTER(CallbackObject, m_pParent, 0x10),
		DC_POINTER(CallbackObject, m_pTarget, 0x14),
		DC_PLAIN(CallbackObject, m_style, 0x18),
		DC_PLAIN(CallbackObject, m_layer, 0x1C),
		DC_PLAIN(CallbackObject, m_originX, 0x20),
		DC_PLAIN(CallbackObject, m_originY, 0x24),
		DC_PLAIN(CallbackObject, m_callbackKey, 0x28),
		DC_PLAIN(CallbackObject, m_texCoords, 0x2C),
	};
	DC_LAYOUT(CallbackObject, 0x4C);

	const DataConvert::SetupPointerTable* FindObjectLayout(unsigned int type)
	{
		switch (type)
		{
		case 'PORG': return &kGroupObject;
		case 'TXET': return &kTextObject;
		case 'RTXT': return &kTextureObject;
		case 'SICS': return &kScissorObject;
		case 'BGSM': return &kMessageBoxObject;
		case 'DROG': return &kGouraudObject;
		case 'PLEH': return &kMarkerObject;
		case 'CRNG': return &kCallbackObject;
		case 'RTNP': return &kPointerAreaObject;
		}
		return 0;
	}

	DC_MEMBERS(TableEntry)
	{
		DC_PLAIN(TableEntry, m_id, 0x0),
		DC_PLAIN(TableEntry, m_type, 0x4),
		DC_BY_TYPE(TableEntry, m_pData, 0x8, FindObjectLayout, m_type),
		DC_POINTER(TableEntry, m_pLoadSet, 0xC),
	};
	DC_LAYOUT(TableEntry, 0x10);

	DC_MEMBERS(ObjectHeader)
	{
		DC_POINTER(ObjectHeader, m_pNext, 0x0),
		DC_POINTER(ObjectHeader, m_pPrevious, 0x4),
		DC_PLAIN(ObjectHeader, m_count, 0x8),
		DC_POINTER(ObjectHeader, m_pDisplacements, 0xC),
		DC_ARRAY(ObjectHeader, m_pEntries, 0x10, TableEntry, m_count),
	};
	DC_LAYOUT(ObjectHeader, 0x14);

	const DataConvert::SetupPointerTable* const kAllLayouts[] =
	{
		&kTexture, &kTextureEntry, &kTexturePack, &kSiffStringEntry, &kTextHeader, &kGlyph, &kFontData, &kFontPointer, &kFontHeader,
		&kCKeyFrameEntry, &kCKeyFrameChunk, &kSceneDefinition, &kSceneLibrary, &kMessageBoxObject, &kScissorObject, &kMarkerObject,
		&kGroupObject, &kTextObject, &kTextureObject, &kPointerAreaObject, &kGouraudObject, &kCallbackObject, &kTableEntry,
		&kObjectHeader,
	};
}

// The quick lookup library ('ULKQ') has none: no file of the game holds one.
const DataConvert::SetupPointerTable* DataConvert::FindSumoToolLayout(unsigned int id)
{
	switch (id)
	{
	case 'XETP': return &kTexturePack;
	case 'TXET': return &kTextHeader;
	case 'TNOF': return &kFontHeader;
	case 'MRFK': return &kCKeyFrameChunk;
	case 'ENCS': return &kSceneLibrary;
	case 'SJBO': return &kObjectHeader;
	}
	return 0;
}

const DataConvert::SetupPointerTable* const* DataConvert::GetSumoToolLayouts(unsigned int* count)
{
	*count = sizeof(kAllLayouts) / sizeof(kAllLayouts[0]);
	return kAllLayouts;
}
