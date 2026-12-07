#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"

#include "SeFile.h"
#include "SeWorkspace/Common/SeProject.h"
#include "SeResource/Common/SeResource.h"

#include "SeWorkspace/Common/SeWorkspace.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlFile/Common/SlFileDevice.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"
#include <math.h>
#include <new>
#include <windows.h>
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

#include "SeCore/Common/SeMessageManager.h"
#include "SlDecompress/Common/SlDecompBufferSet.h"
#include "SeBinaryFileJob.h"
#include "ATG/SumoLibraries/Sdk/SlDecompress/Common/SlDecompBatchClasses.h"
#include "ATG/SumoLibraries/Sdk/SlDecompress/Common/SlDecompressTypes.h"
#include "SlDecompress/Common/SlDecompressAllocator.h"
#include "SlDecompress/Common/SlDecompBufferSet.inl"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SlCore/Common/SlDebug.h"

// The name is descriptive.
// The job's data from a single mux file, when there is one.

SE_RTTI* SeDefinitionNode::GetSE_RTTI() const  // 0x005621F0
{
	return &SeDefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionNode::GetManager() const  // 0x00562200
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionNode::GetManagerListVisible()  // 0x00562220
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionNode::GetMetaFileSerialise() const  // 0x00562230
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00562240
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// A request whose binary file is being registered on the render thread waits for it here (the
// render thread's "done" step signals the request's semaphore).
void SeResourceHandle::WaitForRegistered()
{
	m_registered.Wait();
}

SlJobProgress::SlJobProgress()
{
	InterlockedExchange(&m_refCount.m_value, 1);
}

// Reads NAME.Cpu.Spc (lower case) whole into a CPU block and hands that to the file's job.
int __stdcall SeResourceManager::LoadCpuFile(SePtr<SeBinaryFile>& file, SlStringT<char> name)
{
	int result = 1;
	SlStringT<char> path(name);
	path += ".Cpu";
	path += ".Spc";
	path.SetToLower();
	SlFileDevice device = SlFileDevice_Disk;
	SlFileHandle* const handle = SlFile::OpenBinary(SlStringT<char>(path.AsChar()), SlFileHandle::kFlag_Read, device, 2, 0);
	if (handle != 0)
	{
		const unsigned int size = handle->GetSize();
		if (size != 0)
		{
			void* const data = g_SlRenderAllocator.Alloc(size, 0x10);
			SlDebugPrintf(SlDebugLevel_Info, "Loading Cpu Binary File To: %x Size: %d kb , %d b", data, size >> 10, size);
			handle->Read(data, size, 0, SlFileHandle::kFlag_Wait, 0);
			if (handle->GetLastStatus() != 0)
			{
				result = 0;
			}
			handle->Close(SlFileHandle::kFlag_Wait, 0);
			if (handle->GetLastStatus() != 0)
			{
				result = 0;
			}
			file->m_pJob->m_pCpuData = data;
			file->m_pJob->m_cpuDataSize = size;
		}
		SlFile::DeleteHandle(handle);
	}
	else
	{
		result = 0;
	}
	SlDebugPrintf(SlDebugLevel_Info, "Loaded Binary File: %s", path.AsChar());
	return result;
}

// Reads NAME.Gpu.Spc (lower case) whole into a GPU block and hands that to the file's job.
int __stdcall SeResourceManager::LoadGpuFile(SePtr<SeBinaryFile>& file, SlStringT<char> name)
{
	int result = 1;
	SlStringT<char> path(name);
	path += ".Gpu";
	path += ".Spc";
	path.SetToLower();
	SlFileDevice device = SlFileDevice_Disk;
	SlFileHandle* const handle = SlFile::OpenBinary(SlStringT<char>(path.AsChar()), SlFileHandle::kFlag_Read, device, 2, 0);
	if (handle != 0)
	{
		const unsigned int size = handle->GetSize();
		if (size != 0)
		{
			void* const data = g_SlRenderer_gpuAllocLow(size, 0x10);
			SlDebugPrintf(SlDebugLevel_Info, "Loading Gpu Binary File To: %x Size: %d kb , %d b", data, size >> 10, size);
			handle->Read(data, size, 0, SlFileHandle::kFlag_Wait, 0);
			if (handle->GetLastStatus() != 0)
			{
				result = 0;
			}
			handle->Close(SlFileHandle::kFlag_Wait, 0);
			if (handle->GetLastStatus() != 0)
			{
				result = 0;
			}
			file->m_pJob->m_pGpuData = data;
			file->m_pJob->m_gpuDataSize = size;
		}
		SlFile::DeleteHandle(handle);
	}
	else
	{
		result = 0;
	}
	SlDebugPrintf(SlDebugLevel_Info, "Loaded Binary File: %s", path.AsChar());
	return result;
}

int SeResourceManager::LoadMuxFile(SePtr<SeBinaryFile>& file, SlStringT<char> name)
{
	SlStringT<char> path(name);
	path += ".Mux";
	path += ".Spc";
	path.SetToLower();
	SlFileDevice device = SlFileDevice_Disk;
	if (!SlFile::DoesFileExist(path, device))
	{
		return 0;
	}
	SlJobProgress* const progress = new (g_SlDecompressAllocator.m_pAllocHigh(0x24, 4)) SlJobProgress;
	SlDecompBatch_MuxFile* const batch = new (g_SlDecompressAllocator.m_pAllocHigh(0x9C, 4)) SlDecompBatch_MuxFile;
	file->m_pJob->m_pBuffers = SlDecompBufferSet::Create(false);
	batch->SetProgress(progress);
	batch->SetInstallCallback(false);
	batch->Start(true, file->m_pJob->m_pBuffers, path, false, device, 2);

	// the progress is reported until the batch has been seen to be done twice
	int shown = -1;
	int doneCount = 0;
	do
	{
		const unsigned __int64 completed = progress->GetCompleted();
		double fraction = static_cast<double>(static_cast<__int64>(completed & 0x7FFFFFFFFFFFFFFFull)) + -static_cast<double>(static_cast<__int64>(completed & 0x8000000000000000ull));
		if (fraction != 0.0)
		{
			const unsigned __int64 queued = progress->GetQueued();
			fraction /= static_cast<double>(static_cast<__int64>(queued & 0x7FFFFFFFFFFFFFFFull)) + -static_cast<double>(static_cast<__int64>(queued & 0x8000000000000000ull));
		}
		const int percent = static_cast<int>(floor(fraction * 100.0f + 0.5));
		if (percent != shown)
		{
			SlDebugPrintf(SlDebugLevel_Info, "%2d%%", percent);
		}
		shown = percent;
		if (batch->IsDone(false))
		{
			++doneCount;
		}
	} while (doneCount < 2);
	batch->Wait();

	if (InterlockedDecrement(&batch->m_refCount) == 0)
	{
		batch->~SlDecompBatch_MuxFile();
		g_SlDecompressAllocator.m_pFree(batch);
	}
	if (InterlockedDecrement(&progress->m_refCount.m_value) == 0)
	{
		g_SlDecompressAllocator.m_pFree(progress);
	}

	// the buffer set's first element is the CPU block, its second the GPU block
	SlDecompBufferSetEl* const elements = file->m_pJob->m_pBuffers->m_pElement;
	file->m_pJob->m_pCpuData = elements[0].m_pMemory;
	file->m_pJob->m_cpuDataSize = elements[0].m_size;
	file->m_pJob->m_pGpuData = elements[1].m_pMemory;
	file->m_pJob->m_gpuDataSize = elements[1].m_size;
	return 1;
}

// The handler of binary files: a definition already known by the name is the answer; otherwise
// the file's blocks are read (a mux file, or separate CPU and GPU files) and handed to the render
// thread to register. A file from an older version of the tools is reported and dropped.
void SeResourceManager::ResourceHandler(SePtr<SeResourceHandle > job)
{
	const unsigned int hash = FnvHashString(job->m_fileName.AsChar());
	const SePtr<SeDefinitionNode > existing(FindDefinition(hash).Get());
	if (existing.Get() != 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeResource_BinaryLoader.cpp", 0xEA);
		SlDebugPrintf(SlDebugLevel_Warning, " Already have File:%s Loaded! <Request ignored>", job->m_fileName.AsChar());
		job->m_root = SePtr<SeNodeBase>(SePtr<SeDefinitionNode>(existing));
		return;
	}
	job->m_root = SePtr<SeNodeBase >();
	SePtr<SeBinaryFile > file(SeCreateNode<SeBinaryFile>());
	file->SetUidName(job->m_fileName.AsChar(), 1);
	int loaded = 1;
	if (LoadMuxFile(file, job->m_fileName) == 0)
	{
		loaded = LoadCpuFile(file, job->m_fileName);
		loaded = loaded & LoadGpuFile(file, job->m_fileName) & 1;
	}
	const unsigned int cpuSize = file->m_pJob->m_cpuDataSize;
	const unsigned int gpuSize = file->m_pJob->m_gpuDataSize;
	if (cpuSize == 0 && gpuSize == 0)
	{
		SlDebugPrintf(SlDebugLevel_Fatal, "Cpu and Gpu are size 0 - File not found. Load request aborted on file: %s", job->m_fileName.AsChar());
		return;
	}
	SlDebugPrintf(SlDebugLevel_Info, "Registering Binary Data:%d %d ", cpuSize, gpuSize);
	if (loaded != 0 && (job->m_loadFlags & 2) == 0)
	{
		file->m_pJob->m_pFile = file.Get();
		file->m_pJob->m_pHandle = job.Get();
		SeNodeBase::SetOwnerFile(file.Get());
		file->RegisterResources();
		if ((job->m_loadFlags & 1) == 0)
		{
			SlDebugPrintf(SlDebugLevel_Info, "SeResourceManager::ResourceHandler: Waiting for Render Thread to register data for Binary File: %s.", job->m_fileName.AsChar());
			job->WaitForRegistered();
			SlDebugPrintf(SlDebugLevel_Info, "SeResourceManager::ResourceHandler: Waiting for Render Thread to register data for Binary File: %s <done>.", job->m_fileName.AsChar());
			if (file->m_pJob->m_result == 1)
			{
				SlDebugPrintfNoLevel("****************************************************************************************************************************************************************\n");
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeResource_BinaryLoader.cpp", 0x135);
				SlDebugPrintf(SlDebugLevel_Error, "SeResourceManager::ResourceHandler File:%s has one or more chunks with a version number not as :%d as expected. Please reconvert this file with the latest tools.", job->m_fileName.AsChar(), Sl_File_Version);
				SlDebugPrintfNoLevel("****************************************************************************************************************************************************************\n");
				SeMessageBase* const message = static_cast<SeMessageBase*>(SeMessageManager::ms_pSE_RTTI_SINGLETON->AllocMessage(0, 0));
				if (message != 0)
				{
					message->m_name = "InvalidFileVersion";
					message->m_pSender = SeApp::ms_pSingleton;
					message->m_parameter = file->GetName();
					SeMessageManager::ms_pSE_RTTI_SINGLETON->QueueTimed(message);
				}
				file = 0;
			}
		}
		SeNodeBase::SetOwnerFile(0);
	}
	SlDebugPrintf(SlDebugLevel_Info, "Registering Binary Data:%d %d Done!", cpuSize, gpuSize);
	job->m_root = SePtr<SeNodeBase>(file.Get());
}
