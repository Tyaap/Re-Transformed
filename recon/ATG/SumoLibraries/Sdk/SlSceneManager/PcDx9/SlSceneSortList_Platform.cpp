// The platform sort of a scene sort list.
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"

void SlSceneSortList_Platform::Sort()
{
	for (unsigned int i = 0; i < m_pOwner->m_count; ++i)
	{
		m_pOwner->m_pIndices[i] = i;
	}
	m_pOwner->Radix(0, m_pOwner->m_pIndices, m_pOwner->m_pScratch);
	m_pOwner->Radix(1, m_pOwner->m_pScratch, m_pOwner->m_pIndices);
	m_pOwner->Radix(2, m_pOwner->m_pIndices, m_pOwner->m_pScratch);
	m_pOwner->Radix(3, m_pOwner->m_pScratch, m_pOwner->m_pIndices);
	m_pOwner->Radix(4, m_pOwner->m_pIndices, m_pOwner->m_pScratch);
	m_pOwner->Radix(5, m_pOwner->m_pScratch, m_pOwner->m_pIndices);
	m_pOwner->Radix(6, m_pOwner->m_pIndices, m_pOwner->m_pScratch);
	m_pOwner->Radix(7, m_pOwner->m_pScratch, m_pOwner->m_pIndices);
}
