// The SE_RTTI registrations of SeGI_Attributes.cpp.

#include "SeGI/Common/SeGiDefinitionCameraVolume.h"
#include "SeGI/Common/SeGiDefinitionVolume.h"
#include "SeGI/Common/SeGINodes.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeGI/Common/SeGIManager.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeGiDefinitionVolume::m_SE_RTTI("SeGiDefinitionVolume", &SeDefinitionTransformNode::m_SE_RTTI, "SeGiDefinitionVolume", reinterpret_cast<SeManagerBase**>(&SeGIManager::ms_pSE_RTTI_SINGLETON), sizeof(SeGiDefinitionVolume), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeGiDefinitionVolume>, &SePlacementNew<SeGiDefinitionVolume>, &RttiSlRegisterHandler<SeGiDefinitionVolume>, &RttiOnCreateObjectFromFile<SeGiDefinitionVolume>);  // 0x00EA6738
SE_RTTI SeGiInstanceVolume::m_SE_RTTI("SeGiInstanceVolume", &SeInstanceTransformNode::m_SE_RTTI, "SeGiInstanceVolume", reinterpret_cast<SeManagerBase**>(&SeGIManager::ms_pSE_RTTI_SINGLETON), sizeof(SeGiInstanceVolume), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeGiInstanceVolume>, &SePlacementNew<SeGiInstanceVolume>, &RttiSlRegisterHandler<SeGiInstanceVolume>, &RttiOnCreateObjectFromFile<SeGiInstanceVolume>);  // 0x00EBDC48
SE_RTTI SeGiDefinitionCameraVolume::m_SE_RTTI("SeGiDefinitionCameraVolume", &SeDefinitionTransformNode::m_SE_RTTI, "SeGiDefinitionCameraVolume", reinterpret_cast<SeManagerBase**>(&SeGIManager::ms_pSE_RTTI_SINGLETON), sizeof(SeGiDefinitionCameraVolume), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeGiDefinitionCameraVolume>, &SePlacementNew<SeGiDefinitionCameraVolume>, &RttiSlRegisterHandler<SeGiDefinitionCameraVolume>, &RttiOnCreateObjectFromFile<SeGiDefinitionCameraVolume>);  // 0x00EB1E18
SE_RTTI SeGiInstanceCameraVolume::m_SE_RTTI("SeGiInstanceCameraVolume", &SeInstanceTransformNode::m_SE_RTTI, "SeGiInstanceCameraVolume", reinterpret_cast<SeManagerBase**>(&SeGIManager::ms_pSE_RTTI_SINGLETON), sizeof(SeGiInstanceCameraVolume), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeGiInstanceCameraVolume>, &SePlacementNew<SeGiInstanceCameraVolume>, &RttiSlRegisterHandler<SeGiInstanceCameraVolume>, &RttiOnCreateObjectFromFile<SeGiInstanceCameraVolume>);  // 0x00E9CE08
