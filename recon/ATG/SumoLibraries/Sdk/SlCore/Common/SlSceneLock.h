#pragma once
#include "SlMutex.h"
#include <new>

// Not in the original: one lock for all that makes up the scene (the managers' node lists, the graph, the nodes still
// to resolve, the limbo). The original had a lock for each, and the threads took them in different orders: the main
// thread a manager's, then the resource database's or the graph's; the render thread, a package's nodes made in a
// resource handler, the resource database's, then the graph's, then a manager's. Each could wait for the other for
// ever.
//
// The order: this lock, then the physics manager's or the resource database's, then the rest. Code that takes one of
// those and may reach the scene with it held (a physics step, a resource handler) takes this one first. The file, water,
// particle and animation threads may be waited for with it held: of those only the file thread takes it, in a loaded
// file's event, so no wait for a file's jobs with it held.

// (never destroyed: the managers' last nodes go as the program ends)
inline const SlMutex& SlSceneLock_Get()
{
	static void* memory[(sizeof(SlMutex) + sizeof(void*) - 1) / sizeof(void*)];
	static const SlMutex* const lock = new (memory) SlMutex;
	return *lock;
}

// in the place of the lock each of them had (its size too, for the offsets noted in the classes that hold one)
class SlSceneLock
{
public:
	void Lock() const
	{
		SlSceneLock_Get().Lock();
	}

	void Unlock() const
	{
		SlSceneLock_Get().Unlock();
	}

	operator const SlMutex&() const
	{
		return SlSceneLock_Get();
	}

private:
	void* m_unused[sizeof(SlMutex) / sizeof(void*)];
};
