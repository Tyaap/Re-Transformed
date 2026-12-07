#pragma once
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeManagerBase;
class SeMenu;

class SeInstanceSceneNode : public SeInstanceTransformNode
{
public:
    virtual ~SeInstanceSceneNode() {} // 0x00567FC0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) {} // 0x0079C370
    virtual int OnCreatedObjectFromFile() { return 1; } // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00567F20
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00567F20
    virtual SeManagerBase *GetManager() const; // 0x00567F30
    virtual int GetManagerListVisible(); // 0x00567F50
    virtual unsigned int GetMetaFileSerialise() const; // 0x00567F60
    virtual void SetMetaFileSerialise(unsigned int); // 0x00567F70
    virtual void RemoveFromGraph(unsigned int) override; // 0x00568390

    static SE_RTTI m_SE_RTTI;  // 0x00EAE2B8

    SeInstanceSceneNode();  // 0x00567EA0

    unsigned int m_renderBegin; // +0x160
    unsigned int m_renderEnd; // +0x164
};

#include "SeCore/Common/SePtr.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneListener.h"
#include "SeCore/Common/SeManagerBase.h"

class SeGraphNode;

// Base class given by hand (docs/Overrides.csv).
class SeSceneManager : public SeManagerBase
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    ~SeSceneManager();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SeSceneManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A37C
    static SE_RTTI m_SE_RTTI;  // 0x00EA8F98
    int OnOpen();  // 0x005768C0 folded into RaceApp_FrontEndManager::OnOpen on PC (vtable slot 59)
    void OnDeleteObjects();  // 0x00654060 folded into ScreenSplashManager::DeleteSplashObject on PC (vtable slot 62)
    void OnClose();  // 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63)
    SePtr<SeNodeBase > GetRootNode() const;  // 0x0049D030
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00567E60
    SeSceneManager();  // 0x00568100
    // GetSE_RTTI() const;  // 0x00568150
    // GetManager() const;  // 0x00568160
    // GetManagerListVisible();  // 0x00568180
    // GetMetaFileSerialise() const;  // 0x00568190
    // SetMetaFileSerialise(unsigned int);  // 0x005681A0
    // ~SeSceneManager();  // 0x005681B0
    int OnCreateObjects();  // 0x005682E0
    // ~SeSceneManager();  // 0x00568350

    SePtr<SeGraphNode> m_root; // +0xD0
    Se_TPointerArray<SeSceneListener > m_listeners; // +0xD8
};
