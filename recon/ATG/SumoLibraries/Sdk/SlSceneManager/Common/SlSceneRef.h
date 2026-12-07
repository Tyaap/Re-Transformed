#pragma once
// Hand-written. A counted reference to a scene library object (SlSceneTask and its kin: the scene camera, the task lists, the
// render tasks).
// Known from other reference-counted objects (e.g. SeWindowNode's DOF task functions):
// - the object keeps an interlocked count;
// - taking a reference is InterlockedIncrement on it;
// - dropping the last one calls the object's vtable functions (then its destructor, without deleting) and frees the memory with the scene library's free hook;
// - assigning one reference to another returns this.
// Guessed: the name and the interface, which is only what the reconstructed code needs.
#include "SlRender/Common/SlInterlocked.h"

#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"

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
		// the old object is released first.
		if (this != &other)
		{
			if (m_pObject != 0)
			{
				Release(m_pObject);
			}
			m_pObject = other.m_pObject;
			if (m_pObject != 0)
			{
				AddRef(m_pObject);
			}
		}
		return *this;
	}

	// releases the old object, then takes over a reference the caller already holds (no AddRef)
	void Attach(T* object)
	{
		if (m_pObject != 0)
		{
			Release(m_pObject);
		}
		m_pObject = object;
	}

	// an empty temporary assigned, as SlResPtr::Reset: the self test, the old object released, then the store
	void Reset()
	{
		SlSceneRef empty;
		*this = empty;
	}

	T* Get() const { return m_pObject; }
	// no object referenced (an inline bool test: the caller keeps the flag rather than the pointer)
	bool IsNull() const { return m_pObject == 0; }
	T* operator->() const { return m_pObject; }
	// compared by object (the original compares with a null reference it builds, `ref != SlSceneRef<T>()`)
	bool operator==(const SlSceneRef& other) const { return m_pObject == other.m_pObject; }
	bool operator!=(const SlSceneRef& other) const { return m_pObject != other.m_pObject; }

	// no null test here either (as Release): the queue functions and the scene manager's adds increment a
	// pointer they know is set straight (0x00460B20, 0x0062A450, 0x006682E0)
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
