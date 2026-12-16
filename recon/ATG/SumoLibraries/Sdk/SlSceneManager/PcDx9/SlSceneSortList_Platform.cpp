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
	for (int byte = 0; byte < 8; ++byte)
	{
		if ((byte & 1) == 0)
		{
			m_pOwner->RadixPass(byte, m_pOwner->m_pIndices, m_pOwner->m_pScratch);
		}
		else
		{
			m_pOwner->RadixPass(byte, m_pOwner->m_pScratch, m_pOwner->m_pIndices);
		}
	}
}
