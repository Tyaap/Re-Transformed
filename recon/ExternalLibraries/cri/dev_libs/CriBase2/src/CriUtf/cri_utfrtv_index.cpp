// Parameter lists are descriptive guesses.

#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
extern "C"
{
	void criUtfRtv_DeleteIndexTableForFastSearch(CriUtfRtv* utf, unsigned int table)
	{
		if (table >= 4)
		{
			criErr_Notify(0, "E08012804:Invalid table no");
			return;
		}
		void** const slot = &utf->m_indexes[table].m_table;
		if (*slot == 0)
		{
			criErr_Notify(0, "E08012805:Internal Error");
			return;
		}
		if (utf->m_heap != 0)
		{
			criUtfHeap_Free(utf->m_heap, *slot);
		}
		utf->m_indexes[table].m_field = -1;
		*slot = 0;
	}
}  // extern "C"
