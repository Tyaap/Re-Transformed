// missed or left unnamed around it (sub_004E0000).
// An A* search over a navigable graph (INavigable: nodes, their connections, the cost of taking
// one and an estimate of the cost between two nodes). The search nodes live in one pool, indexed;
// the open list keeps them in total-cost order and the closed list holds the explored ones, both
// linked through the nodes' indices. The path found is the graph's nodes from the start to the
// goal; none when the goal cannot be reached.
// GetCostDefault is the cost callback the arena modes hand GeneratePath: the cost of taking a
// node's connection, from the node it was reached from (the fifth argument is unused).
#include "Libraries/Navigation/Game/Source/NavAStar.h"
#include "Libraries/Navigation/Game/Source/NavPath.h"

#include "NavAStarNode.h"
#include "SeCore/Common/Se_TDataArray.h"

Se_TDataArray<NavAStarNode> AStar::t_nodePool;                           // 0x00BC1CF8
NavAStarLinkedList AStar::t_Open(AStar::t_nodePool);                        // 0x00BC1D18
NavAStarLinkedList AStar::t_Closed(AStar::t_nodePool);                      // 0x00BC1D20
INavigable* AStar::t_pCurrNavObj;                                            // 0x00E9A358

namespace
{
	const unsigned int kNone = 0xFFFFFFFF;
}

// The node at the head of the list, the head being the next node.
inline void NavAStarLinkedList::AddHead(unsigned int index)
{
	NavAStarNode& node = (*m_pPool)[index];
	node.m_next = m_head;
	node.m_prev = kNone;
	if (m_head != kNone)
	{
		(*m_pPool)[m_head].m_prev = index;
	}
	m_head = index;
}

// The head of the list, taken out.
inline unsigned int NavAStarLinkedList::Pop()
{
	const unsigned int head = m_head;
	m_head = (*m_pPool)[head].m_next;
	if (m_head != kNone)
	{
		(*m_pPool)[m_head].m_prev = kNone;
	}
	return head;
}

// The list's node for a node of the graph, if any.
inline unsigned int NavAStarLinkedList::Contains(unsigned int navNode) const
{
	for (unsigned int index = m_head; index != kNone; index = (*m_pPool)[index].m_next)
	{
		if ((*m_pPool)[index].m_navNode == navNode)
		{
			return index;
		}
	}
	return kNone;
}

inline void NavAStarLinkedList::EmptyList()
{
	m_head = kNone;
}

// A new search node for a node of the graph, reached from the search node `parent` (none for the
// start); its index in the pool.
unsigned int AStar::GetNodeFromPool(unsigned int navNode, unsigned int parent)
{
	NavAStarNode node;
	node.m_totalCost = 0.0f;
	node.m_costSoFar = 0.0f;
	node.m_estimate = 0.0f;
	node.m_navNode = navNode;
	node.m_prev = kNone;
	node.m_next = kNone;
	node.m_parent = parent;
	return t_nodePool.Add(node);
}

// The connections of the search node `current` (except back to the node it came from): each
// reached more cheaply than before is (re)opened, costed so far and estimated to the goal. The
// node is then closed.
void AStar::ExploreConnections(unsigned int current, int goal, unsigned int user, CostFn cost)
{
	unsigned int previous = kNone;
	if (t_nodePool[current].m_parent != kNone)
	{
		previous = t_nodePool[t_nodePool[current].m_parent].m_navNode;
	}
	const unsigned int connections = t_pCurrNavObj->GetNumConnections(t_nodePool[current].m_navNode);
	for (unsigned int connection = 0; connection < connections; ++connection)
	{
		const NavAStarNode& node = t_nodePool[current];
		const unsigned int next = t_pCurrNavObj->GetConnection(node.m_navNode, connection);
		if (next == kNone || next == previous)
		{
			continue;
		}
		const float costSoFar = node.m_costSoFar + cost(*t_pCurrNavObj, node.m_navNode, connection, previous, user);
		unsigned int index = t_Open.Contains(next);
		if (index != kNone)
		{
			if (!(t_nodePool[index].m_costSoFar >= costSoFar))
			{
				continue;
			}
			t_Open.Remove(index);
		}
		else
		{
			index = t_Closed.Contains(next);
			if (index != kNone)
			{
				if (!(t_nodePool[index].m_costSoFar >= costSoFar))
				{
					continue;
				}
				t_Closed.Remove(index);
			}
		}
		const float estimate = t_pCurrNavObj->EstimateCost(next, goal);
		const unsigned int added = GetNodeFromPool(next, current);
		t_nodePool[added].m_costSoFar = costSoFar;
		t_nodePool[added].m_estimate = estimate;
		t_nodePool[added].m_totalCost = t_nodePool[added].m_estimate + t_nodePool[added].m_costSoFar;
		t_Open.Insert(added);
	}
	t_Closed.AddHead(current);
}

float AStar::GetCostDefault(const INavigable& navigable, unsigned int node, unsigned int connection, unsigned int previous, unsigned int)
{
	return navigable.GetCost(node, navigable.GetConnection(node, connection), previous);
}

// The cheapest path from the graph node `start` to `goal` into `path` (left as it was when the goal
// cannot be reached).
void AStar::GeneratePath(unsigned int start, unsigned int goal, INavigable& navigable, Se_TDataArray<unsigned int>& path,
	unsigned int user, CostFn cost)
{
	t_nodePool.m_growStep = 0x200;
	t_pCurrNavObj = &navigable;
	const unsigned int first = GetNodeFromPool(start, kNone);
	t_nodePool[first].m_costSoFar = 0.0f;
	t_nodePool[first].m_estimate = navigable.EstimateCost(start, goal);
	t_nodePool[first].m_totalCost = t_nodePool[first].m_estimate + t_nodePool[first].m_costSoFar;
	t_Open.Insert(first);
	while (t_Open.m_head != kNone)
	{
		const unsigned int current = t_Open.Pop();
		if (t_nodePool[current].m_navNode == goal)
		{
			unsigned int count = 0;
			for (unsigned int index = current; index != kNone; index = t_nodePool[index].m_parent)
			{
				++count;
			}
			if (count > path.m_count)
			{
				path.Reserve(count);
			}
			path.m_count = count;
			unsigned int slot = count;
			for (unsigned int index = current; index != kNone; index = t_nodePool[index].m_parent)
			{
				path[--slot] = t_nodePool[index].m_navNode;
			}
			break;
		}
		ExploreConnections(current, goal, user, cost);
	}
	t_Open.EmptyList();
	t_Closed.EmptyList();
	t_nodePool.DestroyAll();
	t_pCurrNavObj = 0;
}

// The node put in total-cost order: before the first node that costs more, else at the end.
void NavAStarLinkedList::Insert(unsigned int index)
{
	if (m_head == kNone)
	{
		m_head = index;
		return;
	}
	NavAStarNode* const nodes = m_pPool->m_pData;
	NavAStarNode& node = nodes[index];
	unsigned int other = m_head;
	unsigned int last;
	do
	{
		if (nodes[other].m_totalCost > node.m_totalCost)
		{
			node.m_prev = nodes[other].m_prev;
			nodes[other].m_prev = index;
			node.m_next = other;
			if (node.m_prev != kNone)
			{
				(*m_pPool)[node.m_prev].m_next = index;
			}
			else
			{
				m_head = index;
			}
			return;
		}
		last = other;
		other = nodes[other].m_next;
	} while (other != kNone);
	nodes[last].m_next = index;
	node.m_prev = last;
}

// The node taken out of the list (its own links left as they were).
void NavAStarLinkedList::Remove(unsigned int index)
{
	NavAStarNode* const nodes = m_pPool->m_pData;
	const NavAStarNode& node = nodes[index];
	if (node.m_prev != kNone)
	{
		nodes[node.m_prev].m_next = node.m_next;
	}
	else
	{
		m_head = node.m_next;
		if (m_head != kNone)
		{
			(*m_pPool)[m_head].m_prev = kNone;
		}
	}
	if (node.m_next != kNone)
	{
		(*m_pPool)[node.m_next].m_prev = node.m_prev;
	}
}
