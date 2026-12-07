// The effect played when a racer changes vehicle. Members: the racer (the GameEffect base), its
// RacerInfo, the transform model's node, eight animation streams of the model (six named by the
// RacerInfo, one per change), three particle systems, the racer's transform locator of each
// vehicle (car, boat, plane, ...), the vehicle being changed to (-1 when none) and the locator's
// position in the racer's space. While a change runs the model and the particle systems are
// placed at that position (no rotation) and their world transforms updated.
#include "GameEffectTransform.h"
#include "Libraries/Race/Source/ManagedParticleSystem.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

SeGraphNode* GameEffectTransform_FindAnimationStream(SeGraphNode* node, const char* name);
void GameEffectTransform_StopAnimationStreams(SeGraphNode* node);

// Every animation stream among a node, its siblings and all their children is stopped.
void GameEffectTransform_StopAnimationStreams(SeGraphNode* node)
{
	do
	{
		if (node->IsA(SeInstanceAnimationStreamNode::m_SE_RTTI))
		{
			node->OnStopTrigger();
		}
		SeGraphNode* const child = node->m_pFirstChild.Get();
		if (child != 0)
		{
			GameEffectTransform_StopAnimationStreams(child);
		}
		node = node->m_pNextSibling.Get();
	} while (node != 0);
}

// The first animation stream of this name among a node, its children and its siblings.
SeGraphNode* GameEffectTransform_FindAnimationStream(SeGraphNode* node, const char* name)
{
	if (node->IsA(SeInstanceAnimationStreamNode::m_SE_RTTI)
		&& strstr(node->GetName(), name) != 0)
	{
		return node;
	}
	SeGraphNode* const child = node->m_pFirstChild.Get();
	if (child != 0)
	{
		SeGraphNode* const found = GameEffectTransform_FindAnimationStream(child, name);
		if (found != 0)
		{
			return found;
		}
	}
	SeGraphNode* const sibling = node->m_pNextSibling.Get();
	if (sibling != 0)
	{
		SeGraphNode* const found = GameEffectTransform_FindAnimationStream(sibling, name);
		if (found != 0)
		{
			return found;
		}
	}
	return 0;
}

void GameEffectTransform::Render(unsigned int)
{
}

void GameEffectTransform::Stop()
{
}

// 0x00697CA0 folded on PC with GameEffectAllStar::Start
void GameEffectTransform::Start(float delay)
{
	GameEffect::Start(delay);
}

void GameEffectTransform::Destroy()
{
	for (unsigned int i = 0; i < 3; ++i)
	{
		if (m_particles[i].Get() != 0)
		{
			m_particles[i]->RemoveFromGraph(1);
			m_particles[i] = 0;
		}
	}
	if (m_pModel.Get() != 0)
	{
		m_pModel->RemoveFromGraph(1);
		m_pModel = 0;
	}
	for (unsigned int i = 0; i < 8; ++i)
	{
		m_animated[i] = 0;
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_locators[i] = 0;
	}
}

// the change to a vehicle: the model shows and the vehicle's animation stream is triggered (not
// looped), the particle systems fire, and the racer's locator of that vehicle gives the position
void GameEffectTransform::TriggerTransformEffect(int vehicle)
{
	SeInstanceTransformNode* const model = m_pModel.Get();
	if (model != 0 && m_animated[vehicle].Get() != 0)
	{
		model->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
		m_animated[vehicle]->OnTrigger();
		m_animated[vehicle]->m_playLooped = 0;
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		ParticleSystemHelpers::Trigger(SePtr<SeInstanceParticleSystemNode >(m_particles[i].Get()));
		ParticleSystemHelpers::SetActive(SePtr<SeInstanceParticleSystemNode >(m_particles[i].Get()), 1);
	}
	Racer* const racer = m_pRacer;
	m_vehicle = -1;
	if (racer == 0)
	{
		return;
	}
	const int type = racer->m_driveMode;
	const SeInstanceTransformNode* const locator = m_locators[type].Get();
	if (locator == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	SlVector4& position = m_position;
	position = locator->m_world.row[3];
	InverseTransformPoint(position, racer->GetEntity(::eVehicleType_Current)->m_world).Store(position);
	m_vehicle = type;
}

int GameEffectTransform::Update(float)
{
	SeInstanceTransformNode* const model = m_pModel.Get();
	if ((model == 0 && m_particles[0].Get() == 0) || m_vehicle == -1)
	{
		return 0;
	}
	using namespace SlSimdMath;
	SlMatrix4R matrix;
	SlVec(cXAxis).Store(matrix.row[0]);
	SlVec(cYAxis).Store(matrix.row[1]);
	SlVec(cZAxis).Store(matrix.row[2]);
	SlVec(m_position).Store(matrix.row[3]);
	if (model != 0)
	{
		SlSimdMath::CopyMatrix(model->m_local, matrix.AsMatrix4());
		model->m_bLocalChanged = 1;
		model->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(model->m_initialMatrix, model->m_local);
		}
		model->OnUpdateWorldTransform();
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		SeInstanceParticleSystemNode* const system = m_particles[i].Get();
		if (system != 0)
		{
			SlSimdMath::CopyMatrix(system->m_local, matrix.AsMatrix4());
			system->m_bLocalChanged = 1;
			system->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(system->m_initialMatrix, system->m_local);
			}
			system->OnUpdateWorldTransform();
		}
	}
	return 0;
}

GameEffectTransform::GameEffectTransform(RacerInfo* racer) : m_pRacerInfo(racer)
{
	m_kind = kKind_Transform;
}

GameEffectTransform::~GameEffectTransform()
{
}

// The effect set up for the racer: the transform model instanced under the racer's node (no
// rotation, hidden) with its animation streams stopped, and the stream of each change the
// RacerInfo names ("(none)" for none) kept; the three particle systems instanced, added to the
// racer's node and switched off; the racer's locator node of each vehicle kept. No change runs.
void GameEffectTransform::Init()
{
	RacerInfo* const info = m_pRacerInfo;
	const SePtr<SeDefinitionEntityNode > definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(info->m_pTransformMeshEffectObject);
	if (definition.Get() != 0)
	{
		m_pModel = SePtr<SeInstanceTransformNode>(definition->Instance(0, m_pRacer->GetNode().Get(), 1));
		SeInstanceTransformNode* const model = m_pModel.Get();
		if (model != 0)
		{
			SlSimdMath::SlMat::IdentityRows().Store(model->m_local);
			model->m_bLocalChanged = 1;
			model->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(model->m_initialMatrix, model->m_local);
			}
			SeInstanceTransformNode* const shown = m_pModel.Get();
			shown->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
			GameEffectTransform_StopAnimationStreams(m_pModel.Get());
			if (strcmp(m_pRacerInfo->m_pCarToPlaneEffect, "(none)") != 0)
			{
				m_animated[3] = static_cast<SeInstanceAnimationStreamNode*>(
					GameEffectTransform_FindAnimationStream(m_pModel.Get(), m_pRacerInfo->m_pCarToPlaneEffect));
			}
			if (strcmp(m_pRacerInfo->m_pPlaneToBoatEffect, "(none)") != 0)
			{
				m_animated[4] = static_cast<SeInstanceAnimationStreamNode*>(
					GameEffectTransform_FindAnimationStream(m_pModel.Get(), m_pRacerInfo->m_pPlaneToBoatEffect));
			}
			if (strcmp(m_pRacerInfo->m_pBoatToCarEffect, "(none)") != 0)
			{
				m_animated[5] = static_cast<SeInstanceAnimationStreamNode*>(
					GameEffectTransform_FindAnimationStream(m_pModel.Get(), m_pRacerInfo->m_pBoatToCarEffect));
			}
			if (strcmp(m_pRacerInfo->m_pCarToBoatEffect, "(none)") != 0)
			{
				m_animated[0] = static_cast<SeInstanceAnimationStreamNode*>(
					GameEffectTransform_FindAnimationStream(m_pModel.Get(), m_pRacerInfo->m_pCarToBoatEffect));
			}
			if (strcmp(m_pRacerInfo->m_pBoatToPlaneEffect, "(none)") != 0)
			{
				m_animated[1] = static_cast<SeInstanceAnimationStreamNode*>(
					GameEffectTransform_FindAnimationStream(m_pModel.Get(), m_pRacerInfo->m_pBoatToPlaneEffect));
			}
			if (strcmp(m_pRacerInfo->m_pPlaneToCarEffect, "(none)") != 0)
			{
				m_animated[2] = static_cast<SeInstanceAnimationStreamNode*>(
					GameEffectTransform_FindAnimationStream(m_pModel.Get(), m_pRacerInfo->m_pPlaneToCarEffect));
			}
		}
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		const SePtr<SeDefinitionNode > particleDefinition = SeParticleManager::ms_pSE_RTTI_SINGLETON->FindDefinition(m_pRacerInfo->m_pTransformParticleEffectObjects[i]);
		if (particleDefinition.Get() != 0)
		{
			const SePtr<SeInstanceNode > instance = particleDefinition->Instance(0, 0, 1);
			m_particles[i] = static_cast<SeInstanceParticleSystemNode*>(instance.Get());
			m_pRacer->GetNode()->AddChildTail(SePtr<SeGraphNode >(instance.Get()));
			ParticleSystemHelpers::SetActive(m_particles[i], 0);
		}
	}
	if (m_pRacer != 0)
	{
		for (unsigned int i = 0; i < 4; ++i)
		{
			m_locators[i].Release();
			const SePtr<SeInstanceTransformNode > entity(m_pRacer->GetEntity(static_cast<::eVehicleTypes>(i)));
			if (entity.Get() != 0)
			{
				const SePtr<SeGraphNode > node = entity->FindNodeByName(m_pRacerInfo->m_pTransformEffectLocator);
				if (node.Get() != 0 && node->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
				{
					m_locators[i] = node;
				}
			}
		}
	}
	m_vehicle = -1;
	SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(m_position);
}
