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
	CSumoToolCallbackClass* AddToolCallback(CSumoToolCallbackClass* callback);  // 0x006A59E0
	void RemoveToolCallback(CSumoToolCallbackClass* callback)  // 0x006A5A40
	{
		CSumoToolCallbackClass* const existing = m_callbacks.Find(callback->m_key);
		if (existing != 0)
		{
			m_callbacks.Remove(existing);
		}
	}
	CurrentKeyFrameState* GetObjectState(unsigned int hash);  // 0x00493C40
	void RegisterSceneLibrary(const char* library, SiffLoadSet* loadSet);  // 0x004935E0
	void UnregisterSceneLibrary(const char* library);  // 0x004936B0
	CSceneEntry* GetScene(unsigned int hash) const;  // the scene, found under the lock
	bool CreateScene(unsigned int hash, bool active, unsigned int viewport);  // 0x00493780
	void KillScene(unsigned int hash);  // 0x004937F0
	void SetSceneActive(unsigned int hash, bool active);  // 0x00493830
	bool MoveObjectToKeyFrame(unsigned int hash, unsigned int frame, PLAYBACKTYPE type, bool immediate);  // 0x00493870
	void SetToKeyframe(unsigned int hash, unsigned int frame, bool immediate);  // 0x004938D0
	bool PlayObjectAnimByHash(unsigned int hash, unsigned int from, unsigned int to, PLAYBACKTYPE type, bool immediate);  // 0x004938F0
	bool PlayObjectAnimByHash(unsigned int hash, unsigned int from, unsigned int to, unsigned int next, PLAYBACKTYPE type, int loops, bool immediate);  // 0x00493920
	bool SetObjectKeyframeByHash(unsigned int hash, unsigned int from, unsigned int to, float time, bool immediate);  // 0x00493990
	void StopObjectAnim(unsigned int hash);  // 0x004939C0
	bool IsObjectAnimFinished(unsigned int hash);  // 0x00493A10
	bool IsObjectActive(unsigned int hash);  // 0x00493A20
	void RenderList(unsigned int id, bool layer0, bool layer1);  // 0x00493A30
	void RenderScenes();  // 0x00493A90
	void RenderBGScenes();  // 0x00493AD0
	bool ShowObject(unsigned int hash, bool children);  // 0x00493B10
	bool HideObject(unsigned int hash, bool children);  // 0x00493B60
	bool SetObjectLockState(unsigned int hash, bool locked);  // 0x00493BB0
	bool IsObjectVisible(unsigned int hash);  // 0x00493C00
	CObjectEntry* GetSumoObject(unsigned int hash);  // 0x00493CA0
	bool GetNormalisedDeltaValuesFromPosition(float& x, float& y, unsigned int hash, unsigned int from, unsigned int to);  // 0x00493CE0
	bool ChangeTextObjectString(unsigned int hash, CStringGenerator* generator);  // 0x00493D40
	bool ChangeTextObjectString(unsigned int hash, unsigned int text);  // 0x00493DB0
	bool ChangeTextObjectString(unsigned int hash, unsigned int text, unsigned int sceneHash);  // 0x00493DE0
	bool SetNewTexture(unsigned int hash, unsigned int texture);  // 0x00493E40
	bool SetNewTexture(unsigned int hash, unsigned int texture, unsigned int sceneHash);  // 0x00493E70
	bool SetOverrideType(unsigned int hash, OverrideType type);  // 0x00493ED0
	unsigned int GetOverrideType(unsigned int hash);  // 0x00493EF0
	char* GetTextString(unsigned int scene, unsigned int hash);  // 0x00493F00
	bool IsSceneCreated(unsigned int hash);  // 0x00493F50
	int GetStringPixelWidth(unsigned int hash);  // 0x00493F90
	bool HideScene(unsigned int hash);  // 0x00493FC0
	bool ShowScene(unsigned int hash);  // 0x00494030
	void AddRenderList(unsigned int id, float width, float height, bool flag, bool onTop);  // 0x004940A0
	void RemoveRenderList(unsigned int id);  // 0x00494130

	SumoAVLTree<unsigned int, CSceneEntry, CSceneEntry::TreeHook, false> m_scenes; // +0x0
	SumoAVLTree<unsigned int, CSumoToolCallbackClass, CSumoToolCallbackClass::hook1, false> m_callbacks; // +0x4
	SumoList<CObjectEntry::ActiveListNode, CObjectEntry::ActiveListNode::ActiveListHook> m_activeList; // +0x8
	SmoToolRenderList m_defaultLists; // +0x10
	SumoAVLTree<unsigned int, SmoToolRenderList, SmoToolRenderList::SmoToolRenderListHook, false> m_renderLists; // +0x58
	unsigned int m_currentListId; // +0x5C
	char m_renderOff; // +0x60
};
