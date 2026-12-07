#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
class Water13Renderable;
class Water13Simulation;

// Base class given by hand (docs/Overrides.csv).
class Water13DefNode : public SeDefinitionTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    void QueueDeletionTask();
    void OnCleanupTask(SlRenderContext &, void *);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EBAA60
    // GetSE_RTTI() const;  // 0x0045B730
    // GetManager() const;  // 0x0045B740
    // GetManagerListVisible();  // 0x0045B760
    // GetMetaFileSerialise() const;  // 0x0045B770
    // SetMetaFileSerialise(unsigned int);  // 0x0045B780
    ~Water13DefNode();  // 0x0045B790
    // ~Water13DefNode();  // 0x0045B850
    Water13DefNode();  // 0x0045BB10
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0045BB30
    SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int);  // 0x0045BB60
    int OnPostLoadResolve();  // 0x0045BC40
    int OnScheduledForDeletion();  // 0x0045BE10
    // OnCleanupTask(SlRenderContext&, void*);  // 0x0045BE50
    // QueueDeletionTask();  // 0x0045D010

    unsigned int m_simulationHash; // +0xD0
    unsigned int m_renderableHash; // +0xD4
    SlResPtr< ::Water13Simulation> m_simulation; // +0xD8
    char m_unknownDC[0x4];
    SlResPtr<Water13Renderable> m_renderable; // +0xE0
};

#include "Libraries/Water/Common/WaterTrailTypes.h"
#include "Libraries/Water/Common/Water13SimulationProperties.h"
#include "Libraries/Water/Common/Water13SplashDefinitions.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Water/Common/WaterWaveTypes.h"

class ShaderDefinitionBaseNode;
class SlSceneObject;
class WaterSimulationNode;

// Base class given by hand (docs/Overrides.csv).
class Water13InstanceNode : public SeInstanceTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    void CreateSceneEntity();
    void OnSetShader(SlRenderContext &, void *);
    void BlendToWaves(const Water13SurfaceWaves::Definition &waves, float time);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00E9EF48
    int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
    SlSceneRef<SlSceneObject > GetSlSceneObject();  // 0x0045BAE0 folded into SeInstanceEntityNode::GetSlSceneObject on PC (vtable slot 73)
    // GetSE_RTTI() const;  // 0x0045B890
    // GetManager() const;  // 0x0045B8A0
    // GetManagerListVisible();  // 0x0045B8C0
    // GetMetaFileSerialise() const;  // 0x0045B8D0
    // SetMetaFileSerialise(unsigned int);  // 0x0045B8E0
    Water13InstanceNode();  // 0x0045BF50
    ~Water13InstanceNode();  // 0x0045BFE0
    // ~Water13InstanceNode();  // 0x0045C060
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0045C180
    void OnDeSerialised();  // 0x0045C1C0
    int OnPostLoadResolve();  // 0x0045C1D0
    int OnReset();  // 0x0045C2A0
    int OnCreateObjects();  // 0x0045C2F0
    int OnScheduledForDeletion();  // 0x0045C940
    void OnCleanupTask(SlRenderContext&, void*);  // 0x0045C980
    void OnUpdatedWorldMatrix();  // 0x0045CA10
    void OnRemovedFromGraph();  // 0x0045CA80
    // CreateSceneEntity();  // 0x0045CAB0
    void OnActivateUpdate();  // 0x0045CC30
    void OnDeactivateUpdate();  // 0x0045CC70
    void OnActivateRender();  // 0x0045CCA0
    void OnDeactivateRender();  // 0x0045CCC0
    void Fill(bool);  // 0x0045CCE0
    void Empty(bool);  // 0x0045CCF0
    // BlendToWaves(Water13SurfaceWaves::Definition const &,float);  // 0x0045CD10
    // OnSetShader(SlRenderContext&, void*);  // 0x0045CD50

    SlSceneRef<WaterSimulationNode> m_sceneEntity; // +0x160
    char m_unknown164[0xC];
    Water13SimulationProperties m_properties; // +0x170
    SePtr<Water13SurfaceWavesDefNode> m_waves; // +0x1C0
    SePtr<ShaderDefinitionBaseNode> m_shader; // +0x1C8
    unsigned int m_wavesUid; // +0x1D0
    unsigned int m_shaderUid; // +0x1D4
    unsigned int m_flags; // +0x1D8
    char m_unknown1DC[0x4];
    SlStringT<char> m_string1E0; // +0x1E0
    SlStringT<char> m_string200; // +0x200
};
