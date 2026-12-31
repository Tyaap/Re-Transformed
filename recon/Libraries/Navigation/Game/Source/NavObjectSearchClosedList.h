#pragma once

class NavObjectSearchNode;
class NavObjectSearchSlice;

class NavObjectSearchClosedList
{
public:
	NavObjectSearchClosedList() : m_pHead(0) {}
	void Add(NavObjectSearchNode* node);
	NavObjectSearchNode* Find(NavObjectSearchSlice* slice, NavObjectSearchNode::NavChoice choice) const;
	void RemoveNoDelete(NavObjectSearchNode* node);

	NavObjectSearchNode* m_pHead; // +0x0
};
