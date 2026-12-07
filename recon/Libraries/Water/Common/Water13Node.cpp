// The editor attributes of a water instance: the uids of its surface waves node and of
// its shader definition, each through a small helper that takes the attribute list in
// edi on the PC, then its simulation properties.
#include "SeCore/Common/SeAttribute.h"

#include "Water13SimulationProperties.h"
#include <new>
#include "Libraries/Water/Common/Water13Node.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Water13Simulation.h"

#include "SeCore/Common/SePtrBase.h"

#include "WaterNodes.h"
#include "Water13Renderable.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include <windows.h>
#include "WaterManager.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SeAnimation/Common/SeGraphNodeFlagForUpdate.h"
#include "SlSceneManager/Common/SlSceneAllocator.h"
// the managers of the surface waves and the shader definitions, each behind a holder
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Water/Common/ShaderDefinitionBase.h"
#include "Libraries/Water/Common/Water13SplashDefinitions.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Water/Common/WaterSceneTaskHD.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

class SeMenu;

void Water13_AddSurfaceWavesUidAttribute(SeAttribute* attributes, unsigned int* uid)
{
	attributes->AddChild("m_uiSurfaceWavesUid", SeDataType(0x8040005, 0, 0x7FFFFFFF), uid, 1, -1, -1, 0);
}

void Water13_AddShaderDefinitionUidAttribute(SeAttribute* attributes, unsigned int* uid)
{
	attributes->AddChild("m_uiShaderDefinitionUid", SeDataType(0x8040005, 0, 0x7FFFFFFF), uid, 1, -1, -1, 0);
}

void Water13InstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu* menu)
{
	Water13_AddSurfaceWavesUidAttribute(attributes, &m_wavesUid);
	Water13_AddShaderDefinitionUidAttribute(attributes, &m_shaderUid);
	m_properties.RegisterAttributes(attributes, menu);
}

// a transform definition with no water data yet; constructed in ESI
Water13DefNode::Water13DefNode()
{
}

// the water's simulation filled
void Water13InstanceNode::Fill(bool instant)
{
	m_properties.Fill(instant);
}

void Water13InstanceNode::Empty(bool instant)
{
	m_properties.Empty(instant);
}

void Water13InstanceNode::BlendToWaves(const Water13SurfaceWaves::Definition& waves, float time)
{
	if (GetDefinition() != 0)
	{
		GetDefinitionPtr<const Water13DefNode*>()->m_simulation->BlendToWaves(waves, time);
	}
}

// Deleting the water: the definition drops its renderable's node and its simulation's floaters;
// the instance clears its flags and drops its surface waves and node references. Each then
// queues its render-thread part and lets its base finish.
int Water13DefNode::OnScheduledForDeletion()
{
	if (m_renderable.Get() != 0)
	{
		m_renderable->ReleaseNode();
	}
	if (m_simulation.Get() != 0)
	{
		m_simulation->DestroySplashes();
	}
	QueueDeletionTask();
	return SeDefinitionTransformNode::OnScheduledForDeletion();
}

void Water13DefNode::QueueDeletionTask()
{
	SlRenderer::AddRenderTask(this, &Water13DefNode::OnCleanupTask, 0, 0);
}

// on the render thread: the simulation forgets the renderable, then both references go
void Water13DefNode::OnCleanupTask(SlRenderContext&, void*)
{
	::Water13Simulation* const simulation = m_simulation.Get();
	if (simulation != 0 && simulation->m_pProperties != 0)
	{
		simulation->m_pProperties->SetRenderable(SlResPtr<Water13Renderable>());
	}
	m_renderable = SlResPtr<Water13Renderable>();
	m_simulation = SlResPtr< ::Water13Simulation>();
}

int Water13InstanceNode::OnScheduledForDeletion()
{
	m_flags = 0;
	m_waves = 0;
	SeNodeRelease::Release(m_shader);
	SlRenderer::AddRenderTask(this, &Water13InstanceNode::OnCleanupTask, 0, 0);
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

// The water's resource lookups (the database's template for the renderable and the simulation,
// out of line here; the flags argument is 0 and 1).
template SlResPtr<Water13Renderable> SlResourceDatabase::FindResourceByHash<Water13Renderable>(unsigned int, unsigned int, int);
template SlResPtr< ::Water13Simulation> SlResourceDatabase::FindResourceByHash< ::Water13Simulation>(unsigned int, unsigned int, int);

int Water13InstanceNode::OnReset()
{
	if ((m_flags & 4) != 0)
	{
		Water13SurfaceWavesDefNode* const waves = m_waves.Get();
		if (waves != 0)
		{
			GetDefinitionPtr<Water13DefNode*>()->m_simulation.Get()->BlendToWaves(waves->m_waves, 0.0f);
		}
	}
	return SeInstanceTransformNode::OnReset();
}

void Water13InstanceNode::OnActivateUpdate()
{
	if ((m_flags & 2) != 0)
	{
		WaterManager::ms_pSE_RTTI_SINGLETON->AddSimulation(GetDefinitionPtr<Water13DefNode*>()->m_simulation.Get());
	}
}

void Water13InstanceNode::OnDeactivateUpdate()
{
	if ((m_flags & 2) != 0 && GetDefinitionPtr<Water13DefNode*>() != 0)
	{
		WaterManager::ms_pSE_RTTI_SINGLETON->RemoveSimulation(GetDefinitionPtr<Water13DefNode*>()->m_simulation.Get());
	}
}

void Water13InstanceNode::OnRemovedFromGraph()
{
	if ((m_flags & 4) != 0)
	{
		WaterSceneTaskHD_QueueRemove(m_sceneEntity.Get());
		m_flags &= ~4u;
	}
}

void Water13InstanceNode::OnCleanupTask(SlRenderContext&, void*)
{
	m_sceneEntity = SlSceneRef<WaterSimulationNode>();
}

// The simulation's world matrix and its inverse (matrix in EAX).
void Water13Simulation::SetWorldMatrix(const SlSimdMath::SlMatrix4& world)
{
	m_matrix = world;
	SlSimdMath::Inverse(SlSimdMath::SlMat(world)).Store(m_inverseMatrix);
}

// a new scene entity, counted (the reference returned through EDI)
SlSceneRef<WaterSimulationNode> WaterSimulationNode_Create()
{
	void* const memory = g_SlSceneAllocator.m_pAllocLow(sizeof(WaterSimulationNode), 0x10);
	return SlSceneRef<WaterSimulationNode>(new (memory) WaterSimulationNode);
}

Water13DefNode::~Water13DefNode()
{
}

SePtr<SeInstanceNode> Water13DefNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<Water13InstanceNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<Water13InstanceNode>(this, GetName(), m_uid);
	}
	SeInstanceNode* const node = instance.Get();
	InstanceDataAndHeirarchy(node, parent, flags);
	InstanceData(static_cast<SeInstanceTransformNode*>(node));
	return SePtr<SeInstanceNode>(node);
}

// both resources must exist at the current version; the simulation shares the renderable's cells
int Water13DefNode::OnPostLoadResolve()
{
	const SlResPtr<Water13Renderable> renderable = SlResourceDatabase::FindResourceByHash<Water13Renderable>(m_renderableHash, SlStringIdHash<18>::Calc("Water13Renderable", kFnvOffsetBasis) >> 4, 0);
	if (renderable.Get() == 0)
	{
		return 0;
	}
	const SlResPtr< ::Water13Simulation> simulation = SlResourceDatabase::FindResourceByHash< ::Water13Simulation>(m_simulationHash, SlStringIdHash<18>::Calc("Water13Simulation", kFnvOffsetBasis) >> 4, 1);
	if (simulation.Get() == 0)
	{
		return 0;
	}
	if (simulation.Get()->CheckVersion() == 0 || renderable.Get()->CheckVersion() == 0)
	{
		return 0;
	}
	m_simulation = SlResPtr< ::Water13Simulation>(simulation);
	m_renderable = SlResPtr<Water13Renderable>(renderable);
	m_simulation->m_pCells = m_renderable->m_pCells;
	return 1;
}

// (the object in ESI)
Water13InstanceNode::Water13InstanceNode()
	: m_wavesUid(0),
	m_shaderUid(0),
	m_flags(0)
{
}

Water13InstanceNode::~Water13InstanceNode()
{
}

// the reference (in EDI) from its uid; true if it is set, or if there is no uid
int Water13_ResolveWaves(SePtr<Water13SurfaceWavesDefNode>& waves, const unsigned int& uid)
{
	if (uid != 0)
	{
		SeManagerBase** const holder = Water13SurfaceWavesDefNode::m_SE_RTTI.m_ppManager;
		SeManagerBase* const manager = holder != 0 && *holder != 0 ? *holder : 0;
		waves = SePtr<Water13SurfaceWavesDefNode>(static_cast<Water13SurfaceWavesDefNode*>(manager->FindDefinition(uid).Get()));
		return waves.Get() != 0;
	}
	return 1;
}

int Water13_ResolveShader(SePtr<ShaderDefinitionBaseNode>& shader, const unsigned int& uid)
{
	if (uid != 0)
	{
		SeManagerBase** const holder = ShaderDefinitionBaseNode::m_SE_RTTI.m_ppManager;
		SeManagerBase* const manager = holder != 0 && *holder != 0 ? *holder : 0;
		shader = SePtr<ShaderDefinitionBaseNode>(static_cast<ShaderDefinitionBaseNode*>(manager->FindDefinition(uid).Get()));
		return shader.Get() != 0;
	}
	return 1;
}

int Water13InstanceNode::OnPostLoadResolve()
{
	if ((m_flags & 1) == 0)
	{
		return 0;
	}
	if ((m_flags & 2) != 0)
	{
		return 1;
	}
	Water13DefNode* const definition = GetDefinitionPtr<Water13DefNode*>();
	if (definition == 0)
	{
		return 0;
	}
	bool resolved = true;
	if (m_waves.Get() == 0 && Water13_ResolveWaves(m_waves, m_wavesUid) == 0)
	{
		resolved = false;
	}
	if (m_shader.Get() == 0 && Water13_ResolveShader(m_shader, m_shaderUid) == 0)
	{
		resolved = false;
	}
	if (definition->m_simulation.Get() != 0 && definition->m_renderable.Get() != 0 && resolved)
	{
		m_flags |= 2;
		SeGraphNode_FlagForUpdate(this);
		return 1;
	}
	return 0;
}

// the first time: the placed matrix becomes relative to the definition's
int Water13InstanceNode::OnCreateObjects()
{
	m_sceneEntity = WaterSimulationNode_Create();
	WaterSimulationNode* const entity = m_sceneEntity.Get();
	entity->SetLayerMask(0);
	entity->SetWindowMask(0x10000FFF);
	entity->SetDrawFlags(0x4000003F);
	const Water13DefNode* const definition = GetDefinitionPtr<Water13DefNode*>();
	if (definition != 0 && m_properties.m_placedStage < 2)
	{
		m_properties.m_placedStage = 2;
		const SlSimdMath::SlMat inverse = SlSimdMath::Inverse(SlSimdMath::SlMat(definition->m_matrix));
		SlSimdMath::Multiply(m_local, inverse).Store(m_local);
		m_bLocalChanged = 1;
		SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			SlSimdMath::CopyMatrix(m_initialMatrix, m_local);
		}
	}
	return 1;
}

void Water13InstanceNode::OnUpdatedWorldMatrix()
{
	if ((m_flags & 4) != 0)
	{
		GetDefinitionPtr<Water13DefNode*>()->m_renderable->UpdateLighting(m_world);
		GetDefinitionPtr<Water13DefNode*>()->m_simulation.Get()->SetWorldMatrix(m_world);
		WaterSceneTaskHD_QueueMove(m_world, m_sceneEntity.Get());
	}
	else if ((m_flags & 2) != 0)
	{
		CreateSceneEntity();
	}
}

// everything resolved: the properties, the waves and the shader go to the resources, and the
// entity enters the scene
void Water13InstanceNode::CreateSceneEntity()
{
	Water13DefNode* const definition = GetDefinitionPtr<Water13DefNode*>();
	m_properties.SetRenderable(definition->m_renderable);
	definition->m_simulation->SetProperties(&m_properties);
	if (m_waves.Get() != 0)
	{
		definition->m_simulation->BlendToWaves(m_waves->m_waves, 0.0f);
	}
	if (m_shader.Get() != 0)
	{
		g_Water_bLatePass = m_shader->IsTranslucent() != 0;
		SlRenderer::AddRenderTask(this, &Water13InstanceNode::OnSetShader, 0, 0);
	}
	definition->m_simulation->SetWorldMatrix(m_world);
	m_sceneEntity->SetRenderable(SlResPtr<Water13Renderable>(GetDefinitionPtr<Water13DefNode*>()->m_renderable));
	WaterSceneTaskHD_QueueAdd(m_world, m_sceneEntity.Get());
	m_flags |= 4;
	if ((m_nodeFlags & SeNodeBaseFlag_RenderActive) != 0)
	{
		OnActivateRender();
	}
	if ((m_nodeFlags & SeNodeBaseFlag_UpdateActive) != 0)
	{
		OnActivateUpdate();
	}
}

// on the render thread: the renderable takes the instance's shader
void Water13InstanceNode::OnSetShader(SlRenderContext&, void*)
{
	const unsigned int detached = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0;
	const Water13DefNode* definition = detached == 0 ? static_cast<const Water13DefNode*>(m_pDefinition.Get()) : 0;
	if (definition->m_renderable.Get() != 0)
	{
		definition = detached == 0 ? static_cast<const Water13DefNode*>(m_pDefinition.Get()) : 0;
		definition->m_renderable->m_shader = m_shader;
	}
}

void Water13DefNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0045BB30
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\water1.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\water1.bmp";
	m_SE_RTTI.m_pszNamePrefix = "SE_WATER_13_SURFACE_";
}

SE_RTTI* Water13DefNode::GetSE_RTTI() const  // 0x0045B730
{
	return &Water13DefNode::m_SE_RTTI;
}

SE_RTTI* Water13DefNode::GetSE_RTTIPtr() const
{
	return &Water13DefNode::m_SE_RTTI;
}

SeManagerBase* Water13DefNode::GetManager() const  // 0x0045B740
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int Water13DefNode::GetManagerListVisible()  // 0x0045B760
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int Water13DefNode::GetMetaFileSerialise() const  // 0x0045B770
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void Water13DefNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0045B780
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* Water13InstanceNode::GetSE_RTTI() const  // 0x0045B890
{
	return &Water13InstanceNode::m_SE_RTTI;
}

SE_RTTI* Water13InstanceNode::GetSE_RTTIPtr() const
{
	return &Water13InstanceNode::m_SE_RTTI;
}

SeManagerBase* Water13InstanceNode::GetManager() const  // 0x0045B8A0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int Water13InstanceNode::GetManagerListVisible()  // 0x0045B8C0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int Water13InstanceNode::GetMetaFileSerialise() const  // 0x0045B8D0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void Water13InstanceNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0045B8E0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void Water13InstanceNode::OnDeSerialised()
{
	m_flags |= 1;
}

void Water13InstanceNode::OnActivateRender()
{
	if ((m_flags & 4) != 0)
	{
		WaterSceneTaskHD_QueueBegin(m_sceneEntity.Get());
	}
}

void Water13InstanceNode::OnDeactivateRender()
{
	if ((m_flags & 4) != 0)
	{
		WaterSceneTaskHD_QueueEnd(m_sceneEntity.Get());
	}
}

// 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44; the class's own override)
int Water13InstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

// 0x0045BAE0 folded into SeInstanceEntityNode::GetSlSceneObject on PC (vtable slot 73; the class's own override)
SlSceneRef<SlSceneObject > Water13InstanceNode::GetSlSceneObject()
{
	return SlSceneRef<SlSceneObject >(m_sceneEntity.Get());
}
