#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "NavPath.h"

class NavAStarLinkedList;
class NavAStarNode;

namespace AStar
{
	typedef float (*CostFn)(const INavigable&, unsigned int, unsigned int, unsigned int, unsigned int);
	unsigned int GetNodeFromPool(unsigned int, unsigned int);
	void ExploreConnections(unsigned int, int, unsigned int, CostFn);
	float GetCostDefault(const INavigable&, unsigned int, unsigned int, unsigned int, unsigned int);
	void GeneratePath(unsigned int, unsigned int, INavigable&, Se_TDataArray<unsigned int>&, unsigned int, CostFn);
	extern NavAStarLinkedList t_Closed;  // 0x00BC1D20
	extern NavAStarLinkedList t_Open;  // 0x00BC1D18
	extern INavigable* t_pCurrNavObj;  // 0x00E9A358
	extern Se_TDataArray<NavAStarNode> t_nodePool;  // 0x00BC1CF8
}

#include "NavAStarNode.h"

class NavAStarLinkedList
{
public:
	NavAStarLinkedList(Se_TDataArray<NavAStarNode>& pool) : m_pPool(&pool), m_head(0xFFFFFFFF) {}
	~NavAStarLinkedList() {}
	void AddHead(unsigned int index);
	void Insert(unsigned int index);  // 0x004EAA60
	void Remove(unsigned int index);  // 0x004EAB10
	unsigned int Pop();
	unsigned int Contains(unsigned int navNode) const;
	void EmptyList();

	Se_TDataArray<NavAStarNode>* m_pPool; // +0x0
	unsigned int m_head; // +0x4
};
