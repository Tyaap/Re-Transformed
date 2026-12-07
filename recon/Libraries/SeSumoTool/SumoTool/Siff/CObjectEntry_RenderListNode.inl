class CObjectEntry;

// An object's place in a render list layer (CObjectEntry::m_renderNode).
class RenderListNode
{
public:
	// the layer's links and order
	struct RenderListHook
	{
		static CObjectEntry::RenderListNode*& GetNext(CObjectEntry::RenderListNode* node) { return node->m_pNext; }
		static CObjectEntry::RenderListNode*& GetPrevious(CObjectEntry::RenderListNode* node) { return node->m_pPrevious; }
		// true when first may stay in front of second: by layer, then z, then object id (name guessed)
		static bool InOrder(const CObjectEntry::RenderListNode* first, const CObjectEntry::RenderListNode* second);
	};

	CObjectEntry* m_pObject;                  // +0x0
	CObjectEntry::RenderListNode* m_pNext;     // +0x4
	CObjectEntry::RenderListNode* m_pPrevious; // +0x8
};
