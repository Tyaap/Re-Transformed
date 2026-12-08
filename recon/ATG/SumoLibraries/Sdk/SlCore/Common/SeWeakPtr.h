#pragma once
// A pointer slot that does not count references, 8 bytes like an SePtr: assigning stores only a different pointer.
// Guessed: the name, the second word's type and the interface beyond construction, assignment and access.
template <class T>
class SeWeakPtr
{
public:
	SeWeakPtr() : m_pObject(0) {}

	SeWeakPtr& operator=(T* object)
	{
		if (m_pObject != object)
		{
			m_pObject = object;
		}
		return *this;
	}

	// from another slot: the same compare-first store of the pointer alone, never a two-word copy.
	SeWeakPtr& operator=(const SeWeakPtr& other)
	{
		if (m_pObject != other.m_pObject)
		{
			m_pObject = other.m_pObject;
		}
		return *this;
	}

	T* Get() const { return m_pObject; }
	T* operator->() const { return m_pObject; }
	operator T* () const { return m_pObject; }

private:
	T* m_pObject;
	// zeroed by its constructor, otherwise untouched (guessed type)
	struct Reserved
	{
		Reserved() : m_value(0) {}
		unsigned int m_value;
	};
	Reserved m_reserved;
};
