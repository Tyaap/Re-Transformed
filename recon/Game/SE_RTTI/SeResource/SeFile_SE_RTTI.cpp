// The SE_RTTI registrations of SeFile.cpp.

#include "SeResource/Common/SeFile.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeResource/Common/SeResource.h"

SE_RTTI SeFile::m_SE_RTTI("SeFile", &SeDefinitionNode::m_SE_RTTI, "SeFile", reinterpret_cast<SeManagerBase**>(&SeResourceManager::ms_pSE_RTTI_SINGLETON), sizeof(SeFile), 128, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeFile>, &SePlacementNew<SeFile>, &RttiSlRegisterHandler<SeFile>, &RttiOnCreateObjectFromFile<SeFile>);  // 0x00EA3090
SE_RTTI SeBinaryFile::m_SE_RTTI("SeBinaryFile", &SeFile::m_SE_RTTI, "SeBinaryFile", reinterpret_cast<SeManagerBase**>(&SeResourceManager::ms_pSE_RTTI_SINGLETON), sizeof(SeBinaryFile), 160, 0, static_cast<SeNodeBase*>(0),
	&SeCreateObject<SeBinaryFile>, &SePlacementNew<SeBinaryFile>, &RttiSlRegisterHandler<SeBinaryFile>, &RttiOnCreateObjectFromFile<SeBinaryFile>);  // 0x00E9E828
