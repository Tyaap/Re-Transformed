#pragma once
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"

class GameEffect;
class SeGraphNode;
namespace WeaponFx { class FxAsset; }

class GameEffectWrapper
{
public:
	// Guessed: the names, after the WeaponFx::AssetType of the row CreateAsset makes the slot from (in its order). The kind
	// of a slot, in m_kind.
	enum
	{
		kKind_None = 0,
		kKind_Model = 1,
		kKind_ParticleSystem = 2,
		kKind_PolyTrail = 3,
		kKind_Locator = 4,
		kKind_Animation = 5,
		kKind_AnimTrigger = 6
	};
	GameEffectWrapper();  // 0x007D9600
	SePtr<SeGraphNode> GetNode() const;  // 0x007D96A0
	void SetPolyTrail(SePtr<SeGraphNode> node, const void* setup);  // 0x007D98F0
	void SetLocator(SePtr<SeGraphNode> node, const void* setup);  // 0x007D99A0
	void Destroy();  // 0x007D9A50
	SePtr<SeGraphNode> GetInstanceNode() const;  // 0x007D9B70
	~GameEffectWrapper();  // 0x007DA980

	int m_kind; // +0x0
	GameEffect* m_pEffect; // +0x4
	SePtr<SeGraphNode> m_node; // +0x8
	int m_anim; // +0x10
	WeaponFx::FxAsset* m_pSetup; // +0x14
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
	static GameEffectWrapper* CreateAsset(WeaponFx::FxAsset* setup, SePtr<SeInstanceNode> parent, GameEffectWrapper* parentSlot, GenericWeaponEffect* effect,
		float scale, const VapourTrailParams* trailParams);  // 0x007D9D40
	void Create(SePtr<SeInstanceNode> parent, const WeaponFx::FxDefinitionGroup* group, unsigned int context, float scale,
		const VapourTrailParams* trailParams, GenericWeaponEffect* previous, SeInstanceNode* const* entities, const unsigned int* entityIds,
		unsigned int entityCount);  // 0x007DA390
	GameEffectWrapper* AllocAsset();  // 0x007D90C0
	void TriggerAnims(unsigned int);  // 0x007D9120
	void StopAnims();  // 0x007D9170
	GameEffectWrapper* FindAsset(unsigned int hash);  // 0x007D91E0
	void Update(const SlSimdMath::SlMatrix4& matrix);  // 0x007D93F0
	void Update(const SlSimdMath::SlVector4& position);  // 0x007D94B0
	void StopParticleSystems();  // 0x007D95A0
	void Create(SePtr<SeInstanceNode> parent, const WeaponObject& weapon, unsigned int context, float scale);  // 0x007DA770
	void Destroy();  // 0x007DA860
	~GenericWeaponEffect();  // 0x007DA9F0
	GenericWeaponEffect();  // 0x007DAA70

	GameEffectWrapper m_slots[16]; // +0x0
	unsigned int m_numAssets; // +0x180
	int m_hasModel; // +0x184
	SePtr<SeInstanceTransformNode> m_model; // +0x188
	WeaponFx::FxDefinition* m_pDefinition; // +0x190
};
