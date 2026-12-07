#include "SeDefinitionSceneNode.h"
#include "SeSceneGraph/Common/SeScene.h"

#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlMemory/Common/SlMemory.h"

#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeMessageManager.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeRTTI.h"
#include "SePostFx/Common/SeDOFNode.h"

#include "SeCore/Common/SeAttribute.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeDefinitionNode.h"
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlSceneDOFTask.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.
// The manager's root is the default scene, a node the engine keeps.

SeSceneManager* SeSceneManager::ms_pSE_RTTI_SINGLETON;            // 0x00E9A37C

// 0x005768C0 folded into RaceApp_FrontEndManager::OnOpen on PC (vtable slot 59; the class's own override)
int SeSceneManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	return 1;
}

// 0x00654060 folded into ScreenSplashManager::DeleteSplashObject on PC (vtable slot 62; the class's own override)
void SeSceneManager::OnDeleteObjects()
{
	m_root = static_cast<SeGraphNode*>(0);
}

// 0x0075B850 folded into SeNodeBase::OnInit on PC (vtable slot 63; the class's own override)
void SeSceneManager::OnClose()
{
}

// 0x0052C8F0 folded into SeDOFTargetDefinitionNode::Instance on PC (identical code)
SePtr<SeInstanceNode > SeDefinitionSceneNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceSceneNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceSceneNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);      // through the vtable (slot 75)
	return SePtr<SeInstanceNode >(instance.Get());
}

SeDefinitionSceneNode::SeDefinitionSceneNode()
{
}

SeInstanceSceneNode::SeInstanceSceneNode()
{
	m_renderBegin = 0;
	m_renderEnd = 0;
}

SE_RTTI* SeDefinitionSceneNode::GetSE_RTTI() const  // 0x00567EC0
{
	return &SeDefinitionSceneNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionSceneNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionSceneNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionSceneNode::GetManager() const  // 0x00567ED0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionSceneNode::GetManagerListVisible()  // 0x00567EF0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionSceneNode::GetMetaFileSerialise() const  // 0x00567F00
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionSceneNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00567F10
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceSceneNode::GetSE_RTTI() const  // 0x00567F20
{
	return &SeInstanceSceneNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceSceneNode::GetSE_RTTIPtr() const
{
	return &SeInstanceSceneNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceSceneNode::GetManager() const  // 0x00567F30
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceSceneNode::GetManagerListVisible()  // 0x00567F50
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceSceneNode::GetMetaFileSerialise() const  // 0x00567F60
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceSceneNode::SetMetaFileSerialise(unsigned int serialise)  // 0x00567F70
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeSceneManager::SeSceneManager()
{
}

SE_RTTI* SeSceneManager::GetSE_RTTI() const  // 0x00568150
{
	return &SeSceneManager::m_SE_RTTI;
}

SE_RTTI* SeSceneManager::GetSE_RTTIPtr() const
{
	return &SeSceneManager::m_SE_RTTI;
}

SeManagerBase* SeSceneManager::GetManager() const  // 0x00568160
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeSceneManager::GetManagerListVisible()  // 0x00568180
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeSceneManager::GetMetaFileSerialise() const  // 0x00568190
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeSceneManager::SetMetaFileSerialise(unsigned int serialise)  // 0x005681A0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// Nothing but its members to let go: the listeners, then the root.
SeSceneManager::~SeSceneManager()
{
}

int SeSceneManager::OnCreateObjects()
{
	SePtr<SeGraphNode>& root = m_root;
	root = SeCreateNode<SeInstanceSceneNode>();
	root->SetUidName("DefaultScene", 1);
	SeNodeBase* const scene = root.Get();
	scene->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	return 1;
}

// A scene leaving the graph first tells the window manager, if there is one, to take it out of
// its windows ("RemoveSceneFromWindows" aimed at the scene), then leaves like any graph node.
void SeInstanceSceneNode::RemoveFromGraph(unsigned int recursive)
{
	static const unsigned int s_windowManagerId = FnvHashString("SeWindowManager");
	static const unsigned int s_removeSceneId = FnvHashString("RemoveSceneFromWindows");
	SeManagerBase* const manager = SeApp::ms_pSingleton->FindManager(s_windowManagerId);
	if (manager != 0)
	{
		SeMessageBase message;
		message.m_pTarget = this;
		// the hash goes to the value word, the one SeWindowManager::OnMessage compares.
		message.m_value = s_removeSceneId;
		message.m_group = 1;
		manager->OnMessage(&message);
	}
	SeGraphNode::RemoveFromGraph(recursive);
}
