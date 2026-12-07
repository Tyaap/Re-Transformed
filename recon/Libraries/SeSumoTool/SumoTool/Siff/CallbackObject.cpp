
#include "SiffObjectTransform.h"
#include "ObjectManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CallbackObject.h"
#include "KeyFrameManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "SceneManager.h"
#include "SiffRenderList.h"
#include "SumoToolPosData.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmTextureManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/GouraudObject.h"
#include "SiffKeyFrame.h"

namespace Siff { namespace KeyFrame { class GouraudKeyFrameData; }}

int CCallbackObject::GetObjectSize()
{
	return 0x208;
}

void CCallbackObject::FixupPointers()
{
	Siff::Object::CallbackObject* const record = m_pRecord;
	const unsigned int id = record->m_targetId;
	if (id == 0)
	{
		return;
	}
	m_pRecord->m_pTarget = g_object_manager.GetSmObject(id);
	m_pTarget = m_pRecord->m_pTarget;
}

// A callback object takes its key frames from its load set, its target object from the object
// manager and its callback from the scene manager's tree, then shows its first frame.
CCallbackObject::CCallbackObject(const Siff::Object::TableEntry* entry)
{
	m_pTableEntry = entry;
	m_pRecord = static_cast<Siff::Object::CallbackObject*>(entry->m_pData);
	m_pRecord->m_pKeyFrames = entry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(m_pRecord->m_keyFrameHash);
	m_pKeyFrames = m_pRecord->m_pKeyFrames;
	m_pRecord->m_pTarget = g_object_manager.GetSmObject(m_pRecord->m_targetId);
	const unsigned int key = m_pRecord->m_callbackKey;
	CSumoToolCallbackClass* const callback = g_SceneManager.m_callbacks.Find(key);
	m_pCallback = callback;
	ResetObject(true);
}

void CCallbackObject::UpdateRenderProperties()
{
	const Siff::Object::CallbackObject* const data = static_cast<const Siff::Object::CallbackObject*>(GetData());
	if (data == 0)
	{
		return;
	}
	SiffObject_UpdateTransform(this, data->m_originX, data->m_originY);
}

namespace
{
	unsigned short kCornerColour[4] = { 0, 2, 3, 1 };                 // 0x00BC32E8

	struct Corner
	{
		float x;
		float y;
	};
}

// Render: when it and its group are shown and it can be seen, the quad goes to the game's callback: its
// corners through the transform, the texture coordinates of the record and the colours of the key frame
// (with a group, multiplied by the group's).
bool CCallbackObject::Render()
{
	const CObjectEntry* const parent = m_pParentObject;
	if ((parent != 0 && parent->m_shown == 0) || m_shown == 0 || m_layer == 0)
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
	const Siff::Object::CallbackObject* const data = static_cast<const Siff::Object::CallbackObject*>(GetData());
	const float left = -data->m_originX;
	const float top = -data->m_originY;
	const float right = data->m_pKeyFrames->m_width - data->m_originX;
	const float bottom = data->m_pKeyFrames->m_height - data->m_originY;
	const float* const m = m_transform.m_matrix;
	const float corners[4][2] =
	{
		{ m[0] * left + m[1] * top + m[2], m[3] * left + m[4] * top + m[5] },
		{ m[0] * right + m[1] * top + m[2], m[3] * right + m[4] * top + m[5] },
		{ m[0] * right + m[1] * bottom + m[2], m[3] * right + m[4] * bottom + m[5] },
		{ m[0] * left + m[1] * bottom + m[2], m[3] * left + m[4] * bottom + m[5] },
	};
	const float u[4] = { data->m_texCoords[0].m_u, data->m_texCoords[1].m_u, data->m_texCoords[2].m_u, data->m_texCoords[3].m_u };
	const float v[4] = { data->m_texCoords[0].m_v, data->m_texCoords[1].m_v, data->m_texCoords[2].m_v, data->m_texCoords[3].m_v };
	for (int i = 0; i < 4; ++i)
	{
		PosData& corner = m_corners[i];
		corner.m_x = corners[i][0];
		corner.m_y = corners[i][1];
		corner.m_z = 1.0f;
		corner.m_u = u[i];
		corner.m_v = v[i];
		if (parent == 0)
		{
			corner.m_red = static_cast<float>(m_gouraudState.m_cornerColours[kCornerColour[i] * 4 + 0]);
			corner.m_green = static_cast<float>(m_gouraudState.m_cornerColours[kCornerColour[i] * 4 + 1]);
			corner.m_blue = static_cast<float>(m_gouraudState.m_cornerColours[kCornerColour[i] * 4 + 2]);
			corner.m_alpha = static_cast<float>(m_gouraudState.m_cornerColours[kCornerColour[i] * 4 + 3]);
		}
		else
		{
			corner.m_alpha = static_cast<float>(parent->m_state.m_alpha) * static_cast<float>(m_gouraudState.m_cornerColours[kCornerColour[i] * 4 + 0]) / 255.0f;
			corner.m_red = static_cast<float>(parent->m_state.m_red) * static_cast<float>(m_gouraudState.m_cornerColours[kCornerColour[i] * 4 + 1]) / 255.0f;
			corner.m_green = static_cast<float>(parent->m_state.m_green) * static_cast<float>(m_gouraudState.m_cornerColours[kCornerColour[i] * 4 + 2]) / 255.0f;
			corner.m_blue = static_cast<float>(parent->m_state.m_blue) * static_cast<float>(m_gouraudState.m_cornerColours[kCornerColour[i] * 4 + 3]) / 255.0f;
		}
	}
	if (m_pCallback != 0)
	{
		m_pCallback->RenderObject(0, this, m_corners);
	}
	return true;
}

// 0x00496290 folded into CTextureObject::GetCornerVerts on PC (identical code)
bool CCallbackObject::GetCornerVerts(float* corners) const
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

// 0x00496410 folded into CTextureObject::IsPointInsideObject on PC (identical code)
bool CCallbackObject::IsPointInsideObject(float x, float y) const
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

// 0x0049A190 folded into CGouraudObject::GetLayer on PC (identical code)
int CCallbackObject::GetLayer() const
{
	return m_pRecord->m_layer;
}

// 0x0049A1A0 folded into CGouraudObject::SetLayer on PC (identical code)
void CCallbackObject::SetLayer(int layer)
{
	m_pRecord->m_layer = layer;
}

// 0x0049A1B0 folded into CGouraudObject::SetObjectKeyframeByHash on PC (identical code)
bool CCallbackObject::SetObjectKeyframeByHash(unsigned int from, unsigned int to, float t, bool)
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

// 0x0049A550 folded into CGouraudObject::MoveToKeyFrame on PC (identical code)
bool CCallbackObject::MoveToKeyFrame(unsigned int id, PLAYBACKTYPE type, bool reverse)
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

// 0x0049A680 folded into CGouraudObject::PlayAnimByHash on PC (identical code)
bool CCallbackObject::PlayAnimByHash(unsigned int start, unsigned int end, unsigned int loopStart, PLAYBACKTYPE type, int loops, bool reverse)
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

// 0x0049A7E0 folded into CGouraudObject::GetKeyframeProperties on PC (identical code)
void CCallbackObject::GetKeyframeProperties()
{
	m_pKeyFrames->GetKeyFrameFromIndex(m_state, m_gouraudState, m_animFrame, m_playbackType, static_cast<OverrideType>(m_overrideType), m_renderListId);
	m_layer = m_state.m_visible;
	UpdateRenderProperties();
}

// 0x0049CB30 folded into CGouraudObject::GetKeyframeDataAtKeyframe on PC (identical code)
bool CCallbackObject::GetKeyframeDataAtKeyframe(Siff::KeyFrame::KeyFrameData& data, unsigned int id)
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
