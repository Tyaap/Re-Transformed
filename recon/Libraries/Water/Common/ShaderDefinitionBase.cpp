#include "SeCore/Common/SeRTTI.h"
#include "ShaderDefinitionBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "WaterManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include <intrin.h>

class SeMenu;

extern "C" __declspec(dllimport) int __stdcall IsDebuggerPresent(void);

// The class's static SE_RTTI object (what GetSE_RTTI returns).
// Defined by the file that registers the class, not here.
SeManagerBase* ShaderDefinitionBaseNode::GetManager() const
{
	SeManagerBase** const managerHandle = m_SE_RTTI.m_ppManager;
	if (managerHandle != 0 && *managerHandle != 0)
	{
		return *managerHandle;
	}
	return 0;
}

int ShaderDefinitionBaseNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ShaderDefinitionBaseNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ShaderDefinitionBaseNode::SetMetaFileSerialise(unsigned int value)
{
	m_SE_RTTI.m_metaFileSerialise = value;
}

// The base class has no shader of its own: derived shader definitions override these four.
void ShaderDefinitionBaseNode::SetColourShader(SlRenderContext&)
{
	if (IsDebuggerPresent())
	{
		__debugbreak();
	}
}

void ShaderDefinitionBaseNode::UnSetColourShader(SlRenderContext&)
{
	if (IsDebuggerPresent())
	{
		__debugbreak();
	}
}

void ShaderDefinitionBaseNode::SetDepthShader(SlRenderContext&)
{
	if (IsDebuggerPresent())
	{
		__debugbreak();
	}
}

void ShaderDefinitionBaseNode::UnSetDepthShader(SlRenderContext&)
{
	if (IsDebuggerPresent())
	{
		__debugbreak();
	}
}

ShaderDefinitionBaseNode::~ShaderDefinitionBaseNode()
{
}

SE_RTTI* ShaderDefinitionBaseNode::GetSE_RTTI() const
{
	return &ShaderDefinitionBaseNode::m_SE_RTTI;
}

SE_RTTI* ShaderDefinitionBaseNode::GetSE_RTTIPtr() const
{
	return &ShaderDefinitionBaseNode::m_SE_RTTI;
}

int ShaderDefinitionBaseNode::IsTranslucent()
{
	return 1;
}

void ShaderDefinitionBaseNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}
