#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "GameEffectParticleSystem.h"
#include "GenericWeaponEffect.h"

#include "Libraries/Race/Source/ManagedParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeCore/Common/SeNodeBase.h"
#include "GameEffectsManager.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "VapourTrailParams.h"
#include "WeaponFxClasses.h"
#include <new>
#include "SeCore/Common/SePtrBase.h"

#include "GameEffectsManager.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "WeaponHelpers.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include <vector>
#include "Libraries/Race/Source/WeaponFx.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "WeaponObject.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// An animation (by name hash; the empty name's hash means none) added to an asset's
// animation effect: its index (the effect's count less one), or -1.
unsigned int g_SlStringT_EmptyHash = 0x97F6E8C2u;                                  // 0x00B916C0 (the hash of an empty name)

int GenericWeaponEffect_IsAssetHash(unsigned int hash, const GenericWeaponEffectSlot* slot);   // 0x007D91B0

GenericWeaponEffectSlot* GenericWeaponEffect::AllocAsset()
{
	if (m_numAssets < 0x10)
	{
		++m_numAssets;
		return &m_slots[m_numAssets - 1];
	}
	return 0;
}

int GenericWeaponEffect_AddAnimation(unsigned int animation, GenericWeaponEffectSlot* slot, int flags)
{
	int index = -1;
	if (animation != g_SlStringT_EmptyHash && slot != 0)
	{
		GameEffectAnimation* const effect = static_cast<GameEffectAnimation*>(slot->m_pEffect);
		if (effect != 0)
		{
			effect->AddAnimation(animation, flags);
			index = static_cast<int>(effect->m_streamCount) - 1;
		}
	}
	return index;
}

void GenericWeaponEffect::TriggerAnims(unsigned int)
{
	for (unsigned int i = 0; i < m_numAssets; ++i)
	{
		if (m_slots[i].m_kind == GenericWeaponEffectSlot::kKind_AnimTrigger)
		{
			GameEffectAnimation* const animation = static_cast<GameEffectAnimation*>(m_slots[i].m_pEffect);
			const int anim = m_slots[i].m_anim;
			if (animation != 0 && anim != -1)
			{
				animation->PlayAnimation(anim, m_slots[i].m_pSetup->m_loopingAnim != 0);
			}
		}
	}
}

void GenericWeaponEffect::StopAnims()
{
	for (unsigned int i = 0; i < m_numAssets; ++i)
	{
		if (m_slots[i].m_kind == GenericWeaponEffectSlot::kKind_AnimTrigger)
		{
			GameEffectAnimation* const effect = static_cast<GameEffectAnimation*>(m_slots[i].m_pEffect);
			if (effect != 0)
			{
				effect->StopAnimation();
			}
		}
	}
}

void GenericWeaponEffect::Update(const SlSimdMath::SlMatrix4& matrix)
{
	if (m_hasModel != 0)
	{
		SeInstanceTransformNode* const node = m_model.Get();
		SlSimdMath::CopyMatrix(node->m_local, matrix);
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
	}
}

void GenericWeaponEffect::Update(const SlSimdMath::SlVector4& position)
{
	if (m_hasModel == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4 matrix;
	matrix = g_SlMatrix4_Identity;
	matrix.row[3].X() = position.X();
	matrix.row[3].Y() = position.Y();
	matrix.row[3].Z() = position.Z();
	SeInstanceTransformNode* const node = m_model.Get();
	SlSimdMath::CopyMatrix(node->m_local, matrix);
	node->m_bLocalChanged = 1;
	node->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
	}
}

// whether a slot's setup column name has the hash (never the empty name's)
int GenericWeaponEffect_IsAssetHash(unsigned int hash, const GenericWeaponEffectSlot* slot)
{
	return hash != g_SlStringT_EmptyHash && slot != 0 && slot->m_pSetup->m_column.GetHash() == hash;
}

// FindAsset: once the effect has its model, the asset (0x18 bytes each) whose name hashes (FNV-1a, cached in it) to the one asked
// for; none otherwise. GenericWeaponEffect_CreateParticleSystem: a particle effect of the given kind under the node at the given
// scale, made through the weapon helpers.

GenericWeaponEffectSlot* GenericWeaponEffect::FindAsset(unsigned int hash)
{
	if (m_hasModel == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < m_numAssets; ++i)
	{
		if (m_slots[i].m_pSetup->m_column.GetHash() == hash)
		{
			return &m_slots[i];
		}
	}
	return 0;
}

// CreateModel: an animation effect (0x210 bytes, 16-byte aligned) with options 2 instances the
// model under the node; without an animation node it is deleted again and the result is
// none, otherwise the world's effects take it and it starts.

namespace
{
	GameEffectAnimation* CreateModel(unsigned int model, SePtr<SeInstanceNode> parent)
	{
		GameEffectAnimation* const effect = new (0x10) GameEffectAnimation();
		if (effect == 0)
		{
			return 0;
		}
		effect->m_options = GameEffectAnimation::kOption_KeepAlive;
		effect->Instance(model, parent.Get());
		if (effect->m_pRoot == 0)
		{
			delete effect;
			return 0;
		}
		RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
		effect->Start(0.0f);
		return effect;
	}
}

GameEffectParticleSystem* GenericWeaponEffect_CreateParticleSystem(unsigned int kind, SePtr<SeInstanceNode> parent, float scale)
{
	GameEffectParticleSystem* system = 0;
	WeaponHelpers::CreateParticleSystem(system, static_cast<GenHashTable_GameEffectHashes>(kind), parent, scale);
	return system;
}

void GenericWeaponEffect::StopParticleSystems()
{
	for (unsigned int i = 0; i < m_numAssets; ++i)
	{
		if (m_slots[i].m_kind == GenericWeaponEffectSlot::kKind_ParticleSystem)
		{
			GameEffectParticleSystem* const effect = static_cast<GameEffectParticleSystem*>(m_slots[i].m_pEffect);
			if (effect != 0)
			{
				ParticleSystemHelpers::SetActive(SePtr<SeInstanceParticleSystemNode >(effect->GetSystem()->Get()), 0);
			}
		}
	}
}

// The effect keeps sixteen effect slots (0x18 bytes each: two words, a node pointer, an id (-1 when free)
// and a word) and clears its own words after them. A slot going away first stops its effect, then drops
// the node. The slot class name is descriptive.
GenericWeaponEffectSlot::GenericWeaponEffectSlot()
{
	m_kind = kKind_None;
	m_pEffect = 0;
	m_node = 0;
	m_anim = -1;
	m_pSetup = 0;
}

// a weapon effect slot's scene node, counted
SePtr<SeGraphNode > GenericWeaponEffectSlot::GetNode() const
{
	return m_node;
}

// A vapour trail for a slot: when the parameters' node is a transform instance, the effects
// manager's vapour trail definition is instanced under it and the trail takes
// the parameters and starts; none otherwise.

SePtr<SeInstanceNodeVapourTrail> GenericWeaponEffect_CreateVapourTrail(const VapourTrailParams& params)
{
	SePtr<SeInstanceNodeVapourTrail> trail;
	if (static_cast<const SeNodeBase*>(params.m_pNode)->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
	{
		const SePtr<SeDefinitionNode> definition(
			static_cast<SeDefinitionNode*>(RaceHandler::m_pWorld->m_pEffectsManager->GetVapourTrailDefinition().Get()));
		if (definition.Get() != 0)
		{
			trail = SePtr<SeInstanceNodeVapourTrail>(static_cast<SeInstanceNodeVapourTrail*>(definition->Instance(0, params.m_pNode, 1).Get()));
			if (trail.Get() != 0)
			{
				trail->SetParams(params);
				trail->Start();
			}
		}
	}
	return trail;
}

// The slot kinds after the particle systems (2) are the vapour trail (3) and the locator node (4),
// named by CreateAsset's messages. GenericWeaponEffect_FindLocator: the locator node of the name
// under the model's root. SetVapourTrail / SetLocator: the slot becomes that kind with the node
// and its setup.

SePtr<SeGraphNode> GenericWeaponEffect_FindLocator(const char* name, SePtr<SeGraphNode> root)
{
	return SePtr<SeGraphNode>(root->FindNodeByName(name).Get());
}

void GenericWeaponEffectSlot::SetVapourTrail(SePtr<SeGraphNode> node, const void* setup)
{
	m_kind = kKind_PolyTrail;
	m_node = SePtr<SeGraphNode>(node.Get());
	m_pSetup = static_cast<WeaponFx::FxAsset*>(const_cast<void*>(setup));
}

void GenericWeaponEffectSlot::SetLocator(SePtr<SeGraphNode> node, const void* setup)
{
	m_kind = kKind_Locator;
	m_node = SePtr<SeGraphNode>(node.Get());
	m_pSetup = static_cast<WeaponFx::FxAsset*>(const_cast<void*>(setup));
}

// Stopping a used slot (a kind, an effect or node, and a setup): an effect of kind 1 is left to
// end in two seconds, a particle system (2) is stopped through the weapon helpers and a
// vapour trail (3) stops and fades over two seconds; then the slot is
// emptied (no effect or node, no animation, kind 0, no setup).

void GenericWeaponEffectSlot::Stop()
{
	const int kind = m_kind;
	GameEffect* const effect = m_pEffect;
	if (kind == kKind_None || (effect == 0 && m_node.Get() == 0) || m_pSetup == 0)
	{
		return;
	}
	switch (kind)
	{
	case kKind_Model:
		effect->m_linger = 2.0f;
		break;
	case kKind_ParticleSystem:
	{
		GameEffectParticleSystem* system = static_cast<GameEffectParticleSystem*>(effect);
		WeaponHelpers::StopParticleSystem(system);
		break;
	}
	case kKind_PolyTrail:
	{
		const SePtr<SeInstanceNodeVapourTrail> trail(static_cast<SeInstanceNodeVapourTrail*>(GetNode().Get()));
		trail->Stop();
		trail->m_lingerTime = 2.0f;
		break;
	}
	}
	m_pEffect = 0;
	m_node = 0;
	m_anim = -1;
	m_kind = kKind_None;
	m_pSetup = 0;
}

SePtr<SeGraphNode> GenericWeaponEffectSlot::GetSceneNode() const
{
	SePtr<SeGraphNode> node;
	const int kind = m_kind;
	GameEffect* const effect = m_pEffect;
	if (kind != kKind_None && (effect != 0 || m_node.Get() != 0) && m_pSetup != 0)
	{
		switch (kind)
		{
		case kKind_Model:
			node = static_cast<GameEffectAnimation*>(effect)->m_pRoot.Get();
			break;
		case kKind_ParticleSystem:
			node = SePtr<SeGraphNode>(static_cast<GameEffectParticleSystem*>(effect)->GetSystem()->Get());
			break;
		case kKind_PolyTrail:
			node = SePtr<SeGraphNode>(GetNode().Get());
			break;
		case kKind_Locator:
			node = SePtr<SeGraphNode>(GetNode().Get());
			break;
		}
	}
	return node;
}

// CreateAsset: one row of the weapon's effect sheet becomes a slot of the effect, by the row's type: a
// model (kind 1), a particle system (2), a poly trail (3, only when the caller gives trail parameters;
// it follows the parent with the row's material and texture, "(none)" meaning none), a locator node
// (4), an animation of the parent's model (5) or a trigger on the parent's animation (6). The slot is
// the next free one; no slot when the effect is full or nothing could be made.
GenericWeaponEffectSlot* GenericWeaponEffect::CreateAsset(WeaponFx::FxAsset* setup, SePtr<SeInstanceNode> parent,
	GenericWeaponEffectSlot* parentSlot, GenericWeaponEffect* effect, float scale, const VapourTrailParams* trailParams)
{
	GenericWeaponEffectSlot* slot = 0;
	const unsigned int type = setup->m_type;
	if (type == WeaponFx::AssetType_Model)
	{
		GameEffectAnimation* const model = CreateModel(setup->m_name.GetHash(), parent);
		if (model == 0)
		{
			SlDebugPrintfNoLevel("GenericWeaponEffect::CreateAsset - failed to create GameEffectAnimation.\n");
		}
		else
		{
			slot = effect->AllocAsset();
			if (slot != 0)
			{
				slot->m_kind = GenericWeaponEffectSlot::kKind_Model;
				slot->m_pEffect = model;
				slot->m_pSetup = setup;
			}
		}
	}
	else if (type == WeaponFx::AssetType_ParticleSystem)
	{
		GameEffectParticleSystem* const system = GenericWeaponEffect_CreateParticleSystem(setup->m_name.GetHash(), parent, scale);
		if (system != 0)
		{
			if (system->GetSystem()->Get() == 0)
			{
				SlDebugPrintfNoLevel("GenericWeaponEffect::CreateAsset - Invalid GameEffectParticleSystem. Failed to create system node.\n");
			}
			else
			{
				slot = effect->AllocAsset();
				if (slot != 0)
				{
					slot->m_kind = GenericWeaponEffectSlot::kKind_ParticleSystem;
					slot->m_pEffect = system;
					slot->m_pSetup = setup;
				}
			}
		}
	}
	else if (type == WeaponFx::AssetType_PolyTrail && trailParams != 0)
	{
		VapourTrailParams params(*trailParams);
		params.m_pNode = parent.Get();
		params.m_materialHash = setup->m_name.GetHash() == WeaponFx::FxInvalidId ? 0 : setup->m_name.GetHash();
		params.m_textureHash = setup->m_texture.GetHash() == WeaponFx::FxInvalidId ? 0 : setup->m_texture.GetHash();
		const SePtr<SeGraphNode> trail(GenericWeaponEffect_CreateVapourTrail(params).Get());
		if (trail.Get() == 0)
		{
			SlDebugPrintfNoLevel("GenericWeaponEffect::CreateAsset - failed to create SeInstanceNodeVapourTrail.\n");
		}
		else
		{
			slot = effect->AllocAsset();
			if (slot != 0)
			{
				slot->SetVapourTrail(trail, setup);
			}
		}
	}
	else if (type == WeaponFx::AssetType_Locator)
	{
		const SePtr<SeGraphNode> locator(GenericWeaponEffect_FindLocator(setup->m_name.AsChar(), SePtr<SeGraphNode>(parent.Get())).Get());
		if (locator.Get() == 0)
		{
			SlDebugPrintfNoLevel("GenericWeaponEffect::CreateAsset - failed to create locator node.\n");
		}
		else
		{
			slot = effect->AllocAsset();
			if (slot != 0)
			{
				slot->SetLocator(locator, setup);
			}
		}
	}
	else if (type == WeaponFx::AssetType_Animation)
	{
		const int animation = GenericWeaponEffect_AddAnimation(setup->m_name.GetHash(), parentSlot, static_cast<int>(setup->m_loopingAnim));
		if (animation != -1)
		{
			slot = effect->AllocAsset();
			if (slot != 0)
			{
				slot->m_kind = GenericWeaponEffectSlot::kKind_Animation;
				slot->m_pEffect = parentSlot->m_pEffect;
				slot->m_anim = animation;
				slot->m_pSetup = setup;
			}
		}
	}
	else if (type == WeaponFx::AssetType_AnimTrigger)
	{
		if (GenericWeaponEffect_IsAssetHash(setup->m_parent.GetHash(), parentSlot))
		{
			slot = effect->AllocAsset();
			if (slot != 0)
			{
				slot->m_kind = GenericWeaponEffectSlot::kKind_AnimTrigger;
				slot->m_pEffect = parentSlot->m_pEffect;
				slot->m_anim = parentSlot->m_anim;
				slot->m_pSetup = setup;
			}
		}
	}
	return slot;
}

// CreateAssetTree: the rows under a parent are made and each goes on to the rows under it, those with
// a node of their own (or an animation, which adds to the same model) hanging from it.
void GenericWeaponEffect_CreateAssetTree(std::vector<WeaponFx::FxAsset>& assets, unsigned int parentHash, SePtr<SeInstanceNode> parent,
	GenericWeaponEffectSlot* parentSlot, GenericWeaponEffect* effect, float scale, const VapourTrailParams* trailParams)
{
	for (unsigned int i = 0; i < assets.size(); ++i)
	{
		WeaponFx::FxAsset& asset = assets[i];
		if (asset.m_parent.GetHash() != parentHash)
		{
			continue;
		}
		GenericWeaponEffectSlot* const slot = GenericWeaponEffect::CreateAsset(&asset, parent, parentSlot, effect, scale, trailParams);
		if (slot == 0 || slot->m_kind == GenericWeaponEffectSlot::kKind_None || (slot->m_pEffect == 0 && slot->m_node.Get() == 0) || slot->m_pSetup == 0 || slot->m_kind == GenericWeaponEffectSlot::kKind_AnimTrigger)
		{
			continue;
		}
		const SePtr<SeGraphNode> node(slot->GetSceneNode().Get());
		if (node.Get() != 0 || slot->m_kind == GenericWeaponEffectSlot::kKind_Animation)
		{
			GenericWeaponEffect_CreateAssetTree(assets, asset.m_column.GetHash(), SePtr<SeInstanceNode>(static_cast<SeInstanceNode*>(node.Get())),
				slot, effect, scale, trailParams);
		}
	}
}

// Create: once, on a parent node and when the group has rows for the context, the effect gets its own
// transform node under the parent and keeps the rows. The rows under the root hang from that
// node; with an earlier effect, the rows under each of its rows hang from that row's slot and node;
// with entity nodes given, the rows under an entity's id hang from that entity.
// The overload for a weapon takes the group of the weapon's owner, and tells when nothing was made.

void GenericWeaponEffect::Create(SePtr<SeInstanceNode> parent, const WeaponFx::FxDefinitionGroup* group, unsigned int context, float scale,
	const VapourTrailParams* trailParams, GenericWeaponEffect* previous, SeInstanceNode* const* entities, const unsigned int* entityIds, unsigned int entityCount)
{
	if (parent.Get() == 0 || m_hasModel != 0)
	{
		return;
	}
	// the rows are not changed but for the hashes of their names, which they cache
	WeaponFx::FxDefinition* const definition = const_cast<WeaponFx::FxDefinition*>(group->GetDefinition(context));
	if (definition == 0 || definition->m_assets.size() == 0)
	{
		return;
	}
	m_model = SeCreateNode<SeInstanceTransformNode>();
	if (m_model.Get() == 0)
	{
		return;
	}
	parent->AddChildTail(SePtr<SeGraphNode>(m_model.Get()));
	m_pDefinition = definition;
	GenericWeaponEffect_CreateAssetTree(definition->m_assets, WeaponFx::FxRootId, SePtr<SeInstanceNode>(m_model.Get()), 0, this,
		scale, trailParams);
	if (previous != 0 && previous->m_pDefinition != 0)
	{
		std::vector<WeaponFx::FxAsset>& earlier = previous->m_pDefinition->m_assets;
		for (unsigned int i = 0; i < earlier.size(); ++i)
		{
			const unsigned int hash = earlier[i].m_column.GetHash();
			GenericWeaponEffectSlot* const slot = previous->FindAsset(hash);
			const SePtr<SeInstanceNode> node(slot != 0 ? SePtr<SeInstanceNode>(slot->GetSceneNode()) : SePtr<SeInstanceNode>(SePtr<SeGraphNode>()));
			GenericWeaponEffect_CreateAssetTree(definition->m_assets, hash, node, slot, this, scale, trailParams);
		}
	}
	if (entities != 0 && entityIds != 0 && entityCount != 0)
	{
		for (unsigned int i = 0; i < entityCount; ++i)
		{
			if (entities[i] != 0)
			{
				GenericWeaponEffect_CreateAssetTree(definition->m_assets, entityIds[i], SePtr<SeInstanceNode>(entities[i]), 0, this, scale, trailParams);
			}
		}
	}
	m_hasModel = 1;
}

void GenericWeaponEffect::Create(SePtr<SeInstanceNode> parent, const WeaponObject& weapon, unsigned int context, float scale)
{
	Racer* const owner = weapon.m_pOwnerRacer;
	if (owner == 0)
	{
		return;
	}
	const WeaponFx::FxDefinitionGroup* const group = WeaponFx::GetDefinitionGroupForRacer(*owner, weapon.GetFxDefinitionType());
	if (group == 0)
	{
		return;
	}
	Create(parent, group, context, scale, 0, 0, 0, 0, 0);
	if (m_hasModel == 0)
	{
		SlDebugPrintfNoLevel("WARNING : failed to create weapon FX for racer=\"%s\" with context=\"%u\"\n",
			owner->m_pRacerInfo != 0 ? owner->m_pRacerInfo->m_pDisplayName : "unknown", context);
	}
}

// Destroy: with a model, the particle system slots stop first and then every other slot, the
// slots are forgotten, the model node leaves the graph (RemoveFromGraph(1)) and is let
// go, and the effect has no model or extra node. The destructor destroys, lets
// the model reference go and destroys the sixteen slots (last first, as the array's destructor).
void GenericWeaponEffect::Destroy()
{
	if (m_hasModel == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_numAssets; ++i)
	{
		if (m_slots[i].m_kind == GenericWeaponEffectSlot::kKind_ParticleSystem)
		{
			m_slots[i].Stop();
		}
	}
	for (unsigned int i = 0; i < m_numAssets; ++i)
	{
		if (m_slots[i].m_kind != GenericWeaponEffectSlot::kKind_ParticleSystem)
		{
			m_slots[i].Stop();
		}
	}
	m_numAssets = 0;
	m_model->RemoveFromGraph(1);
	SeNodeRelease::Release(m_model);
	m_pDefinition = 0;
	m_hasModel = 0;
}

GenericWeaponEffectSlot::~GenericWeaponEffectSlot()
{
	Stop();
}

GenericWeaponEffect::~GenericWeaponEffect()
{
	Destroy();
}

GenericWeaponEffect::GenericWeaponEffect()
{
	m_numAssets = 0;
	m_hasModel = 0;
	m_pDefinition = 0;
}
