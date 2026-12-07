// AddObjectUnsorted, RemoveObject and InsertSorted take the node or object they work on as an argument.
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "SceneManager.h"
#include "SiffRenderList.h"
#include <string.h>

// true when first may stay in front of second: by layer, then z, then object id
bool CObjectEntry::RenderListNode::RenderListHook::InOrder(const CObjectEntry::RenderListNode* first, const CObjectEntry::RenderListNode* second)
{
	const unsigned int firstLayer = first->m_pObject->GetLayer();
	const unsigned int secondLayer = second->m_pObject->GetLayer();
	if (secondLayer != firstLayer)
	{
		return secondLayer < firstLayer;
	}
	const float firstZ = first->m_pObject->GetZPosition();
	const float secondZ = second->m_pObject->GetZPosition();
	if (firstZ != secondZ)
	{
		return secondZ < firstZ;
	}
	return first->m_pObject->m_pTableEntry->m_id <= second->m_pObject->m_pTableEntry->m_id;
}

void SmoToolRenderList::AddObject(CObjectEntry* object)
{
	m_layers[static_cast<unsigned int>(object->GetLayer()) > 200].InsertSorted(&object->m_renderNode);
}

void SmoToolRenderList::AddObjectUnsorted(CObjectEntry* object)
{
	m_layers[static_cast<unsigned int>(object->GetLayer()) > 200].InsertEnd(&object->m_renderNode);
}

void SmoToolRenderList::RemoveObject(CObjectEntry* object)
{
	m_layers[static_cast<unsigned int>(object->GetLayer()) > 200].Remove(&object->m_renderNode);
}

// One queue: sorted first when it changed, then each entry renders.
void SmoToolRenderList::Render(QUEUE_ID queue)
{
	if (m_dirty[queue] != 0)
	{
		Sort(queue);
		m_dirty[queue] = 0;
	}
	for (const CObjectEntry::RenderListNode* node = m_layers[queue].m_pHead; node != 0; node = node->m_pNext)
	{
		node->m_pObject->Render();
	}
}

void SmoToolRenderList::Sort(QUEUE_ID queue)
{
	m_layers[queue].InsertionSort();
}

void SmoToolRenderList::SortAll()
{
	Sort(QUEUE_ID_Scene);
	Sort(QUEUE_ID_Background);
}

void SmoToolRenderList::SetSortFlag(unsigned int id)
{
	if (id == 0)
	{
		memset(g_SceneManager.m_defaultLists.m_dirty, 1, sizeof(g_SceneManager.m_defaultLists.m_dirty));
		return;
	}
	SmoToolRenderList* const lists = g_SceneManager.m_renderLists.Find(id);
	if (lists != 0)
	{
		memset(lists->m_dirty, 1, sizeof(lists->m_dirty));
	}
}
