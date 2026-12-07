// The run-time class information accessors of the node classes above: GetManager returns the manager the
// class' SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or
// write words of the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is
// declared extern below. The g_<Class>_RTTI names are descriptive.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SePostFx/Common/SeToneMappingNode_Attributes.h"
#include "SePostFx/Common/SeToneMappingNode.h"

class SeMenu;

SeManagerBase* SeToneMappingDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeToneMappingDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeToneMappingDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeToneMappingDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeToneMappingInstanceNode::GetSE_RTTI() const
{
	return &SeToneMappingInstanceNode::m_SE_RTTI;
}

SE_RTTI* SeToneMappingInstanceNode::GetSE_RTTIPtr() const
{
	return &SeToneMappingInstanceNode::m_SE_RTTI;
}

SeManagerBase* SeToneMappingInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeToneMappingInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeToneMappingInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeToneMappingInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeToneMappingDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
}

SE_RTTI* SeToneMappingDefinitionNode::GetSE_RTTI() const
{
	return &SeToneMappingDefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeToneMappingDefinitionNode::GetSE_RTTIPtr() const
{
	return &SeToneMappingDefinitionNode::m_SE_RTTI;
}

int SeToneMappingInstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

void SeToneMappingInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
	attributes->AddChild("Middle_Gray", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_middleGray, 1, -1, -1, 0);
	attributes->AddChild("Bloom_enabled", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_params.m_bloomEnabled, 1, -1, -1, 0);
	attributes->AddChild("Output_texture", SeDataType(5, 0, 0x7FFFFFFF), &m_params.m_outputTexture, 1, -1, -1, 0);
	attributes->AddChild("Bloom_multiplier", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_bloomMultiplier, 1, -1, -1, 0);
	attributes->AddChild("Light_pre_pass_filter_cutoff", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_lightPrePassFilterCutoff, 1, -1, -1, 0);
	attributes->AddChild("Light_pre_pass_offset", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_lightPrePassOffset, 1, -1, -1, 0);
	attributes->AddChild("Pattanaik_adapt_rate", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_pattanaikAdaptRate, 1, -1, -1, 0);
	attributes->AddChild("Blur_pass_count", SeDataType(5, 0, 0x7FFFFFFF), &m_params.m_blurPassCount, 1, -1, -1, 0);
	attributes->AddChild("Blur_kernel_sigma_amount", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_blurKernelSigmaAmount, 1, -1, -1, 0);
	attributes->AddChild("Blue_shift_scale", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_blueShiftScale, 1, -1, -1, 0);
	attributes->AddChild("Blue_shift_offset", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_blueShiftOffset, 1, -1, -1, 0);
}
