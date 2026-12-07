#pragma once
// Hand-written (docs/Overrides.csv: hand). The SumoTool list: an intrusive doubly linked list of
// nodes (head, tail). The hook is a type with the node's links: GetNext / GetPrevious.

template <class T, class Hook>
class SumoList
{
public:
	SumoList() : m_pHead(0), m_pTail(0) {}

	void InsertStart(T* node);
	void InsertEnd(T* node);
	void Remove(T* node);

	T* m_pHead;
	T* m_pTail;
};

template <class T, class Hook>
void SumoList<T, Hook>::InsertStart(T* node)
{
	if (m_pHead == 0)
	{
		m_pHead = node;
		m_pTail = node;
		Hook::GetNext(node) = 0;
		Hook::GetPrevious(node) = 0;
		return;
	}
	Hook::GetNext(node) = m_pHead;
	Hook::GetPrevious(node) = 0;
	Hook::GetPrevious(m_pHead) = node;
	m_pHead = node;
}

template <class T, class Hook>
void SumoList<T, Hook>::InsertEnd(T* node)
{
	if (m_pTail == 0)
	{
		m_pHead = node;
		m_pTail = node;
		Hook::GetNext(node) = 0;
		Hook::GetPrevious(node) = 0;
		return;
	}
	Hook::GetNext(node) = 0;
	Hook::GetPrevious(node) = m_pTail;
	Hook::GetNext(m_pTail) = node;
	m_pTail = node;
}

template <class T, class Hook>
void SumoList<T, Hook>::Remove(T* node)
{
	T* const next = Hook::GetNext(node);
	T* const previous = Hook::GetPrevious(node);
	if (previous == 0)
	{
		m_pHead = next;
	}
	else
	{
		Hook::GetNext(previous) = next;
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
}
