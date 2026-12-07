#pragma once
// Hand-written: a binary file's load job (in SeBinaryFile), 0x4C bytes, made by the SeBinaryFile
// constructor. The job's data is handed to the resource
// database on the render thread: the five render calls are the steps (register, unregister, the two "done"
// steps and the final destroy, an empty function), each run with the job itself. No name in the original's
// symbols. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRenderCommand.h"

class SeBinaryFile;
class SeResourceHandle;
class SlDecompBufferSet;

// Guessed: the names (behaviour). The resource registration of a binary file job, in m_state (names kept from the old file-local consts).
enum SeBinaryFileJobState
{
    SeBinaryFileJobState_Unregistered = 0,
    SeBinaryFileJobState_Registering = 1,
    SeBinaryFileJobState_Registered = 2,
    SeBinaryFileJobState_Unregistering = 3,
};

struct SeBinaryFileJob
{
	// the job starts empty (the render calls are set by the file's constructor)
	SeBinaryFileJob()
		: m_pFile(0), m_pHandle(0), m_state(SeBinaryFileJobState_Unregistered), m_pBuffers(0), m_pCpuData(0), m_pGpuData(0), m_cpuDataSize(0), m_gpuDataSize(0),
		m_result(0)
	{
	}

	~SeBinaryFileJob();                                     // 0x00563AD0

	SeBinaryFile* m_pFile;                // +0x00 the file (the owner file while registering)
	SeResourceHandle* m_pHandle;          // +0x04 the request it was loaded for
	SeBinaryFileJobState m_state;                            // +0x08 1 registering, 2 registered, 3 unregistering, 0 unregistered
	SlDecompBufferSet* m_pBuffers;        // +0x0C the decompressed buffers holding both blocks (mux files)
	void* m_pCpuData;                       // +0x10 the CPU block
	void* m_pGpuData;                       // +0x14 the GPU block
	unsigned int m_cpuDataSize;             // +0x18
	unsigned int m_gpuDataSize;             // +0x1C
	ISlRenderCallback m_register;              // +0x20 SeBinaryFile::RegisterResourcesRenderTask
	ISlRenderCallback m_unregister;            // +0x28 SeBinaryFile::UnRegisterResourcesRenderTask
	ISlRenderCallback m_doneUnregister;        // +0x30 SeBinaryFile::DoneUnRegisterResourcesRenderTask
	ISlRenderCallback m_doneRegister;          // +0x38 SeBinaryFile::DoneRegisterResourcesRenderTask
	ISlRenderCallback m_destroy;               // +0x40 SeBinaryFile::DestroyBinfileResourcesRenderTask
	int m_result;                           // +0x48 the resource database's answer (0 registered)
};
