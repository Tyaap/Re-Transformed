#pragma once
#include "SumoAVLTree.h"
#include "CToolTreeNode.h"
#include "OverrideType.h"

class CObjectEntry;
class CTextObject;
class CTextureObject;
class SiffLoadSet;

class ObjectManager
{
public:
	unsigned int GetObjectSize(unsigned int id, const SiffLoadSet* loadSet);  // 0x004975F0
	ObjectManager() {}
	~ObjectManager() {}
	CObjectEntry* GetSmObject(unsigned int id);  // 0x00497220
	CTextObject* GetTextObject(unsigned int id);  // 0x00497250
	CTextureObject* GetTextureObject(unsigned int id);  // 0x004972A0
	void CreateObject(unsigned int id, const SiffLoadSet* loadSet, bool sorted);  // 0x004972F0
	bool IsObjectAnimFinished(unsigned int id);  // 0x00497570
	bool IsObjectActive(unsigned int id);  // 0x004975B0
	bool SetObjectKeyframeByHash(unsigned int id, unsigned int first, unsigned int second, float position, bool update);  // 0x004976D0
	bool SetOverrideType(unsigned int id, OverrideType type);  // 0x00497730
	int GetOverrideType(unsigned int id);  // 0x00497780

	SumoAVLTree<unsigned int, CToolTreeNode, CToolTreeNode::ToolTreeTreeHook, false> m_tree; // +0x0
};

extern ObjectManager g_object_manager;  // 0x00EC1F2C
extern char* g_SumoToolObjectMemory;  // 0x00EC1F30
