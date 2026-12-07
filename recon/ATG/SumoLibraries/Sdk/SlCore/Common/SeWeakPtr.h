#pragma once
// Hand-written. A pointer slot that does not count references, 8 bytes like an SePtr.
// Known from the PC binary (SeDefinitionParticleStyleNode):
// - constructing it zeroes both words (the style node's constructor does the same for its slots);
// - assigning compares first and stores only a different pointer, with no reference counting, nulling included;
// - nothing reads the second word. It is an object of its own, zeroed by its own constructor; an owner's constructor that
// nulls the slot in its body re-reads the slot before the compare, which a second word zeroed by the slot's own
// constructor does not give.
// Guessed: the name (the engine's own name for it is unknown), the second word's type and the interface beyond
// construction, assignment and access.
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
