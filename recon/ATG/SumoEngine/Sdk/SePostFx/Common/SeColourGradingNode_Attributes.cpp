// The run-time class information accessors of the node classes above: GetManager returns the manager the
// class' SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or
// write words of the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is
// declared extern below. The g_<Class>_RTTI names are descriptive.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SePostFx/Common/SeColourGradingNode_Attributes.h"
#include "SePostFx/Common/SeColourGradingNode.h"

class SeMenu;

SeManagerBase* SeColourGradingDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeColourGradingDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeColourGradingDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeColourGradingDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeColourGradingInstanceNode::GetSE_RTTI() const
{
	return &SeColourGradingInstanceNode::m_SE_RTTI;
}

SE_RTTI* SeColourGradingInstanceNode::GetSE_RTTIPtr() const
{
	return &SeColourGradingInstanceNode::m_SE_RTTI;
}

SeManagerBase* SeColourGradingInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeColourGradingInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeColourGradingInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeColourGradingInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SeColourGradingDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
}

SE_RTTI* SeColourGradingDefinitionNode::GetSE_RTTI() const
{
	return &SeColourGradingDefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeColourGradingDefinitionNode::GetSE_RTTIPtr() const
{
	return &SeColourGradingDefinitionNode::m_SE_RTTI;
}

int SeColourGradingInstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

void SeColourGradingInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
	attributes->AddChild("Red_multiply", SeDataType(7, 0, 0x7FFFFFFF), &m_parameters.m_redMultiply, 1, -1, -1, 0);
	attributes->AddChild("Green_multiply", SeDataType(7, 0, 0x7FFFFFFF), &m_parameters.m_greenMultiply, 1, -1, -1, 0);
	attributes->AddChild("Blue_multiply", SeDataType(7, 0, 0x7FFFFFFF), &m_parameters.m_blueMultiply, 1, -1, -1, 0);
	attributes->AddChild("Blend", SeDataType(7, 0, 0x7FFFFFFF), &m_parameters.m_blend, 1, -1, -1, 0);
}
