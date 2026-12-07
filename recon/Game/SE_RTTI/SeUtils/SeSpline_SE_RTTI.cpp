// The SE_RTTI registrations of SeSpline.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "SeUtils/Common/SeSpline.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeUtils/Common/SeSpline_Attributes.h"
#include "SeSceneGraph/Common/SeTransform.h"

SE_RTTI SeSplineManager::m_SE_RTTI("SeSplineManager", &SeManagerBase::m_SE_RTTI, "SeSplineManager", reinterpret_cast<SeManagerBase**>(&SeSplineManager::ms_pSE_RTTI_SINGLETON), 0xD0, 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeSplineManager>, &SePlacementNew<SeSplineManager>, &RttiSlRegisterHandler<SeSplineManager>, &RttiOnCreateObjectFromFile<SeSplineManager>);  // 0x00EAEE98
SE_RTTI SeDefinitionSplinePoint::m_SE_RTTI("SeDefinitionSplinePoint", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionSplinePoint", reinterpret_cast<SeManagerBase**>(&SeSplineManager::ms_pSE_RTTI_SINGLETON), 0x130, 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionSplinePoint>, &SePlacementNew<SeDefinitionSplinePoint>, &RttiSlRegisterHandler<SeDefinitionSplinePoint>, &RttiOnCreateObjectFromFile<SeDefinitionSplinePoint>);  // 0x00EAD938
SE_RTTI SeInstanceSplinePoint::m_SE_RTTI("SeInstanceSplinePoint", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceSplinePoint", reinterpret_cast<SeManagerBase**>(&SeSplineManager::ms_pSE_RTTI_SINGLETON), 0x1C0, 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceSplinePoint>, &SePlacementNew<SeInstanceSplinePoint>, &RttiSlRegisterHandler<SeInstanceSplinePoint>, &RttiOnCreateObjectFromFile<SeInstanceSplinePoint>);  // 0x00EBA340
SE_RTTI SeDefinitionSplineNode::m_SE_RTTI("SeDefinitionSplineNode", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionSplineNode", reinterpret_cast<SeManagerBase**>(&SeSplineManager::ms_pSE_RTTI_SINGLETON), 0xE0, 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionSplineNode>, &SePlacementNew<SeDefinitionSplineNode>, &RttiSlRegisterHandler<SeDefinitionSplineNode>, &RttiOnCreateObjectFromFile<SeDefinitionSplineNode>);  // 0x00EAF0F8
SE_RTTI SeInstanceSplineNode::m_SE_RTTI("SeInstanceSplineNode", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceSplineNode", reinterpret_cast<SeManagerBase**>(&SeSplineManager::ms_pSE_RTTI_SINGLETON), 0x190, 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceSplineNode>, &SePlacementNew<SeInstanceSplineNode>, &RttiSlRegisterHandler<SeInstanceSplineNode>, &RttiOnCreateObjectFromFile<SeInstanceSplineNode>);  // 0x00EA2250
