#pragma once

class NavAStarNode
{
public:
    float m_totalCost; // +0x0
    float m_costSoFar; // +0x4
    float m_estimate; // +0x8
    unsigned int m_navNode; // +0xC
    unsigned int m_prev; // +0x10
    unsigned int m_next; // +0x14
    unsigned int m_parent; // +0x18
};
