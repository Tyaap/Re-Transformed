#pragma once
#include "SiffRenderList.h"
#include "SumoList.h"
#include "SumoAVLTree.h"
#include "SceneEntry.h"
#include "CallbackObject.h"
#include "PLAYBACKTYPE.h"
#include "OverrideType.h"
#include "SlCore/Common/SlMutex.h"

class CStringGenerator;

// held to search or change the registered scenes, font packs and quick lookup libraries (not in the original)
extern SlMutex g_SiffRegistryLock;

class SceneManager
{
public:
	SceneManager();  // 0x00493570
	~SceneManager() {}
	CSumoToolCallbackClass* AddToolCallback(CSumoToolCallbackClass*);  // 0x006A59E0
	void RemoveToolCallback(CSumoToolCallbackClass* callback)  // 0x006A5A40
	{
		CSumoToolCallbackClass* const existing = m_callbacks.Find(callback->m_key);
		if (existing != 0)
		{
			m_callbacks.Remove(existing);
		}
	}
	CurrentKeyFrameState* GetObjectState(unsigned int);  // 0x00493C40
	void RegisterSceneLibrary(const char*, SiffLoadSet*);  // 0x004935E0
	void UnregisterSceneLibrary(const char*);  // 0x004936B0
	CSceneEntry* FindScene(unsigned int hash) const;  // the scene, found under the lock
	bool CreateScene(unsigned int, bool, unsigned int);  // 0x00493780
	void KillScene(unsigned int);  // 0x004937F0
	void SetSceneActive(unsigned int, bool);  // 0x00493830
	bool MoveObjectToKeyFrame(unsigned int, unsigned int, PLAYBACKTYPE, bool);  // 0x00493870
	void SetToKeyframe(unsigned int, unsigned int, bool);  // 0x004938D0
	bool PlayObjectAnimByHash(unsigned int, unsigned int, unsigned int, PLAYBACKTYPE, bool);  // 0x004938F0
	bool PlayObjectAnimByHash(unsigned int, unsigned int, unsigned int, unsigned int, PLAYBACKTYPE, int, bool);  // 0x00493920
	bool SetObjectKeyframeByHash(unsigned int, unsigned int, unsigned int, float, bool);  // 0x00493990
	void StopObjectAnim(unsigned int);  // 0x004939C0
	bool IsObjectAnimFinished(unsigned int);  // 0x00493A10
	bool IsObjectActive(unsigned int);  // 0x00493A20
	void RenderList(unsigned int, bool, bool);  // 0x00493A30
	void RenderScenes();  // 0x00493A90
	void RenderBGScenes();  // 0x00493AD0
	bool ShowObject(unsigned int, bool);  // 0x00493B10
	bool HideObject(unsigned int, bool);  // 0x00493B60
	bool SetObjectLockState(unsigned int, bool);  // 0x00493BB0
	bool IsObjectVisible(unsigned int);  // 0x00493C00
	CObjectEntry* GetSumoObject(unsigned int);  // 0x00493CA0
	bool GetNormalisedDeltaValuesFromPosition(float&, float&, unsigned int, unsigned int, unsigned int);  // 0x00493CE0
	bool ChangeTextObjectString(unsigned int, CStringGenerator*);  // 0x00493D40
	bool ChangeTextObjectString(unsigned int, unsigned int);  // 0x00493DB0
	bool ChangeTextObjectString(unsigned int, unsigned int, unsigned int);  // 0x00493DE0
	bool SetNewTexture(unsigned int, unsigned int);  // 0x00493E40
	bool SetNewTexture(unsigned int, unsigned int, unsigned int);  // 0x00493E70
	bool SetOverrideType(unsigned int, OverrideType);  // 0x00493ED0
	unsigned int GetOverrideType(unsigned int);  // 0x00493EF0
	char* GetTextString(unsigned int, unsigned int);  // 0x00493F00
	bool IsSceneCreated(unsigned int);  // 0x00493F50
	int GetStringPixelWidth(unsigned int);  // 0x00493F90
	bool HideScene(unsigned int);  // 0x00493FC0
	bool ShowScene(unsigned int);  // 0x00494030
	void AddRenderList(unsigned int, float, float, bool, bool);  // 0x004940A0
	void RemoveRenderList(unsigned int);  // 0x00494130

	SumoAVLTree<unsigned int, CSceneEntry, CSceneEntry::TreeHook, false> m_scenes; // +0x0
	SumoAVLTree<unsigned int, CSumoToolCallbackClass, CSumoToolCallbackClass::hook1, false> m_callbacks; // +0x4
	SumoList<CObjectEntry::ActiveListNode, CObjectEntry::ActiveListNode::ActiveListHook> m_activeList; // +0x8
	SmoToolRenderList m_defaultLists; // +0x10
	SumoAVLTree<unsigned int, SmoToolRenderList, SmoToolRenderList::SmoToolRenderListHook, false> m_renderLists; // +0x58
	unsigned int m_currentListId; // +0x5C
	char m_renderOff; // +0x60
};
