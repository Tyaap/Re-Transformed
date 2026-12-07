// EmSumoToolManager::EmSumoToolManager() is inline (no copy of its own: it is part of
// SePlacementNew<EmSumoToolManager>).
// The run-time class information accessors of the node classes above: GetManager returns the manager the class' SE_RTTI
// block points at (a word, when set), GetManagerListVisible and Get/SetMetaFileSerialise read or write words of the block
// and GetSE_RTTI returns the block itself. The blocks are statics; each is declared extern below. The g_<Class>_RTTI
// names are descriptive.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include <new>
#include "SlMemory/Common/SlMemory.h"

#include "EmSumoToolNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmRenderer.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"

class SeMenu;

SeManagerBase* EmSumoToolManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int EmSumoToolManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int EmSumoToolManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void EmSumoToolManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The SumoTool managers: the scene manager is a single static object; the texture
// manager and the renderer are kept in the object.
SceneManager g_SceneManager;                                                      // 0x00EC1EC8 (descriptive name)

SceneManager* EmSumoToolManager::GetSceneManager()
{
	return &g_SceneManager;
}

ST_EmRuntimeTextureManager* EmSumoToolManager::GetTextureManager()
{
	return m_pTextureManager;
}

SiffRendererEm* EmSumoToolManager::GetRenderer()
{
	return m_pRenderer;
}

// The scene manager's scene root, as a counted copy.
SePtr<SeNodeBase > SeSceneManager::GetRootNode() const
{
	return m_root;
}

EmSumoToolManager* EmSumoToolManager::ms_pSE_RTTI_SINGLETON;      // 0x00E9A3FC

EmSumoToolNode* g_pEmSumoToolNode = 0;                                    // 0x00E9A98C

int EmSumoToolManager::OnOpen()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	void* const textureMemory = g_pGlobalAllocator->Alloc(sizeof(ST_EmRuntimeTextureManager), 4, 0, 0);
	m_pTextureManager = new (textureMemory) ST_EmRuntimeTextureManager();
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	void* const memory = g_pGlobalAllocator->Alloc(0x170, 0x10, 0, 0);
	SiffRendererEm* const renderer = new (memory) SiffRendererEm();
	m_pRenderer = renderer;
	return m_pTextureManager != 0 && renderer != 0;
}

void EmSumoToolManager::OnClose()
{
	m_pTextureManager->OnClose();
	m_node->RemoveFromGraph(1);
	m_node = static_cast<EmSumoToolNode*>(0);
	ST_EmRuntimeTextureManager* const textures = m_pTextureManager;
	if (textures != 0)
	{
		if (textures->m_textures.m_pData != 0)
		{
			SumoToolGlobalFree(textures->m_textures.m_pData, 0);
		}
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(textures, 0);
	}
	delete m_pRenderer;
}

// All the managers exist: the SumoTool node goes into the scene graph under the scene's root, and
// the SumoTool library is told how to allocate and sets up its renderer.
void EmSumoToolManager::OnPostManagersInitialised()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	void* const memory = g_pGlobalAllocator->Alloc(sizeof(EmSumoToolNode), 4, 0, 0);
	m_node = new (memory) EmSumoToolNode();
	EmSumoToolNode* const node = m_node.Get();
	node->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	m_node->OnCreate();
	const bool onTop = g_SlDisplay_isWidescreen != 1;
	g_pEmSumoToolNode = m_node.Get();
	void* (* const alloc)(unsigned int, int, int, int) = reinterpret_cast<void* (*)(unsigned int, int, int, int)>(&SlGlobalMalloc);
	if (alloc != 0)
	{
		SumoToolGlobalMalloc = alloc;
	}
	void (* const release)(void*, int) = SlGlobalFree;
	if (release != 0)
	{
		SumoToolGlobalFree = release;
	}
	SiffRendererEm_Initialise();
	g_SceneManager.m_defaultLists.m_onTop = onTop;
	const SePtr<SeGraphNode> root(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode());
	if (root.Get() != 0)
	{
		root->AddChildTail(SePtr<SeGraphNode>(m_node.Get()));
	}
	m_node->SetUidName("SumoTool_Renderer", 1);
}

// The scene factory's entry for the manager
// The SumoTool manager drops its node; the manager base's destructor runs after it.

EmSumoToolManager::~EmSumoToolManager()
{
}

SE_RTTI* EmSumoToolManager::GetSE_RTTI() const
{
	return &EmSumoToolManager::m_SE_RTTI;
}

SE_RTTI* EmSumoToolManager::GetSE_RTTIPtr() const
{
	return &EmSumoToolManager::m_SE_RTTI;
}

void EmSumoToolManager::OnDeleteObjects()
{
}

void EmSumoToolManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}
