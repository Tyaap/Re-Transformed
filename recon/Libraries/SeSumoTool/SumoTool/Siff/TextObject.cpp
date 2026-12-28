#include "TextObject.h"
#include "CStringGenerator.h"
#include "SiffObjectTransform.h"
#include "ObjectManager.h"
#include "SiffLoader.h"
#include "TextManager.h"
#include "SiffFont.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "FontManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "GroupObject.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmRenderer.h"
#include <string.h>

class SiffRendererEm;

int CTextObject::GetLayer() const
{
	return m_pRecord->m_layer;
}

void CTextObject::SetLayer(int layer)
{
	m_pRecord->m_layer = layer;
}

// lets go of the string generator (deleting it when owned) and takes the object out of the
// render queue and the active list
void CTextObject::KillObject()
{
	SetStringGenerator(0);
	RemoveFromRenderQueue(false);
	RemoveFromActiveList();
}

int CTextObject::GetObjectSize()
{
	return sizeof(CTextObject);
}

void CTextObject::FixupPointers()
{
	Siff::Object::TextObject* record = m_pRecord;
	const unsigned int first = record->m_targetId;
	if (first != 0)
	{
		record->m_pTarget = g_object_manager.GetSmObject(first);
		record = m_pRecord;
		m_pTarget = record->m_pTarget;
	}
	const unsigned int second = record->m_parentId;
	if (second == 0)
	{
		return;
	}
	record->m_pParent = g_object_manager.GetSmObject(second);
	m_pLinkedParent = m_pRecord->m_pParent;
}

// The destructor lets go of the string generator as KillObject does (deleting it when owned);
// the entry's destructor then leaves the lists.
CTextObject::~CTextObject()
{
	SetStringGenerator(0);
}

// ChangeString: the record shows another string of a text manager (the object's scene data's, or
// a load set's); the string generator is let go of (deleted when owned) and the object marked
// dirty. The first form changes nothing for a string it does not find.
bool CTextObject::ChangeString(unsigned int id)
{
	const char* const text = m_pSceneData->m_texts.GetString(id);
	if (text == 0)
	{
		return false;
	}
	m_dirty = 1;
	SetStringGenerator(0);
	m_pRecord->m_pString = text;
	return true;
}

bool CTextObject::ChangeString(unsigned int id, const SiffLoadSet* loadSet)
{
	const char* const text = loadSet->m_texts.GetString(id);
	m_dirty = 1;
	SetStringGenerator(0);
	if (text == 0)
	{
		return false;
	}
	m_pRecord->m_pString = text;
	return true;
}

// Decodes one, two and three byte UTF-8 sequences into a terminated wide string
void CText_Utf8ToWide(unsigned short* dest, const char* text)
{
	while (*text != 0)
	{
		const unsigned short lead = *text;
		++text;
		unsigned short wide = lead;
		if (static_cast<char>(lead) < 0)
		{
			if ((lead & 0x20) != 0)
			{
				// not in the original: the tests for the end of the text, which a name cut inside a character
				// (or one that ends in a four byte character) runs past
				if (*text == 0)
				{
					break;
				}
				wide = static_cast<unsigned short>((*text & 0x3F | lead << 6) << 6);
				++text;
			}
			else
			{
				wide = static_cast<unsigned short>((lead & 0x1F) << 6);
			}
			if (*text == 0)
			{
				break;
			}
			wide |= *text & 0x3F;
			++text;
		}
		*dest = wide;
		++dest;
	}
	*dest = 0;
}

// The first line of a wide text in pixels: each character's advance, and between two characters the
// kerning. The codes up to 7 change the colour and take no room.
int Siff::Font::FontData::GetStringWidth(const unsigned short* text) const
{
	int width = 0;
	if (text == 0)
	{
		return 0;
	}
	unsigned short previous = 0xFFFF;
	for (; *text != 0 && *text != 10; ++text)
	{
		if (*text > 7)
		{
			width += AddWidth(*text, previous);
		}
	}
	return width;
}

int Siff::Font::FontData::GetStringWidth(const unsigned short* text, unsigned int maxLength) const
{
	int width = 0;
	if (text == 0)
	{
		return 0;
	}
	unsigned short previous = 0xFFFF;
	for (unsigned int i = 0; *text != 0 && *text != 10 && i < maxLength; ++text, ++i)
	{
		if (*text > 7)
		{
			width += AddWidth(*text, previous);
		}
	}
	return width;
}

// The pixel width of the text as it is shown (its generator's when it has one, in wide characters)
int CTextObject::GetStringPixelWidth()
{
	char text[4096];
	unsigned short wide[4096];
	const char* source;
	if (m_pGenerator != 0)
	{
		m_pGenerator->GenerateString(reinterpret_cast<unsigned char*>(text));
		source = text;
	}
	else
	{
		source = m_pRecord->m_pString;
	}
	CText_Utf8ToWide(wide, source);
	const Siff::Font::FontData* const font = m_pRecord->m_pFont;
	return font != 0 ? font->GetStringWidth(wide) : 0;
}

int CTextObject::GetStringPixelWidth(unsigned int maxLength)
{
	char text[4096];
	unsigned short wide[4096];
	const char* source;
	if (m_pGenerator != 0)
	{
		m_pGenerator->GenerateString(reinterpret_cast<unsigned char*>(text));
		source = text;
	}
	else
	{
		source = m_pRecord->m_pString;
	}
	CText_Utf8ToWide(wide, source);
	const Siff::Font::FontData* const font = m_pRecord->m_pFont;
	return font != 0 ? font->GetStringWidth(wide, maxLength) : 0;
}

// The object takes a sized generator holding what the given one produces now.
void CTextObject::CopyStringGenerator(CStringGenerator* source)
{
	CSizedStringGen* copy = 0;
	if (source != 0)
	{
		unsigned char text[4096];
		source->GenerateString(text);
		const unsigned int size = static_cast<unsigned int>(strlen(reinterpret_cast<const char*>(text))) + 1;
		copy = new CSizedStringGen(size);
		memcpy(copy->m_pBuffer, text, size);
	}
	CStringGenerator* previous = m_pGenerator;
	if (m_ownsGenerator != 0 && previous != copy)
	{
		m_ownsGenerator = 0;
		--previous->m_refCount;
		delete m_pGenerator;
		previous = 0;
	}
	m_pGenerator = copy;
	if (copy != 0)
	{
		++copy->m_refCount;
	}
	if (previous != 0)
	{
		--previous->m_refCount;
	}
	m_ownsGenerator = copy != 0;
}

void CTextObject::UpdateRenderProperties()
{
	const Siff::Object::TextObject* const data = static_cast<const Siff::Object::TextObject*>(GetData());
	if (data == 0)
	{
		return;
	}
	SiffObject_UpdateTransform(this, data->m_originX, data->m_originY);
	m_onScreen = 1;
}

// The record of the table entry gets its pointers from its hashes and ids; the object starts over.
CTextObject::CTextObject(const Siff::Object::TableEntry* entry)
{
	m_pSceneData = entry->m_pLoadSet;
	m_pGenerator = 0;
	m_ownsGenerator = 0;
	m_pTableEntry = entry;
	Siff::Object::TextObject* const data = static_cast<Siff::Object::TextObject*>(entry->m_pData);
	m_pRecord = data;
	data->m_pKeyFrames = entry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(data->m_keyFrameHash);
	m_pKeyFrames = m_pRecord->m_pKeyFrames;
	m_pRecord->m_pFont = g_font_manager.FindFont(m_pRecord->m_fontHash);
	m_pRecord->m_pString = m_pSceneData->m_texts.GetString(m_pRecord->m_stringHash);
	m_pRecord->m_pTarget = g_object_manager.GetSmObject(m_pRecord->m_targetId);
	m_pRecord->m_pParent = g_object_manager.GetSmObject(m_pRecord->m_parentId);
	m_pLinkedParent = m_pRecord->m_pParent;
	ResetObject(false);
}

// Drawn when it and its group are shown, it can be seen, and it has a generator or a string to show.
bool CTextObject::Render()
{
	const CObjectEntry* const parent = m_pParentObject;
	if ((parent != 0 && parent->m_shown == 0) || m_shown == 0 || m_layer == 0 || m_onScreen == 0)
	{
		return false;
	}
	if (parent != 0)
	{
		if (static_cast<float>(m_state.m_alpha * parent->m_state.m_alpha) <= 0.005f || parent->m_state.m_visible == 0)
		{
			return false;
		}
	}
	else if (static_cast<float>(m_state.m_alpha) <= 0.005f)
	{
		return false;
	}
	CStringGenerator* const generator = m_pGenerator;
	if (generator == 0 && m_pRecord->m_pString == 0)
	{
		return false;
	}
	SiffRendererEm* const renderer = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetRenderer();
	SiffRendererEm_RenderKeyframeText(&m_state, this, renderer, static_cast<const CGroupObject*>(parent),
		generator, m_pRecord);
	m_dirty = 0;
	return true;
}
