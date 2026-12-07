// A texture object of a SumoTool scene reads its file record: its layer and its image's shape,
// whose width and height give the object's size.
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "ObjectManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmTextureManager.h"
#include "SiffObjectTransform.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmRenderer.h"

// The object's record is the table entry's data: after the pointers are fixed up, its key frames and
// its parent are looked up by their ids, then the object is reset.
CTextureObject::CTextureObject(const Siff::Object::TableEntry* entry)
{
	m_pSceneData = entry->m_pLoadSet;
	m_pTableEntry = entry;
	m_pData = static_cast<Siff::Object::TextureObject*>(entry->m_pData);
	FixupPointers();
	Siff::Object::TextureObject* record = m_pData;
	record->m_pKeyFrames = m_pTableEntry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(record->m_keyFrameHash);
	record = m_pData;
	m_pKeyFrames = record->m_pKeyFrames;
	record->m_pParent = g_object_manager.GetSmObject(record->m_parentId);
	m_pLinkedParent = m_pData->m_pParent;
	ResetObject(false);
}

void CTextureObject::FixupPointers()
{
	Siff::Object::TextureObject* record = m_pData;
	const unsigned int target = record->m_targetId;
	if (target != 0)
	{
		record->m_pTarget = g_object_manager.GetSmObject(target);
		record = m_pData;
		m_pTarget = record->m_pTarget;
	}
	m_pData->m_pTexture = m_pSceneData->m_textures.GetTexture(record->m_textureHash);
	m_pData->m_pSecondTexture = m_pSceneData->m_textures.GetTexture(m_pData->m_secondTextureHash);
	record = m_pData;
	const unsigned int parent = record->m_parentId;
	if (parent == 0)
	{
		return;
	}
	record->m_pParent = g_object_manager.GetSmObject(parent);
	m_pLinkedParent = m_pData->m_pParent;
}

int CTextureObject::GetLayer() const
{
	return m_pData->m_layer;
}

void CTextureObject::SetLayer(int layer)
{
	m_pData->m_layer = layer;
}

float CTextureObject::GetObjectWidth()
{
	return m_pData->m_pKeyFrames->m_width;
}

float CTextureObject::GetObjectHeight()
{
	return m_pData->m_pKeyFrames->m_height;
}

// SetNewTexture: a texture known to the tool's texture manager, or to the object's scene (its
// custom textures), becomes the object's and the object is redrawn. 0 for an unknown texture.
bool CTextureObject::SetNewTexture(unsigned int id)
{
	const SiffLoadSet* const scene = m_pSceneData;
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetRenderer();
	const ST_EmRuntimeTextureManager* const textures = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetTextureManager();
	if (textures->GetTexture(id) == 0)
	{
		if (scene->m_textures.GetTexture(id) == 0)
		{
			return 0;
		}
	}
	ST_EmTextureEntry* const texture = m_pSceneData->m_textures.GetTexture(id);
	if (texture != 0)
	{
		m_pData->m_pTexture = texture;
	}
	m_dirty = 1;
	return 1;
}

// SetNewTexture from a given scene's textures (SceneManager::SetNewTexture with a scene; the PC
// version takes the scene in EDI and the texture in ESI). false for an unknown texture.
bool CTextureObject::SetNewTexture(unsigned int id, const SiffLoadSet* scene)
{
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetRenderer();
	const ST_EmRuntimeTextureManager* const textures = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetTextureManager();
	if (textures->GetTexture(id) == 0)
	{
		if (scene->m_textures.GetTexture(id) == 0)
		{
			return false;
		}
	}
	ST_EmTextureEntry* const texture = scene->m_textures.GetTexture(id);
	if (texture == 0)
	{
		return false;
	}
	m_pData->m_pTexture = texture;
	m_dirty = 1;
	return true;
}

// GetCornerVerts / IsPointInsideObject: the object's quad from its texture data (its image's
// width and height less the pivot), each corner put through the object's 2D transform
// (x' = a x + b y + tx, y' = c x + d y + ty). The point is inside when it is on the same side of
// all four edges.
namespace
{
	struct Corner
	{
		float x;
		float y;
	};
}

bool CTextureObject::GetCornerVerts(float* corners) const
{
	const Siff::Object::TextureObject* const data = static_cast<const Siff::Object::TextureObject*>(GetData());
	if (data == 0)
	{
		return false;
	}
	const float left = -data->m_originX;
	const float right = data->m_pKeyFrames->m_width - data->m_originX;
	const float top = data->m_originY;
	const float bottom = data->m_pKeyFrames->m_height - data->m_originY;
	corners[0] = left;
	corners[1] = -top;
	corners[2] = right;
	corners[4] = right;
	corners[3] = -top;
	corners[5] = bottom;
	corners[7] = bottom;
	corners[6] = left;
	const float* const m = m_transform.m_matrix;
	for (int i = 0; i < 4; ++i)
	{
		const float x = corners[i * 2];
		const float y = corners[i * 2 + 1];
		corners[i * 2] = m[1] * y + m[0] * x + m[2];
		corners[i * 2 + 1] = m[3] * x + m[4] * y + m[5];
	}
	return true;
}

bool CTextureObject::IsPointInsideObject(float x, float y) const
{
	const Siff::Object::TextureObject* const data = static_cast<const Siff::Object::TextureObject*>(GetData());
	if (data == 0)
	{
		return false;
	}
	const float* const m = m_transform.m_matrix;
	const float left = -data->m_originX;
	const float top = -data->m_originY;
	const float right = data->m_pKeyFrames->m_width - data->m_originX;
	const float bottom = data->m_pKeyFrames->m_height - data->m_originY;
	const Corner p0 = { m[0] * left + m[1] * top + m[2], m[3] * left + m[4] * top + m[5] };
	const Corner p1 = { m[0] * right + m[1] * top + m[2], m[3] * right + m[4] * top + m[5] };
	const Corner p2 = { m[0] * right + m[1] * bottom + m[2], m[3] * right + m[4] * bottom + m[5] };
	const Corner p3 = { m[0] * left + m[1] * bottom + m[2], m[3] * left + m[4] * bottom + m[5] };
	const bool s2 = (p1.y - p2.y) * (x - p2.x) - (p1.x - p2.x) * (y - p2.y) < 0.0f;
	const bool s3 = (p2.y - p3.y) * (x - p3.x) - (p2.x - p3.x) * (y - p3.y) < 0.0f;
	if (((p0.y - p1.y) * (x - p1.x) - (p0.x - p1.x) * (y - p1.y) < 0.0f) == s2 && s2 == s3 && s3 == ((p3.y - p0.y) * (x - p0.x) - (p3.x - p0.x) * (y - p0.y) < 0.0f))
	{
		return true;
	}
	return false;
}

// Drawn when it and its group are shown and it can be seen.

bool CTextureObject::Render()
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
	SiffRendererEm* const renderer = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetRenderer();
	SiffRendererEm_DrawTexture(renderer, m_state, *this, parent);
	m_dirty = 0;
	return true;
}

// UpdateRenderProperties: the screen transform at the record's origin, then the on-screen test of its box.
void CTextureObject::UpdateRenderProperties()
{
	const Siff::Object::TextureObject* const data = static_cast<const Siff::Object::TextureObject*>(GetData());
	if (data == 0)
	{
		return;
	}
	SiffObject_UpdateTransform(this, data->m_originX, data->m_originY);
	SiffObject_UpdateOnScreen(this, data->m_pKeyFrames->m_width, data->m_pKeyFrames->m_height);
}

int CTextureObject::GetObjectSize()
{
	return 0x13C;
}

const void* CTextureObject::GetData() const
{
	return m_pData;
}
