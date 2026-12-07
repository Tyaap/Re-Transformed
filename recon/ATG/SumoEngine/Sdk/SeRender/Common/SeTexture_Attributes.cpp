// SeTexture_Attributes.cpp: split from SeTexture.cpp (the Wii U object SeTexture_Attributes holds these functions).
#include "SeRender/Common/SeTexture.h"
#include "SeInstanceTextureNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlTexture.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeTextureManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"

void SeTextureManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x00537440
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

void SeDefinitionTextureNode::SetTexture(SlTexture* texture)
{
	m_texture = SlResPtr<SlTexture>(texture);
}

// A texture definition loaded from a file finds the texture resource of its own uid.
int SeDefinitionTextureNode::OnCreatedObjectFromFile()
{
	const unsigned int uid = m_uid;
	const SlResPtr<SlTexture> texture = SlResourceDatabase::FindResourceByHash<SlTexture>(uid, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
	SetTexture(texture.Get());
	return 1;
}
