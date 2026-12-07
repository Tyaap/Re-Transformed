#pragma once

// No vtable of its own (abstract); its virtual function count is unknown.
class CToolTreeNode
{
public:
    struct ToolTreeTreeHook { static unsigned int& GetKey(CToolTreeNode* node) { return node->m_key; } static int& GetDepth(CToolTreeNode* node) { return node->m_height; } static CToolTreeNode*& GetLeft(CToolTreeNode* node) { return node->m_pSmaller; } static CToolTreeNode*& GetRight(CToolTreeNode* node) { return node->m_pBigger; } static CToolTreeNode*& GetParent(CToolTreeNode* node) { return node->m_pParent; } };  // the tree links

    int m_height; // +0x0
    CToolTreeNode * m_pSmaller; // +0x4
    CToolTreeNode * m_pBigger; // +0x8
    CToolTreeNode * m_pParent; // +0xC
    unsigned int m_key; // +0x10
};
