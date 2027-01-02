#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "SiffKeyFrame.h"
#include "SiffTransform.h"
#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "PLAYBACKTYPE.h"
#include "OverrideType.h"
#include "CToolTreeNode.h"

class CSceneEntry;
class SmoToolRenderList;
class SmoVector2;

// base CToolTreeNode
class CObjectEntry : public CToolTreeNode
{
public:
	// An object's place in a render list layer (CObjectEntry::m_renderNode).
	class RenderListNode
	{
	public:
    	// the layer's links and order
    	struct RenderListHook
    	{
    		static CObjectEntry::RenderListNode*& GetNext(CObjectEntry::RenderListNode* node) { return node->m_pNext; }
static CObjectEntry::RenderListNode*& GetPrevious(CObjectEntry::RenderListNode* node)
{
	return node->m_pPrevious;
}
    		// true when first may stay in front of second: by layer, then z, then object id (name guessed)
    		static bool InOrder(const CObjectEntry::RenderListNode* first, const CObjectEntry::RenderListNode* second);
    	};

    	CObjectEntry* m_pObject; // +0x0
    	CObjectEntry::RenderListNode* m_pNext; // +0x4
    	CObjectEntry::RenderListNode* m_pPrevious; // +0x8
	};

	// An object's place in the scene manager's active list (CObjectEntry::m_activeNode).
	class ActiveListNode
	{
	public:
    	// the list's links
    	struct ActiveListHook
    	{
    		static CObjectEntry::ActiveListNode*& GetNext(CObjectEntry::ActiveListNode* node) { return node->m_pNext; }
static CObjectEntry::ActiveListNode*& GetPrevious(CObjectEntry::ActiveListNode* node)
{
	return node->m_pPrevious;
}
    	};

    	CObjectEntry* m_pObject; // +0x0
    	CObjectEntry::ActiveListNode* m_pNext; // +0x4
    	CObjectEntry::ActiveListNode* m_pPrevious; // +0x8
	};

	virtual ~CObjectEntry(); // 0x0049C710
	virtual void CreateObject(); // 0x00494BB0
	virtual void CreateObjectUnsorted(); // 0x00494C10
	virtual void KillObject(); // 0x00494C70
	virtual void PlayAnim(float start, float loopStart, float end, PLAYBACKTYPE type, int loops, bool); // 0x00494FD0
	virtual bool PlayAnimByHash(unsigned int start, unsigned int end, unsigned int loopStart, PLAYBACKTYPE type, int loops, bool reverse); // 0x00494C90
	virtual bool MoveToKeyFrame(unsigned int id, PLAYBACKTYPE type, bool reverse); // 0x00494E40
	virtual bool SetObjectKeyframeByHash(unsigned int from, unsigned int to, float t, bool reverse); // 0x00494EE0
	virtual void StopAnim(); // 0x00495080
	virtual void Update(float dt); // 0x00495090
	virtual bool Render() = 0;
	virtual void ActivateObject(); // 0x00495930
	virtual void DeactivateObject(); // 0x00495950
	virtual void AddToRenderQueue(bool); // 0x00495500
	virtual void AddToRenderQueueUnsorted(bool); // 0x00495560
	virtual void RemoveFromRenderQueue(bool); // 0x004955A0
	virtual void AddToActiveList(); // 0x00495440
	virtual void RemoveFromActiveList(); // 0x004954A0
	virtual void ShowObject(bool followParent); // 0x00495860
	virtual void ShowObject(); // 0x004958D0
	virtual void HideObject(bool); // 0x004958E0
	virtual void HideObject(); // 0x00495900
	virtual void GetObjectPosition(SmoVector2& position); // 0x00495970
	virtual bool GetKeyframeDataAtKeyframe(Siff::KeyFrame::KeyFrameData& data, unsigned int id); // 0x004955D0
	virtual bool GetNormalisedDeltaValuesFromPosition(float& dx, float& dy, unsigned int from, unsigned int to); // 0x00495670
	virtual bool GetKeyframeDataAtFrame(Siff::KeyFrame::KeyFrameData& data, unsigned int frame); // 0x00495780
	virtual bool SetPositionAtKeyframe(unsigned int keyFrameId, float x, float y); // 0x00495710
	virtual const void * GetData() const = 0;
	virtual int GetLayer() const = 0;
	virtual void SetLayer(int) = 0;
	virtual int GetObjectSize() = 0;
	virtual void ResetObject(bool visible); // 0x004953D0
	virtual void SetOverrideType(OverrideType type); // 0x00495830
	virtual unsigned int GetOverrideType(); // 0x00494950
	virtual float GetObjectWidth(); // 0x005937E0
	virtual float GetObjectHeight() { return 0.0f; } // 0x005937E0
	virtual void FixupPointers(); // 0x0075B850
	virtual bool GetCornerVerts(float*) const { return false; } // 0x00494960
	virtual bool IsPointInsideObject(float, float) const; // 0x00494970
	virtual void SetScene(const CSceneEntry* scene); // 0x00494980
	virtual float GetZPosition(); // 0x004959C0
	virtual void UpdateRenderProperties() {} // 0x0075B850
	virtual void SetPaused(bool paused); // 0x00494990
	virtual void UpdateAnimation(float dt); // 0x00495150
	virtual void GetKeyframeProperties(); // 0x004957E0

	static void operator delete(void* memory) { SumoToolGlobalFree(memory, 0); }

	CObjectEntry();  // 0x004949A0
	void BaseInit(const Siff::Object::TableEntry*);  // 0x00494A90
	bool IsAnimFinished() const;  // 0x00494BA0
	unsigned int GetObjectKeyFrameActualFrame(unsigned int keyFrameId);  // 0x00494DF0
	CurrentKeyFrameState* GetKeyFrameState();  // 0x00495910

	CObjectEntry::RenderListNode m_renderNode; // +0x18
	CObjectEntry::ActiveListNode m_activeNode; // +0x24
	CurrentKeyFrameState m_state; // +0x30
	unsigned int m_stopState[4]; // +0x58
	PLAYBACKTYPE m_playbackType; // +0x68
	float m_animStart; // +0x6C
	float m_animEnd; // +0x70
	float m_animLoopStart; // +0x74
	float m_animFrame; // +0x78
	unsigned int m_queuedStart[3]; // +0x7C
	unsigned int m_queuedLoopStart[3]; // +0x88
	unsigned int m_queuedEnd[3]; // +0x94
	PLAYBACKTYPE m_queuedPlayback[3]; // +0xA0
	unsigned int m_queuedObject[3]; // +0xAC
	int m_queuedLoops[3]; // +0xB8
	int m_queuedCount; // +0xC4
	unsigned int m_animTime; // +0xC8
	int m_animLoops; // +0xCC
	unsigned short m_layer; // +0xD0
	char m_playQueued; // +0xD2
	bool m_shown; // +0xD3
	char m_inRenderQueue; // +0xD4
	char m_inActiveList; // +0xD5
	char m_animating; // +0xD6
	char m_dirty; // +0xD7
	unsigned char m_onScreen; // +0xD8
	char m_deactivated; // +0xD9
	unsigned int m_overrideType; // +0xDC
	const Siff::Object::TableEntry* m_pTableEntry; // +0xE0
	CKeyFrameEntry* m_pKeyFrames; // +0xE4
	CObjectEntry* m_pParentObject; // +0xE8
	SiffLoadSet* m_pSceneData; // +0xEC
	CObjectEntry* m_pTarget; // +0xF0
	CObjectEntry* m_pLinkedParent; // +0xF4
	const CSceneEntry* m_pScene; // +0xF8
	SmoToolRenderList* m_pRenderEntry; // +0xFC
	unsigned int m_renderListId; // +0x100
	SiffTransform m_transform; // +0x104
	char m_locked; // +0x130
	bool m_paused; // +0x131
	bool m_besideArea; // +0x132 (padding in the original) shown beside the 16:9 area too (SiffScreenFit.h)
	unsigned char m_anchor; // +0x133 (padding in the original) SiffScreenFit::Anchor: its place in a view taller than the area
	CObjectEntry* m_pNextChild; // +0x134
};
