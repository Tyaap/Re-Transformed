#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeAudio_Wwise/Common/SeGameResult.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "SeNodeBase.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionNode;
class SeInstanceNode;
class SeMenu;
class SeMessageBase;

class SeManagerBase : public SeNodeBase
{
public:
    // OnRendererFlush's stage (SeApp: once the objects are created; two passes before they are deleted; after).
    // Guessed: the names.
    enum
    {
        kRendererFlush_Created = -1,
        kRendererFlush_ShutdownPass0 = 0,
        kRendererFlush_ShutdownPass1 = 1,
        kRendererFlush_Deleted = 2
    };

    virtual ~SeManagerBase(); // 0x00403030
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x005097D0
    virtual SeOnGameResult OnGameStart(unsigned int); // 0x0050ABD0
    virtual SeOnGameResult OnGameStop(unsigned int); // 0x0050AD30
    virtual void OnUpdate() override; // 0x0075B850
    virtual int OnReset(); // 0x0050AA90
    virtual void OnMessage(SeMessageBase*) override; // 0x004019F0
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI *GetSE_RTTI() const; // 0x00509970
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00509970
    virtual SeManagerBase *GetManager() const; // 0x00509980
    virtual int GetManagerListVisible(); // 0x005099A0
    virtual unsigned int GetMetaFileSerialise() const; // 0x005099B0
    virtual void SetMetaFileSerialise(unsigned int); // 0x005099C0
    virtual int OnOpen(); // 0x0050B3E0
    virtual void OnPostManagersInitialised(); // 0x0075B850
    virtual void OnRendererFlush(int) {} // 0x0068CB30
    virtual void OnDeleteObjects(); // 0x0050B380
    virtual void OnClose(); // 0x0050B940
    virtual int OnTerminate() { return 1; } // 0x0052CCC0
    virtual SePtr<SeDefinitionNode > FindDefinition(unsigned int) const; // 0x0050A1C0
    virtual unsigned int FindDefinitionsByTag(const char *, Se_TPointerArray<SeManagedNode > &) const; // 0x0050A220
    virtual SePtr<SeManagedNode > FindNodeByName(unsigned int, unsigned int, unsigned int); // 0x00509DE0
    virtual SePtr<SeInstanceNode > FindInstance(unsigned int) const; // 0x0050A350
    virtual SePtr<SeInstanceNode > FindInstanceByShortName(const char *) const; // 0x0050A3C0
    virtual unsigned int FindInstancesByTag(const char *, Se_TPointerArray<SeManagedNode > &) const; // 0x0050A720
    virtual unsigned int FindInstancesByTagPrefix(const char *, Se_TPointerArray<SeManagedNode > &) const; // 0x0050A860
    virtual SePtr<SeInstanceNode > FindInstanceByPartialName(const char *, unsigned int) const; // 0x0050A570
    virtual void OnSynchronisedUpdate() {} // 0x0075B850
    virtual void OnEndUpdate(); // 0x0075B850
    virtual int OnDump(); // 0x0050AEA0
    virtual int OnRefCheck(); // 0x0050B230
    virtual void OnPostOnRenderTraversal() {} // 0x0075B850
    virtual void OnPostRenderDisplayLists() {} // 0x0075B850

    int OnCreateObjects() { return 1; }
    int RegisterManagedNode(SeManagedNode *, SeManagedNodeMap *);
    int UnRegisterManagedNode(SeManagedNode *, SeManagedNodeMap *);
    int UnRegisterManagedNode(SeManagedNode *);
    SePtr<SeNodeBase > CreateObject(unsigned int, unsigned int, const char *);
    SeNodeBase *CreateNode(unsigned int, unsigned int, const char *);
    static SeManagerBase *ms_pSE_RTTI_SINGLETON;  // 0x00E9A35C
    static SE_RTTI m_SE_RTTI;  // 0x00EB1BB8

    // CreateNode(unsigned int, unsigned int, const char*);  // 0x005051B0
    // CreateObject(unsigned int, unsigned int, const char*);  // 0x00505840
    SeManagerBase();  // 0x00509850
    // ~SeManagerBase();  // 0x005099D0
    SePtr<SeDefinitionNode> FindDefinition(const char*) const;  // 0x00509F10
    SePtr<SeDefinitionNode> FindDefinition(const SlStringT<char>&) const;  // 0x00509FF0
    SePtr<SeInstanceNode> FindInstance(const char*) const;  // 0x0050A0E0
    void Empty();  // 0x0050A9C0
    // RegisterManagedNode(SeManagedNode*, std::map<unsigned int, SeManagedNode*>*);  // 0x0050B590
    // UnRegisterManagedNode(SeManagedNode*, std::map<unsigned int, SeManagedNode*>*);  // 0x0050B750
    int RegisterManagedNode(SeManagedNode*);  // 0x0050B7E0 [file-fp]
    // UnRegisterManagedNode(SeManagedNode*);  // 0x0050B890

    Se_TPointerArray<SeMessageHandlerBase > m_nodeTypes; // +0x40
    SeManagerBase * m_pNextManager; // +0x58
    mutable int m_definitionWalks; // +0x5C
    mutable int m_instanceWalks; // +0x60
    SlMutex m_definitionLock; // +0x64
    SlMutex m_instanceLock; // +0x80
    SeManagedNodeMap * m_pDefinitions; // +0x9C
    SeManagedNodeMap * m_pInstances; // +0xA0
    float m_version; // +0xA4
    const char * m_pNobody; // +0xA8
    int m_iPriority; // +0xAC
    Se_TPointerArray<SE_RTTI > m_rttiBlocks; // +0xB0
    unsigned int m_openFlags; // +0xC8
    char m_unknownCC[0x4]; // up to the class size 0xD0
};
