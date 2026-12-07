#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "CScissorObject.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "KeyFrameManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"

namespace
{
	const int kObjectSize = 0x150;
}

const void* CScissorObject::GetData() const
{
	return m_pDefinition;
}

// the data's key frames found in its load set's library; then shown from the first frame,
// not playing, marked dirty and in no list
CScissorObject::CScissorObject(const Siff::Object::TableEntry* entry)
{
	m_pTableEntry = entry;
	Siff::Object::ScissorObject* const data = static_cast<Siff::Object::ScissorObject*>(entry->m_pData);
	m_pDefinition = data;
	data->m_pKeyFrames = entry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(data->m_keyFrameHash);
	m_pKeyFrames = m_pDefinition->m_pKeyFrames;
	ResetObject(false);
}

int CScissorObject::GetObjectSize()
{
	return kObjectSize;
}

// The scissor is applied through the renderer while the object is visible and in a layer.
bool CScissorObject::Render()
{
	if (m_shown != 0 && static_cast<short>(m_layer) != 0)
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetRenderer();
	}
	return true;
}

// The transform: scaled to the key frames' size and moved to the position past the origin, then
// through the parent's and the scene's transforms. The rectangle's corners (the origin taken
// off) through it give the clip rectangle, which is valid when it has an area.
void CScissorObject::UpdateRenderProperties()
{
	const CObjectEntry* const parent = m_pParentObject;
	const Siff::Object::ScissorObject* const data = static_cast<const Siff::Object::ScissorObject*>(GetData());
	const float width = data->m_pKeyFrames->m_width;
	const float height = data->m_pKeyFrames->m_height;
	const float top = -data->m_originY;
	const float left = -data->m_originX;
	const float bottom = height + top;
	const float right = width + left;
	float* const m = m_transform.m_matrix;
	m[0] = m_state.m_scaleX / width;
	m[4] = m_state.m_scaleY / height;
	m[2] = m_state.m_x + data->m_originX;
	m[5] = m_state.m_y + data->m_originY;
	if (parent != 0)
	{
		m_transform.TransformBy(parent->m_transform);
	}
	if (m_pScene != 0)
	{
		m_transform.TransformBy(m_pScene->m_transforms[2]);
	}
	const float y0 = left * m[3] + top * m[4] + m[5];
	const float x0 = left * m[0] + m[1] * top + m[2];
	const float y1 = right * m[3] + bottom * m[4] + m[5];
	const float x1 = right * m[0] + m[1] * bottom + m[2];
	if (y1 > y0)
	{
		m_clipTop = y0;
		m_clipBottom = y1;
	}
	else
	{
		m_clipTop = y1;
		m_clipBottom = y0;
	}
	if (x1 > x0)
	{
		m_clipLeft = x0;
		m_clipRight = x1;
	}
	else
	{
		m_clipRight = x0;
		m_clipLeft = x1;
	}
	m_clipValid = m_clipRight - m_clipLeft > 1.1920929e-07f && m_clipBottom - m_clipTop > 1.1920929e-07f;
}
