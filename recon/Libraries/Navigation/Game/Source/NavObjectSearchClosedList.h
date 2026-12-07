#pragma once

class NavObjectSearchNode;
class NavObjectSearchSlice;

class NavObjectSearchClosedList
{
public:
    NavObjectSearchClosedList() : m_pHead(0) {}
    void Add(NavObjectSearchNode*);
    NavObjectSearchNode *Find(NavObjectSearchSlice*, NavObjectSearchNode::NavChoice) const;
    void RemoveNoDelete(NavObjectSearchNode*);

    NavObjectSearchNode * m_pHead; // +0x0
};
