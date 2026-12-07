#include "CMessageBox.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "KeyFrameManager.h"
#include "ObjectManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"

void CMessageBox::SetLayer(int layer)
{
	m_pData->m_layer = layer;
}

int CMessageBox::GetLayer() const
{
	return m_pData->m_layer;
}

CMessageBox::CMessageBox(const Siff::Object::TableEntry* entry)
{
	m_pTableEntry = entry;

	Siff::Object::MessageBoxObject* const data = static_cast<Siff::Object::MessageBoxObject*>(entry->m_pData);
	m_pData = data;
	data->m_pKeyFrames = entry->m_pLoadSet->m_keyFrames.GetKeyFrameEntry(data->m_keyFrameHash);
	m_pKeyFrames = m_pData->m_pKeyFrames;

	Siff::Object::MessageBoxObject* const own = m_pData;
	own->m_pParent = g_object_manager.GetSmObject(own->m_parentId);
	m_pLinkedParent = m_pData->m_pParent;
}

void CMessageBox::FixupPointers()
{
	Siff::Object::MessageBoxObject* data = m_pData;
	if (data->m_linkedId != 0)
	{
		data->m_pLinked = g_object_manager.GetSmObject(data->m_linkedId);
	}

	data = m_pData;
	if (data->m_parentId != 0)
	{
		data->m_pParent = g_object_manager.GetSmObject(data->m_parentId);
		m_pLinkedParent = m_pData->m_pParent;
	}
}

bool CMessageBox::Render()
{
	if (m_shown == 0 || static_cast<short>(m_layer) == 0)
	{
		return false;
	}

	const CObjectEntry* const other = m_pParentObject;
	if (other != 0)
	{
		const float combined = static_cast<float>(
			m_state.m_alpha * other->m_state.m_alpha);
		if (combined == 0.0f || static_cast<short>(other->m_state.m_visible) == 0)
		{
			return false;
		}
	}
	else if (m_state.m_alpha == 0)
	{
		return false;
	}

	// the result is not used; nothing is drawn by this function on PC
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetRenderer();
	return true;
}

int CMessageBox::GetObjectSize()
{
	return 316;
}
