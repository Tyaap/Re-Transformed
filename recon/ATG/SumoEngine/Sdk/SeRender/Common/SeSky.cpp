// SeSky.cpp: split from SeSky_Attributes.cpp (the Wii U object SeSky holds these functions).
#include "SeRender/Common/SeSky.h"
#include "SeSkyManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeRender/Common/SeEntity.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SlSceneManager/Common/SlSceneManager.h"
#include "SlSceneManager/Common/SlSceneModel.h"
#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlModel/Common/SlModel.h"
#include "SeEntitySceneSetup.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlModel/Common/SlModelResource.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include "SeCore/Common/SeRTTI.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SeSkyManager::SeSkyManager()
{
}

SeDefinitionSkyNode::SeDefinitionSkyNode()
{
}

int SeInstanceSkyNode::OnCreateObjects()
{
	return SeInstanceEntityNode::OnCreateObjects();
}

SE_RTTI* SeSkyManager::GetSE_RTTI() const  // 0x00537620
{
	return &SeSkyManager::m_SE_RTTI;
}

SeManagerBase* SeSkyManager::GetManager() const  // 0x00537630
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeSkyManager::GetManagerListVisible()  // 0x00537650
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeSkyManager::GetMetaFileSerialise() const  // 0x00537660
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeSkyManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00537670
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionSkyNode::GetSE_RTTI() const  // 0x00537680
{
	return &SeDefinitionSkyNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionSkyNode::GetManager() const  // 0x00537690
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionSkyNode::GetManagerListVisible()  // 0x005376B0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionSkyNode::GetMetaFileSerialise() const  // 0x005376C0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionSkyNode::SetMetaFileSerialise(unsigned int serialise)  // 0x005376D0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceSkyNode::GetSE_RTTI() const  // 0x00537760
{
	return &SeInstanceSkyNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceSkyNode::GetManager() const  // 0x00537770
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceSkyNode::GetManagerListVisible()  // 0x00537790
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceSkyNode::GetMetaFileSerialise() const  // 0x005377A0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceSkyNode::SetMetaFileSerialise(unsigned int serialise)  // 0x005377B0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeInstanceSkyNode::SeInstanceSkyNode()
{
	m_entityFlags.m_forceForwardRender = 1;
	m_entityFlags.m_shadowCast = 0;
	m_sortLayer = -127;
}

SeInstanceSkyNode::~SeInstanceSkyNode()
{
}

// An instance made from the definition (with the definition's name and a uid stamp when it has no
// name of its own), filled in and given the definition's data.

SePtr<SeInstanceNode> SeDefinitionSkyNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceSkyNode> instance;
	if (name == 0)
	{
		instance = SeCreateNode<SeInstanceSkyNode>(this, GetName(), m_uid);
	}
	else
	{
		instance = SeCreateNode<SeInstanceSkyNode>(this, name);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return instance;
}

// render thread: without a model yet the sky gets the definition's (an instance of its own when it
// has an animator), its bounds centre and passes; then it takes the world matrix and joins the
// scene like an entity, but drawn unlit, always with flags 2, sort layer 0 and draw mask bits 13
// and 14 clear
void SeInstanceSkyNode::OnAddToSceneManagerTask(SlRenderContext& context, void* data)
{
	const SeEntitySceneSetup* const setup = static_cast<const SeEntitySceneSetup*>(data);
	if (m_pSceneEntity->GetModel().Get() == 0 && setup->m_pModel != 0)
	{
		SlResPtr<SlModel> instance;
		if (setup->m_pAnimator != 0)
		{
			instance = SlModel::Create();
			instance->Instance(context, SlResPtr<SlModel>(setup->m_pModel), 0);
		}
		else
		{
			instance = SlResPtr<SlModel>(setup->m_pModel);
		}
		m_pSceneEntity->SetModel(instance);
		m_pSceneEntity->m_boundingSphere = instance->m_centre;
		m_pSceneEntity->UpdateCullSphere();
		m_pSceneEntity->m_passFlags = instance->m_pResource->m_passFlags;
	}
	if (m_pSceneEntity->GetModel().Get() != 0 && (m_graphFlags & 2) == 0)
	{
		SlSimdMath::SlMat(setup->m_world).Store(m_pSceneEntity->m_matrix);
		m_pSceneEntity->UpdateCullSphere();
		SeWindowManager::ms_pSceneManager->AddUnlitEntity(SlSceneRef<SlSceneEntity>(m_pSceneEntity));
		m_graphFlags |= 2;
	}
}

// out of the scene (the sky is an unlit entity), its model let go

void SeInstanceSkyNode::OnRemoveFromSceneManagerTask(SlRenderContext&, void*)
{
	if ((m_graphFlags & 2) == 0)
	{
		return;
	}
	SeWindowManager::ms_pSceneManager->RemoveUnlitEntity(SlSceneRef<SlSceneEntity>(m_pSceneEntity));
	m_graphFlags &= 0xFFFFFFFD;
	m_pSceneEntity->SetModel(SlResPtr<SlModel>());
}

void SeInstanceSkyNode::OnAddedToGraph()
{
	SeGraphNode::OnAddedToGraph();
	SeEntitySceneSetup setup;
	const SeDefinitionNode* const definition = m_pDefinition;
	setup.m_pModel = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && definition != 0 ? static_cast<const SeDefinitionEntityNode*>(definition)->m_model.Get() : 0;
	SlSimdMath::SlMat(m_world).Store(setup.m_world);
	setup.m_entityFlags = 2;
	setup.m_sortLayer = 0;
	setup.m_drawMask = 0xFFFF9FFF;
	setup.m_pAnimator = m_pAnimator;
	SlRenderer::AddRenderTask(this, &SeInstanceSkyNode::OnAddToSceneManagerTask, &setup, sizeof(setup));
}

void SeInstanceSkyNode::OnRemovedFromGraph()
{
	SlRenderer::AddRenderTask(this, &SeInstanceSkyNode::OnRemoveFromSceneManagerTask, 0, 0);
}
