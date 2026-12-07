#pragma once
#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;

class SeDefinitionViewportOverlayNode : public SeDefinitionNode
{
public:
    virtual ~SeDefinitionViewportOverlayNode(); // 0x00651440
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00650F30
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00650EF0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00650EF0
    virtual SeManagerBase * GetManager() const override; // 0x00651080
    virtual int GetManagerListVisible() override; // 0x00650F00
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00650F10
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00650F20
    virtual SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int) override; // 0x00652230

    static SE_RTTI m_SE_RTTI;  // 0x00EB22D8

    SeDefinitionViewportOverlayNode();  // 0x00650ED0
};

#include "Libraries/Race/Source/RacingGame/ViewportOverlayNodeRenderTaskData.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SeParticle/Common/SeParticleReference.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeManagerBase;
class ViewportOverlayNodeRenderable;

class SeInstanceViewportOverlayNode : public SeInstanceNode
{
public:
    virtual ~SeInstanceViewportOverlayNode(); // 0x00651A10
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00650F40
    virtual int OnCreateObjects() override; // 0x00652310
    virtual void OnPostUpdate() override; // 0x00652E30
    virtual int OnCreatedObjectFromFile() override; // 0x0052CCC0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006519B0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006519B0
    virtual SeManagerBase * GetManager() const override; // 0x006519F0
    virtual int GetManagerListVisible() override; // 0x006519C0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006519D0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x006519E0
    virtual void OnRemovedFromGraph() override; // 0x00652A30
    virtual void OnAddedToGraph() override; // 0x00652A50
    virtual void OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int) override; // 0x00651480

    void OnUpdateWriteBufferIndexTask(SlRenderContext&, void*);
    void SendMachineGunReticle(unsigned int view);
    void SendHudMessages(unsigned int view);
    static SE_RTTI m_SE_RTTI;  // 0x00EB8B80

    bool AddInstance(ViewportOverlayNodeRenderable*, unsigned int);  // 0x00650F50 [file-fp]
    bool RemoveInstance(ViewportOverlayNodeRenderable*);  // 0x00650FA0
    SeInstanceViewportOverlayNode();  // 0x00651AD0
    void OnAddToSceneManagerTask(SlRenderContext&, void*);  // 0x00651B60
    void OnRemoveFromSceneManagerTask(SlRenderContext&, void*);  // 0x00651C30
    // OnUpdateWriteBufferIndexTask(SlRenderContext&, void*);  // 0x00651CE0
    // SendMachineGunReticle(unsigned int);  // 0x006524A0
    // SendHudMessages(unsigned int);  // 0x00652A70

    ViewportOverlayNodeRenderable * m_pRenderables[128]; // +0x80
    SlSceneRef<SeSceneManagerTask > m_sceneTask; // +0x280
    ViewportOverlayNodeRenderTaskData m_renderData[6]; // +0x290
    ViewportOverlayNodeRenderTaskData m_updateData[6]; // +0x1610
    float m_machineGunTracking[6]; // +0x2990
};

#include "SlSceneManager/Common/SlResPtr.h"
#include "SeCore/Common/SeManagerBase.h"

class SlMaterial2;
class SlRenderContext;
class SlVertexDeclaration;

class SeManagerViewportOverlay : public SeManagerBase
{
public:
    virtual ~SeManagerViewportOverlay(); // 0x00652CE0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00650EC0
    virtual int OnCreateObjects() override; // 0x006530F0
    virtual void OnPostUpdate() override; // 0x00652180
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00652810
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00652810
    virtual SeManagerBase * GetManager() const override; // 0x00652850
    virtual int GetManagerListVisible() override; // 0x00652820
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00652830
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00652840
    virtual int OnOpen() override; // 0x00651F30
    virtual void OnDeleteObjects() override; // 0x00652E10
    virtual void OnClose() override; // 0x0075B850
    virtual void OnPostOnRenderTraversal() override; // 0x00652D20
    virtual void OnPostRenderDisplayLists() override; // 0x00652930

    void RenderTaskRenderingComplete(SlRenderContext&, void*) {}  // empty body
    static SE_RTTI m_SE_RTTI;  // 0x00EAF5B8
    static SeManagerViewportOverlay *ms_pSE_RTTI_SINGLETON;  // 0x00E9A434

    SeManagerViewportOverlay();  // 0x006527E0
    // ~SeManagerViewportOverlay();  // 0x00652870
    void RenderTaskOnDeleteObjects(SlRenderContext&, void*);  // 0x00652950
    void RenderTaskCreateRenderResources(SlRenderContext&, void*);  // 0x00652F20

    SlResPtr<SlMaterial2 > m_material; // +0xD0
    SlResPtr<SlVertexDeclaration > m_vertexDeclaration; // +0xD4
};
