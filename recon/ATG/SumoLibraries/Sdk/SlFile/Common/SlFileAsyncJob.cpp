#include "SlFileAsyncJob.h"
#include "SlFileHandle.h"
#include "SlFile.h"
#include "SlFileJobList.h"
#include "SlMemory/Common/SlMemory.h"

SlAsyncFileJob::SlAsyncFileJob(SlFileHandle* fileHandle, int op)
{
	m_flags = 0;
	m_cancelled = 0;
	m_maxProcessSize = 0;
	m_sizeOfDataToProcess = 0;
	m_pData = 0;
	m_pUserData = 0;
	m_op = op;
	m_state = State_Initialising;
	m_pFileHandle = fileHandle;
}

void SlAsyncFileJob::SetJobCancelled()
{
	m_cancelled = 1;
}

void SlAsyncFileJob::SetSizeOfData(unsigned int size)
{
	m_sizeOfData = size;
	m_sizeOfDataToProcess = size;
}

unsigned int SlAsyncFileJob::GetJobChunkSize()
{
	const unsigned int chunk = m_maxProcessSize;
	if (chunk == 0)
	{
		return m_sizeOfData;
	}
	return m_sizeOfDataToProcess > chunk ? chunk : m_sizeOfDataToProcess;
}

// 0x004DDBA0
int SlAsyncFileJob::GetState()
{
	return m_state;
}

// 0x005028B0
void SlAsyncFileJob::SetOp(int op)
{
	m_op = op;
}

// 0x00609E30
unsigned int SlAsyncFileJob::GetJobCancelled()
{
	return m_cancelled;
}

// 0x00609E50
void SlAsyncFileJob::SetDataPtr(void* data)
{
	m_pData = data;
}

// 0x00609E60
void SlAsyncFileJob::SetUserDataPtr(void* data)
{
	m_pUserData = data;
}

// 0x00609E70
void* SlAsyncFileJob::GetUserDataPtr()
{
	return m_pUserData;
}

// 0x00609E80
void SlAsyncFileJob::SetSizeOfDataToProcess(unsigned int size)
{
	m_sizeOfDataToProcess = size;
}

// 0x00747D30
unsigned int SlAsyncFileJob::GetFlags()
{
	return m_flags;
}

// 0x007B02A0
unsigned int SlAsyncFileJob::GetSizeOfDataToProcess()
{
	return m_sizeOfDataToProcess;
}

// 0x007FB300
unsigned int SlAsyncFileJob::GetSizeOfData()
{
	return m_sizeOfData;
}

// 0x007FB5C0
void* SlAsyncFileJob::GetDataPtr()
{
	return m_pData;
}

// 0x008B8730
void SlAsyncFileJob::SetState(int state)
{
	m_state = state;
}

void SlAsyncFileJob::CleanUp()
{
	if ((m_flags & SlFileHandle::kFlag_OwnsBuffer) != 0)
	{
		delete[] static_cast<char*>(m_pUserData);
		m_pUserData = 0;
	}
}

void SlAsyncFileJob::SetMaxProcessSize(unsigned int size)
{
	m_maxProcessSize = size;
}

int SlAsyncFileJob::GetOp()
{
	return m_op;
}

void SlAsyncFileJob::SetFlags(unsigned int flags)
{
	m_flags = flags;
}

SlFileHandle* SlAsyncFileJob::GetOwnerPtr()
{
	return m_pFileHandle;
}
