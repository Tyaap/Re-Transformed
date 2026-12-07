#include "Libraries/SeSumoTool/SumoTool/Siff/GouraudObject.h"
#include "SiffKeyFrame.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "ObjectManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "SiffObjectTransform.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmRenderer.h"

namespace Siff { namespace KeyFrame { class GouraudKeyFrameData; }}

// playing between key frames named by hash (each looked up on its own, unlike CObjectEntry); an
// unknown key frame resets the object instead
bool CGouraudObject::PlayAnimByHash(unsigned int start, unsigned int end, unsigned int loopStart, PLAYBACKTYPE type, int loops, bool reverse)
{
	const Siff::KeyFrame::GouraudKeyFrameData* const startFrame = m_pKeyFrames->GetGouraudKeyFrameDataByHash(start);
	const Siff::KeyFrame::GouraudKeyFrameData* const endFrame = m_pKeyFrames->GetGouraudKeyFrameDataByHash(end);
	const Siff::KeyFrame::GouraudKeyFrameData* const loopFrame = m_pKeyFrames->GetGouraudKeyFrameDataByHash(loopStart);
	if (startFrame == 0 || endFrame == 0 || loopFrame == 0)
	{
		ResetObject(true);
		return 0;
	}
	m_animLoops = loops;
	PlayAnim(static_cast<float>(startFrame->m_frame), static_cast<float>(endFrame->m_frame),
		static_cast<float>(loopFrame->m_frame), type, loops, reverse);
	return 1;
}

// the frame at the animation time with its corner colours, the layer from its visibility, then
// the render properties from it
void CGouraudObject::GetKeyframeProperties()
{
	m_pKeyFrames->GetKeyFrameFromIndex(m_state, m_gouraudState, m_animFrame, m_playbackType, static_cast<OverrideType>(m_overrideType), m_renderListId);
	m_layer = m_state.m_visible;
	UpdateRenderProperties();
}

int CGouraudObject::GetObjectSize()
{
	return 0x174;
}

bool CGouraudObject::IsPointInsideObject(float x, float y) const
{
	const Siff::Object::GouraudObject* const data = static_cast<const Siff::Object::GouraudObject*>(GetData());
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

// The object's record is the table entry's data: its key frames and its two linked objects are
// looked up by their ids, then the object is reset.
CGouraudObject::CGouraudObject(const Siff::Object::TableEntry* entry)
{
	m_pTableEntry = entry;
	Siff::Object::GouraudObject* const data = static_cast<Siff::Object::GouraudObject*>(entry->m_pData);
	m_pRecord = data;
	data->m_pKeyFrames = entry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(data->m_keyFrameHash);
	Siff::Object::GouraudObject* const record = m_pRecord;
	m_pKeyFrames = record->m_pKeyFrames;
	record->m_pTarget = g_object_manager.GetSmObject(record->m_targetId);
	m_pRecord->m_pParent = g_object_manager.GetSmObject(m_pRecord->m_parentId);
	ResetObject(false);
}

void CGouraudObject::FixupPointers()
{
	Siff::Object::GouraudObject* record = m_pRecord;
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

bool CGouraudObject::GetCornerVerts(float* corners) const
{
	const Siff::Object::GouraudObject* const data = static_cast<const Siff::Object::GouraudObject*>(GetData());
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

// The state of a named key frame: read into the caller's data, the gouraud colours are dropped.
bool CGouraudObject::GetKeyframeDataAtKeyframe(Siff::KeyFrame::KeyFrameData& data, unsigned int id)
{
	const Siff::KeyFrame::GouraudKeyFrameData* const keyFrame = m_pKeyFrames->GetGouraudKeyFrameDataByHash(id);
	if (keyFrame == 0)
	{
		return 0;
	}
	Siff::KeyFrame::GouraudKeyFrameData gouraud;
	m_pKeyFrames->GetKeyFrameFromIndex(data, gouraud, static_cast<float>(keyFrame->m_frame), m_playbackType,
		static_cast<OverrideType>(m_overrideType), m_renderListId);
	m_layer = m_state.m_visible;
	return 1;
}

bool CGouraudObject::SetObjectKeyframeByHash(unsigned int from, unsigned int to, float t, bool)
{
	const CKeyFrameEntry* const table = m_pKeyFrames;
	const Siff::KeyFrame::GouraudKeyFrameData* const fromFrame = table->GetGouraudKeyFrameDataByHash(from);
	const Siff::KeyFrame::GouraudKeyFrameData* const toFrame = table->GetGouraudKeyFrameDataByHash(to);
	if (fromFrame == 0 || toFrame == 0)
	{
		ResetObject(true);
		return 0;
	}
	const float start = static_cast<float>(fromFrame->m_frame);
	const float end = static_cast<float>(toFrame->m_frame);
	const float frame = start + t * (end - start);
	PlayAnim(frame, frame, frame, PLAYBACK_LINEAR, 1, true);
	return 1;
}

// Plays from the current frame on to the key frame named by the id; an unknown key frame, or no
// key frame data at the current frame, resets the object instead.
bool CGouraudObject::MoveToKeyFrame(unsigned int id, PLAYBACKTYPE type, bool reverse)
{
	const unsigned int frame = static_cast<unsigned int>(m_animFrame);
	const Siff::KeyFrame::GouraudKeyFrameData* const start = m_pKeyFrames->GetGouraudKeyFrameDataByFrame(frame);
	const Siff::KeyFrame::GouraudKeyFrameData* const end = m_pKeyFrames->GetGouraudKeyFrameDataByFrame(frame);
	const Siff::KeyFrame::GouraudKeyFrameData* const keyFrame = m_pKeyFrames->GetGouraudKeyFrameDataByHash(id);
	if (start == 0 || end == 0 || keyFrame == 0)
	{
		ResetObject(true);
		return 0;
	}
	m_animLoops = 1;
	PlayAnim(static_cast<float>(start->m_frame), static_cast<float>(end->m_frame), static_cast<float>(keyFrame->m_frame), type, 1, reverse);
	return 1;
}

// Drawn when it and its group are shown and it can be seen.
bool CGouraudObject::Render()
{
	const CObjectEntry* const parent = m_pParentObject;
	if ((parent != 0 && parent->m_shown == 0) || m_shown == 0 || m_layer == 0 || m_onScreen == 0)
	{
		return false;
	}
	if (parent == 0)
	{
		if (static_cast<float>(m_state.m_alpha) <= 0.005f)
		{
			return false;
		}
	}
	else if (static_cast<float>(m_state.m_alpha * parent->m_state.m_alpha) <= 0.005f || parent->m_state.m_visible == 0)
	{
		return false;
	}
	SiffRendererEm* const renderer = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetRenderer();
	SiffRendererEm_DrawGouraud(renderer, m_gouraudState, parent, *this);
	return true;
}

// UpdateRenderProperties: the screen transform at the record's origin, then the on-screen test of its box.
void CGouraudObject::UpdateRenderProperties()
{
	const Siff::Object::GouraudObject* const data = static_cast<const Siff::Object::GouraudObject*>(GetData());
	if (data == 0)
	{
		return;
	}
	SiffObject_UpdateTransform(this, data->m_originX, data->m_originY);
	SiffObject_UpdateOnScreen(this, data->m_pKeyFrames->m_width, data->m_pKeyFrames->m_height);
}

const void* CGouraudObject::GetData() const
{
	return m_pRecord;
}

int CGouraudObject::GetLayer() const
{
	return m_pRecord->m_layer;
}

void CGouraudObject::SetLayer(int layer)
{
	m_pRecord->m_layer = layer;
}
