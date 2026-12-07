class CObjectEntry;

// An object's place in the scene manager's active list (CObjectEntry::m_activeNode).
class ActiveListNode
{
public:
	// the list's links
	struct ActiveListHook
	{
		static CObjectEntry::ActiveListNode*& GetNext(CObjectEntry::ActiveListNode* node) { return node->m_pNext; }
		static CObjectEntry::ActiveListNode*& GetPrevious(CObjectEntry::ActiveListNode* node) { return node->m_pPrevious; }
	};

	CObjectEntry* m_pObject;                  // +0x0
	CObjectEntry::ActiveListNode* m_pNext;     // +0x4
	CObjectEntry::ActiveListNode* m_pPrevious; // +0x8
};
