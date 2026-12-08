// The SE_RTTI registrations of SgNodeVapourTrail.cpp.

#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/SgNodeVapourTrail.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/DriftZone.h"
#include "Libraries/Race/Source/GameEffectSlipstream.h"

SE_RTTI SeTrailManager::m_SE_RTTI("SeTrailManager", &SeManagerBase::m_SE_RTTI, "SeTrailManager", reinterpret_cast<SeManagerBase**>(&SeTrailManager::ms_pSE_RTTI_SINGLETON), sizeof(SeTrailManager), 208, 0, static_cast<SeManagerBase*>(0),
	&SeCreateObject<SeTrailManager>, &SePlacementNew<SeTrailManager>, &RttiSlRegisterHandler<SeTrailManager>, &RttiOnCreateObjectFromFile<SeTrailManager>);  // 0x00EB9500
SE_RTTI SeDefinitionNodeVapourTrail::m_SE_RTTI("SeDefinitionNodeVapourTrail", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionNodeVapourTrail", reinterpret_cast<SeManagerBase**>(&SeTrailManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionNodeVapourTrail), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionNodeVapourTrail>, &SePlacementNew<SeDefinitionNodeVapourTrail>, &RttiSlRegisterHandler<SeDefinitionNodeVapourTrail>, &RttiOnCreateObjectFromFile<SeDefinitionNodeVapourTrail>);  // 0x00EBA5A0
SE_RTTI SeDefinitionNodeDriftZone::m_SE_RTTI("SeDefinitionNodeDriftZone", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionNodeDriftZone", reinterpret_cast<SeManagerBase**>(&SeTrailManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionNodeDriftZone), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionNodeDriftZone>, &SePlacementNew<SeDefinitionNodeDriftZone>, &RttiSlRegisterHandler<SeDefinitionNodeDriftZone>, &RttiOnCreateObjectFromFile<SeDefinitionNodeDriftZone>);  // 0x00EB41C0
SE_RTTI SeDefinitionNodeSlipstream::m_SE_RTTI("SeDefinitionNodeSlipstream", &SeDefinitionTransformNode::m_SE_RTTI, "SeDefinitionNodeSlipstream", reinterpret_cast<SeManagerBase**>(&SeTrailManager::ms_pSE_RTTI_SINGLETON), sizeof(SeDefinitionNodeSlipstream), 208, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeDefinitionNodeSlipstream>, &SePlacementNew<SeDefinitionNodeSlipstream>, &RttiSlRegisterHandler<SeDefinitionNodeSlipstream>, &RttiOnCreateObjectFromFile<SeDefinitionNodeSlipstream>);  // 0x00EA51D8
SE_RTTI SeInstanceNodeVapourTrail::m_SE_RTTI("SeInstanceNodeVapourTrail", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceNodeVapourTrail", reinterpret_cast<SeManagerBase**>(&SeTrailManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceNodeVapourTrail), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceNodeVapourTrail>, &SePlacementNew<SeInstanceNodeVapourTrail>, &RttiSlRegisterHandler<SeInstanceNodeVapourTrail>, &RttiOnCreateObjectFromFile<SeInstanceNodeVapourTrail>);  // 0x00EB4430
SE_RTTI SeInstanceNodeDriftZone::m_SE_RTTI("SeInstanceNodeDriftZone", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceNodeDriftZone", reinterpret_cast<SeManagerBase**>(&SeTrailManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceNodeDriftZone), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceNodeDriftZone>, &SePlacementNew<SeInstanceNodeDriftZone>, &RttiSlRegisterHandler<SeInstanceNodeDriftZone>, &RttiOnCreateObjectFromFile<SeInstanceNodeDriftZone>);  // 0x00EB7F98
SE_RTTI SeInstanceNodeSlipstream::m_SE_RTTI("SeInstanceNodeSlipstream", &SeInstanceTransformNode::m_SE_RTTI, "SeInstanceNodeSlipstream", reinterpret_cast<SeManagerBase**>(&SeTrailManager::ms_pSE_RTTI_SINGLETON), sizeof(SeInstanceNodeSlipstream), 352, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeInstanceNodeSlipstream>, &SePlacementNew<SeInstanceNodeSlipstream>, &RttiSlRegisterHandler<SeInstanceNodeSlipstream>, &RttiOnCreateObjectFromFile<SeInstanceNodeSlipstream>);  // 0x00EA2970
