// The platform sort of a scene sort list.
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlSceneSortList.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"

void SlSceneSortList_Platform::Sort()
{
	SlSceneSortList* const owner = m_pOwner;
	for (unsigned int i = 0; i < owner->m_count; ++i)
	{
		owner->m_pIndices[i] = i;
	}
	for (int byte = 0; byte < 8; ++byte)
	{
		if ((byte & 1) == 0)
		{
			owner->RadixPass(byte, owner->m_pIndices, owner->m_pScratch);
		}
		else
		{
			owner->RadixPass(byte, owner->m_pScratch, owner->m_pIndices);
		}
	}
}
