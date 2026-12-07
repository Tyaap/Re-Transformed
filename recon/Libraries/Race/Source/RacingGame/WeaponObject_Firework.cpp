#include "GameEffectParticleSystem.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "WeaponObject.h"
#include "WeaponObject_Firework.h"
#include "GameEffectsManager.inl"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/World.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SeRender/Common/SeEntity.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "WeaponHelpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class GameEffectAnimation;

void WeaponObject_Firework::UpdateEffect(GameEffectAnimation*, WeaponObject*)
{
	if (m_pParticles == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4 matrix = m_pRocketNode->m_world;
	matrix.row[3].W() = 1.0f;
	m_pParticles->SetParticleSystemWorldTransform(matrix, 0);
}

// EndEffect: the trail particles stop and are let go, the rocket node is let go
// and the vapour trail stops, lingers for two seconds and is let go.
void WeaponObject_Firework::EndEffect(GameEffectAnimation*, int)
{
	if (m_pParticles != 0)
	{
		m_pParticles->Stop();
	}
	m_pParticles = 0;
	m_pRocketNode = static_cast<SeInstanceTransformNode*>(0);
	if (m_pVapourTrail != 0)
	{
		m_pVapourTrail->Stop();
		m_pVapourTrail->m_lingerTime = 2.0f;
		m_pVapourTrail = static_cast<SeInstanceNodeVapourTrail*>(0);
	}
}

SePtr<SeNodeBase > WeaponObject::GetSceneNode(int index) const
{
	return m_sceneNodes[index];
}

// The firework's destructor: its vapour trail and rocket nodes are let go before the mine's.
// The firework starts with no particles, rocket node or vapour trail (the two nodes reset after
// construction as well).
WeaponObject_Firework::WeaponObject_Firework()
{
	m_pParticles = 0;
	m_pRocketNode = 0;
	m_pVapourTrail = 0;
}

WeaponObject_Firework::~WeaponObject_Firework()
{
}

float g_WeaponObject_Firework_TrailStartValue = 0.25f;   // 0x00B94C28 the start value
float g_WeaponObject_Firework_TrailFadeTime = 5.0f;   // 0x00B94C2C the fade time
float g_WeaponObject_Firework_TrailParam30 = 0.75f;   // 0x00B94C30 the node's +0x30
float g_WeaponObject_Firework_TrailParam3C = 0.25f;   // 0x00B94C34 the node's +0x3C
float g_WeaponObject_Firework_TrailWidthScale = 1.0f;   // 0x00B94C38 the width scale

// A vapour trail attached to the entity at no offset: width, colour, fade and material set, mode 2
// and started. The out pointer is cleared first; no world or no definition leaves it so.
void WeaponObject_Firework::SetupTrail(SeInstanceEntityNode* entity, const char* material, const char*, SePtr<SeInstanceNodeVapourTrail>& trail, float width)
{
	trail = static_cast<SeInstanceNodeVapourTrail*>(0);
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	const SePtr<SeDefinitionNodeVapourTrail> definition(
		static_cast<SeDefinitionNodeVapourTrail*>(RaceHandler::m_pWorld->m_pEffectsManager->GetVapourTrailDefinition().Get()));
	if (definition.Get() == 0)
	{
		return;
	}
	const SePtr<SeInstanceNodeVapourTrail> instance(static_cast<SeInstanceNodeVapourTrail*>(definition->Instance(0, entity, 1).Get()));
	SeInstanceNodeVapourTrail* const node = instance.Get();
	if (node != 0)
	{
		SlSimdMath::SlVector4 offset;
		SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(offset);
		node->Attach(entity, offset);
		const float scaled = g_WeaponObject_Firework_TrailWidthScale * width;
		node->m_segmentLength = scaled * 0.5f;
		node->m_trailParam3C = g_WeaponObject_Firework_TrailParam3C;
		node->m_colour = SlColourStatic<SlColourRGBA>::ORANGE.m_packed;
		node->m_trailParam30 = g_WeaponObject_Firework_TrailParam30;
		trail = instance;
		trail->m_fadeTime = g_WeaponObject_Firework_TrailFadeTime;
		trail->SetMaterial(material);
		trail->m_mode = 2;
		trail->Start(g_WeaponObject_Firework_TrailStartValue);
	}
}

// AddEffects: the rocket is the weapon's first scene node, placed (unrotated) at the weapon and its world transforms
// updated, or the node's firework locator when it has one; the sparks are made under the weapons' effects node and
// put at the rocket, and the trail is set up behind the rocket.
void WeaponObject_Firework::AddEffects(const WeaponLaunchProperties&)
{
	using namespace SlSimdMath;
	WeaponObject* const weapon = m_pWeapon;
	{
		const SePtr<SeNodeBase> node = weapon->GetSceneNode(0);
		m_pRocketNode = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(node.Get()));
	}
	if (m_pRocketNode.Get() != 0)
	{
		if (weapon != 0)
		{
			m_pRocketNode.Get()->m_local.row[0] = g_SlMatrix4_Identity.row[0];
			m_pRocketNode.Get()->m_local.row[1] = g_SlMatrix4_Identity.row[1];
			m_pRocketNode.Get()->m_local.row[2] = g_SlMatrix4_Identity.row[2];
			SeInstanceTransformNode* const node = m_pRocketNode.Get();
			node->m_local.row[3] = weapon->m_position;
			node->m_bLocalChanged = 1;
			node->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(m_pRocketNode.Get()->m_initialMatrix, m_pRocketNode.Get()->m_local);
			}
			m_pRocketNode->TraverseUpdateWorldTransforms(false);
		}
		const SePtr<SeInstanceTransformNode> locator(m_pRocketNode->FindNodeByName("se_locator_firework_loc"));
		if (locator.Get() != 0 && locator->DerivesFrom(SeInstanceNode::m_SE_RTTI))
		{
			m_pRocketNode = SePtr<SeInstanceTransformNode>(locator.Get());
		}
	}
	const SePtr<SeInstanceNode> effects(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
	if (effects.Get() != 0)
	{
		WeaponHelpers::CreateParticleSystem(m_pParticles, GameEffectHash_FireworkTRAIL_01, effects, weapon->m_age);
		if (m_pParticles != 0 && m_pParticles->IsValid())
		{
			const SlMatrix4& rocket = m_pRocketNode->m_world;
			SlMatrix4 world;
			SlMat(SlVec(rocket.row[0]), SlVec(rocket.row[1]), SlVec(rocket.row[2]), SlVec(rocket.row[3])).Store(world);
			world.row[3].W() = 1.0f;
			m_pParticles->SetParticleSystemWorldTransform(world, 1);
		}
	}
	if (m_pVapourTrail.Get() == 0 && m_pRocketNode.Get() != 0)
	{
		SetupTrail(static_cast<SeInstanceEntityNode*>(m_pRocketNode.Get()),
			"materials/genericfx/slipstream_constant.dae:slipstream_constant.material",
			"assets/default/genericfx/sourceimages/homingtrail_a_diff.tga.texture",
			m_pVapourTrail, weapon->m_modelScale);
	}
}
