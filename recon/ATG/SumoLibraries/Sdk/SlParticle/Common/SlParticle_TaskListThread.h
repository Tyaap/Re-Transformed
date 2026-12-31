#pragma once
// A particle task thread and its task buffer: a ring of tasks guarded by a critical section, the reader sleeping on an
// event while it is empty.
// The thread runs tasks until told to stop; two slow semaphores (reached, released) with a busy
// flag make its sync point with the sync controller.
#include "SlCore/Common/SlEventSlow.h"
#include "SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlSemaphoreSlow.h"
#include "SlCore/PcDx9/SlThread_Platform.h"

// a task's function: run on a particle thread with the task's data (the result is not used)
typedef unsigned int (*SlParticleTaskFn)(void* data);

// a task: a function and its data
struct SlParticleTask
{
	SlParticleTaskFn m_function;
	void* m_data;

	SlParticleTask() : m_function(0), m_data(0) {}
};

class SlParticle_TaskBuffer
{
public:
	SlParticle_TaskBuffer()
		: m_read(0), m_write(0), m_readCount(0), m_writeCount(0), m_capacity(0), m_pTasks(0)
	{
	}

	~SlParticle_TaskBuffer()
	{
		Shutdown();
	}

	void Shutdown();  // 0x0061BD90
	void Init(unsigned int capacity);  // 0x00624260
	int Push(const void* taskIn);  // 0x00624300

	unsigned int m_read; // +0x00
	unsigned int m_write; // +0x04
	unsigned int m_readCount; // +0x08
	unsigned int m_writeCount; // +0x0C
	unsigned int m_waiting; // +0x10 the reader has slept
	SlMutex m_lock; // +0x14
	SlEventSlow m_event; // +0x30 the reader sleeps on it
	unsigned int m_capacity; // +0x38
	SlParticleTask* m_pTasks; // +0x3C
};

class SlParticle_TaskListThread
{
public:
	SlParticle_TaskListThread();  // 0x0061C5A0
	~SlParticle_TaskListThread();  // 0x0061C010
	void ReleaseSync();  // 0x0061BD00
	static unsigned int ThreadFunction_Task(void* data);  // 0x00624390
	static unsigned int ThreadTask_ShutdownThread(void* thread);  // 0x0061BD80
	int AddTask(SlParticleTaskFn function, void* data);  // 0x00624480
	void Init(const char* name, unsigned int capacity);  // 0x006244E0

	const char* m_pName; // +0x00
	SlThread_Platform m_thread; // +0x04
	SlParticle_TaskBuffer m_tasks; // +0x1C
	unsigned int m_running; // +0x5C
	unsigned int m_stop; // +0x60
	SlSemaphoreSlow m_reached; // +0x64
	SlSemaphoreSlow m_released; // +0x70
	unsigned int m_busy; // +0x7C
};
