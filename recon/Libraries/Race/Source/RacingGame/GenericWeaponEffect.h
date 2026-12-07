#pragma once
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"

class GameEffect;
class SeGraphNode;
namespace WeaponFx { class FxAsset; }

class GenericWeaponEffectSlot
{
public:
    // Guessed: the names, after the WeaponFx::AssetType of the row CreateAsset makes the slot from (in its order). The kind of a slot, in m_kind.
    enum { kKind_None = 0, kKind_Model = 1, kKind_ParticleSystem = 2, kKind_PolyTrail = 3, kKind_Locator = 4, kKind_Animation = 5, kKind_AnimTrigger = 6 };
    GenericWeaponEffectSlot();  // 0x007D9600
    SePtr<SeGraphNode > GetNode() const;  // 0x007D96A0
    void SetVapourTrail(SePtr<SeGraphNode >, const void*);  // 0x007D98F0
    void SetLocator(SePtr<SeGraphNode >, const void*);  // 0x007D99A0
    void Stop();  // 0x007D9A50
    SePtr<SeGraphNode > GetSceneNode() const;  // 0x007D9B70
    ~GenericWeaponEffectSlot();  // 0x007DA980

    int m_kind; // +0x0
    GameEffect * m_pEffect; // +0x4
    SePtr<SeGraphNode > m_node; // +0x8
    int m_anim; // +0x10
    WeaponFx::FxAsset * m_pSetup; // +0x14
};

#include "SeCore/Common/SePtr.h"

class VapourTrailParams;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }
namespace WeaponFx { class FxDefinition; }
namespace WeaponFx { class FxDefinitionGroup; }

class GenericWeaponEffect
{
public:
    static GenericWeaponEffectSlot *CreateAsset(WeaponFx::FxAsset *, SePtr<SeInstanceNode>, GenericWeaponEffectSlot *, GenericWeaponEffect *, float, const VapourTrailParams *);
    void Create(SePtr<SeInstanceNode>, const WeaponFx::FxDefinitionGroup *, unsigned int, float, const VapourTrailParams *, GenericWeaponEffect *, SeInstanceNode *const *, const unsigned int *, unsigned int);
    GenericWeaponEffectSlot * AllocAsset();  // 0x007D90C0
    void TriggerAnims(unsigned int);  // 0x007D9120
    void StopAnims();  // 0x007D9170 [callgraph2]
    GenericWeaponEffectSlot * FindAsset(unsigned int);  // 0x007D91E0
    void Update(const SlSimdMath::SlMatrix4&);  // 0x007D93F0 [callgraph3]
    void Update(const SlSimdMath::SlVector4&);  // 0x007D94B0 [callgraph2]
    void StopParticleSystems();  // 0x007D95A0 [scored]
    // CreateAsset(WeaponFx::FxAsset*, SePtr<SeInstanceNode>, GenericWeaponEffectSlot*, GenericWeaponEffect*, float, const VapourTrailParams*) static;  // 0x007D9D40
    // Create(SePtr<SeInstanceNode>, const WeaponFx::FxDefinitionGroup*, unsigned int, float, const VapourTrailParams*, GenericWeaponEffect*, SeInstanceNode* const*, const unsigned int*, unsigned int);  // 0x007DA390
    void Create(SePtr<SeInstanceNode >, const WeaponObject&, unsigned int, float);  // 0x007DA770
    void Destroy();  // 0x007DA860 [callgraph2]
    ~GenericWeaponEffect();  // 0x007DA9F0
    GenericWeaponEffect();  // 0x007DAA70

    GenericWeaponEffectSlot m_slots[16]; // +0x0
    unsigned int m_numAssets; // +0x180
    int m_hasModel; // +0x184
    SePtr<SeInstanceTransformNode > m_model; // +0x188
    WeaponFx::FxDefinition * m_pDefinition; // +0x190
};
