#pragma once
// A counted reference to a scene library object (SlSceneTask and its kin: the scene camera, the task lists, the render
// tasks). The last reference destroys the object and frees its memory with the scene library's free hook.
// Guessed: the name and the interface.
#include "SlRender/Common/SlInterlocked.h"
#include "SlSceneRtti.h"
#include "SlSceneAllocator.h"

template <class T>
class SlSceneRef
{
public:
	SlSceneRef() : m_pObject(0) {}
	explicit SlSceneRef(T* object) : m_pObject(object) { if (m_pObject != 0) AddRef(m_pObject); }
	SlSceneRef(const SlSceneRef& other) : m_pObject(other.m_pObject) { if (m_pObject != 0) AddRef(m_pObject); }
	// converting copy, e.g. a scene manager task reference from a derived task's
	template <class U>
	SlSceneRef(const SlSceneRef<U>& other) : m_pObject(other.Get()) { if (m_pObject != 0) AddRef(m_pObject); }
	~SlSceneRef()
	{
		if (m_pObject != 0)
		{
			Release(m_pObject);
		}
	}

	inline SlSceneRef& operator=(const SlSceneRef& other)
	{
		// the old object is released last, as SePtr does: this reference (a water window's, WaterSceneTaskWindow) or the
		// other can be inside it. The original released it first and then wrote to the freed memory.
		if (this != &other)
		{
			T* const old = m_pObject;
			m_pObject = other.m_pObject;
			if (m_pObject != 0)
			{
				AddRef(m_pObject);
			}
			if (old != 0)
			{
				Release(old);
			}
		}
		return *this;
	}

	// takes over a reference the caller already holds (no AddRef), then releases the old object
	void Attach(T* object)
	{
		T* const old = m_pObject;
		m_pObject = object;
		if (old != 0)
		{
			Release(old);
		}
	}

	// an empty temporary assigned, as SlResPtr::Reset
	void Reset()
	{
		SlSceneRef empty;
		*this = empty;
	}

	T* Get() const { return m_pObject; }
	// no object referenced (an inline bool test: the caller keeps the flag rather than the pointer)
	bool IsNull() const { return m_pObject == 0; }
	T* operator->() const { return m_pObject; }
	// compared by object
	bool operator==(const SlSceneRef& other) const { return m_pObject == other.m_pObject; }
	bool operator!=(const SlSceneRef& other) const { return m_pObject != other.m_pObject; }

	// no null test here, as in Release: callers pass a pointer they know is set
	static void AddRef(T* object)
	{
		SlSceneRtti* const counted = object;
		InterlockedIncrement(&counted->m_refCount);
	}

	// no null test here: the reference's own members test before calling it, and callers that
	// hand it a pointer they know is set (a task's entity) call it straight
	static void Release(T* object)
	{
		SlSceneRtti* const counted = object;
		if (InterlockedDecrement(&counted->m_refCount) == 0)
		{
			counted->OnRefCount0();
			counted->~SlSceneRtti();
			g_SlSceneAllocator.m_pFree(counted);
		}
	}

private:
	T* m_pObject;
};
