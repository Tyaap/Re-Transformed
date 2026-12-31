#include "Driver.h"
#include "Animator.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "DriverManager.h"
#include "Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeResource/Common/SeFile.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "GenHashTable_AnimationHashes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "AnimationManager.h"
#include "GameConfig.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeRender/Common/SeEntityManager.h"
#include "SeRender/Common/SeEntity.h"
#include "GameManager.h"
#include "SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "VehicleModel.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>

int g_DriverNodeCount;  // 0x00C49AC8

// drops the animator node and the bone
HeadTrackingProcNode::~HeadTrackingProcNode()
{
	m_animatorNode = static_cast<SeInstanceAnimatorNode*>(0);
	m_boneIndex = -1;
}

void HeadTrackingProcNode::SetTarget(SlSimdMath::SlVector4& target)
{
	m_target = target;
}

HeadTrackingProcNode* Driver::GetHeadTrackingProcNode()
{
	return &GetDriverModelInfo()->m_headTracking;
}

void Driver::SetAnimParams(void* params)
{
	for (int i = 0; i < 4; ++i)
	{
		m_models[i].m_animator.SetAnimParams(params);
	}
	m_altModel.m_animator.SetAnimParams(params);
}

void Driver::UpdateAnimations()
{
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_models[i].m_animator.Update(frameTime);
	}
	m_altModel.m_animator.Update(frameTime);
}

// the slot of the racer's current vehicle type (the car one without a racer)
DriverModelInfo* Driver::GetDriverModelInfo()
{
	int type = 0;
	if (m_pRacer != 0)
	{
		type = m_pRacer->GetVehicleModelType();
	}
	return &m_models[type];
}

void HeadTrackingProcNode::SetActive(bool active)
{
	m_active = active;
}

void HeadTrackingProcNode::SetNewTarget()
{
	m_hasTarget = 1;
}

bool HeadTrackingProcNode::IsTargetInRange(const SlSimdMath::SlVector4& target)
{
	const SlSimdMath::SlVector4 local = SlSimdMath::TransformPoint(SlSimdMath::SlVec(target), m_localSpace);
	const float x = local.X();
	const float y = local.Y();
	const float z = local.Z();
	if (!(fabsf(atan2f(x, z)) < m_yawLimit))
	{
		return false;
	}
	const float across = sqrtf(x * x + z * z);
	return fabsf(-atan2f(y, across)) < m_pitchLimit;
}

void SlMatrix4_PreRotateX(SlSimdMath::SlMatrix4* matrix, float angle)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	Multiply(SlMat(SlVec(cXAxis), SlVec(0.0f, c, s, 0.0f), SlVec(0.0f, -s, c, 0.0f), SlVec(cWAxis)), *matrix).Store(*matrix);
}

// A matrix turned about the y axis (the rotation applied before it: the x and z rows mix, the y and position rows stay).
void SlMatrix4_PreRotateY(SlSimdMath::SlMatrix4* matrix, float angle)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	Multiply(SlMat(SlVec(c, 0.0f, -s, 0.0f), SlVec(cYAxis), SlVec(s, 0.0f, c, 0.0f), SlVec(cWAxis)), *matrix).Store(*matrix);
}

// the animator of the current slot, when the slot has a model
Animator* Driver::GetMyAnimator()
{
	DriverModelInfo* const slot = GetDriverModelInfo();
	if (slot == 0 || slot->m_model.Get() == 0)
	{
		return 0;
	}
	return &slot->m_animator;
}

SeInstanceNode* Driver::GetDriverModel()
{
	return GetDriverModelInfo()->m_model.Get();
}

SeInstanceNode* Driver::GetAltDriverModel()
{
	return m_altModel.m_model.Get();
}

void Driver::SetDefaultAnimation()
{
	if (GetMyAnimator() != 0)
	{
		GetMyAnimator()->Reset();
		GetMyAnimator()->RequestAnimState(HASH_AnimStateDriving, true, false);
	}
	if (m_altModel.m_model.Get() != 0)
	{
		m_altModel.m_animator.Reset();
		m_altModel.m_animator.RequestAnimState(HASH_AnimStateDriving, true, false);
	}
}

void Driver::RemoveFromWorld()
{
	for (int i = 0; i < 4; ++i)
	{
		if (m_models[i].m_model.Get() != 0)
		{
			SlDebugPrintfNoLevel("Driver::RemoveFromWorld() %s\n", m_models[i].m_model.Get()->GetShortName());
			m_models[i].m_model.Get()->RemoveFromGraph(1);
		}
	}
	if (m_altModel.m_model.Get() != 0)
	{
		m_altModel.m_model->RemoveFromGraph(1);
	}
	if (m_pExtraNode.Get() != 0)
	{
		m_pExtraNode->RemoveFromGraph(1);
	}
}

void Driver::RequestAnimation(GenHashTable_AnimationHashes state)
{
	Animator* const animator = GetMyAnimator();
	if (state != HASH_AnimStateUnknown)
	{
		if (animator != 0)
		{
			animator->RequestAnimState(state, false, true);
		}
		if (m_altModel.m_model.Get() != 0)
		{
			m_altModel.m_animator.RequestAnimState(state, false, true);
		}
	}
	UpdateAnimations();
}

unsigned char HeadTrackingProcNode::IsCapable()
{
	return m_boneIndex >= 0 && m_animatorNode.Get() != 0;
}

void Driver::Destroy()
{
	RemoveFromWorld();
	m_pExtraNode = static_cast<SeGraphNode*>(0);
	for (int i = 0; i < 4; ++i)
	{
		m_models[i].m_animator.Destroy();
	}
	m_altModel.m_animator.Destroy();
	SeNodeRelease::Release(m_pFile);
	for (int i = 0; i < 4; ++i)
	{
		DriverModelInfo* const slot = &m_models[i];
		SeNodeRelease::Release(slot->m_model);
		slot->m_pEntity = 0;
	}
	SeNodeRelease::Release(m_altModel.m_model);
	m_altModel.m_pEntity = 0;
}

Driver::~Driver()
{
	Destroy();
}

void Driver::SynchronisedUpdate()
{
}

void Driver::OnUpdateNodeTransform()
{
}

void Driver::Update(float)
{
}

void Driver::OnPreIntegrate(float)
{
}

// shows the driver models and / or the alternate driver (bit 1 clear)
void Driver::Enable(unsigned int models, unsigned int alternate)
{
	if (models != 0)
	{
		for (unsigned int i = 0; i < 4; ++i)
		{
			SeNodeBase* const model = m_models[i].m_model.Get();
			if (model != 0)
			{
				model->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
			}
		}
	}
	if (alternate != 0)
	{
		SeNodeBase* const model = m_altModel.m_model.Get();
		if (model != 0)
		{
			model->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
			m_altModel.m_animator.Reset();
			m_altModel.m_animator.RequestAnimState(HASH_AnimStateDriving, true, false);
		}
	}
}

// hides the driver models and / or the alternate driver (bit 1 set)
void Driver::Disable(unsigned int models, unsigned int alternate)
{
	if (models != 0)
	{
		for (unsigned int i = 0; i < 4; ++i)
		{
			SeNodeBase* const model = m_models[i].m_model.Get();
			if (model != 0)
			{
				model->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
			}
		}
	}
	if (alternate != 0)
	{
		SeNodeBase* const model = m_altModel.m_model.Get();
		if (model != 0)
		{
			model->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
			m_altModel.m_animator.Reset();
			m_altModel.m_animator.RequestAnimState(HASH_AnimStateDriving, true, false);
		}
	}
}

void Driver::AddToWorld(eVehicleTypes type, SeInstanceNode* entity, SeInstanceNode* parentNode)
{
	SeGraphNode* parent = parentNode;
	DriverModelInfo* const slot = &m_models[static_cast<int>(type)];
	SeInstanceTransformNode* const model = slot->m_model.Get();
	if (model != 0)
	{
		if (model->GetParent() == 0 && entity != 0)
		{
			SlDebugPrintfNoLevel("VehicleModel::AddToWorld()%s -> %s\n", model->GetShortName(), entity->GetShortName());
			slot->m_pEntity = entity;
			if (parent == 0)
			{
				parent = entity;
			}
			if (slot->m_model.Get() != 0)
			{
				parent->AddChildTail(SePtr<SeGraphNode>(slot->m_model.Get()));
				SeGraphNode* shown = m_pExtraNode.Get();
				if (shown == 0)
				{
					shown = slot->m_model.Get();
				}
				else
				{
					parent->AddChildTail(SePtr<SeGraphNode>(shown));
					shown = m_pExtraNode.Get();
				}
				shown->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
			}
		}
	}
	if (m_altModel.m_pEntity != 0 || m_altModel.m_model.Get() == 0 || m_pRacer == 0)
	{
		return;
	}
	Racer* const racer = m_pRacer;
	if (racer->GetNode().Get() == 0)
	{
		return;
	}
	SlDebugPrintfNoLevel("VehicleModel::AddToWorld()%s -> %s\n", m_altModel.m_model.Get()->GetShortName(), racer->GetNode().Get()->GetShortName());
	m_altModel.m_pEntity = racer->GetNode().Get();
	racer->GetNode().Get()->AddChildTail(SePtr<SeGraphNode>(m_altModel.m_model.Get()));
	SeNodeBase* const real = m_altModel.m_model.Get();
	real->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
}

void Driver::SwitchVehicle(eVehicleTypes type)
{
	const int previous = m_pRacer->GetPreviousVehicle();
	SeInstanceTransformNode* const entity = m_pRacer->GetEntity(type);
	Animator* const vehicleAnimator = m_pRacer->GetVehicleAnimator();
	SeGraphNode* const parent = m_pRacer->GetVehicleModel(type)->m_pBodyNode.Get();
	if (entity == 0)
	{
		return;
	}
	SeInstanceTransformNode* const oldModel = m_models[previous].m_model.Get();
	if (oldModel != 0)
	{
		SlDebugPrintfNoLevel("Driver::RemoveFromWorld() %s\n", oldModel->GetShortName());
		oldModel->RemoveFromGraph(0);
		SeNodeBase* const hidden = m_models[previous].m_model.Get();
		hidden->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	if (m_pExtraNode.Get() != 0)
	{
		m_pExtraNode->RemoveFromGraph(0);
		SeNodeBase* const hidden = m_pExtraNode.Get();
		hidden->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	AddToWorld(type, entity, static_cast<SeInstanceNode*>(parent));
	if (vehicleAnimator != 0)
	{
		m_models[previous].m_animator.RequestAnimState(HASH_AnimStateDriving, true, false);
		m_models[previous].m_animator.SetEnabled(0);
		DriverModelInfo* const slot = &m_models[static_cast<int>(type)];
		slot->m_animator.m_pVehicleAnimator = vehicleAnimator;
		slot->m_animator.RequestAnimState(HASH_AnimStateDriving, true, false);
		slot->m_animator.SetEnabled(1);
	}
}

// The animator whose bone is turned towards the target (the head node is taken and dropped unused).
inline void HeadTrackingProcNode::Init(SePtr<SeInstanceTransformNode>, SePtr<SeInstanceAnimatorNode> animator, const char* bone)
{
	m_boneIndex = -1;
	m_animatorNode = animator;
	if (m_animatorNode.Get() != 0)
	{
		m_boneIndex = m_animatorNode->GetJointIndexFromName(bone);
	}
}

HeadTrackingProcNode::HeadTrackingProcNode()
{
	m_animatorNode = static_cast<SeInstanceAnimatorNode*>(0);
	m_pitch = 0.0f;
	m_yaw = 0.0f;
	m_boneIndex = -1;
	m_pitchRate = 1.0f;
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(m_target);
	m_yawRate = 1.0f;
	m_active = 0;
	m_hasTarget = 0;
	m_pitchLimit = kQuarterPi;
	m_unknown30 = -1.0f;
	m_yawLimit = 80.0f * kDegreesToRadians;
	m_blendWeight = 0.0f;
	m_blendRate = 0.1f;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(m_localSpace.row[0]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(m_localSpace.row[1]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(m_localSpace.row[2]);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(m_localSpace.row[3]);
}

DriverModelInfo::DriverModelInfo()
{
}

DriverModelInfo::~DriverModelInfo()
{
}

void Driver::InitHeadTracking(const char* bone)
{
	for (int i = 0; i < 4; ++i)
	{
		DriverModelInfo* const slot = &m_models[i];
		if (slot->m_model.Get() == 0)
		{
			continue;
		}
		const SePtr<SeGraphNode> animator(slot->m_model->FindFirstDecendantThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI).Get());
		if (animator.Get() == 0)
		{
			continue;
		}
		// the bone's node is looked for under the model, not under the animator
		SePtr<SeInstanceTransformNode> head;
		const SePtr<SeGraphNode> node(slot->m_model->FindFirstDecendantByPartialName(bone).Get());
		if (node.Get() != 0 && node->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
		{
			head = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(node.Get()));
		}
		slot->m_headTracking.Init(head, SePtr<SeInstanceAnimatorNode>(static_cast<SeInstanceAnimatorNode*>(animator.Get())), bone);
	}
}

// the driver model of a vehicle slot from a scene, a model and an animation set
// name. A slot that already holds the same entity ("<scene>.mb:se_entity_<model>.model") shares its
// model; otherwise the first root entity definition of the character file whose short name (after the
// last '|', '\' or '/') holds the entity and the scene names is instanced (named after the file plus a
// running number) and its "se_entity_<model>_skeleton.model" node hidden. Unless the game manager says
// otherwise, the dynamic LODs of every entity in the model are turned off. The slot then keeps the
// model, the entity name and the model name and its animator runs the "driver" animations of the set.
// The path argument is only copied (lower case) and dropped.
void Driver::CreateDriverModel(eVehicleTypes type, SlStringT<char>& path, const char* scene, const char* model, const char* animations, RacerAnimParams* params)
{
	const int kind = static_cast<int>(type);
	SePtr<SeInstanceTransformNode> node;
	SlStringT<char> lowered(path);
	lowered.SetToLower();
	char sceneFile[256];
	char entityName[256];
	char skeletonName[256];
	sprintf(sceneFile, "%s.mb", scene);
	sprintf(entityName, "%s.mb:se_entity_%s.model", scene, model);
	sprintf(skeletonName, "se_entity_%s_skeleton.model", model);
	DriverModelInfo* const slot = &m_models[kind];
	for (int i = 0; i < 4; ++i)
	{
		DriverModelInfo* const other = &m_models[i];
		if (other->m_entityName == entityName && other->m_model.Get() != 0)
		{
			slot->m_modelName = model;
			slot->m_entityName = entityName;
			slot->m_model = other->m_model;
			node = slot->m_model;
			break;
		}
	}
	if (node.Get() == 0)
	{
		for (unsigned int i = 0; i < static_cast<unsigned int>(InterlockedExchangeAdd(&m_pFile->m_definitions.m_count, 0)); ++i)
		{
			SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(m_pFile->m_definitions.m_ppItems[i]);
			if (definition->DerivesFrom("SeDefinitionEntityNode") == 0)
			{
				continue;
			}
			if (definition->GetParent() != 0)
			{
				continue;
			}
			const char* const name = definition->GetShortName();
			if (strstr(name, entityName) == 0 || strstr(name, sceneFile) == 0)
			{
				continue;
			}
			const int number = g_DriverNodeCount++;
			const char* fileName = m_pFile->GetName();
			char instanceName[64];
			sprintf_s(instanceName, sizeof(instanceName), "%s%X", fileName, number);
			node = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(definition->Instance(instanceName, 0, 1).Get()));
			const SePtr<SeGraphNode> skeleton(node->FindFirstDecendantByPartialName(skeletonName).Get());
			if (skeleton.Get() != 0)
			{
				skeleton->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
			}
			if (node.Get() == 0)
			{
				return;
			}
			break;
		}
		if (node.Get() == 0)
		{
			return;
		}
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_dynamicLods == 0)
	{
		Se_TPointerArray<SeGraphNode> entities;
		SeGraphNodeFindVisitor visitor = { &entities };
		node->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
		for (unsigned int i = 0; i < entities.GetSize(); ++i)
		{
			static_cast<SeInstanceEntityNode*>(entities[i])->DebugDisableDynamicLods();
		}
	}
	::sAnimStateInfo* const defs = RaceHandler::m_pWorld->m_pAnimationManager->GetAnimDefs("driver", animations);
	slot->m_animator.Create(node.Get(), defs, params, eAnimatorPriorityLevel_High, 0);
	slot->m_model = node;
	slot->m_entityName = entityName;
	slot->m_modelName = model;
}

// keeps the racer's character file and, with one, makes the driver model of each vehicle
// slot from the racer info's model, scene and skeleton names (car 0, boat 2 and plane 1 each with
// their own, the transform slot 3 with the car's model and scene but its own skeleton). Reala and
// NiGHTS also get their "real" form (the entity definition of their realreala / realnights model,
// instanced into the alternate slot) animated by the "real" animation definitions of the
// character's animation set. The driver starts hidden.
void Driver::Create(RacerAnimParams* params, SePtr<SeFile> file)
{
	m_pFile = file;
	if (file.Get() != 0)
	{
		const RacerInfo* info = m_pInfo;
		CreateDriverModel(eVehicleType_Car, m_modelPath, info->m_pCharacterMayaFile, info->m_pCharacterEntity, info->m_pCarAnimationFilePrefix, params);
		info = m_pInfo;
		CreateDriverModel(eVehicleType_Boat, m_modelPath, info->m_pCharacter2Name, info->m_pCharacter2Entity, info->m_pBoatAnimationFilePrefix, params);
		info = m_pInfo;
		CreateDriverModel(eVehicleType_Plane, m_modelPath, info->m_pCharacter3Name, info->m_pCharacter3Entity, info->m_pPlaneAnimationFilePrefix, params);
		info = m_pInfo;
		CreateDriverModel(eVehicleType_Transform, m_modelPath, info->m_pCharacterMayaFile, info->m_pCharacterEntity, info->m_pTransformAnimationFilePrefix, params);
		if (m_pInfo->m_hash == Hash("reala"))
		{
			// the definition is not held while it is instanced
			SeDefinitionNode* const node = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/characters/reala/scenes/realreala.mb:se_entity_realreala.model").Get();
			if (node != 0)
			{
				m_altModel.m_model = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(node->Instance(0, 0, 1).Get()));
			}
		}
		else if (m_pInfo->m_hash == Hash("nights"))
		{
			// the definition is not held while it is instanced
			SeDefinitionNode* const node = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition("assets/default/characters/nights/scenes/realnights.mb:se_entity_realnights.model").Get();
			if (node != 0)
			{
				m_altModel.m_model = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(node->Instance(0, 0, 1).Get()));
			}
		}
		else
		{
			Disable(1, 1);
			return;
		}
		::sAnimStateInfo* const defs = RaceHandler::m_pWorld->m_pAnimationManager->GetAnimDefs("real", m_pInfo->m_pRealAnimationFilePrefix);
		SeInstanceTransformNode* const real = m_altModel.m_model.Get();
		if (defs != 0 && real != 0)
		{
			m_altModel.m_animator.Create(real, defs, params, eAnimatorPriorityLevel_Low, 0);
		}
	}
	Disable(1, 1);
}

void Driver::LinkDriverAnimatorToVehicleAnimator(Animator* vehicleAnimator)
{
	DriverModelInfo* const slot = GetDriverModelInfo();
	if (slot != 0 && slot->m_model.Get() != 0)
	{
		Animator* const animator = &slot->m_animator;
		if (animator != 0)
		{
			animator->m_pVehicleAnimator = vehicleAnimator;
			animator->SetEnabled(1);
		}
	}
	if (m_altModel.m_model.Get() != 0)
	{
		m_altModel.m_animator.SetEnabled(1);
	}
	InitHeadTracking("Neck");
}

Driver::Driver(DriverCreation& creation, RacerInfo* info)
	: m_pRacer(0), m_pInfo(info), m_unknown18(0), m_unknown1C(0), m_modelPath(creation.m_racerName), m_name(creation.m_name)
{
	for (int i = 0; i < 4; ++i)
	{
		DriverModelInfo* const slot = &m_models[i];
		slot->m_locatorName = "EM_LOCATOR_VehicleBody";
		slot->m_pEntity = 0;
		slot->m_entityName = "";
		slot->m_modelName = "";
		slot->m_model = static_cast<SeInstanceTransformNode*>(0);
	}
	m_altModel.m_locatorName = 0;
	m_altModel.m_pEntity = 0;
	m_altModel.m_entityName = "";
	m_altModel.m_modelName = "";
	m_altModel.m_model = static_cast<SeInstanceTransformNode*>(0);
	Create(0, creation.m_file);
}
