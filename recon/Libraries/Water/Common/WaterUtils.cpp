// The water shaders' texture slots (see Libraries/Water/Common/WaterShaderUtils.h): a name hash is looked up as a
// texture definition through the texture definitions' manager; a node whose texture is missing
// is asked to load it and checked again; at render-thread creation each node's
// texture goes into its material sampler unless the sampler already holds it.
// The names are descriptive.
#include "SeCore/Common/SeRTTI.h"
#include "SeRender/Common/SeTexture.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "WaterShaderUtils.h"

int WaterUtils_ResolveTextureNode(SePtr<SeDefinitionTextureNode>& node, const unsigned int& hash)
{
	if (hash == 0)
	{
		return 1;
	}
	SeManagerBase** const manager = SeDefinitionTextureNode::m_SE_RTTI.m_ppManager;
	SeManagerBase* const textures = manager != 0 && *manager != 0 ? *manager : 0;
	const SePtr<SeDefinitionNode> found = textures->FindDefinition(hash);
	node = SePtr<SeDefinitionTextureNode>(static_cast<SeDefinitionTextureNode*>(found.Get()));
	return node.Get() != 0;
}

int WaterUtils_IsTextureLoaded(const SePtr<SeDefinitionTextureNode>& node)
{
	if (node.Get() == 0)
	{
		return 0;
	}
	if (node->GetTexture().Get() == 0)
	{
		// the node's texture loaded as after a file load
		node->OnCreatedObjectFromFile();
	}
	return node->GetTexture().Get() != 0;
}

void WaterUtils_SetMaterialTexture(const SePtr<SeDefinitionTextureNode>& node, SlRenderContext& context,
	SlResPtr<SlMaterial2>& material, unsigned int sampler)
{
	SlTexture* texture = 0;
	if (node.Get() != 0)
	{
		texture = node->GetTexture().Get();
	}
	// the sampler's current texture
	SlTexture* const current = material->GetTexture(context, sampler).Get();
	if (current == texture)
	{
		return;
	}
	const SlResPtr<SlTexture> keep(texture);
	if (sampler < 8)
	{
		SlSampler* const slot = material->m_samplers[sampler];
		if (slot != 0)
		{
			slot->SetTexture(context, keep);
		}
	}
}
