#include "CPointerAreaObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "KeyFrameManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "SiffKeyFrame.h"
#include "SiffObjectTransform.h"

int CPointerAreaObject::GetLayer() const
{
	return m_pData->m_layer;
}

void CPointerAreaObject::SetLayer(int layer)
{
	m_pData->m_layer = layer;
}

bool CPointerAreaObject::IsPointInsideObject(float x, float y) const
{
	const Siff::Object::PointerAreaObject* const data = static_cast<const Siff::Object::PointerAreaObject*>(GetData());
	if (data == 0)
	{
		return false;
	}
	const CKeyFrameEntry* const shape = data->m_pKeyFrames;
	const float* const m = m_transform.m_matrix;
	const float left = -data->m_originX;
	const float top = -data->m_originY;
	const float right = shape->m_width - data->m_originX;
	const float bottom = shape->m_height - data->m_originY;
	float cornerX[4];
	float cornerY[4];
	cornerX[0] = m[0] * left + m[1] * top + m[2];
	cornerY[0] = m[4] * top + m[3] * left + m[5];
	cornerX[1] = m[2] + m[0] * right + m[1] * top;
	cornerY[1] = m[5] + m[3] * right + m[4] * top;
	cornerX[2] = m[2] + m[1] * bottom + m[0] * right;
	cornerY[2] = m[5] + m[4] * bottom + m[3] * right;
	cornerX[3] = m[0] * left + m[1] * bottom + m[2];
	cornerY[3] = m[5] + m[4] * bottom + m[3] * left;
	const bool side0 = (cornerY[0] - cornerY[1]) * (x - cornerX[1]) - (cornerX[0] - cornerX[1]) * (y - cornerY[1]) < 0.0f;
	const bool side1 = (x - cornerX[2]) * (cornerY[1] - cornerY[2]) - (y - cornerY[2]) * (cornerX[1] - cornerX[2]) < 0.0f;
	const bool side2 = (cornerY[2] - cornerY[3]) * (x - cornerX[3]) - (y - cornerY[3]) * (cornerX[2] - cornerX[3]) < 0.0f;
	const bool side3 = (cornerY[3] - cornerY[0]) * (x - cornerX[0]) - (y - cornerY[0]) * (cornerX[3] - cornerX[0]) < 0.0f;
	return side0 == side1 && side1 == side2 && side2 == side3;
}
bool CPointerAreaObject::GetCornerVerts(float* corners) const
{
	const Siff::Object::PointerAreaObject* const data = static_cast<const Siff::Object::PointerAreaObject*>(GetData());
	if (data == 0)
	{
		return false;
	}
	const float left = -data->m_originX;
	const float right = data->m_pKeyFrames->m_width - data->m_originX;
	const float top = -data->m_originY;
	const float bottom = data->m_pKeyFrames->m_height - data->m_originY;
	corners[0] = left;
	corners[1] = top;
	corners[2] = right;
	corners[4] = right;
	corners[3] = top;
	corners[5] = bottom;
	corners[7] = bottom;
	corners[6] = left;
	const float* const m = m_transform.m_matrix;
	const float x0 = corners[0];
	corners[0] = m[1] * corners[1] + m[0] * x0 + m[2];
	corners[1] = m[3] * x0 + m[4] * corners[1] + m[5];
	const float x1 = corners[2];
	corners[2] = m[1] * corners[3] + m[0] * x1 + m[2];
	corners[3] = m[3] * x1 + m[4] * corners[3] + m[5];
	const float x2 = corners[4];
	corners[4] = m[1] * corners[5] + m[0] * x2 + m[2];
	corners[5] = m[3] * x2 + m[4] * corners[5] + m[5];
	const float x3 = corners[6];
	corners[6] = m[1] * corners[7] + m[0] * x3 + m[2];
	corners[7] = m[3] * x3 + m[4] * corners[7] + m[5];
	return true;
}

// The record's key frames are found by hash; the object starts on the first frame, out of the
// active list.
CPointerAreaObject::CPointerAreaObject(const Siff::Object::TableEntry* entry)
{
	m_pTableEntry = entry;
	m_pData = static_cast<Siff::Object::PointerAreaObject*>(entry->m_pData);
	m_pData->m_pKeyFrames = entry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(m_pData->m_keyFrameHash);
	m_pKeyFrames = m_pData->m_pKeyFrames;
	m_state = *m_pKeyFrames->m_pFrames;
	m_animFrame = 0.0f;
	m_animTime = 0;
	m_animating = 0;
	m_locked = 0;
	m_paused = false;
	GetKeyframeProperties();
	m_overrideType = 0;
	m_dirty = 1;
	AddToRenderQueue(false);
	RemoveFromActiveList();
}

// The rotation and scale of the frame at the area's origin, through the scene and the parent.
void CPointerAreaObject::UpdateRenderProperties()
{
	const Siff::Object::PointerAreaObject* const data = static_cast<const Siff::Object::PointerAreaObject*>(GetData());
	if (data == 0)
	{
		return;
	}
	SiffObject_UpdateTransform(this, data->m_originX, data->m_originY);
}

int CPointerAreaObject::GetObjectSize()
{
	return 316;
}

bool CPointerAreaObject::Render()
{
	return true;
}
