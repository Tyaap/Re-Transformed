#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SlParticleStyleTypes.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

class SE_RTTI;
class SeAttribute;
class SeInstanceNode;
class SeMenu;
class SlParticleStyle;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SeDefinitionParticleStyleNode : public SeDefinitionNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    ~SeDefinitionParticleStyleNode();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EB60B0
    SePtr<SeInstanceNode > Instance(const char*, SeInstanceNode*, unsigned int);  // 0x005295A0 folded into SeDefinitionParticleAffectorNode::Instance on PC (vtable slot 74)
    int OnCreatedObjectFromFile();  // 0x0051F9C0
    // SetMetaFileSerialise(unsigned int);  // 0x0051F9E0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x0051F9F0
    // ~SeDefinitionParticleStyleNode();  // 0x00523360
    // GetSE_RTTI() const;  // 0x00523400
    // GetManager() const;  // 0x00523410
    // GetManagerListVisible();  // 0x00523430
    // GetMetaFileSerialise() const;  // 0x00523440
    int OnCreate();  // 0x00523450
    SeOnGameResult OnGameStart(unsigned int);  // 0x00523510
    SeOnGameResult OnGameStop(unsigned int);  // 0x00523530
    void OnRemoveFromProject();  // 0x00523890
    // ~SeDefinitionParticleStyleNode();  // 0x005238E0
    int OnScheduledForDeletion();  // 0x00523920
    void OnDelete();  // 0x005239B0
    SeDefinitionParticleStyleNode();  // 0x00523A80
    void UpdateStyle();  // 0x00523CF0
    int ResolveTextureNames();  // 0x00524020
    int OnPostLoadResolve();  // 0x00524420
    void OnAddedToGraph();  // 0x00524440

    SlParticleStyleBasics m_basics; // +0x80
    SlParticleStyleParams m_params; // +0xD0
    SeParticleStyleRenderParams m_render; // +0x140
    SlSimdMath::SlVector4 m_cameraOffset; // +0x1A0
    int m_maxParticlesPerContainer; // +0x1B0
    unsigned int m_affectorSets; // +0x1B4
    int m_uvRectAsTiles; // +0x1B8
    int m_uvRectAsTilesDim; // +0x1BC
    SeWeakPtr<SlParticleStyle > m_pStyle; // +0x1C0
    SeParticleNodeRef m_texture; // +0x1C8
    SeParticleNodeRef m_spawnEventEmitter; // +0x1F4
    SeParticleNodeRef m_colourRamp; // +0x220
    SeParticleNodeRef m_scaleRamp; // +0x24C
};
