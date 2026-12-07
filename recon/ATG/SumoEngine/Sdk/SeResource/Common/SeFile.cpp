
#include "SeResource/Common/SeResource.h"
#include "SlDecompress/Common/SlDecompBufferSet.h"
#include "SeBinaryFileJob.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlDecompress/Common/SlDecompressAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeFile.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

#include "SlCore/Common/SlDebug.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

// A binary file's load job (SeBinaryFileJob.h) runs on the render thread: registering hands both
// blocks to the resource database with the file as the owner and queues the "done" step, which
// marks the job and wakes the request waiting for it; unregistering takes the blocks back out and
// queues the two final steps.
// Deleting a binary file clears its name and destroys its load job.
// the files are not listed in the manager list, and their node names are file names
// Deleting a file: its nodes are told first, then the ones nobody else holds are released. The
// file can go when none is left.

void SeFile::OnDelete()
{
	static_cast<SeNodeBase*>(this)->SetUidName(0, 1);
}

// the job is registered and the request waiting for it is woken
// wakes the request waiting for the file's resources to be registered
void SeResourceHandle::SignalRegistered()
{
	m_registered.Signal();
}

void SeBinaryFile::RegisterResourcesRenderTask(SlRenderContext& context, void* data)
{
	SeBinaryFileJob* const job = static_cast<SeBinaryFileJob*>(data);
	SlDebugPrintf(SlDebugLevel_Info, "SeBinaryFile::RegisterResourcesRenderTask Gpu Is Registering Data for file: %s ...", job->m_pHandle->m_fileName.AsChar());
	SeNodeBase::SetOwnerFile(job->m_pFile);
	job->m_result = SlResourceDatabase_RegisterData(job->m_pCpuData, job->m_cpuDataSize, job->m_pGpuData, job->m_gpuDataSize, &context, 0);
	SeNodeBase::SetOwnerFile(0);
	const char* const result = job->m_result != 0 ? "Failed" : "Ok";
	SlDebugPrintf(SlDebugLevel_Info, "SeBinaryFile::RegisterResourcesRenderTask Gpu Is Registering Data for file: %s ... <Done><%s>", job->m_pHandle->m_fileName.AsChar(), result);
	// The empty function called here is left out; its name is unknown.
	SlRenderer::AddRenderTask(&job->m_doneRegister, job);
}

void SeBinaryFile::DoneRegisterResourcesRenderTask(SlRenderContext&, void* data)
{
	SeBinaryFileJob* const job = static_cast<SeBinaryFileJob*>(data);
	job->m_state = SeBinaryFileJobState_Registered;
	SlDebugPrintf(SlDebugLevel_Info, "SeBinaryFile::DoneRegisterResourcesRenderTask Gpu Is Registering Data for file: %s ... <Done>.", job->m_pHandle->m_fileName.AsChar());
	job->m_pHandle->SignalRegistered();
}

void SeBinaryFile::UnRegisterResourcesRenderTask(SlRenderContext&, void* data)
{
	SeBinaryFileJob* const job = static_cast<SeBinaryFileJob*>(data);
	SlResourceDatabase_UnregisterData(job->m_pCpuData, job->m_cpuDataSize, job->m_pGpuData, job->m_gpuDataSize, 0, 0);
	SlRenderer::AddRenderTask(&job->m_doneUnregister, job);
	SlRenderer::AddRenderTask(&job->m_destroy, job);
}

void SeBinaryFile::DoneUnRegisterResourcesRenderTask(SlRenderContext&, void* data)
{
	static_cast<SeBinaryFileJob*>(data)->m_state = SeBinaryFileJobState_Unregistered;
}

// a job with data goes to the render thread to be registered
void SeBinaryFile::RegisterResources()
{
	if (m_pJob != 0 && (m_pJob->m_pCpuData != 0 || m_pJob->m_pGpuData != 0))
	{
		m_pJob->m_state = SeBinaryFileJobState_Registering;
		SlRenderer::AddRenderTask(&m_pJob->m_register, m_pJob);
	}
}

void SeBinaryFile::UnRegisterResources()
{
	if (m_pJob != 0 && (m_pJob->m_pCpuData != 0 || m_pJob->m_pGpuData != 0))
	{
		m_pJob->m_state = SeBinaryFileJobState_Unregistering;
		SlRenderer::AddRenderTask(&m_pJob->m_unregister, m_pJob);
	}
}

// the job's blocks freed: the decompressed buffers when they hold them (the last reference
// frees the set), otherwise each block with its own allocator's free
SeBinaryFileJob::~SeBinaryFileJob()
{
	SlDecompBufferSet* const buffers = m_pBuffers;
	if (buffers != 0)
	{
		if (InterlockedDecrement(&buffers->m_refCount) == 0)
		{
			buffers->FreeSet();
			g_SlDecompressAllocator.m_pFree(buffers);
		}
		m_pBuffers = 0;
		m_pCpuData = 0;
		m_pGpuData = 0;
		return;
	}
	if (m_pCpuData != 0)
	{
		g_SlRenderAllocator.Free(m_pCpuData);
	}
	if (m_pGpuData != 0)
	{
		g_SlRenderer_gpuFree(m_pGpuData);
	}
	m_pCpuData = 0;
	m_pGpuData = 0;
}

int SeFile::OnScheduledForDeletion()
{
	int held = 0;
	const int result = SeDefinitionNode::OnScheduledForDeletion();
	for (int i = InterlockedExchangeAdd(&m_instances.m_count, 0) - 1; i >= 0; --i)
	{
		SeNodeBase* const node = m_instances.m_ppItems[i];
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_OwnerDeleting, 0);
			if (node->DerivesFrom(SeGraphNode::m_SE_RTTI) != 0)
			{
				static_cast<SeGraphNode*>(node)->RemoveFromGraph(1);
			}
			node->OnScheduledForDeletion();
		}
	}
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_definitions.m_count, 0)); ++i)
	{
		SeNodeBase* const node = m_definitions.m_ppItems[i];
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_OwnerDeleting, 0);
			if (node->DerivesFrom(SeGraphNode::m_SE_RTTI) != 0)
			{
				static_cast<SeGraphNode*>(node)->RemoveFromGraph(1);
			}
			node->OnScheduledForDeletion();
			SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(node);
			const Se_TPointerArray<SeInstanceNode >* const instances = definition->GetInstances();
			for (int k = static_cast<int>(instances->GetSize()) - 1; k >= 0; --k)
			{
				SeInstanceNode* const instance = instances->m_ppItems[k];
				instance->SetDefinitionPtr(0);
				definition->RemoveInstance(instance);
			}
		}
	}
	for (int i = InterlockedExchangeAdd(&m_instances.m_count, 0) - 1; i >= 0; --i)
	{
		if (m_instances.m_ppItems[i] != 0)
		{
			if (m_instances.m_ppItems[i]->m_refCount.Get() == 1)
			{
				SeNodeRelease::Release(m_instances.m_ppItems[i]);
			}
			else
			{
				held += m_instances.m_ppItems[i]->m_refCount.Get();
			}
		}
	}
	if (held == 0)
	{
		m_instances.Destroy();
	}
	for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_definitions.m_count, 0)); ++i)
	{
		if (m_definitions.m_ppItems[i] != 0)
		{
			if (m_definitions.m_ppItems[i]->m_refCount.Get() == 1)
			{
				SeNodeRelease::Release(m_definitions.m_ppItems[i]);
			}
			else
			{
				held += m_definitions.m_ppItems[i]->m_refCount.Get();
			}
		}
	}
	if (held == 0)
	{
		m_definitions.Destroy();
		return result & 1;
	}
	// (while any are held) The empty function called here is left out; its name is unknown.
	return (held == 0) & result;
}

void SeBinaryFile::OnDelete()
{
	SetUidName(0, 1);
	delete m_pJob;
	m_pJob = 0;
}

// also waits for the render thread: a few passes first, then until the job is neither registering
// nor unregistering; registered blocks are taken back first
int SeBinaryFile::OnScheduledForDeletion()
{
	const int result = SeFile::OnScheduledForDeletion();
	if (result == 0 || m_pJob == 0)
	{
		return result;
	}
	if (m_deleteAttempts < 3)
	{
		++m_deleteAttempts;
		return 0;
	}
	const SeBinaryFileJobState state = m_pJob->m_state;
	if (state == SeBinaryFileJobState_Registering || state == SeBinaryFileJobState_Unregistering)
	{
		return 0;
	}
	if ((m_pJob->m_pCpuData != 0 || m_pJob->m_pGpuData != 0) && state == SeBinaryFileJobState_Registered)
	{
		if (m_pJob->m_result == 0)
		{
			UnRegisterResources();
		}
		return 0;
	}
	return state == SeBinaryFileJobState_Unregistered ? result : 0;
}

// nothing is left to do on PC (folded, 0x0082AA10)
void SeBinaryFile::DestroyBinfileResourcesRenderTask(SlRenderContext&, void*)
{
}

// The file's nodes: the two lists construct themselves and go with the destructor.
SeFile::SeFile()
{
}

SE_RTTI* SeFile::GetSE_RTTI() const  // 0x00564230
{
	return &SeFile::m_SE_RTTI;
}

SE_RTTI* SeFile::GetSE_RTTIPtr() const
{
	return &SeFile::m_SE_RTTI;
}

SeManagerBase* SeFile::GetManager() const  // 0x00564240
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeFile::GetManagerListVisible()  // 0x00564260
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeFile::GetMetaFileSerialise() const  // 0x00564270
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeFile::SetMetaFileSerialise(unsigned int serialise)  // 0x00564280
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// A node joins the file's definitions or instances: its index there. Anything else is not kept,
// and what comes back is its reference count.

int SeFile::Register(SeNodeBase* node, unsigned int)
{
	unsigned int classId = SeDefinitionNode::m_SE_RTTI.m_classId;
	if (node->DerivesFrom(classId) != 0)
	{
		return m_definitions.PushBack(node);
	}
	classId = SeInstanceNode::m_SE_RTTI.m_classId;
	if (node->DerivesFrom(classId) != 0)
	{
		return m_instances.PushBack(node);
	}
	return node->m_refCount.Get();
}

// Only the members and the bases to let go of.
SeFile::~SeFile()
{
}

SeBinaryFile::SeBinaryFile()
{
	m_deleteAttempts = 0;
	m_pJob = new SeBinaryFileJob;
	m_pJob->m_register.m_pData = 0;
	m_pJob->m_register.m_function.m_pTask = &SeBinaryFile::RegisterResourcesRenderTask;
	m_pJob->m_doneRegister.m_pData = 0;
	m_pJob->m_doneRegister.m_function.m_pTask = &SeBinaryFile::DoneRegisterResourcesRenderTask;
	m_pJob->m_unregister.m_pData = 0;
	m_pJob->m_unregister.m_function.m_pTask = &SeBinaryFile::UnRegisterResourcesRenderTask;
	m_pJob->m_doneUnregister.m_pData = 0;
	m_pJob->m_doneUnregister.m_function.m_pTask = &SeBinaryFile::DoneUnRegisterResourcesRenderTask;
	m_pJob->m_destroy.m_pData = 0;
	m_pJob->m_destroy.m_function.m_pTask = &SeBinaryFile::DestroyBinfileResourcesRenderTask;
}

SE_RTTI* SeBinaryFile::GetSE_RTTI() const  // 0x00564820
{
	return &SeBinaryFile::m_SE_RTTI;
}

SE_RTTI* SeBinaryFile::GetSE_RTTIPtr() const
{
	return &SeBinaryFile::m_SE_RTTI;
}

SeManagerBase* SeBinaryFile::GetManager() const  // 0x00564830
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeBinaryFile::GetManagerListVisible()  // 0x00564850
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeBinaryFile::GetMetaFileSerialise() const  // 0x00564860
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeBinaryFile::SetMetaFileSerialise(unsigned int serialise)  // 0x00564870
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeResourceManager::AdjustThreadParams(SlThreadCreationParams&)
{
}
