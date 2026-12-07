// SeScene_Attributes.cpp: split from SeScene.cpp (the Wii U object SeScene_Attributes holds these functions).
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
#include "SeCore/Common/SeRTTI.h"
#include "SePostFx/Common/SeDOFNode.h"

#include "SeCore/Common/SeAttribute.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeDefinitionNode.h"
#include "SeCore/Common/SePtr.h"
#include "SlSceneManager/Common/SlSceneDOFTask.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

void SeSceneManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00567E60
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

void SeDefinitionSceneNode::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00567E70
{
	m_SE_RTTI.m_pszNamePrefix = "SE_SCENE_";
}
