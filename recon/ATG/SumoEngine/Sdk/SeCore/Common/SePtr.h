#pragma once
// The engine's reference-counting smart pointer for scene-graph nodes: 8 bytes, the pointer and a word nothing uses.
// Construction and assignment count the new node up and release the old one (SeNodeBase.inl); releasing the last
// reference destroys the node.
// Guessed: the interface beyond construction, assignment, destruction and access.
#include "SePtrBase.h"
#include "SeAudio_Wwise/Common/SeGameResult.h"
#include "SlRender/Common/SlInterlocked.h"

class SeNodeBase;

// where SeNodeBase::m_refCount is: after the vtable pointer and five words (SeNodeBase.h checks it)
const size_t kSeNodeRefCountOffset = sizeof(void*) + 5 * sizeof(int);

template <class T>
class SePtr
{
public:
	SePtr() : m_pNode(0) {}
	SePtr(T* node) : m_pNode(node) { AddRef(); }
	SePtr(const SePtr& other) : m_pNode(other.m_pNode) { AddRef(); }
	// converting copy, e.g. SePtr<SeInstanceNode> from SePtr<a derived node class>
	template <class U>
	SePtr(const SePtr<U>& other) : m_pNode(static_cast<T*>(other.Get())) { AddRef(); }
	~SePtr()
	{
		if (m_pNode != 0)
		{
			Base()->Release();
		}
	}

	// the new node gets a reference first, then the old one is released (SeNodeBase.inl).
	SePtr& operator=(T* node);
	// likewise: as operator=(T*), the other pointer's node
	SePtr& operator=(const SePtr& other);

	// the reference dropped through SePtrBase::Release (what the destructor does)
	void Release() { Base()->Release(); }

	// the word cleared without a release: for a word that holds something else for a while (a
	// graph node's parent holds the parent's name until it is found)
	void Forget() { m_pNode = 0; }
	// the node word itself, for code that releases it in place (SeNodeRelease::Release)
	T*& Node() { return m_pNode; }

	T* operator->() const { return m_pNode; }
	T* Get() const { return m_pNode; }
	operator T* () const { return m_pNode; }

private:
	SePtrBase* Base() { return reinterpret_cast<SePtrBase*>(this); }
	void AddRef()
	{
		if (m_pNode != 0)
		{
			InterlockedIncrement(reinterpret_cast<long volatile*>(reinterpret_cast<char*>(m_pNode) + kSeNodeRefCountOffset));
		}
	}

	T* m_pNode;
	// never written by any constructor or assignment.
	char m_reserved[4];
};

template <class T>
SePtr<T>& SePtr<T>::operator=(T* node)
{
	T* const old = m_pNode;
	if (old != node)
	{
		m_pNode = node;
		AddRef();
		if (old != 0)
		{
			reinterpret_cast<SeNodeBase*>(old)->Release();
		}
	}
	return *this;
}

template <class T>
SePtr<T>& SePtr<T>::operator=(const SePtr& other)
{
	T* const node = other.m_pNode;
	T* const old = m_pNode;
	if (old != node)
	{
		m_pNode = node;
		AddRef();
		if (old != 0)
		{
			reinterpret_cast<SeNodeBase*>(old)->Release();
		}
	}
	return *this;
}
