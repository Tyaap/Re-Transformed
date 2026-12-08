// The SE_RTTI registrations of SeMaterial.cpp.

#include "SeRender/Common/SeMaterial.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"

SE_RTTI SeMaterialManager::m_SE_RTTI("SeMaterialManager", &SeManagerBase::m_SE_RTTI, "SeMaterialManager", reinterpret_cast<SeManagerBase**>(&SeMaterialManager::ms_pSE_RTTI_SINGLETON), sizeof(SeMaterialManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeMaterialManager>, &SePlacementNew<SeMaterialManager>, &RttiSlRegisterHandler<SeMaterialManager>, &RttiOnCreateObjectFromFile<SeMaterialManager>);  // 0x00E9C480
SE_RTTI SeDefinitionMaterialNode::m_SE_RTTI("SeDefinitionMaterialNode", &SeDefinitionNode::m_SE_RTTI, "SeDefinitionMaterialNode", reinterpret_cast<SeManagerBase**>(&SeMaterialManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionMaterialNode), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionMaterialNode>, &SePlacementNew<SeDefinitionMaterialNode>, &RttiSlRegisterHandler<SeDefinitionMaterialNode>, &RttiOnCreateObjectFromFile<SeDefinitionMaterialNode>);  // 0x00EA1088
