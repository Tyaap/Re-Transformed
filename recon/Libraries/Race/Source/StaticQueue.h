#pragma once
// Hand-written. A fixed ring of N items: pushing to the tail, popping from the head (the popped
// slot takes the empty item). The original's symbols: StaticQueue<T, unsigned int N> with
// StaticQueue(const T &), Push(const T &) and Pop() returning unsigned int, and Clear().
// Instances: StaticQueue<GameState_ShowRewardEarned::stXPGrow, 32> (GameState_ShowRewardEarned_PlayerGrowXP.inl)
// and StaticQueue<Ticker::stTickerObject, 16> (Ticker::MessageManager).
//
// Known: the layout (items, capacity, empty item, count, head, tail) and Push/Pop/the constructor
// from both instances. The constructor and Clear memset the items with a word of the empty item
// that differs per instance (stXPGrow: its target, stTickerObject: its hash); the item's header
// supplies it as StaticQueueFill(const T &). Guessed: that mechanism. Not verified against the
// running game. The default argument builds the queues of an array member (ScoringMoveService).
#include <string.h>
template <class T, unsigned int N>
class StaticQueue
{
public:
	explicit StaticQueue(const T& empty = T(0))
		: m_uCapacity(N), m_tEmpty(empty)
	{
		memset(m_aItems, StaticQueueFill(m_tEmpty), sizeof(m_aItems));
		m_uCount = 0;
		m_uHead = 0;
		m_uTail = 0;
	}

	void Clear()
	{
		memset(m_aItems, StaticQueueFill(m_tEmpty), sizeof(m_aItems));
		m_uCount = 0;
		m_uHead = 0;
		m_uTail = 0;
	}

	// 1 when the item was queued, 0 when the queue is full
	unsigned int Push(const T& item)
	{
		if (m_uCount == m_uCapacity)
		{
			return 0;
		}
		if (m_uCount != 0)
		{
			++m_uTail;
			if (m_uTail == m_uCapacity)
			{
				m_uTail = 0;
			}
		}
		m_aItems[m_uTail] = item;
		++m_uCount;
		return 1;
	}

	// drops the head item: 1 when there was one
	unsigned int Pop()
	{
		if (m_uCount == 0)
		{
			return 0;
		}
		m_aItems[m_uHead] = m_tEmpty;
		--m_uCount;
		if (m_uCount == 0)
		{
			m_uTail = 0;
			m_uHead = 0;
		}
		else
		{
			++m_uHead;
			if (m_uHead == m_uCapacity)
			{
				m_uHead = 0;
			}
		}
		return 1;
	}

	T& Front() { return m_aItems[m_uHead]; }

	T m_aItems[N];
	unsigned int m_uCapacity;
	T m_tEmpty;
	unsigned int m_uCount;
	unsigned int m_uHead;
	unsigned int m_uTail;
};
