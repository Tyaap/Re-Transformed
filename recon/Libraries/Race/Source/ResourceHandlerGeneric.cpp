// A finished read of a resource file (op 3, state 4) marks the resource manager's entry of that
// file (by the name of the job's file) as loaded (the loaded flag). The null-entry path's store through a null-based
// address is not reproduced.
// Members are reached by offset.
#include "ResourceLoadEvent.h"
#include "ResourceManager.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "SlFile/Common/SlFileHandle.h"
#include "ResourceDataBaseEntry.h"
#include "SlCore/Common/SlStringT.h"

void ResourceLoadEvent::OnEvent(SlAsyncFileJob* job)
{
	if (job->GetOp() != SlAsyncFileJob::Op_Read || job->GetState() != SlAsyncFileJob::State_Done)
	{
		return;
	}
	const SlStringT<char> name(job->GetOwnerPtr()->GetPathAndFilename());
	ResourceDataBaseEntry* const entry = g_pResourceManager->GetResourceEntry(name);
	// a missing entry is marked as failed through the null pointer (both builds store to 0x58, the
	// m_failed offset, on that path)
	if (entry != 0)
	{
		entry->m_ready = 1;
	}
	else
	{
		entry->m_failed = 1;
	}
}
