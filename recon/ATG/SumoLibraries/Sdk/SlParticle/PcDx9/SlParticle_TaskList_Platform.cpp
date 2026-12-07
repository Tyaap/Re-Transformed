// A particle task thread runs tasks (a function and its data) from its task buffer until told to
// stop (the classes are described in recon/ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticle_TaskListThread.h). The constructor,
// destructor, ReleaseSync and the buffer's Shutdown are SlParticle_Platform.cpp's (both builds).
#include "SlMemory/Common/SlMemory.h"
#include "SlParticle/Common/SlParticle_TaskListThread.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include <new>
#include "SlCore/Common/SlDebug.h"

// room for a number of tasks, all empty, and the reader's event
void SlParticle_TaskBuffer::Init(unsigned int capacity)
{
	m_capacity = capacity;
	m_pTasks = new SlParticleTask[capacity];
	m_read = 0;
	m_write = 0;
	m_readCount = 0;
	m_writeCount = 0;
	m_waiting = 0;
	m_event.Create();
}

// a task added once there is room (spinning on the lock), the reader woken if it sleeps
int SlParticle_TaskBuffer::Push(const void* taskIn)
{
	const SlParticleTask& task = *static_cast<const SlParticleTask*>(taskIn);
	m_lock.Lock();
	const unsigned int next = (m_write + 1) % m_capacity;
	while (next == m_read)
	{
		m_lock.Unlock();
		m_lock.Lock();
	}
	m_pTasks[m_write] = task;
	m_write = (m_write + 1) % m_capacity;
	++m_writeCount;
	if (m_waiting != 0)
	{
		m_event.Signal();
	}
	m_lock.Unlock();
	return 1;
}

// the thread: tasks run in order until stopped, sleeping while there are none
unsigned int SlParticle_TaskListThread::ThreadFunction_Task(void* data)
{
	SlParticle_TaskListThread& self = *static_cast<SlParticle_TaskListThread*>(data);
	SlParticle_TaskBuffer& buffer = self.m_tasks;
	self.m_running = 1;
	while (self.m_stop == 0)
	{
		buffer.m_lock.Lock();
		while (buffer.m_readCount == buffer.m_writeCount)
		{
			buffer.m_waiting = 1;
			buffer.m_lock.Unlock();
			buffer.m_event.Wait();
			buffer.m_lock.Lock();
		}
		const SlParticleTask task = buffer.m_pTasks[buffer.m_read];
		buffer.m_read = (buffer.m_read + 1) % buffer.m_capacity;
		++buffer.m_readCount;
		buffer.m_lock.Unlock();
		task.m_function(task.m_data);
	}
	self.m_running = 0;
	return 0;
}

int SlParticle_TaskListThread::AddTask(SlParticleTaskFn function, void* data)
{
	if (m_tasks.m_capacity <= m_tasks.m_writeCount - m_tasks.m_readCount)
	{
		SlDebugPrintfNoLevel("SlParticle_TaskListThread::AddTask() m_TaskBuffer Is Full. %s\n", m_pName);
		return 0;
	}
	SlParticleTask task;
	task.m_function = function;
	task.m_data = data;
	m_tasks.Push(&task);
	return 1;
}

// the name, a task buffer of the given size, the sync semaphores, and the thread started
void SlParticle_TaskListThread::Init(const char* name, unsigned int capacity)
{
	m_pName = name;
	m_stop = 0;
	m_running = 0;
	m_tasks.Init(capacity);
	m_reached.Create(1, 0);
	m_released.Create(1, 0);
	SlThreadCreationParams creation = { &SlParticle_TaskListThread::ThreadFunction_Task, this, 0, name, -99999, 0x80000000 };
	m_thread.Start(creation);
}
