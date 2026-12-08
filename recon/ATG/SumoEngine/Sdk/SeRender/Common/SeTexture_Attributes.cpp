#include "SeTexture.h"
#include "SeInstanceTextureNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlTexture.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeTextureManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeCreateNode.h"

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
	const SlResPtr<SlTexture> texture = SlResourceDatabase::FindResourceByHash<SlTexture>(m_uid, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
	SetTexture(texture.Get());
	return 1;
}
