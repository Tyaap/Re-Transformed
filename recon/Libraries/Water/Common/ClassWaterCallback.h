#pragma once
// ClassWaterCallback<T>: a water task that calls a member of an object.
// The water manager's tasks (WaterManager::AllocTask) hold an IWaterCallback: this one keeps the
// object and the member function and calls it with the task's data. There is one instance per class
// (WaterTrail, Water13Renderable).
#include "IWaterCallback.h"
#include "WaterManager.h"
#include <new>

template <class T>
class ClassWaterCallback : public IWaterCallback
{
public:
	typedef void (T::* Method)(void* task);

	ClassWaterCallback(T* object, Method method) : m_object(object), m_method(method)
	{
	}

	virtual void ExecuteTask(void* task)
	{
		(m_object->*m_method)(task);
	}

	T* m_object;
	Method m_method;
};

// a task's header (16 bytes): its data follows the callback
struct ClassWaterTaskHeader
{
	union
	{
		unsigned int m_dataOffset;
		void* m_pData;  // with kClassWaterTask_External in m_size: the callback gets this instead
	};
	unsigned int m_size;
	unsigned int m_reserved[sizeof(void*) == 8 ? 1 : 2];
};
static_assert(sizeof(ClassWaterTaskHeader) == 16, "a task's data is 16-byte aligned");

// the room a task keeps for its callback (the callback's data, when it has any, follows)
struct ClassWaterCallbackSlot
{
	void* m_words[4];
};

const unsigned int kClassWaterTask_External = 0x80000000;

// a task without data of its own: its header and its callback's slot
const unsigned int kClassWaterTask_Size = sizeof(ClassWaterTaskHeader) + sizeof(ClassWaterCallbackSlot);

// a task that calls `method` of `object` on the render thread with a pointer the main thread keeps
template <class T>
inline void QueueClassWaterObjectTask(WaterManager* manager, T* object, typename ClassWaterCallback<T>::Method method, void* data)
{
	const WaterTaskLock lock;
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(manager->AllocTask(kClassWaterTask_Size));
	new (header + 1) ClassWaterCallback<T>(object, method);
	header->m_size = kClassWaterTask_External | kClassWaterTask_Size;
	header->m_pData = data;
}

// a task with no data of its own that calls `method` of `object` on the render thread
template <class T>
inline void QueueClassWaterTask(WaterManager* manager, T* object, typename ClassWaterCallback<T>::Method method)
{
	const WaterTaskLock lock;
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(manager->AllocTask(kClassWaterTask_Size));
	new (header + 1) ClassWaterCallback<T>(object, method);
	header->m_dataOffset = sizeof(ClassWaterCallbackSlot);
	header->m_size = kClassWaterTask_Size;
}
