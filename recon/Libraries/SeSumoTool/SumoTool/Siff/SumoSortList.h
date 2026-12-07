#pragma once
// Hand-written (docs/Overrides.csv: hand). The SumoTool sorted list: an intrusive doubly linked list
// of nodes (head, tail, count), kept in the order its hook gives. The hook is a type with the
// node's links and the order: GetNext / GetPrevious and InOrder(first, second), true when first may
// stay in front of second.

template <class T, class Hook>
class SumoSortList
{
public:
	SumoSortList() : m_pHead(0), m_pTail(0), m_count(0) {}

	void InsertEnd(T* node);
	void InsertSorted(T* node);
	void Remove(T* node);
	void InsertionSort();

	T* m_pHead;
	T* m_pTail;
	unsigned int m_count;
};

template <class T, class Hook>
void SumoSortList<T, Hook>::InsertEnd(T* node)
{
	if (m_pTail == 0)
	{
		m_pHead = node;
		m_pTail = node;
		Hook::GetNext(node) = 0;
		Hook::GetPrevious(node) = 0;
		++m_count;
		return;
	}
	Hook::GetNext(node) = 0;
	Hook::GetPrevious(node) = m_pTail;
	Hook::GetNext(m_pTail) = node;
	++m_count;
	m_pTail = node;
}

template <class T, class Hook>
void SumoSortList<T, Hook>::InsertSorted(T* node)
{
	T* previous = 0;
	T* existing = m_pHead;
	while (existing != 0 && Hook::InOrder(existing, node))
	{
		previous = existing;
		existing = Hook::GetNext(existing);
	}
	if (previous != 0)
	{
		Hook::GetNext(previous) = node;
		Hook::GetPrevious(node) = previous;
	}
	else
	{
		Hook::GetPrevious(node) = 0;
		m_pHead = node;
	}
	if (existing != 0)
	{
		Hook::GetPrevious(existing) = node;
		Hook::GetNext(node) = existing;
		++m_count;
		return;
	}
	Hook::GetNext(node) = 0;
	++m_count;
	m_pTail = node;
}

template <class T, class Hook>
void SumoSortList<T, Hook>::Remove(T* node)
{
	if (Hook::GetPrevious(node) != 0)
	{
		Hook::GetNext(Hook::GetPrevious(node)) = Hook::GetNext(node);
	}
	else
	{
		m_pHead = Hook::GetNext(node);
	}
	if (Hook::GetNext(node) != 0)
	{
		Hook::GetPrevious(Hook::GetNext(node)) = Hook::GetPrevious(node);
	}
	else
	{
		m_pTail = Hook::GetPrevious(node);
	}
	Hook::GetNext(node) = 0;
	Hook::GetPrevious(node) = 0;
	--m_count;
}

// an insertion sort, keeping the order of equal nodes
template <class T, class Hook>
void SumoSortList<T, Hook>::InsertionSort()
{
	if (m_count <= 1)
	{
		return;
	}
	T* sorted = m_pHead;
	T* node = Hook::GetNext(sorted);
	while (node != 0)
	{
		T* const next = Hook::GetNext(node);
		if (Hook::InOrder(node, sorted))
		{
			Hook::GetNext(sorted) = Hook::GetNext(node);
			if (Hook::GetNext(node) != 0)
			{
				Hook::GetPrevious(Hook::GetNext(node)) = sorted;
			}
			else
			{
				m_pTail = sorted;
			}
			T* before = Hook::GetPrevious(sorted);
			while (before != 0 && Hook::InOrder(node, before))
			{
				sorted = before;
				before = Hook::GetPrevious(before);
			}
			Hook::GetPrevious(node) = Hook::GetPrevious(sorted);
			Hook::GetNext(node) = sorted;
			Hook::GetPrevious(sorted) = node;
			if (Hook::GetPrevious(node) != 0)
			{
				Hook::GetNext(Hook::GetPrevious(node)) = node;
			}
			else
			{
				m_pHead = node;
			}
			if (next != 0)
			{
				sorted = Hook::GetPrevious(next);
			}
		}
		else
		{
			sorted = node;
		}
		node = next;
	}
}
