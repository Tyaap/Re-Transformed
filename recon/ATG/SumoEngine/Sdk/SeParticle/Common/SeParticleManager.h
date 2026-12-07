#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlPrimitive.h"
#include "ATG/SumoEngine/Sdk/SeParticle/Common/SeParticleManagerLists.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SeParticle/PcDx9/SeParticleManager_Platform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeCallback.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionParticleStyleNode;
class SeMenu;
class SlInstanceParticleSystem;

// Base class given by hand (docs/Overrides.csv).
class SeParticleManager : public SeManagerBase
{
public:
    void OnEmitterSystemFound(SeGraphNode *);  // 0x0068CB30 folded into SumoNet::NetSteamServer::OnP2PSessionConnectFail on PC (empty; called by SeInstanceParticleEmitterNode::FindAndAddToSystem)
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    SlResPtr<SlPrimitive> &GetCurrentPrimitive(SlRenderContext &);
    void ReleaseVertices(SlRenderContext &, unsigned int count) { if (count <= m_usedVertices) { m_usedVertices -= count; } }
    void ReleaseIndices(SlRenderContext &, unsigned int count) { if (count <= m_usedIndices) { m_usedIndices -= count; } }
    ~SeParticleManager();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SeParticleManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3C0
    static SE_RTTI m_SE_RTTI;  // 0x00EAB0D8
    // GetCurrentPrimitive(SlRenderContext&);  // 0x005163F0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x005199F0
    void OnUpdate();  // 0x00519B70
    void RegisterMaterial_Task(SlRenderContext&, void*);  // 0x00519BD0
    void OnPostUpdate();  // 0x00519C10
    void NotifyVertexDeclChanged(SeDefinitionParticleStyleNode*);  // 0x00519CA0
    void RenderTaskOnRender(SlRenderContext&, void*);  // 0x00519CF0
    void OnRenderingComplete(SlRenderContext&, void*);  // 0x00519D20
    void ClearActiveSystems();  // 0x00519E00
    void OnSeCallback(SeCallback, void*);  // 0x0051A0C0
    void RemoveActiveParticleSystem(SeInstanceParticleSystemNode*);  // 0x0051A0E0
    void AddActiveParticleSystem(SeInstanceParticleSystemNode*);  // 0x0051A180
    int OnOpen();  // 0x0051A2A0
    void AddFlushSystemTask(SlInstanceParticleSystem*);  // 0x0051A5A0
    void ResetSystem(SlInstanceParticleSystem*);  // 0x0051A630
    void AddStyleChange(SeGraphNode*, SeDefinitionParticleEmitterNode*, SlParticleStyle*);  // 0x0051A6C0
    void DestroyResources_Task(SlRenderContext&, void*);  // 0x0051A7D0
    void AddDeletingNode(const SePtr<SeNodeBase >&);  // 0x0051A8F0
    void OnRender();  // 0x0051AAC0
    void OnPostRenderDisplayLists();  // 0x0051AAE0
    void DoFrameEndThreadSafeJobs();  // 0x0051AB00
    void OnSynchronisedUpdate();  // 0x0051AE50
    SeParticleManager();  // 0x0051B0F0
    // GetSE_RTTI() const;  // 0x0051B310
    // GetManager() const;  // 0x0051B320
    // GetManagerListVisible();  // 0x0051B340
    // GetMetaFileSerialise() const;  // 0x0051B350
    // SetMetaFileSerialise(unsigned int);  // 0x0051B360
    // ~SeParticleManager();  // 0x0051B370
    void OnDeleteObjects();  // 0x0051B720
    // ~SeParticleManager();  // 0x0051B870
    void CreateResources_Task(SlRenderContext&, void*);  // 0x0051B8B0
    int OnCreateObjects();  // 0x0051C1A0
    // ReleaseVertices(SlRenderContext&, unsigned int);  // 0x00524D20
    // ReleaseIndices(SlRenderContext&, unsigned int);  // 0x00524D40

    float m_paramsScale; // +0xD0
    unsigned int m_paramsFlag; // +0xD4
    SeParticleManager_Platform m_tPlatform; // +0xD8
    SlResPtr<SlPrimitive> m_primitives[2]; // +0xDC
    unsigned int m_usedVertices; // +0xE4
    unsigned int m_vertexCapacity; // +0xE8
    unsigned int m_usedIndices; // +0xEC
    unsigned int m_indexCapacity; // +0xF0
    unsigned int m_currentBuffer; // +0xF4
    SlResPtr<SlVertexDeclaration > m_vertexDecl; // +0xF8
    SlResPtr<SlMaterial2 > m_material; // +0xFC
    SePointerArray m_flushSystems; // +0x100
    SePointerArray m_resetSystems; // +0x120
    SeParticleStyleChangeList m_styleChanges; // +0x140
    SeNodeRefArray m_deletingNodes; // +0x160
    SlMutex m_locks[5]; // +0x170
    SePointerArray m_updateCallbacks; // +0x1FC
    Se_TPointerArray<SeInstanceParticleSystemNode > m_activeSystems; // +0x21C
    SlMutex m_activeLock; // +0x234
};
