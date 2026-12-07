// A scene entry's objects: the count (through a pointer into the scene's data) and the pairs {its
// file entry (the id first), the live object}; the scene's created flag and user count, and its
// allocation (freed when the scene is killed). Each object is looked up by its id in the global
// object manager (its tree).
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "ObjectManager.h"
#include "SlMemory/Common/SlMemory.h"
#include <math.h>
#include "SiffRenderList.h"
#include "SceneManager.h"
#include "SiffKeyFrame.h"

// every object of the scene is found again and shown (active) or hidden
void CSceneEntry::SetSceneActive(bool active)
{
	for (unsigned int i = 0; i < *m_pNumObjects; ++i)
	{
		m_pObjects[i].m_pObject = g_object_manager.GetSmObject(m_pObjects[i].m_pEntry->m_id);
		if (m_pObjects[i].m_pObject == 0)
		{
			continue;
		}
		if (active)
		{
			m_pObjects[i].m_pObject->ShowObject();
		}
		else
		{
			m_pObjects[i].m_pObject->HideObject();
		}
	}
}

// the last user kills the scene: each object is killed, destroyed and taken out of the
// object manager, then the scene's data is freed
void CSceneEntry::KillScene()
{
	if (m_created == false)
	{
		return;
	}
	if (--m_users != 0)
	{
		return;
	}
	m_created = false;
	for (unsigned int i = 0; i < *m_pNumObjects; ++i)
	{
		const unsigned int hash = m_pObjects[i].m_pEntry->m_id;
		CObjectEntry* const object = g_object_manager.GetSmObject(hash);
		if (object != 0)
		{
			object->KillObject();
			object->~CObjectEntry();
		}
		g_object_manager.m_tree.Remove(g_object_manager.m_tree.Find(hash));
		m_pObjects[i].m_pObject = 0;
	}
	if (m_pAllocation != 0)
	{
		SumoToolGlobalFree(m_pAllocation, 1);
		m_pAllocation = 0;
	}
}

SmoToolRenderList* SiffObject_FindByLayer();                                 // 0x004984A0

namespace
{
	// kept: one transform's set-up.
	void InitTransform(SiffTransform& transform, float cosine, float sine)
	{
		transform.m_angle = 0.0f;
		transform.m_cos = cosine;
		transform.m_sin = sine;
		transform.m_matrix[0] = 1.0f;
		transform.m_matrix[1] = 0.0f;
		transform.m_matrix[2] = 0.0f;
		transform.m_matrix[3] = 0.0f;
		transform.m_matrix[4] = 1.0f;
		transform.m_matrix[5] = 0.0f;
	}
}

// The scene's transforms start unrotated: the aspect of its definition and that aspect's inverse,
// and the same against the current render list when it draws on top.
CSceneEntry::CSceneEntry(const Siff::Object::SceneDefinition* definition, SiffLoadSet* data)
{
	m_height = 0;
	m_pSmaller = 0;
	m_pBigger = 0;
	m_pParent = 0;
	m_hash = 0;
	m_pNumObjects = 0;
	m_pObjects = 0;
	m_created = false;
	m_paused = 0;
	m_users = 0;
	const float cosine = cosf(0.0f);
	const float sine = sinf(0.0f);
	InitTransform(m_transforms[0], cosine, sine);
	InitTransform(m_transforms[1], cosine, sine);
	InitTransform(m_transforms[2], cosine, sine);
	InitTransform(m_transforms[3], cosine, sine);
	m_pAllocation = 0;
	m_pData = data;
	m_objectsSize = 0;
	m_pDefinition = definition;
	m_hash = definition->m_hash;
	m_pNumObjects = &definition->m_objectCount;
	if (definition->m_objectCount != 0)
	{
		m_pObjects = new Siff::Object::SceneObject[definition->m_objectCount];
	}
	const float aspect = m_pDefinition->m_width / m_pDefinition->m_height;
	m_transforms[0].m_matrix[0] = 1.0f;
	m_transforms[0].m_matrix[4] = aspect;
	m_transforms[1].m_matrix[0] = 1.0f;
	m_transforms[1].m_matrix[4] = 1.0f / aspect;
	const SmoToolRenderList* const list = SiffObject_FindByLayer();
	float inverse;
	if (list == 0 || !list->m_onTop)
	{
		inverse = 1.0f;
		m_transforms[2].m_matrix[0] = 1.0f;
		m_transforms[2].m_matrix[4] = 1.0f;
		m_transforms[3].m_matrix[0] = 1.0f;
	}
	else
	{
		const float listAspect = list->m_viewWidth / list->m_viewHeight / aspect;
		m_transforms[2].m_matrix[0] = 1.0f;
		m_transforms[2].m_matrix[4] = listAspect;
		m_transforms[3].m_matrix[0] = 1.0f;
		inverse = 1.0f / listAspect;
	}
	m_transforms[3].m_matrix[4] = inverse;
	const Siff::Object::SceneObjectRef* entry = m_pDefinition->m_pObjects;
	for (unsigned int i = 0; i < *m_pNumObjects; ++i)
	{
		m_pObjects[i].m_pEntry = entry;
		m_pObjects[i].m_pObject = 0;
		++entry;
	}
}

// The scene's pixels on the render list by the definition's fit mode: WidthVisible and Width scale by
// the design width and centre vertically, HeightVisible and Height scale by the design height with the
// border and centre horizontally, Stretch and StretchB stretch. The Visible ones clip to the visible part,
// the others to the whole view.
void CSceneEntry::FitToScreen()
{
	const SmoToolRenderList* const list = SiffObject_FindByLayer();
	const Siff::Object::SceneDefinition* const definition = m_pDefinition;
	switch (definition->m_fitMode)
	{
	case Siff::Object::SceneDefinition::kFit_WidthVisible:
	{
		m_pixelWidth = definition->m_width;
		m_pixelHeight = definition->m_height;
		m_scaleY = m_scaleX = list->m_designWidth / m_pixelWidth;
		m_scaleX = list->m_viewWidth / list->m_designWidth * m_scaleX;
		m_scaleY = list->m_viewHeight / list->m_designHeight * m_scaleY;
		m_offsetX = 0.0f;
		m_offsetY = (list->m_viewHeight - m_pixelHeight * m_scaleY) * 0.5f;
		m_clipLeft = 0.0f;
		m_clipRight = list->m_viewWidth;
		const float top = m_offsetY;
		m_clipTop = top;
		if (top < 0.0f)
		{
			m_clipTop = 0.0f;
		}
		const float bottom = list->m_viewHeight - m_offsetY;
		m_clipBottom = bottom;
		if (list->m_viewHeight < bottom)
		{
			m_clipBottom = list->m_viewHeight;
		}
		return;
	}
	case Siff::Object::SceneDefinition::kFit_HeightVisible:
	{
		m_pixelWidth = definition->m_width;
		m_pixelHeight = definition->m_height;
		m_scaleX = m_scaleY = (list->m_border + list->m_designHeight) / m_pixelHeight;
		m_scaleX = list->m_viewWidth / list->m_designWidth * m_scaleX;
		m_scaleY = list->m_viewHeight / list->m_designHeight * m_scaleY;
		m_offsetX = (list->m_viewWidth - m_scaleX * m_pixelWidth) * 0.5f;
		m_offsetY = -list->m_border * 0.5f;
		m_clipTop = 0.0f;
		m_clipBottom = list->m_viewHeight;
		const float left = m_offsetX;
		m_clipLeft = left;
		if (left < 0.0f)
		{
			m_clipLeft = 0.0f;
		}
		const float right = list->m_viewWidth - m_offsetX;
		m_clipRight = right;
		if (list->m_viewWidth < right)
		{
			m_clipRight = list->m_viewWidth;
		}
		return;
	}
	case Siff::Object::SceneDefinition::kFit_Stretch:
	case Siff::Object::SceneDefinition::kFit_StretchB:
		m_pixelWidth = definition->m_width;
		m_pixelHeight = definition->m_height;
		m_scaleX = list->m_designWidth / m_pixelWidth;
		m_scaleY = (list->m_border + list->m_designHeight) / m_pixelHeight;
		m_scaleX = list->m_viewWidth / list->m_designWidth * m_scaleX;
		m_scaleY = list->m_viewHeight / list->m_designHeight * m_scaleY;
		m_offsetX = 0.0f;
		m_offsetY = -list->m_border * 0.5f;
		break;
	case Siff::Object::SceneDefinition::kFit_Width:
		m_pixelWidth = definition->m_width;
		m_pixelHeight = definition->m_height;
		m_scaleY = m_scaleX = list->m_designWidth / m_pixelWidth;
		m_scaleX = list->m_viewWidth / list->m_designWidth * m_scaleX;
		m_scaleY = list->m_viewHeight / (list->m_designHeight - list->m_border) * m_scaleY;
		m_offsetX = 0.0f;
		m_offsetY = (list->m_viewHeight - m_pixelHeight * m_scaleY) * 0.5f;
		break;
	case Siff::Object::SceneDefinition::kFit_Height:
		m_pixelWidth = definition->m_width;
		m_pixelHeight = definition->m_height;
		m_scaleX = m_scaleY = (list->m_border + list->m_designHeight) / m_pixelHeight;
		m_scaleX = list->m_viewWidth / list->m_designWidth * m_scaleX;
		m_scaleY = list->m_viewHeight / list->m_designHeight * m_scaleY;
		m_offsetX = (list->m_viewWidth - m_scaleX * m_pixelWidth) * 0.5f;
		m_offsetY = -list->m_border * 0.5f;
		break;
	default:
		return;
	}
	m_clipLeft = 0.0f;
	m_clipRight = list->m_viewWidth;
	m_clipTop = 0.0f;
	m_clipBottom = list->m_viewHeight;
}

// The first user of a scene creates it: it is fitted to the screen, its objects get one block of memory
// and are built there unsorted, the current render list is sorted once, and then every object learns its
// scene and fixes up what it refers to (which needs all of them to exist).
void CSceneEntry::CreateScene()
{
	++m_users;
	if (m_created == true)
	{
		return;
	}
	m_created = true;
	FitToScreen();
	CalculateObjectsSize();
	m_pAllocation = SumoToolGlobalMalloc(m_objectsSize + 0x10, 4, 1, 0);
	g_SumoToolObjectMemory = static_cast<char*>(m_pAllocation);
	for (unsigned int i = 0; i < *m_pNumObjects; ++i)
	{
		g_object_manager.CreateObject(m_pObjects[i].m_pEntry->m_id, m_pData, false);
		m_pObjects[i].m_pObject = g_object_manager.GetSmObject(m_pObjects[i].m_pEntry->m_id);
	}
	const unsigned int listId = g_SceneManager.m_currentListId;
	SmoToolRenderList* lists = &g_SceneManager.m_defaultLists;
	if (listId != 0)
	{
		lists = g_SceneManager.m_renderLists.Find(listId);
	}
	lists->SortAll();
	for (unsigned int i = 0; i < *m_pNumObjects; ++i)
	{
		CObjectEntry* const object = m_pObjects[i].m_pObject;
		if (object != 0)
		{
			object->SetScene(this);
			object->FixupPointers();
			object->UpdateRenderProperties();
		}
	}
}

// the render list of the current id, the default one for id 0
SmoToolRenderList* SiffObject_FindByLayer()
{
	const unsigned int id = g_SceneManager.m_currentListId;
	if (id == 0)
	{
		return &g_SceneManager.m_defaultLists;
	}
	return g_SceneManager.m_renderLists.Find(id);
}
