#include "SeTextureManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeTexture.h"
#include "SlRender/Common/SlMaterialRegistration.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include <string.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"

#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeTextureData.h"

SePtr<SeDefinitionTextureNode> g_SeTextureManager_DefaultColourGrade;   // 0x00BC4068
unsigned int g_SeDefaultColourGrade_Size = 0x180u;     // 0x00BB7720
unsigned int g_SeDefaultColourGrade_Size2 = 0x900u;    // 0x00BB7724

// Render thread: a system node holds the default colour grade, its material is registered from the
// file bytes built into the game, and the node takes the texture that registration made.
void SeTextureManager::OnCreateObjects_RT_Task(SlRenderContext& context, void*)
{
	SlResPtr<SlTexture> texture;
	g_SeTextureManager_DefaultColourGrade = SeCreateNode<SeDefinitionTextureNode>();
	g_SeTextureManager_DefaultColourGrade->SetUidName("SeDefaultColourGrade", 1);
	g_SeTextureManager_DefaultColourGrade.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	SlMaterialRegistration::RegisterUserDefaultMaterial(context, g_SeDefaultColourGrade_Data, g_SeDefaultColourGrade_Size,
		g_SeDefaultColourGrade_Data2, g_SeDefaultColourGrade_Size2);
	const unsigned int name = SlStringIdHash<56>::Calc("defaultcolourgrading256.defaultcolourgrading256.texture", kFnvOffsetBasis);
	texture = SlResourceDatabase::FindResourceByHash<SlTexture>(name, SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
	g_SeTextureManager_DefaultColourGrade->SetTexture(texture);
	g_SeTextureManager_DefaultColourGrade.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
}

int SeTextureManager::OnOpen()
{
	return 1;
}

void SeTextureManager::OnClose()
{
}

// Render thread: the default colour grade's texture leaves the resource database, the node goes, and
// the default material the create task registered for it goes.
void SeTextureManager::OnDeleteObjects_RT_Task(SlRenderContext& context, void*)
{
	if (g_SeTextureManager_DefaultColourGrade.Get() != 0)
	{
		SlResourceDatabase::UnRegisterResource(g_SeTextureManager_DefaultColourGrade->GetTexture().Get(), SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4);
		g_SeTextureManager_DefaultColourGrade->m_texture = SlResPtr<SlTexture>();
	}
	g_SeTextureManager_DefaultColourGrade = static_cast<SeDefinitionTextureNode*>(0);
	SlMaterialRegistration::UnregisterUserDefaultMaterial(context, g_SeDefaultColourGrade_Data, g_SeDefaultColourGrade_Size,
		g_SeDefaultColourGrade_Data2, g_SeDefaultColourGrade_Size2);
}

void SeTextureManager::OnCreateRuntimeTextureTask(SlRenderContext& context, void* data)
{
	CreateRuntimeTextureData* const task = static_cast<CreateRuntimeTextureData*>(data);
	SlResPtr<SlTexture> texture = SlTexture_Create();
	texture->m_width = task->m_params.m_width;
	texture->m_height = task->m_params.m_height;
	texture->m_depth = task->m_params.m_depth;
	texture->m_arraySize = task->m_params.m_arraySize;
	texture->m_format = task->m_params.m_format;
	texture->m_cubeMap = task->m_params.m_cubeMap;
	texture->m_platform.Create(context, &task->m_params);
	SlResourceDatabase::RegisterResource(texture.Get(), SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 0, 0);
	task->m_pNode->SetTexture(texture);
}

// Format 4 has half a byte a texel and format 1 four bytes; everything else one.
void SeDefinitionTextureNode::OnCopyDataRuntimeTextureTask(SlRenderContext& context, void* data)
{
	const char* source = *static_cast<const char* const*>(data);
	const SlResPtr<SlTexture> texture = GetTexture();
	SlTextureLock lock;
	texture->m_platform.Lock(context, &lock, 0, 0, 2);
	if (lock.m_pBits != 0 && source != 0)
	{
		int remaining = texture->m_height * texture->m_width;
		if (texture->m_format == 4)
		{
			remaining >>= 1;
		}
		else if (texture->m_format == 1)
		{
			remaining *= 4;
		}
		char* target = lock.m_pBits;
		for (; 0 < remaining; remaining -= lock.m_pitch)
		{
			memcpy(target, source, lock.m_pitch);
			source += lock.m_pitch;
			target += lock.m_pitch;
		}
	}
	texture->m_platform.Unlock(context, &lock, 0, 0);
}
