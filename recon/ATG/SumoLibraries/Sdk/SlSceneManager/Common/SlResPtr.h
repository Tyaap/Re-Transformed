#pragma once
// Hand-written. The engine's counted resource pointer (the console build SlResPtr<T>):
// - the resource keeps an interlocked count, its m_refCount;
// - taking a reference is InterlockedIncrement on it;
// - dropping the last one hands the resource to SlResPtrFree<T>: by default its destructor runs
// and the memory goes back through the resource free hook; a resource freed
// another way specialises it (the skeleton: the animation library's hook, SlSkeleton.h);
// - assigning compares the two pointer slots first (assigning a pointer to itself does nothing).
// Guessed: the interface, which is only what the reconstructed code needs, and SlResPtrFree. T must
// be a complete type with an accessible destructor where Release is instantiated.
#include "SlRender/Common/SlInterlocked.h"

#include "SlRender/Common/SlRenderAllocator.h"

// what happens to a resource when its last reference goes
template <class T>
struct SlResPtrFree
{
	static void Free(T* resource)
	{
		resource->~T();
		g_SlRenderAllocator.Free(const_cast<void*>(static_cast<const void*>(resource)));
	}
};

template <class T>
class SlResPtr
{
public:
	SlResPtr() : m_pResource(0) {}
	explicit SlResPtr(T* resource) : m_pResource(resource) { AddRef(m_pResource); }
	SlResPtr(const SlResPtr& other) : m_pResource(other.m_pResource) { AddRef(m_pResource); }
	inline ~SlResPtr() { Release(m_pResource); }

	SlResPtr& operator=(const SlResPtr& other)
	{
		if (this != &other)
		{
			Release(m_pResource);
			m_pResource = other.m_pResource;
			AddRef(m_pResource);
		}
		return *this;
	}

	// takes a reference to another resource (nothing happens for the one held)
	SlResPtr& operator=(T* resource)
	{
		if (m_pResource != resource)
		{
			Release(m_pResource);
			m_pResource = resource;
			AddRef(m_pResource);
		}
		return *this;
	}

	// drops the reference (the "= 0" of the original)
	void Reset()
	{
		SlResPtr empty;
		*this = empty;
	}

	// starts the slot empty in memory no constructor ran on (an array constructor building its
	// elements in place); nothing is released
	void InitEmpty() { m_pResource = 0; }

	T* Get() const { return m_pResource; }
	bool operator==(const SlResPtr& other) const { return m_pResource == other.m_pResource; }
	bool operator!=(const SlResPtr& other) const { return m_pResource != other.m_pResource; }
	bool IsValid() const { return m_pResource != 0; }
	T* operator->() const { return m_pResource; }

	static void AddRef(T* resource)
	{
		if (resource != 0)
		{
			InterlockedIncrement(const_cast<long volatile*>(&resource->m_refCount));
		}
	}

	// drops one reference of a resource that is not null; true when it was the last one
	static bool DropRef(T* resource)
	{
		return InterlockedDecrement(const_cast<long volatile*>(&resource->m_refCount)) == 0;
	}

	static void Release(T* resource)
	{
		if (resource != 0 && InterlockedDecrement(const_cast<long volatile*>(&resource->m_refCount)) == 0 && resource != 0)
		{
			SlResPtrFree<T>::Free(resource);
		}
	}

private:
	T* m_pResource;
};
