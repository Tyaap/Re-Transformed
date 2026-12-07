#include "SeRender/Common/SeTexture.h"
#include "SeInstanceTextureNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlTexture.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeTextureManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SlRender/Common/SlRenderAllocator.h"

SeTextureManager* SeTextureManager::ms_pSE_RTTI_SINGLETON;                                             // 0x00E9A388

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.
SeTextureManager::SeTextureManager()
{
}

// A texture made while the game runs: the node exists straight away, the render thread makes its
// texture, and the overload with data has the render thread copy the pixels in afterwards.
SePtr<SeDefinitionTextureNode> SeTextureManager::CreateRuntimeTexture(SlTextureCreationParams& params)
{
	SePtr<SeDefinitionTextureNode> node(SeCreateNode<SeDefinitionTextureNode>());
	CreateRuntimeTextureData data;
	data.m_pNode = node.Get();
	data.m_params = params;
	SlRenderer::AddRenderTask(this, &SeTextureManager::OnCreateRuntimeTextureTask, &data, sizeof(data));
	return node;
}

SePtr<SeDefinitionTextureNode> SeTextureManager::CreateRuntimeTexture(SlTextureCreationParams& params, void* data, int size)
{
	SePtr<SeDefinitionTextureNode> node(CreateRuntimeTexture(params).Get());
	SlRenderer::AddRenderTask(node.Get(), &SeDefinitionTextureNode::OnCopyDataRuntimeTextureTask, data, size);
	return node;
}

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SeInstanceTextureNode::SeInstanceTextureNode()
{
}

SE_RTTI* SeTextureManager::GetSE_RTTI() const  // 0x00536EF0
{
	return &SeTextureManager::m_SE_RTTI;
}

SE_RTTI* SeTextureManager::GetSE_RTTIPtr() const
{
	return &SeTextureManager::m_SE_RTTI;
}

SeManagerBase* SeTextureManager::GetManager() const  // 0x00536F00
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeTextureManager::GetManagerListVisible()  // 0x00536F20
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeTextureManager::GetMetaFileSerialise() const  // 0x00536F30
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeTextureManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00536F40
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceTextureNode::GetSE_RTTI() const  // 0x00536F50
{
	return &SeInstanceTextureNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceTextureNode::GetSE_RTTIPtr() const
{
	return &SeInstanceTextureNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceTextureNode::GetManager() const  // 0x00536F60
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceTextureNode::GetManagerListVisible()  // 0x00536F80
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceTextureNode::GetMetaFileSerialise() const  // 0x00536F90
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceTextureNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00536FA0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeTextureManager::OnCreateObjects()
{
	SlRenderer::QueueFunctionTask(&SeTextureManager::OnCreateObjects_RT_Task, 0, 0);
	return 1;
}

// The texture goes on the render thread: the task keeps a reference until it runs.

void SlTexture_ReleaseRef(SlRenderContext&, void* data)
{
	SlTexture* const texture = static_cast<SlTexture*>(data);
	if (InterlockedDecrement(&texture->m_refCount) == 0 && texture != 0)
	{
		texture->~SlTexture();
		g_SlRenderAllocator.Free(texture);
	}
}

void SeTextureManager::OnDeleteObjects()
{
	SlRenderer::AddRenderTask(this, &SeTextureManager::OnDeleteObjects_RT_Task, 0, 0);
}

SeDefinitionTextureNode::SeDefinitionTextureNode()
{
	m_unknown88 = 0xBADF00D;
	m_unknown8C = 0xBADF00D;
}

// The definition's texture, counted.
SlResPtr<SlTexture > SeDefinitionTextureNode::GetTexture() const
{
	return m_texture;
}

SE_RTTI* SeDefinitionTextureNode::GetSE_RTTI() const  // 0x005370D0
{
	return &SeDefinitionTextureNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionTextureNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionTextureNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionTextureNode::GetManager() const  // 0x005370E0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionTextureNode::GetManagerListVisible()  // 0x00537100
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionTextureNode::GetMetaFileSerialise() const  // 0x00537110
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionTextureNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00537120
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeDefinitionTextureNode::OnScheduledForDeletion()
{
	SlTexture* const texture = m_texture.Get();
	if (texture != 0)
	{
		InterlockedIncrement(&texture->m_refCount);
		SlRenderer::QueueFunctionTask(&SlTexture_ReleaseRef, texture, 0);
	}
	m_texture = SlResPtr<SlTexture >();
	return SeDefinitionNode::OnScheduledForDeletion();
}

SeDefinitionTextureNode::~SeDefinitionTextureNode()
{
	// m_texture is released by its own destructor
}
