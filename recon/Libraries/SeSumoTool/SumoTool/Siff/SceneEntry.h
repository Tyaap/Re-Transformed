#pragma once
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffKeyFrame.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffTransform.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

class CSceneEntry
{
public:
    struct TreeHook { static unsigned int& GetKey(CSceneEntry* node) { return node->m_hash; } static int& GetDepth(CSceneEntry* node) { return node->m_height; } static CSceneEntry*& GetLeft(CSceneEntry* node) { return node->m_pSmaller; } static CSceneEntry*& GetRight(CSceneEntry* node) { return node->m_pBigger; } static CSceneEntry*& GetParent(CSceneEntry* node) { return node->m_pParent; } };  // the tree links
    static void *operator new(unsigned int size) { return SumoToolGlobalMalloc(size, 1, 0, 0); }
    static void operator delete(void *memory) { SumoToolGlobalFree(memory, 0); }
    void CalculateObjectsSize();
    void FitToScreen();
    bool ShowScene() { for (unsigned int i = 0; i < *m_pNumObjects; ++i) { CObjectEntry* const object = m_pObjects[i].m_pObject; if (object != 0) { object->ActivateObject(); } } return true; }
    bool HideScene() { for (unsigned int i = 0; i < *m_pNumObjects; ++i) { CObjectEntry* const object = m_pObjects[i].m_pObject; if (object != 0) { object->DeactivateObject(); } } return true; }
    // operator delete(void*) static;  // 0x00493560
    CSceneEntry(const Siff::Object::SceneDefinition*, SiffLoadSet*);  // 0x004984E0
    // FitToScreen();  // 0x00498710
    void CreateScene();  // 0x00498AA0
    void SetSceneActive(bool);  // 0x00498BF0 [scored]
    void KillScene();  // 0x00498C70 [fp-callees]
    // CalculateObjectsSize();  // 0x00498D50

    int m_height; // +0x0
    CSceneEntry * m_pSmaller; // +0x4
    CSceneEntry * m_pBigger; // +0x8
    CSceneEntry * m_pParent; // +0xC
    void * m_pAllocation; // +0x10
    char m_unknown14[0x4];
    unsigned int m_objectsSize; // +0x18
    const Siff::Object::SceneDefinition * m_pDefinition; // +0x1C
    unsigned int m_hash; // +0x20
    const unsigned int * m_pNumObjects; // +0x24
    Siff::Object::SceneObject * m_pObjects; // +0x28
    bool m_created; // +0x2C
    char m_paused; // +0x2D
    int m_users; // +0x30
    SiffLoadSet * m_pData; // +0x34
    SiffTransform m_transforms[4]; // +0x38
    float m_pixelWidth; // +0xE8
    float m_pixelHeight; // +0xEC
    float m_scaleX; // +0xF0
    float m_scaleY; // +0xF4
    float m_offsetX; // +0xF8
    float m_offsetY; // +0xFC
    float m_clipLeft; // +0x100
    float m_clipTop; // +0x104
    float m_clipRight; // +0x108
    float m_clipBottom; // +0x10C
};
