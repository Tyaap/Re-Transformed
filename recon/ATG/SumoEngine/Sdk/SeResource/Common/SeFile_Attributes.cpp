// SeFile_Attributes.cpp: split from SeFile.cpp (the Wii U object SeFile_Attributes holds these functions).

#include "SeResource/Common/SeResource.h"
#include "SlDecompress/Common/SlDecompBufferSet.h"
#include "SeBinaryFileJob.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlDecompress/Common/SlDecompressAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeFile.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"

#include "SlCore/Common/SlDebug.h"

void SeFile::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_nodeNameIsAFilename = 1;
}

void SeBinaryFile::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_managerListVisible = 0;
	m_SE_RTTI.m_nodeNameIsAFilename = 1;
}
