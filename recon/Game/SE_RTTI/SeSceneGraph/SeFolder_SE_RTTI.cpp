// The SE_RTTI registrations of SeFolder.cpp.

#include "SeSceneGraph/Common/SeDefinitionFolderNode.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"

SE_RTTI SeFolderManager::m_SE_RTTI("SeFolderManager", &SeManagerBase::m_SE_RTTI, "SeFolderManager", (&SeFolderManager::ms_pSE_RTTI_SINGLETON), sizeof(SeFolderManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeFolderManager>, &SePlacementNew<SeFolderManager>, &RttiSlRegisterHandler<SeFolderManager>, &RttiOnCreateObjectFromFile<SeFolderManager>);  // 0x00EB99C0
SE_RTTI SeDefinitionFolderNode::m_SE_RTTI("SeDefinitionFolderNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionFolderNode", reinterpret_cast<SeManagerBase**>(&SeFolderManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionFolderNode), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionFolderNode>, &SePlacementNew<SeDefinitionFolderNode>, &RttiSlRegisterHandler<SeDefinitionFolderNode>, &RttiOnCreateObjectFromFile<SeDefinitionFolderNode>);  // 0x00EB5BF0
SE_RTTI SeInstanceFolderNode::m_SE_RTTI("SeInstanceFolderNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceFolderNode", reinterpret_cast<SeManagerBase**>(&SeFolderManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceFolderNode), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceFolderNode>, &SePlacementNew<SeInstanceFolderNode>, &RttiSlRegisterHandler<SeInstanceFolderNode>, &RttiOnCreateObjectFromFile<SeInstanceFolderNode>);  // 0x00EA2E30
