#pragma once
// Hand-written. The engine's reference-counting smart pointer for scene-graph nodes.
// Known from the PC binary:
// - an SePtr<T> is 8 bytes: the pointer and a second dword nothing writes (SeMessageBase's constructor nulls its SePtrs
// but not their second words); a by-value SePtr argument takes 8 bytes of stack (SeWindowNode::SetCamera takes one,
// WeaponEffect_IceCannon::ChangeParent two, and callers take 8 bytes and store only the pointer);
// - assigning is inline: if the pointer changes it stores it, increments the new node's count with InterlockedIncrement
// and releases the old node (SeNodeBase.inl); the out-of-line copy is where it is not inlined; assigning 0 is in line at
// 117 sites (the slot nulled before the release);
// - constructing from a node or another SePtr is inline: store the pointer, then InterlockedIncrement the count when it is
// not null (e.g. SeGraphNode::GetFirstChild);
// - copy-assigning from another SePtr likewise (out of line; in line in ShieldParams' implicit operator=);
// - destroying decrements the count, destroys the node when it reaches zero, and nulls the pointer;
// - passed and returned by value as an object (a function returning one takes a hidden pointer).
// The release body is declared as SePtrBase::Release in the generated headers (a descriptive name; the class name
// SePtrBase is invented to hold it).
// Guessed: everything about the template's interface beyond construction, assignment, destruction and access, which is
// all the reconstructed code needs.
// Included at the end of src/Types.h, after the forward declarations.
#include "SeCore/Common/SePtrBase.h"
// The node callbacks OnGameStart / OnGameStop (of every node class) return this through a hidden pointer;
// it rides along here so that every generated header sees it.
#include "SeAudio_Wwise/Common/SeGameResult.h"
#include "SlRender/Common/SlInterlocked.h"

class SeNodeBase;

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

	// defined after the class (not inline-marked): out of line where not inlined; the new node gets a
	// reference first, then the old one is released (SeNodeBase.inl). Assigning 0 inlines almost everywhere.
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
			InterlockedIncrement(reinterpret_cast<long volatile*>(reinterpret_cast<char*>(m_pNode) + 0x18));
		}
	}

	T* m_pNode;
	// never written by any constructor or assignment; a char array: a function with an address-taken SePtr local is a
	// stack-checked one (a plain word here regressed 24 functions).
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
