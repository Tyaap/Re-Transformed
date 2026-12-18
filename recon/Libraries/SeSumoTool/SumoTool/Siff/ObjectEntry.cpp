#include "ObjectEntry.h"
#include "SceneEntry.h"
#include "SceneManager.h"
#include "Libraries/Race/Source/SmoVector2.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_FramePositions.h"
#include <string.h>
#include <math.h>

unsigned int CObjectEntry::GetOverrideType()
{
	return m_overrideType;
}

bool CObjectEntry::IsPointInsideObject(float, float) const
{
	return false;
}

void CObjectEntry::SetScene(const CSceneEntry* scene)
{
	m_pScene = scene;
}

void CObjectEntry::SetPaused(bool paused)
{
	m_paused = paused;
}

bool CObjectEntry::IsAnimFinished() const
{
	return m_animating == 0;
}

unsigned int CObjectEntry::GetObjectKeyFrameActualFrame(unsigned int keyFrameId)
{
	const Siff::KeyFrame::KeyFrameData* const entry = m_pKeyFrames->GetKeyFrameDataByHash(keyFrameId);
	if (entry == 0)
	{
		return 0;
	}
	return entry->m_frame;
}

void CObjectEntry::PlayAnim(float start, float loopStart, float end, PLAYBACKTYPE type, int loops, bool)
{
	if (m_locked != 0)
	{
		return;
	}

	m_animating = 1;
	if (loopStart == start && end == start && loops != -1)
	{
		// a single frame: nothing to animate, only a refresh if the frame changed
		m_animating = 0;
		if (start != m_animStart)
		{
			m_dirty = 1;
		}
	}
	m_animStart = start;
	m_animFrame = start;
	m_playbackType = type;
	m_animLoopStart = loopStart;
	m_animLoops = loops;
	m_animEnd = end;
	m_animTime = 0;
	GetKeyframeProperties();
	AddToRenderQueue(false);
	AddToActiveList();
}

void CObjectEntry::ResetObject(bool visible)
{
	m_animFrame = 0.0f;
	m_animTime = 0;
	m_animating = 0;
	m_locked = 0;
	m_paused = false;
	GetKeyframeProperties();
	m_overrideType = 0;
	m_dirty = 1;
	if (visible)
	{
		AddToRenderQueue(false);
		RemoveFromActiveList();
		return;
	}
	AddToRenderQueueUnsorted(false);
	RemoveFromActiveList();
}

void CObjectEntry::AddToActiveList()
{
	if (m_inActiveList != 0 || m_deactivated != 0)
	{
		return;
	}

	g_SceneManager.m_activeList.InsertEnd(&m_activeNode);
	m_inActiveList = 1;
}

void CObjectEntry::RemoveFromActiveList()
{
	if (m_inActiveList != 1)
	{
		return;
	}

	g_SceneManager.m_activeList.Remove(&m_activeNode);
	m_inActiveList = 0;
}

void CObjectEntry::RemoveFromRenderQueue(bool)
{
	if (m_inRenderQueue == 1)
	{
		m_pRenderEntry->RemoveObject(this);
		m_inRenderQueue = 0;
	}
}

bool CObjectEntry::SetPositionAtKeyframe(unsigned int keyFrameId, float x, float y)
{
	Siff::KeyFrame::KeyFrameData* const entry = m_pKeyFrames->GetKeyFrameDataByHash(keyFrameId);
	if (entry == 0)
	{
		return 0;
	}
	entry->m_x = x;
	entry->m_y = y;
	UpdateRenderProperties();
	return 1;
}

void CObjectEntry::SetOverrideType(OverrideType type)
{
	if (type == OverrideType_None)
	{
		m_overrideType = 0;
	}
	else
	{
		m_overrideType |= static_cast<unsigned int>(type);
	}
	GetKeyframeProperties();
}

void CObjectEntry::ShowObject()
{
	ShowObject(false);
}

void CObjectEntry::HideObject()
{
	HideObject(false);
}

CurrentKeyFrameState* CObjectEntry::GetKeyFrameState()
{
	// the caller is about to change the state: mark it dirty and make sure it is drawn
	m_dirty = 1;
	AddToRenderQueue(false);
	return &m_state;
}

void CObjectEntry::DeactivateObject()
{
	RemoveFromRenderQueue(false);
	RemoveFromActiveList();
	m_deactivated = 1;
}

void CObjectEntry::GetObjectPosition(SmoVector2& position)
{
	const CObjectEntry* const parent = m_pParentObject;
	if (parent != 0)
	{
		// through the parent's scale and offset
		position.x = m_state.m_x * parent->m_transform.m_matrix[0] + parent->m_transform.m_matrix[2];
		position.y = m_state.m_y * parent->m_transform.m_matrix[4] + parent->m_transform.m_matrix[5];
		return;
	}
	position.x = m_state.m_x;
	position.y = m_state.m_y;
}

float CObjectEntry::GetZPosition()
{
	CObjectEntry* const parent = m_pParentObject;
	if (parent != 0)
	{
		return parent->GetZPosition() + m_state.m_z;
	}
	return m_state.m_z;
}

// Creating, killing, showing and activating objects (through the object's own virtual queue and
// list functions). An object draws in the render list of its list id: 0 is the default list, other
// ids are looked up in the tree of render lists (nodes: left, right and the id; the node itself is the
// list). A shown object is queued when it and all of its parents have frames (the shown flag).
void CObjectEntry::CreateObject()
{
	// the render list of the id (0: the default one)
	m_pRenderEntry = m_renderListId == 0 ? &g_SceneManager.m_defaultLists : g_SceneManager.m_renderLists.Find(m_renderListId);
	ResetObject(true);
	AddToRenderQueue(false);
}

void CObjectEntry::CreateObjectUnsorted()
{
	// the render list of the id (0: the default one)
	m_pRenderEntry = m_renderListId == 0 ? &g_SceneManager.m_defaultLists : g_SceneManager.m_renderLists.Find(m_renderListId);
	ResetObject(false);
	AddToRenderQueueUnsorted(false);
}

void CObjectEntry::KillObject()
{
	RemoveFromRenderQueue(false);
	RemoveFromActiveList();
}

void CObjectEntry::StopAnim()
{
	m_animating = 0;
	RemoveFromActiveList();
}

// shown (unless asked to follow a hidden parent); drawn only when the whole chain has frames
void CObjectEntry::ShowObject(bool followParent)
{
	const CObjectEntry* const parent = m_pParentObject;
	if (!followParent || parent == 0 || static_cast<unsigned char>(parent->m_shown) != 0)
	{
		m_shown = 1;
	}
	if (static_cast<unsigned char>(m_shown) != 1)
	{
		return;
	}
	for (const CObjectEntry* entry = this; entry != 0; entry = entry->m_pParentObject)
	{
		if (entry->m_state.m_visible == 0)
		{
			RemoveFromRenderQueue(false);
			return;
		}
	}
	AddToRenderQueue(false);
}

void CObjectEntry::HideObject(bool)
{
	m_shown = 0;
	RemoveFromRenderQueue(false);
}

void CObjectEntry::ActivateObject()
{
	m_deactivated = 0;
	AddToRenderQueue(false);
	AddToActiveList();
}

void CObjectEntry::Update(float dt)
{
	if (static_cast<unsigned char>(m_animating) != 0 && static_cast<unsigned char>(m_pScene->m_paused) == 0
		&& static_cast<unsigned char>(m_locked) == 0 && !m_paused)
	{
		UpdateAnimation(dt);
	}
	if (static_cast<unsigned char>(m_animating) != 0 || m_state.m_alpha != 0)
	{
		bool drawable = true;
		for (const CObjectEntry* entry = this; entry != 0; entry = entry->m_pParentObject)
		{
			if (entry->m_state.m_visible == 0)
			{
				drawable = false;
				break;
			}
		}
		if (drawable)
		{
			AddToRenderQueue(true);
		}
		else
		{
			RemoveFromRenderQueue(true);
		}
	}
	else
	{
		RemoveFromRenderQueue(false);
	}
	if (static_cast<unsigned char>(m_inActiveList) == 1 && static_cast<unsigned char>(m_animating) == 0)
	{
		RemoveFromActiveList();
	}
	if (static_cast<unsigned char>(m_dirty) == 0 && m_pTarget != 0)
	{
		m_dirty = m_pTarget->m_dirty;
	}
}

bool CObjectEntry::MoveToKeyFrame(unsigned int id, PLAYBACKTYPE type, bool reverse)
{
	const Siff::KeyFrame::KeyFrameData* const keyFrame = m_pKeyFrames->GetKeyFrameDataByHash(id);
	if (keyFrame == 0)
	{
		return 0;
	}
	m_animLoops = 1;
	PlayAnim(m_animFrame, m_animFrame, static_cast<float>(keyFrame->m_frame), type, 1, reverse);
	return 1;
}

// playing between key frames named by hash (the end and loop key frames reuse an earlier lookup
// when they name the same one); an unknown key frame resets the object instead
bool CObjectEntry::PlayAnimByHash(unsigned int start, unsigned int end, unsigned int loopStart, PLAYBACKTYPE type, int loops, bool reverse)
{
	const Siff::KeyFrame::KeyFrameData* const startFrame = m_pKeyFrames->GetKeyFrameDataByHash(start);
	const Siff::KeyFrame::KeyFrameData* const endFrame = end == start ? startFrame : m_pKeyFrames->GetKeyFrameDataByHash(end);
	const Siff::KeyFrame::KeyFrameData* loopFrame;
	if (loopStart == start)
	{
		loopFrame = startFrame;
	}
	else if (loopStart == end)
	{
		loopFrame = endFrame;
	}
	else
	{
		loopFrame = m_pKeyFrames->GetKeyFrameDataByHash(loopStart);
	}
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

// holding a point between two key frames (t from 0 to 1) as a one-frame animation
bool CObjectEntry::SetObjectKeyframeByHash(unsigned int from, unsigned int to, float t, bool reverse)
{
	const Siff::KeyFrame::KeyFrameData* const fromFrame = m_pKeyFrames->GetKeyFrameDataByHash(from);
	const Siff::KeyFrame::KeyFrameData* const toFrame = to == from ? fromFrame : m_pKeyFrames->GetKeyFrameDataByHash(to);
	if (fromFrame == 0 || toFrame == 0)
	{
		ResetObject(true);
		return 0;
	}
	const float start = static_cast<float>(fromFrame->m_frame);
	const float end = static_cast<float>(toFrame->m_frame);
	const float frame = start + (end - start) * t;
	PlayAnim(frame, frame, frame, PLAYBACK_LINEAR, 1, reverse);
	return 1;
}

bool CObjectEntry::GetNormalisedDeltaValuesFromPosition(float& dx, float& dy, unsigned int from, unsigned int to)
{
	const Siff::KeyFrame::KeyFrameData* const fromFrame = m_pKeyFrames->GetKeyFrameDataByHash(from);
	const Siff::KeyFrame::KeyFrameData* const toFrame = m_pKeyFrames->GetKeyFrameDataByHash(to);
	if (fromFrame == 0 || toFrame == 0)
	{
		dy = 0.0f;
		dx = 0.0f;
		return 0;
	}
	dx = toFrame->m_x - fromFrame->m_x;
	dy = toFrame->m_y - fromFrame->m_y;
	return 1;
}

// An entry leaves the active list and the render queue when it goes.
CObjectEntry::~CObjectEntry()
{
	SumoToolAnim_Forget(this);  // not in the original: the frame's time animation lists it no more
	RemoveFromActiveList();
	if (m_inRenderQueue == 1)
	{
		m_pRenderEntry->RemoveObject(this);
		m_inRenderQueue = 0;
	}
}

void CObjectEntry::AddToRenderQueueUnsorted(bool)
{
	if (m_state.m_visible != 0 && m_inRenderQueue == 0 && m_deactivated == 0)
	{
		m_pRenderEntry->AddObjectUnsorted(this);
		m_inRenderQueue = 1;
	}
}

CObjectEntry::CObjectEntry()
{
	m_height = 0;
	m_pSmaller = 0;
	m_pBigger = 0;
	m_pParent = 0;
	m_renderNode.m_pNext = 0;
	m_renderNode.m_pPrevious = 0;
	m_activeNode.m_pNext = 0;
	m_activeNode.m_pPrevious = 0;
	m_animStart = 0.0f;
	m_animEnd = 0.0f;
	m_animLoopStart = 0.0f;
	m_layer = 1;
	m_animFrame = 0.0f;
	m_animLoops = 0;
	m_animating = 0;
	m_dirty = 0;
	m_onScreen = 0;
	m_pKeyFrames = 0;
	m_pSceneData = 0;
	m_transform.m_angle = 0.0f;
	m_transform.m_cos = cosf(0.0f);
	m_transform.m_sin = sinf(0.0f);
	m_transform.m_matrix[0] = 1.0f;
	m_transform.m_matrix[1] = 0.0f;
	m_transform.m_matrix[2] = 0.0f;
	m_transform.m_matrix[3] = 0.0f;
	m_transform.m_matrix[5] = 0.0f;
	m_transform.m_matrix[4] = 1.0f;
	m_pNextChild = 0;
	m_besideArea = false;  // not in the original
	BaseInit(0);
}

// A fresh entry: shown, in no list, on the scene manager's current render list, with no animations
// waiting. Waiting animations start, on any object, when this one's animation finishes.
void CObjectEntry::BaseInit(const Siff::Object::TableEntry*)
{
	m_pTableEntry = 0;
	m_deactivated = 0;
	m_shown = 1;
	m_inRenderQueue = 0;
	m_inActiveList = 0;
	m_overrideType = 0;
	m_pParentObject = 0;
	m_animTime = 0;
	m_pScene = 0;
	m_locked = 0;
	m_paused = false;
	m_renderListId = g_SceneManager.m_currentListId;
	// the render list of the id (0: the default one)
	m_pRenderEntry = m_renderListId == 0 ? &g_SceneManager.m_defaultLists : g_SceneManager.m_renderLists.Find(m_renderListId);
	m_pTarget = 0;
	for (int i = 0; i < 3; ++i)
	{
		m_queuedStart[i] = 0;
		m_queuedLoopStart[i] = 0;
		m_queuedEnd[i] = 0;
		m_queuedPlayback[i] = PLAYBACK_LINEAR;
		m_queuedObject[i] = 0;
		m_queuedLoops[i] = 0;
	}
	m_queuedCount = 0;
	m_playQueued = 0;
	m_renderNode.m_pObject = this;
	m_activeNode.m_pObject = this;
}

void CObjectEntry::UpdateAnimation(float dt)
{
	const float start = m_animStart;
	const float end = m_animEnd;
	const float loopStart = m_animLoopStart;
	float frame = m_animFrame;
	bool finished = false;

	if (end == start)
	{
		// a single frame range: run to the loop point and back
		if (end != frame || end != loopStart)
		{
			if (m_animTime == 0)
			{
				frame += loopStart <= start ? -dt : dt;
				if (frame == loopStart)
				{
					m_animTime = 1;
				}
			}
			else if (m_animTime == 1)
			{
				frame += end <= loopStart ? -dt : dt;
				if (end == frame)
				{
					if (m_animLoops != -1)
					{
						--m_animLoops;
					}
					if (m_animLoops == 0)
					{
						m_animating = 0;
						m_animTime = 0;
						if (m_playQueued != 0)
						{
							finished = true;
							m_playQueued = 0;
						}
					}
					else
					{
						frame = loopStart;
						if (start == end)
						{
							m_animTime = 0;
							frame = start;
						}
					}
				}
			}
		}
	}
	else
	{
		frame += end <= start ? -dt : dt;
		if (start < end ? frame >= end : frame <= end)
		{
			if (m_animLoops != -1)
			{
				--m_animLoops;
			}
			if (m_animLoops == 0)
			{
				m_animating = 0;
				frame = m_animEnd;
				if (m_playQueued != 0)
				{
					finished = true;
					m_playQueued = 0;
				}
			}
			else
			{
				frame = m_animLoopStart;
			}
		}
	}

	m_animFrame = frame;
	if (finished)
	{
		for (int i = 0; i < m_queuedCount; ++i)
		{
			g_SceneManager.PlayObjectAnimByHash(m_queuedObject[i], m_queuedStart[i], m_queuedEnd[i], m_queuedLoopStart[i],
				m_queuedPlayback[i], m_queuedLoops[i], true);
		}
		m_queuedCount = 0;
		m_playQueued = 0;
	}
	GetKeyframeProperties();
	m_dirty = 1;
}

void CObjectEntry::AddToRenderQueue(bool)
{
	if (m_state.m_visible != 0 && m_inRenderQueue == 0 && m_deactivated == 0)
	{
		m_pRenderEntry->AddObject(this);
		m_inRenderQueue = 1;
	}
}

bool CObjectEntry::GetKeyframeDataAtKeyframe(Siff::KeyFrame::KeyFrameData& data, unsigned int id)
{
	const Siff::KeyFrame::KeyFrameData* const keyFrame = m_pKeyFrames->GetKeyFrameDataByHash(id);
	if (keyFrame == 0)
	{
		return 0;
	}
	m_pKeyFrames->GetKeyFrameFromIndex(data, static_cast<float>(keyFrame->m_frame), m_playbackType, static_cast<OverrideType>(m_overrideType), m_renderListId);
	m_layer = m_state.m_visible;
	UpdateRenderProperties();
	return 1;
}

bool CObjectEntry::GetKeyframeDataAtFrame(Siff::KeyFrame::KeyFrameData& data, unsigned int frame)
{
	m_pKeyFrames->GetKeyFrameFromIndex(data, static_cast<float>(frame), m_playbackType, static_cast<OverrideType>(m_overrideType), m_renderListId);
	m_layer = m_state.m_visible;
	UpdateRenderProperties();
	return 1;
}

void CObjectEntry::GetKeyframeProperties()
{
	m_pKeyFrames->GetKeyFrameFromIndex(m_state, m_animFrame, m_playbackType, static_cast<OverrideType>(m_overrideType), m_renderListId);
	m_layer = m_state.m_visible;
	UpdateRenderProperties();
}

SiffTransform* SiffTransform::SetRotation(float angle)
{
	if (m_angle != angle)
	{
		m_angle = angle;
		m_cos = cosf(angle);
		m_sin = sinf(angle);
	}
	m_matrix[0] = m_cos;
	m_matrix[1] = -m_sin;
	m_matrix[3] = m_sin;
	m_matrix[4] = m_cos;
	return this;
}

void SiffTransform::TransformBy(const SiffTransform& other)
{
	const float* const o = other.m_matrix;
	float result[8];
	result[0] = m_matrix[3] * o[1] + o[0] * m_matrix[0];
	result[6] = 0.0f;
	result[7] = 0.0f;
	result[1] = m_matrix[1] * o[0] + o[1] * m_matrix[4];
	result[2] = o[1] * m_matrix[5] + o[0] * m_matrix[2] + o[2];
	result[3] = m_matrix[3] * o[4] + o[3] * m_matrix[0];
	result[4] = m_matrix[1] * o[3] + m_matrix[4] * o[4];
	result[5] = o[4] * m_matrix[5] + o[3] * m_matrix[2] + o[5];
	memcpy(m_matrix, result, sizeof(result));
}

void SiffTransform::PreTransformBy(const SiffTransform& other)
{
	const float* const o = other.m_matrix;
	float result[8];
	result[0] = m_matrix[1] * o[3] + o[0] * m_matrix[0];
	result[6] = 0.0f;
	result[7] = 0.0f;
	result[1] = o[1] * m_matrix[0] + m_matrix[1] * o[4];
	result[2] = m_matrix[1] * o[5] + o[2] * m_matrix[0] + m_matrix[2];
	result[3] = o[3] * m_matrix[4] + o[0] * m_matrix[3];
	result[4] = o[1] * m_matrix[3] + o[4] * m_matrix[4];
	result[5] = m_matrix[4] * o[5] + m_matrix[3] * o[2] + m_matrix[5];
	memcpy(m_matrix, result, sizeof(result));
}

void CObjectEntry::FixupPointers()
{
}

float CObjectEntry::GetObjectWidth()
{
	return 0.0f;
}
