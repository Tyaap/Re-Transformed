#include "GroupObject.h"
#include "ObjectEntry.h"
#include "SceneEntry.h"
#include "ObjectManager.h"
#include "KeyFrameManager.h"
#include "SiffLoader.h"
#include "SlMemory/Common/SlMemory.h"
#include "SiffTransform.h"

class SmoVector2;

float CGroupObject::GetZPosition()
{
	return m_z;
}

void CGroupObject::PlayAnim(float start, float loopStart, float end, PLAYBACKTYPE type, int loops, bool children)
{
	if (m_locked == 0)
	{
		CObjectEntry::PlayAnim(start, loopStart, end, type, loops, children);
	}
	if (children && m_locked == 0)
	{
		for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
		{
			if (m_pChildren[i] != 0)
			{
				m_pChildren[i]->PlayAnim(m_animStart, m_animLoopStart,
					m_animEnd, type, loops, true);
			}
		}
	}
	m_dirty = 1;
}

void CGroupObject::StopAnim()
{
	m_stopState[2] = 0;
	m_stopState[1] = 0;
	m_stopState[3] = 0;
	m_stopState[0] = 0;
	m_animating = 0;
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)
		{
			m_pChildren[i]->StopAnim();
		}
	}
}

void CGroupObject::SetScene(const CSceneEntry* scene)
{
	m_pScene = scene;
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)
		{
			m_pChildren[i]->SetScene(scene);
		}
	}
}

void CGroupObject::Update(float deltaTime)
{
	m_dirty = 1;
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)
		{
			m_pChildren[i]->m_dirty = 1;
		}
	}

	if (m_animating != 0 && m_pScene->m_paused == 0)
	{
		UpdateAnimation(deltaTime);
	}
	if (m_inActiveList == 1 && m_animating == 0)
	{
		RemoveFromActiveList();
	}
	UpdateRenderProperties();

	// drawn only when this group and all its parents are visible
	for (const CObjectEntry* object = this; object != 0; object = object->m_pParentObject)
	{
		if (object->m_state.m_visible == 0)
		{
			RemoveFromRenderQueue(true);
			return;
		}
	}
	AddToRenderQueue(true);
}

void CGroupObject::AddToRenderQueue(bool children)
{
	if (children && m_inRenderQueue == 0 && m_state.m_visible != 0)
	{
		for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
		{
			if (m_pChildren[i] != 0)  // not in the original: the test, as elsewhere in this class
			{
				m_pChildren[i]->AddToRenderQueue(true);
			}
		}
		m_inRenderQueue = 1;
	}
}

void CGroupObject::AddToRenderQueueUnsorted(bool children)
{
	if (children && m_inRenderQueue == 0 && m_state.m_visible != 0)
	{
		for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
		{
			if (m_pChildren[i] != 0)  // not in the original: the test, as elsewhere in this class
			{
				m_pChildren[i]->AddToRenderQueueUnsorted(true);
			}
		}
		m_inRenderQueue = 1;
	}
}

void CGroupObject::RemoveFromRenderQueue(bool children)
{
	if (m_inRenderQueue == 1)
	{
		if (children)
		{
			for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
			{
				if (m_pChildren[i] != 0)  // not in the original: the test, as elsewhere in this class
				{
					m_pChildren[i]->RemoveFromRenderQueue(true);
				}
			}
		}
		m_inRenderQueue = 0;
	}
}

int CGroupObject::GetObjectSize()
{
	int size = sizeof(CGroupObject);
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)  // not in the original: the test, as elsewhere in this class
		{
			size += m_pChildren[i]->GetObjectSize();
		}
	}
	return size;
}

void CGroupObject::ShowObject(bool children)
{
	if (children)
	{
		for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
		{
			if (m_pChildren[i] != 0)
			{
				m_pChildren[i]->ShowObject();
			}
		}
	}
	m_shown = 1;
}

void CGroupObject::ShowObject()
{
	ShowObject(true);
}

void CGroupObject::HideObject(bool children)
{
	if (children)
	{
		for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
		{
			if (m_pChildren[i] != 0)
			{
				m_pChildren[i]->HideObject();
			}
		}
	}
	m_shown = 0;
}

void CGroupObject::HideObject()
{
	HideObject(true);
}

void CGroupObject::ActivateObject()
{
	m_deactivated = 0;
	AddToActiveList();
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)
		{
			m_pChildren[i]->ActivateObject();
		}
	}
}

void CGroupObject::DeactivateObject()
{
	RemoveFromActiveList();
	m_deactivated = 1;
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)
		{
			m_pChildren[i]->DeactivateObject();
		}
	}
}

void CGroupObject::CreateObject()
{
	CObjectEntry* previous = 0;
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		g_object_manager.CreateObject(m_pDefinition->m_childIds[i], m_pTableEntry->m_pLoadSet, true);
		m_pChildren[i] = g_object_manager.GetSmObject(m_pDefinition->m_childIds[i]);
		if (previous != 0)
		{
			previous->m_pNextChild = m_pChildren[i];
		}
		previous = m_pChildren[i];
		if (previous != 0)
		{
			m_pChildren[i]->m_pParentObject = this;
		}
	}
}

void CGroupObject::CreateObjectUnsorted()
{
	CObjectEntry* previous = 0;
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		g_object_manager.CreateObject(m_pDefinition->m_childIds[i], m_pTableEntry->m_pLoadSet, false);
		m_pChildren[i] = g_object_manager.GetSmObject(m_pDefinition->m_childIds[i]);
		if (previous != 0)
		{
			previous->m_pNextChild = m_pChildren[i];
		}
		previous = m_pChildren[i];
		if (previous != 0)
		{
			m_pChildren[i]->m_pParentObject = this;
		}
	}
}

CGroupObject::CGroupObject(const Siff::Object::TableEntry* entry)
{
	m_pTableEntry = entry;
	Siff::Object::GroupObject* const definition = static_cast<Siff::Object::GroupObject*>(entry->m_pData);
	m_unknown148 = 0.0f;
	m_pDefinition = definition;
	m_unknown14C = 1.0f;
	m_unknown164 = 0;
	m_unknown150 = 1.0f;
	m_unknown168 = 0;
	m_unknown154 = 1.0f;
	m_unknown158 = 0.0f;
	const unsigned int count = definition->m_childCount;
	if (count == 0)
	{
		CObjectEntry** const children = new CObjectEntry*[1];
		m_pChildren = children;
		children[0] = 0;
	}
	else
	{
		m_pChildren = new CObjectEntry*[count];
		for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
		{
			m_pChildren[i] = 0;
		}
	}
	Siff::Object::GroupObject* const own = m_pDefinition;
	own->m_pKeyFrames = m_pTableEntry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(own->m_keyFrameHash);
	m_pKeyFrames = m_pDefinition->m_pKeyFrames;
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		CObjectEntry* const child = m_pChildren[i];
		if (child != 0)
		{
			child->ResetObject(true);
		}
	}
	m_pDefinition->m_pParent = g_object_manager.GetSmObject(m_pDefinition->m_parentId);
	m_pLinkedParent = m_pDefinition->m_pParent;
	m_animTime = 0;
	m_animating = 0;
	m_state = m_pKeyFrames->m_pFrames[0];
	m_animFrame = 0.0f;
	m_layer = m_state.m_visible;
	m_overrideType = 0;
	m_dirty = 1;
}

// The rest of the group: killing destroys each child found by its id (then again with 0) and has the object manager
// forget it; pausing, resetting and fixing up pointers are forwarded to every child, the group itself then resetting its
// animation state to the first key frame and updating its render properties. The destructor frees the child list (the
// CObjectEntry part leaves the active list and the render queue).
CGroupObject::~CGroupObject()
{
	CObjectEntry** const children = m_pChildren;
	if (children != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(children, 1);
		m_pChildren = 0;
	}
	if (static_cast<unsigned char>(m_inRenderQueue) == 1)
	{
		m_inRenderQueue = 0;
	}
}

void CGroupObject::SetPaused(bool paused)
{
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		CObjectEntry* const child = m_pChildren[i];
		if (child != 0)
		{
			child->SetPaused(paused);
		}
	}
	m_paused = paused;
}

void CGroupObject::FixupPointers()
{
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)
		{
			m_pChildren[i]->FixupPointers();
		}
	}
	Siff::Object::GroupObject* const definition = m_pDefinition;
	definition->m_pParent = g_object_manager.GetSmObject(definition->m_parentId);
	m_pLinkedParent = m_pDefinition->m_pParent;
}

void CGroupObject::KillObject()
{
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		const unsigned int id = m_pDefinition->m_childIds[i];
		CObjectEntry* const child = g_object_manager.GetSmObject(id);
		if (child != 0)
		{
			child->KillObject();
			child->~CObjectEntry();
		}
		g_object_manager.m_tree.Remove(g_object_manager.m_tree.Find(id));
	}
}

void CGroupObject::ResetObject(bool reset)
{
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)
		{
			m_pChildren[i]->ResetObject(reset);
		}
	}
	m_animTime = 0;
	m_animating = 0;
	m_state = m_pKeyFrames->m_pFrames[0];
	m_animFrame = 0.0f;
	m_layer = m_state.m_visible;
	m_overrideType = 0;
	m_dirty = 1;
	UpdateRenderProperties();
	RemoveFromActiveList();
}

// the group's colour is the frame's; the transform is the frame's rotation
// and scale, through the scene, placed so that the record's origin lands on the frame's position.
// Its z is the frame's; under a parent the transform also goes through the parent's, the parent's
// z is added and the colour multiplied by the parent's (unless that is white). Every child then
// updates its own.
void CGroupObject::UpdateRenderProperties()
{
	const Siff::Object::GroupObject* const data = static_cast<const Siff::Object::GroupObject*>(GetData());
	if (data != 0)
	{
		m_colour.m_value = m_state.m_colour;
		const float originX = data->m_originX;
		const float originY = data->m_originY;
		SiffTransform* const transform = m_transform.SetRotation(m_state.m_rotation);
		const float scaleX = m_state.m_scaleX;
		const float scaleY = m_state.m_scaleY;
		transform->m_matrix[0] = scaleX * transform->m_matrix[0];
		transform->m_matrix[1] = scaleY * transform->m_matrix[1];
		transform->m_matrix[3] = transform->m_matrix[3] * scaleX;
		transform->m_matrix[4] = scaleY * transform->m_matrix[4];
		transform->m_matrix[2] = 0.0f;
		transform->m_matrix[5] = 0.0f;
		if (m_pScene != 0)
		{
			m_transform.PreTransformBy(m_pScene->m_transforms[1]);
			m_transform.TransformBy(m_pScene->m_transforms[0]);
		}
		const float originYAt = transform->m_matrix[4] * originY + transform->m_matrix[3] * originX + transform->m_matrix[5];
		const float y = (m_state.m_y + data->m_originY) - originYAt;
		const float originXAt = transform->m_matrix[1] * originY + transform->m_matrix[0] * originX + transform->m_matrix[2];
		transform->m_matrix[2] = (m_state.m_x + data->m_originX) - originXAt;
		transform->m_matrix[5] = y;
		m_z = m_state.m_z;
		if (m_pParentObject != 0)
		{
			m_transform.TransformBy(m_pParentObject->m_transform);
			m_z = m_pParentObject->GetZPosition() + m_z;
			const unsigned int parent = static_cast<CGroupObject*>(m_pParentObject)->m_colour.m_value;
			if (parent != 0xFFFFFFFFu)
			{
				m_colour.m_value = (((((parent >> 24) + 1) * m_colour.m_alpha & 0xFFFFFF00u) << 8 |
					(((parent >> 16) & 0xFF) + 1) * m_colour.m_blue & 0xFF00u) << 8) |
					(((parent >> 8) & 0xFF) + 1) * m_colour.m_green & 0xFF00u |
					((parent & 0xFF) + 1) * m_colour.m_red >> 8 & 0xFF;
			}
		}
	}
	for (unsigned int i = 0; i < m_pDefinition->m_childCount; ++i)
	{
		if (m_pChildren[i] != 0)
		{
			m_pChildren[i]->UpdateRenderProperties();
		}
	}
}

int CGroupObject::GetLayer() const
{
	return m_pDefinition->m_layer;
}

void CGroupObject::SetLayer(int layer)
{
	m_pDefinition->m_layer = layer;
}

bool CGroupObject::Render()
{
	return false;
}

void CGroupObject::GetObjectPosition(SmoVector2&)
{
}
