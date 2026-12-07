#pragma once
// ClassWaterCallback<T>: a water task that calls a member of an object (hand-written).
// The water manager's tasks (WaterManager::AllocTask) hold an IWaterCallback: this one keeps the
// object and the member function and calls it with the task's data. There is one instance per class
// (WaterTrail, Water13Renderable).
// Not verified against the running game.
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

// a task's header: its data follows the callback (+0x10) and the whole task is 0x20 bytes
struct ClassWaterTaskHeader
{
	union
	{
		unsigned int m_dataOffset;
		void* m_pData;  // with kClassWaterTask_External in m_size: the callback gets this instead
	};
	unsigned int m_size;
	unsigned int m_reserved[2];
};

// the 0x10 bytes a task keeps for its callback (the callback's data, when it has any, follows)
struct ClassWaterCallbackSlot
{
	unsigned int m_words[4];
};

const unsigned int kClassWaterTask_External = 0x80000000;

// a task that calls `method` of `object` on the render thread with a pointer the main thread keeps
template <class T>
inline void QueueClassWaterObjectTask(WaterManager* manager, T* object, typename ClassWaterCallback<T>::Method method, void* data)
{
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(manager->AllocTask(0x20));
	new (header + 1) ClassWaterCallback<T>(object, method);
	header->m_size = kClassWaterTask_External | 0x20;
	header->m_pData = data;
}

// a task with no data of its own that calls `method` of `object` on the render thread
template <class T>
inline void QueueClassWaterTask(WaterManager* manager, T* object, typename ClassWaterCallback<T>::Method method)
{
	ClassWaterTaskHeader* const header = static_cast<ClassWaterTaskHeader*>(manager->AllocTask(0x20));
	new (header + 1) ClassWaterCallback<T>(object, method);
	header->m_dataOffset = 0x10;
	header->m_size = 0x20;
}
