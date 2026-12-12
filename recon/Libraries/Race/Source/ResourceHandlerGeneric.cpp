// A finished read of a resource file (op 3, state 4) marks the resource manager's entry of that file (by the name of
// the job's file) as loaded (the loaded flag).
//
// Not as in the original: the file thread looks the entry up while the main thread may still be adding entries to
// the map, so an entry can be missed (or not yet be there) for a moment. The original then stores through a null
// pointer (the m_failed offset, 0x58) and crashes; here the lookup is tried again for a short while, and a file
// that still has no entry is left alone.
#include "ResourceLoadEvent.h"
#include "ResourceManager.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "SlFile/Common/SlFileHandle.h"
#include "ResourceDataBaseEntry.h"
#include "SlCore/Common/SlStringT.h"
#include <windows.h>

void ResourceLoadEvent::OnEvent(SlAsyncFileJob* job)
{
	if (job->GetOp() != SlAsyncFileJob::Op_Read || job->GetState() != SlAsyncFileJob::State_Done)
	{
		return;
	}
	const SlStringT<char> name(job->GetOwnerPtr()->GetPathAndFilename());
	ResourceDataBaseEntry* entry = g_pResourceManager->GetResourceEntry(name);
	for (unsigned int attempt = 0; entry == 0 && attempt < 50; ++attempt)
	{
		Sleep(1);
		entry = g_pResourceManager->GetResourceEntry(name);
	}
	if (entry != 0)
	{
		entry->m_ready = 1;
	}
}
