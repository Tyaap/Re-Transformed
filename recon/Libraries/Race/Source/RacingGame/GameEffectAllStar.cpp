#include "Libraries/Race/Source/AllStarSetup.h"
#include "CameraEffectNode.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "GameEffectAllStar.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include <intrin.h>
#include <math.h>
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlRenderer.h"
#include "CameraManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/ManagedParticleSystem.h"
#include "Libraries/Race/Source/Racer.h"

#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SeCamera.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "GameCamera.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeParticle/Common/SeParticleSystem_Attributes.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SlModel/Common/SlModel.h"
#include <string.h>
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "SeRender/Common/SeEntity.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The all star camera effect (m_cameraEffect of the game effect) is a node: when it has its model,
// starting it shows it (node flag 2), marks it active, restarts its blend and sets its target and
// strength to 1; stopping it at once hides it and clears them, otherwise only the target goes to 0
// so that it fades out. A game effect's duration is m_duration.

namespace
{
	typedef SePtr<SeInstanceParticleSystemNode > SystemPtr;

	const unsigned int kNumMaterialBuffers = 8;
}

const char* g_AllStarCameraEffect_sceneName = "assets/default/weapons/scenes/asm_speedlines_entity.mb:se_entity_asm_speed.model";   // 0x00B6626C the camera effect's scene
// the particle systems' name hashes (FNV-1, set by dynamic initializers; the first exit copy is unused)
unsigned int g_ASMExitAsmPSHash = SlStringIdHash<16>::Calc("ASM_exit_asm_PS", kFnvOffsetBasis);    // 0x00BC7E90
unsigned int g_ASMTriggerPSHash = SlStringIdHash<15>::Calc("ASM_trigger_PS", kFnvOffsetBasis);     // 0x00BC7E94 the trigger system
unsigned int g_ASMConstantPSHash = SlStringIdHash<16>::Calc("ASM_constant_PS", kFnvOffsetBasis);   // 0x00BC7E98 the vehicle system
unsigned int g_ASMExitAsmPSHash_2 = SlStringIdHash<16>::Calc("ASM_exit_asm_PS", kFnvOffsetBasis);  // 0x00BC7E9C the exit system

SE_RTTI* AllStarFX::CameraEffectNode::GetSE_RTTI() const
{
	return &AllStarFX::CameraEffectNode::m_SE_RTTI;
}

SE_RTTI* AllStarFX::CameraEffectNode::GetSE_RTTIPtr() const
{
	return &AllStarFX::CameraEffectNode::m_SE_RTTI;
}

int AllStarFX::CameraEffectNode::GetManagerListVisible()
{
	return AllStarFX::CameraEffectNode::m_SE_RTTI.m_managerListVisible;
}

unsigned int AllStarFX::CameraEffectNode::GetMetaFileSerialise() const
{
	return AllStarFX::CameraEffectNode::m_SE_RTTI.m_metaFileSerialise;
}

void AllStarFX::CameraEffectNode::SetMetaFileSerialise(unsigned int serialise)
{
	AllStarFX::CameraEffectNode::m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* AllStarFX::CameraEffectNode::GetManager() const
{
	SeManagerBase** const handle = AllStarFX::CameraEffectNode::m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void GameEffectAllStar::Start(float delay)
{
	GameEffect::Start(delay);
}

void GameEffectAllStar::SetCameraEffectSpeedRange(float minSpeed, float maxSpeed)
{
	if (m_cameraEffect.Get() != 0)
	{
		m_cameraEffect->m_minSpeed = minSpeed;
		m_cameraEffect->m_maxSpeed = maxSpeed;
	}
}

void AllStarFX::CameraEffectNode::StartEffect()
{
	if (m_model.Get() == 0)
	{
		return;
	}
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	m_active = 1;
	m_blend = 0.0f;
	m_target = 1.0f;
	m_strength = 1.0f;
}

void AllStarFX::CameraEffectNode::StopEffect(unsigned int fadeOut)
{
	if (fadeOut != 0)
	{
		m_target = 0.0f;
		return;
	}
	m_strength = 0.0f;
	m_target = 0.0f;
	m_blend = 0.0f;
	m_active = 0;
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
}

// every member back to its start: no effect root, model or material, not active, white multiplier,
// no offset, the speed range from the tunables (0x00BCFAF8 / 0x00BCFAFC)
void AllStarFX::CameraEffectNode::Reset()
{
	m_effectRoot = 0;
	m_model = 0;
	m_material = SlResPtr<SlMaterial2 >();
	m_active = 0;
	m_pRacer = 0;
	m_colourMul = SlColourf<0, 1, 2, 3>(1.0f, 1.0f, 1.0f, 1.0f);
	m_colourAdd = SlColourf<0, 1, 2, 3>(0.0f, 0.0f, 0.0f, 0.0f);
	m_blend = 0.0f;
	m_target = 0.0f;
	m_minSpeed = AllStar::AllStarSetup::m_defaultSetup.m_cameraEffectMinSpeed;
	m_maxSpeed = AllStar::AllStarSetup::m_defaultSetup.m_cameraEffectMaxSpeed;
	m_strength = 1.0f;
	m_mulMember.m_pDescription = 0;
	m_mulMember.m_buffer = 0;
	m_addMember.m_pDescription = 0;
	m_addMember.m_buffer = 0;
}

AllStarFX::CameraEffectNode::CameraEffectNode()
{
	Reset();
}

namespace
{
	// places a particle system and hands it the colours (each optional)
	// kept: a function of the original's anonymous namespace
	void UpdateParticleSystem(SystemPtr system, const SlSimdMath::SlMatrix4& matrix, const SlColourf<0, 1, 2, 3>* colourMul, const SlColourf<0, 1, 2, 3>* colourAdd)
	{
		SeInstanceParticleSystemNode* const node = system.Get();
		if (node == 0)
		{
			return;
		}
		node->m_local = matrix;
		node->m_bLocalChanged = 1;
		node->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
		}
		node->OnUpdateWorldTransform();
		if (colourMul != 0)
		{
			node->m_colourMul.X() = (*colourMul)[0];
			node->m_colourMul.Y() = (*colourMul)[1];
			node->m_colourMul.Z() = (*colourMul)[2];
			node->m_colourMul.W() = (*colourMul)[3];
		}
		if (colourAdd != 0)
		{
			node->m_colourAdd.X() = (*colourAdd)[0];
			node->m_colourAdd.Y() = (*colourAdd)[1];
			node->m_colourAdd.Z() = (*colourAdd)[2];
			node->m_colourAdd.W() = (*colourAdd)[3];
		}
	}
}

// hides the effect model on the other players' windows
void AllStarFX::CameraEffectNode::InitForViewport()
{
	if (m_model.Get() == 0)
	{
		return;
	}
	SePtr<SeGraphNode > model(m_model);
	RacerHelpers::REC_DisableOnWindows(model, m_pRacer, 1);
}

// follows the racer's game camera
void AllStarFX::CameraEffectNode::UpdatePostIntegrate(float)
{
	if (m_model.Get() == 0 || m_active == 0)
	{
		return;
	}
	const SlSimdMath::SlMatrix4& from = m_pRacer->m_pGameCamera->m_pCameraNode->m_local;
	// the camera's matrix, moved one unit back along its forward row
	const SlSimdMath::SlVec forward(from.row[2]);
	const SlSimdMath::SlVec right(from.row[0]);
	const SlSimdMath::SlVec up(from.row[1]);
	const SlSimdMath::SlVec position = SlSimdMath::SlVec::Splat(-1.0f) * forward + SlSimdMath::SlVec(from.row[3]);
	right.Store(m_local.row[0]);
	up.Store(m_local.row[1]);
	forward.Store(m_local.row[2]);
	position.Store(m_local.row[3]);
	m_bLocalChanged = 1;
	SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_initialMatrix, m_local);
	}
}

void GameEffectAllStar::PlayTransformEffect()
{
	if (m_transformSystem.Get() == 0)
	{
		return;
	}
	ParticleSystemHelpers::Trigger(m_transformSystem);
	ParticleSystemHelpers::SetActive(m_transformSystem, 1);
	m_transformPlaying = 1;
}

void GameEffectAllStar::StopTransformEffect()
{
	if (m_transformPlaying == 0 || m_transformSystem.Get() == 0)
	{
		return;
	}
	ParticleSystemHelpers::SetActive(m_transformSystem, 0);
	m_transformPlaying = 0;
}

void GameEffectAllStar::PlayTriggerEffect()
{
	if (m_triggerSystem.Get() == 0)
	{
		return;
	}
	ParticleSystemHelpers::Trigger(m_triggerSystem);
	ParticleSystemHelpers::SetActive(m_triggerSystem, 1);
	m_triggerPlaying = 1;
}

void GameEffectAllStar::StopTriggerEffect()
{
	if (m_triggerPlaying == 0 || m_triggerSystem.Get() == 0)
	{
		return;
	}
	ParticleSystemHelpers::SetActive(m_triggerSystem, 0);
	m_triggerPlaying = 0;
}

void GameEffectAllStar::PlayVehicleEffect()
{
	if (m_vehicleSystem.Get() == 0)
	{
		return;
	}
	ParticleSystemHelpers::Trigger(m_vehicleSystem);
	ParticleSystemHelpers::SetActive(m_vehicleSystem, 1);
	m_vehiclePlaying = 1;
}

void GameEffectAllStar::StopVehicleEffect()
{
	if (m_vehiclePlaying == 0 || m_vehicleSystem.Get() == 0)
	{
		return;
	}
	ParticleSystemHelpers::SetActive(m_vehicleSystem, 0);
	m_vehiclePlaying = 0;
}

void GameEffectAllStar::PlayExitEffect()
{
	if (m_exitSystem.Get() == 0)
	{
		return;
	}
	ParticleSystemHelpers::Trigger(m_exitSystem);
	ParticleSystemHelpers::SetActive(m_exitSystem, 1);
	m_exitPlaying = 1;
}

void GameEffectAllStar::StopExitEffect()
{
	if (m_exitPlaying == 0 || m_exitSystem.Get() == 0)
	{
		return;
	}
	ParticleSystemHelpers::SetActive(m_exitSystem, 0);
	m_exitPlaying = 0;
}

GameEffectAllStar::GameEffectAllStar()
{
	m_transformPlaying = 0;
	m_triggerPlaying = 0;
	m_vehiclePlaying = 0;
	m_exitPlaying = 0;
	m_colourMul[0] = 0.0f;
	m_colourMul[1] = 0.0f;
	m_colourMul[2] = 0.0f;
	m_colourMul[3] = 1.0f;
	m_colourAdd[0] = 0.0f;
	m_colourAdd[1] = 0.0f;
	m_colourAdd[2] = 0.0f;
	m_colourAdd[3] = 0.0f;
	m_kind = kKind_AllStar;
}

// A particle system instanced from its definition under the scene's root, not running yet.
SePtr<SeInstanceParticleSystemNode> GameEffectAllStar_CreateParticleSystem(unsigned int hash)
{
	SePtr<SeInstanceParticleSystemNode> system;
	SeManagerBase* const manager = SeParticleManager::ms_pSE_RTTI_SINGLETON;
	const SePtr<SeDefinitionParticleSystemNode> definition(manager->FindDefinition(hash));
	if (definition.Get() != 0)
	{
		SeDefinitionParticleSystemNode* const node = definition.Get();
		const SePtr<SeInstanceParticleSystemNode> instance(node->Instance(0, 0, 1));
		if (instance.Get() != 0)
		{
			system = instance.Get();
			{
				const SePtr<SeGraphNode> child(system);
				static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())->AddChildTail(child);
			}
			ParticleSystemHelpers::SetActive(system, 0);
		}
	}
	return system;
}

// The node goes under the scene's root with the effect's scene instanced under it, in place; its
// material follows on the render thread.
void AllStarFX::CameraEffectNode::Setup(Racer* racer)
{
	m_active = 0;
	m_pRacer = racer;
	if (m_effectRoot.Get() == 0)
	{
		static const unsigned int s_hash = FnvHashString(g_AllStarCameraEffect_sceneName);
		SeManagerBase* const manager = SeEntityManager::ms_pSE_RTTI_SINGLETON;
		m_effectRoot = SePtr<SeNodeBase>(manager->FindDefinition(s_hash));
	}
	if (m_effectRoot.Get() != 0)
	{
		SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(m_effectRoot.Get());
		m_model = SePtr<SeGraphNode>(definition->Instance(0, 0, 1));
		if (m_model.Get() != 0)
		{
			{
				const SePtr<SeGraphNode> self(this);
				static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())->AddChildTail(self);
			}
			{
				const SePtr<SeGraphNode> child(m_model);
				this->AddChildTail(child);
			}
			SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(m_model.Get());
			SlSimdMath::CopyMatrix(node->m_local, g_SlMatrix4_Identity);
			node->m_bLocalChanged = 1;
			node->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				SlSimdMath::CopyMatrix(node->m_initialMatrix, node->m_local);
			}
			ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		}
	}
	SlRenderer::AddRenderTask(this, &AllStarFX::CameraEffectNode::FindMaterial, 0, 0);
}

void GameEffectAllStar::InitForViewport()
{
	if (m_cameraEffect.Get() != 0)
	{
		m_cameraEffect.Get()->InitForViewport();
	}
}

void GameEffectAllStar::UpdatePostIntegrate(float dt)
{
	if (m_cameraEffect.Get() != 0)
	{
		m_cameraEffect.Get()->UpdatePostIntegrate(dt);
	}
}

void GameEffectAllStar::StartCameraEffect()
{
	AllStarFX::CameraEffectNode* const camera = m_cameraEffect.Get();
	if (camera != 0)
	{
		camera->StartEffect();
	}
}

void GameEffectAllStar::StopCameraEffect(unsigned int fadeOut)
{
	AllStarFX::CameraEffectNode* const camera = m_cameraEffect.Get();
	if (camera != 0)
	{
		camera->StopEffect(fadeOut);
	}
}

void GameEffectAllStar::StopAllEffects(unsigned int immediately)
{
	StopCameraEffect(immediately);
	StopTransformEffect();
	StopTriggerEffect();
	StopVehicleEffect();
	StopExitEffect();
	GameEffect::Stop();
}

void AllStarCameraEffect_SetMaterialVector(SlRenderContext& context, SlResPtr<SlMaterial2> material, const SlMaterialMemberRef& member, const SlColourf<0, 1, 2, 3>* value)
{
	const SlShaderConstantDesc* const description = member.m_pDescription;
	if (description != 0 && description->m_class == 1 && description->m_columns == 4)
	{
		char* constants;
		SlConstantBuffer* buffer;
		if (member.m_buffer < kNumMaterialBuffers && (buffer = material->m_pConstantBuffers[member.m_buffer]) != 0)
		{
			buffer->m_locked = 1;
			constants = reinterpret_cast<char*>(buffer->m_platform.Lock(context));
		}
		else
		{
			constants = 0;
		}
		if (description->m_type == 1 || description->m_type == 0)
		{
			SlSimdMath::SlVector4* const target = reinterpret_cast<SlSimdMath::SlVector4*>(constants + description->m_offset);
			target->X() = (*value)[0];
			target->Y() = (*value)[1];
			target->Z() = (*value)[2];
			target->W() = (*value)[3];
		}
		if (member.m_buffer < kNumMaterialBuffers && material->m_pConstantBuffers[member.m_buffer] != 0)
		{
			material->m_pConstantBuffers[member.m_buffer]->m_locked = 0;
		}
	}
}

// the camera effect's colours: the multiply alpha is the strength times the blend, the add alpha 0
void AllStarFX::CameraEffectNode::UpdateMaterial(SlRenderContext& context, void*)
{
	if (m_material.Get() != 0)
	{
		m_colourMul[3] = m_strength * m_blend;
		m_colourAdd[3] = 0.0f;
		AllStarCameraEffect_SetMaterialVector(context, m_material, m_mulMember, &m_colourMul);
		AllStarCameraEffect_SetMaterialVector(context, m_material, m_addMember, &m_colourAdd);
	}
}

// On the render thread: the speed lines' material of the effect's cone is kept, with its two
// colour constants.
void AllStarFX::CameraEffectNode::FindMaterial(SlRenderContext& context, void*)
{
	static const char* entityName = "se_entity_asm_cone_speed_01.model";   // 0x00B66268
	static const char* materialName = "asm_eggman_speedlines.material";   // 0x00B66264
	if (m_model.Get() == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode > entities;
	SeGraphNodeFindVisitor visitor = { &entities };
	m_model->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < entities.GetSize(); ++i)
	{
		SeInstanceEntityNode* const entity = static_cast<SeInstanceEntityNode*>(entities[i]);
		if (entity == 0)
		{
			continue;
		}
		const char* const name = entity->GetName();
		if (strstr(name, entityName) == 0)
		{
			continue;
		}
		const SlResPtr<SlModel> model = entity->m_pSceneEntity->GetModel();
		if (model.Get() == 0)
		{
			continue;
		}
		const unsigned int count = model->m_materialCount;
		for (unsigned int index = 0; index < count; ++index)
		{
			const SlResPtr<SlMaterial2> material = model->GetMaterial(context, index);
			if (material.Get() != 0 && strstr(material->m_pName, materialName) != 0)
			{
				m_mulMember.m_pDescription = material->FindBufferMember(context, SlStringIdHash<11>::Calc("gColourMul", kFnvOffsetBasis), &m_mulMember.m_buffer);
				m_addMember.m_pDescription = material->FindBufferMember(context, SlStringIdHash<11>::Calc("gColourAdd", kFnvOffsetBasis), &m_addMember.m_buffer);
				m_material = material;
				break;
			}
		}
	}
	if (m_material.Get() == 0)
	{
		SlDebugPrintfNoLevel("Failed to find material \"%s\" for entity \"%s\"", materialName, entityName);
	}
}

// the counted pointers are released by their destructors (exit, vehicle, trigger, transform,
// then the camera effect)
GameEffectAllStar::~GameEffectAllStar()
{
}

void GameEffectAllStar::Destroy()
{
	if (m_transformSystem.Get() != 0)
	{
		m_transformSystem->RemoveFromGraph(1);
		m_transformSystem = static_cast<SeInstanceParticleSystemNode*>(0);
	}
	if (m_triggerSystem.Get() != 0)
	{
		m_triggerSystem->RemoveFromGraph(1);
		m_triggerSystem = static_cast<SeInstanceParticleSystemNode*>(0);
	}
	if (m_vehicleSystem.Get() != 0)
	{
		m_vehicleSystem->RemoveFromGraph(1);
		m_vehicleSystem = static_cast<SeInstanceParticleSystemNode*>(0);
	}
	if (m_exitSystem.Get() != 0)
	{
		m_exitSystem->RemoveFromGraph(1);
		m_exitSystem = static_cast<SeInstanceParticleSystemNode*>(0);
	}
	AllStarFX::CameraEffectNode* const camera = m_cameraEffect.Get();
	if (camera != 0)
	{
		camera->RemoveFromGraph(1);
		camera->Reset();
		m_cameraEffect = static_cast<AllStarFX::CameraEffectNode*>(0);
	}
}

void GameEffectAllStar::Stop()
{
	StopAllEffects(0);
}

void GameEffectAllStar::Init()
{
	const int control = m_pRacer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
	{
		m_cameraEffect = SeCreateNode<AllStarFX::CameraEffectNode>();
		if (m_cameraEffect.Get() != 0)
		{
			m_cameraEffect->Setup(m_pRacer);
		}
	}
	m_triggerSystem = GameEffectAllStar_CreateParticleSystem(g_ASMTriggerPSHash);
	m_vehicleSystem = GameEffectAllStar_CreateParticleSystem(g_ASMConstantPSHash);
	m_exitSystem = GameEffectAllStar_CreateParticleSystem(g_ASMExitAsmPSHash_2);
	m_transformPlaying = 0;
	m_triggerPlaying = 0;
	m_vehiclePlaying = 0;
	m_exitPlaying = 0;
}

// The material and the two nodes are the node's own, the rest is the entity's.
AllStarFX::CameraEffectNode::~CameraEffectNode()
{
}

int GameEffectAllStar::Update(float dt)
{
	if (m_isActive == 0)
	{
		return 0;
	}
	SlSimdMath::SlMatrix4 matrix;
	if (AllStar::AllStarSetup::m_defaultSetup.m_useTrackOrientedEffects == 0)
	{
		matrix = m_pRacer->GetPhysicsBody()->m_worldTransform;
	}
	else
	{
		m_pRacer->m_lineTracker.m_location.GetTrackSide(&matrix.row[0]);
		m_pRacer->m_lineTracker.m_location.GetTrackUp(&matrix.row[1]);
		m_pRacer->m_lineTracker.m_location.GetTrackDir(&matrix.row[2]);
		matrix.row[3] = m_pRacer->GetPhysPosition();
	}
	const SlColourf<0, 1, 2, 3>* const colourMul = &m_colourMul;
	const SlColourf<0, 1, 2, 3>* const colourAdd = &m_colourAdd;
	UpdateParticleSystem(m_transformSystem, matrix, colourMul, colourAdd);
	UpdateParticleSystem(m_triggerSystem, matrix, colourMul, colourAdd);
	UpdateParticleSystem(m_vehicleSystem, matrix, colourMul, colourAdd);
	UpdateParticleSystem(m_exitSystem, matrix, colourMul, colourAdd);
	AllStarFX::CameraEffectNode* const camera = m_cameraEffect.Get();
	if (camera != 0)
	{
		camera->m_colourMul[0] = (*colourMul)[0];
		camera->m_colourAdd[0] = (*colourAdd)[0];
		camera->m_colourMul[1] = (*colourMul)[1];
		camera->m_colourAdd[1] = (*colourAdd)[1];
		camera->m_colourMul[2] = (*colourMul)[2];
		camera->m_colourAdd[2] = (*colourAdd)[2];
		camera->m_colourMul[3] = (*colourMul)[3];
		camera->m_colourAdd[3] = (*colourAdd)[3];
		m_cameraEffect->UpdateEffect(dt);
	}
	return 0;
}

void AllStarFX::CameraEffectNode::UpdateEffect(float dt)
{
	if (m_model.Get() == 0 || m_active == 0)
	{
		return;
	}
	Racer* const racer = m_pRacer;
	SePtr<SeWindowNode > viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(racer).Get());
	const GameCamera* const camera = racer->m_pGameCamera;
	const int mode = static_cast<int>(camera->m_type);
	const SlCameraSubject* const setting = camera->m_pCameras[mode]->m_pSubject;
	if (viewport->m_pCamera == camera->m_pCameraNode && static_cast<int>(camera->m_type) == 3 &&
		setting->m_twist == 0.0f && setting->m_twistTan == 0.0f && !racer->IsInTeleportState(0) &&
		RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	}
	else
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	if ((m_nodeFlags & SeNodeBaseFlag_EnableRender) != 0)
	{
		SlRenderer::AddRenderTask(this, &AllStarFX::CameraEffectNode::UpdateMaterial, 0, 0);
	}
	const float target = m_target;
	if (target < m_blend)
	{
		if (!(target >= m_blend))
		{
			m_blend = m_blend - AllStar::AllStarSetup::m_defaultSetup.m_effectFadeOutSpeed * dt;
			if (!(m_blend > m_target))
			{
				StopEffect(0);
			}
		}
	}
	else
	{
		m_blend = AllStar::AllStarSetup::m_defaultSetup.m_effectFadeInSpeed * dt + m_blend;
		if (m_target <= m_blend)
		{
			m_blend = m_target;
		}
	}
	float mph = static_cast<float>(racer->GetVehicleSpeedMps() * 2.2367573f);
	const float low = m_minSpeed;
	const float high = m_maxSpeed;
	if (mph < low)
	{
		mph = low;
	}
	else if (high < mph)
	{
		mph = high;
	}
	m_strength = (mph - m_minSpeed) / (m_maxSpeed - m_minSpeed);
}

void GameEffect::SetDuration(float duration)
{
	m_duration = duration;
}
