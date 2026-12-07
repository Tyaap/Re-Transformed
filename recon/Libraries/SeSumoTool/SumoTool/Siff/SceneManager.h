#pragma once
#include "SiffRenderList.h"
#include "SumoList.h"
#include "SumoAVLTree.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/CallbackObject.h"
#include "PLAYBACKTYPE.h"
#include "OverrideType.h"

class CStringGenerator;

class SceneManager
{
public:
    SceneManager();
    ~SceneManager() {}
    void AddToolCallback(CSumoToolCallbackClass *);
    void RemoveToolCallback(CSumoToolCallbackClass *callback) { CSumoToolCallbackClass* const existing = m_callbacks.Find(callback->m_key); if (existing != 0) { m_callbacks.Remove(existing); } }  // 0x006A5A40, a header inline
    CurrentKeyFrameState *GetObjectState(unsigned int);
    // SceneManager();  // 0x00493570
    void RegisterSceneLibrary(const char*, SiffLoadSet*);  // 0x004935E0
    void UnregisterSceneLibrary(const char*);  // 0x004936B0
    bool CreateScene(unsigned int, bool, unsigned int);  // 0x00493780 [callgraph3]
    void KillScene(unsigned int);  // 0x004937F0 [callgraph3]
    void SetSceneActive(unsigned int, bool);  // 0x00493830
    bool MoveObjectToKeyFrame(unsigned int, unsigned int, PLAYBACKTYPE, bool);  // 0x00493870
    void SetToKeyframe(unsigned int, unsigned int, bool);  // 0x004938D0
    bool PlayObjectAnimByHash(unsigned int, unsigned int, unsigned int, PLAYBACKTYPE, bool);  // 0x004938F0 [callgraph3]
    bool PlayObjectAnimByHash(unsigned int, unsigned int, unsigned int, unsigned int, PLAYBACKTYPE, int, bool);  // 0x00493920
    bool SetObjectKeyframeByHash(unsigned int, unsigned int, unsigned int, float, bool);  // 0x00493990 [callgraph2]
    void StopObjectAnim(unsigned int);  // 0x004939C0
    bool IsObjectAnimFinished(unsigned int);  // 0x00493A10 [callgraph3]
    bool IsObjectActive(unsigned int);  // 0x00493A20
    void RenderList(unsigned int, bool, bool);  // 0x00493A30 [file-fp]
    void RenderScenes();  // 0x00493A90
    void RenderBGScenes();  // 0x00493AD0
    bool ShowObject(unsigned int, bool);  // 0x00493B10 [callgraph3]
    bool HideObject(unsigned int, bool);  // 0x00493B60 [callgraph3]
    bool SetObjectLockState(unsigned int, bool);  // 0x00493BB0 [callgraph2]
    bool IsObjectVisible(unsigned int);  // 0x00493C00
    // GetObjectState(unsigned int);  // 0x00493C40
    CObjectEntry * GetSumoObject(unsigned int);  // 0x00493CA0
    bool GetNormalisedDeltaValuesFromPosition(float&, float&, unsigned int, unsigned int, unsigned int);  // 0x00493CE0
    bool ChangeTextObjectString(unsigned int, CStringGenerator*);  // 0x00493D40 [callgraph2]
    bool ChangeTextObjectString(unsigned int, unsigned int);  // 0x00493DB0 [callgraph2]
    bool ChangeTextObjectString(unsigned int, unsigned int, unsigned int);  // 0x00493DE0 [callgraph3]
    bool SetNewTexture(unsigned int, unsigned int);  // 0x00493E40 [callgraph3]
    bool SetNewTexture(unsigned int, unsigned int, unsigned int);  // 0x00493E70 [callgraph3]
    bool SetOverrideType(unsigned int, OverrideType);  // 0x00493ED0
    unsigned int GetOverrideType(unsigned int);  // 0x00493EF0
    char * GetTextString(unsigned int, unsigned int);  // 0x00493F00 [callgraph3]
    bool IsSceneCreated(unsigned int);  // 0x00493F50 [callgraph3]
    int GetStringPixelWidth(unsigned int);  // 0x00493F90 [callgraph2]
    bool HideScene(unsigned int);  // 0x00493FC0
    bool ShowScene(unsigned int);  // 0x00494030
    void AddRenderList(unsigned int, float, float, bool, bool);  // 0x004940A0 [file-fp]
    void RemoveRenderList(unsigned int);  // 0x00494130
    // AddToolCallback(CSumoToolCallbackClass*);  // 0x006A59E0
    // RemoveToolCallback(CSumoToolCallbackClass*);  // 0x006A5A40

    SumoAVLTree<unsigned int, CSceneEntry, CSceneEntry::TreeHook, false> m_scenes; // +0x0
    SumoAVLTree<unsigned int, CSumoToolCallbackClass, CSumoToolCallbackClass::hook1, false> m_callbacks; // +0x4
    SumoList<CObjectEntry::ActiveListNode, CObjectEntry::ActiveListNode::ActiveListHook> m_activeList; // +0x8
    SmoToolRenderList m_defaultLists; // +0x10
    SumoAVLTree<unsigned int, SmoToolRenderList, SmoToolRenderList::SmoToolRenderListHook, false> m_renderLists; // +0x58
    unsigned int m_currentListId; // +0x5C
    char m_renderOff; // +0x60
};
