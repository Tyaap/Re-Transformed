#pragma once
// Hand-written (docs/Overrides.csv: hand). The SumoTool render lists: a tree of lists by id (plus
// a default one in the scene manager), each with two layers (queues) of objects kept in order. An
// object is in queue 1 when its GetLayer() is over 200. Not verified against the running game.
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "SumoSortList.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/QUEUE_ID.h"

class SceneManager;

// a render list: a node of the scene manager's AVL tree of lists by id (SceneManager::AddRenderList
// 0x004940A0 allocates them) with its two queues. The values AddRenderList is given (+0x30 /
// +0x34, copied to +0x38 / +0x3C, +0x40 0) are not read anywhere known.
class SmoToolRenderList
{
public:
	SmoToolRenderList() : m_height(0), m_pSmaller(0), m_pBigger(0), m_pParent(0)
	{
		m_dirtyBoth = 0;
		m_onTop = 0;
	}

	// the tree links
	struct SmoToolRenderListHook
	{
		static unsigned int& GetKey(SmoToolRenderList* node) { return node->m_id; }
		static int& GetDepth(SmoToolRenderList* node) { return node->m_height; }
		static SmoToolRenderList*& GetLeft(SmoToolRenderList* node) { return node->m_pSmaller; }
		static SmoToolRenderList*& GetRight(SmoToolRenderList* node) { return node->m_pBigger; }
		static SmoToolRenderList*& GetParent(SmoToolRenderList* node) { return node->m_pParent; }
	};

	static void SetSortFlag(unsigned int id);
	void AddObject(CObjectEntry* object);
	void AddObjectUnsorted(CObjectEntry* object);
	void RemoveObject(CObjectEntry* object);
	void Render(QUEUE_ID queue);
	void Sort(QUEUE_ID queue);
	void SortAll();

	int m_height;                           // +0x00 in the tree
	SmoToolRenderList* m_pSmaller;        // +0x04
	SmoToolRenderList* m_pBigger;         // +0x08
	SmoToolRenderList* m_pParent;         // +0x0C
	unsigned int m_id;                      // +0x10 the key
	union
	{
		unsigned char m_dirty[2];           // +0x14 a queue to sort (by queue)
		unsigned short m_dirtyBoth;
	};
	char m_pad16[0x2];
	SumoSortList<CObjectEntry::RenderListNode, CObjectEntry::RenderListNode::RenderListHook> m_layers[2]; // +0x18
	float m_viewWidth;                      // +0x30 AddRenderList's first value
	float m_viewHeight;                      // +0x34 its second
	float m_designWidth;                      // +0x38 the first again
	float m_designHeight;                      // +0x3C the second again
	float m_border;                      // +0x40 (0)
	bool m_isOverlay;                       // +0x44 AddRenderList's first flag
	bool m_onTop;                           // +0x45 (callers pass whether it draws on top)
	char m_pad46[0x2];
};

// the one scene manager, which owns the default list and the tree of the others
extern SceneManager g_SceneManager;
