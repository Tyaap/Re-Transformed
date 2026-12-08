#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeFogNode.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include <new>

class SeMenu;

SeManagerBase* SeFogDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeFogDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeFogDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeFogDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeFogInstanceNode::GetSE_RTTI() const
{
	return &SeFogInstanceNode::m_SE_RTTI;
}

SE_RTTI* SeFogInstanceNode::GetSE_RTTIPtr() const
{
	return &SeFogInstanceNode::m_SE_RTTI;
}

SeManagerBase* SeFogInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeFogInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeFogInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeFogInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// white fog at 0.3 intensity from 150 to 2000, density 0.5, the ground fog from -500
SeFogInstanceParams::SeFogInstanceParams()
{
	m_colour[0] = 1.0f;
	m_enabled = 0;
	m_colour[1] = 1.0f;
	m_colour[2] = 1.0f;
	m_colour[3] = 1.0f;
	m_intensity = 0.3f;
	m_near = 150.0f;
	m_far = 2000.0f;
	m_density = 0.5f;
	m_groundFog[0] = 0.0f;
	m_groundFog[1] = -500.0f;
	m_groundFog[2] = 0.0f;
}

void SeFogDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
}

// The render thread's part: the fog parameters copied for it go to the model library: the fog
// range (near, far, the density while on, one over the range length), the colour scaled by the
// intensity and the ground fog.
void SeFogInstanceNode::OnUpdateForSceneManagerTask(SlRenderContext& context, void* data)
{
	const SeFogInstanceParams* const fog = static_cast<const SeFogInstanceParams*>(data);
	const float inverseRange = fog->m_far != fog->m_near ? 1.0f / (fog->m_far - fog->m_near) : 0.0f;
	const float density = fog->m_enabled != 0 ? fog->m_density : 0.0f;
	SlSimdMath::SlVector4 params;
	params = SlSimdMath::SlVec(fog->m_near, fog->m_far, density, inverseRange);
	SlModelLibrary::SetFogParams(context, params);
	SlSimdMath::SlVector4 colour;
	colour = SlSimdMath::SlVec(fog->m_colour[0] * fog->m_intensity, fog->m_colour[1] * fog->m_intensity, fog->m_colour[2] * fog->m_intensity, fog->m_colour[3] * fog->m_intensity);
	SlModelLibrary::SetFogColour(context, colour);
	SlModelLibrary::SetGroundFogParams(context, fog->m_groundFog[0], fog->m_groundFog[1], fog->m_groundFog[2]);
}

SE_RTTI* SeFogDefinitionNode::GetSE_RTTI() const
{
	return &SeFogDefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeFogDefinitionNode::GetSE_RTTIPtr() const
{
	return &SeFogDefinitionNode::m_SE_RTTI;
}

int SeFogInstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

void SeFogInstanceNode::OnActivateRender()
{
	m_params.m_enabled = 1;
}

void SeFogInstanceNode::OnAddedToGraph()
{
	m_params.m_enabled = 1;
}

void SeFogInstanceNode::OnDeactivateRender()
{
	m_params.m_enabled = 0;
	SlRenderer::AddRenderTask(this, &SeFogInstanceNode::OnUpdateForSceneManagerTask, &m_params, sizeof(m_params));
}

int SeFogInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

SeFogInstanceNode::~SeFogInstanceNode()
{
}

void SeFogInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
	attributes->AddChild("Fog_Colour", SeDataType(kDataType_Colour, 0, 0x7FFFFFFF), &m_params, 1, -1, -1, 0);
	attributes->AddChild("Fog_Colour_Intensity", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_intensity, 1, -1, -1, 0);
	attributes->AddChild("Fog_Start", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_near, 1, -1, -1, 0);
	attributes->AddChild("Fog_End", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_far, 1, -1, -1, 0);
	SeAttribute* const fogMax = attributes->AddChild("Fog_Max", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_density, 1, -1, -1, 0);
	fogMax->m_type.m_fMin = 0.0f;
	fogMax->m_type.m_fMax = 1.0f;
	attributes->AddChild("GroundFog_Top", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_groundFog[0], 1, -1, -1, 0);
	attributes->AddChild("GroundFog_Bottom", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_groundFog[1], 1, -1, -1, 0);
	SeAttribute* const groundFogMax = attributes->AddChild("GroundFog_Max", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_params.m_groundFog[2], 1, -1, -1, 0);
	groundFogMax->m_type.m_fMin = 0.0f;
	groundFogMax->m_type.m_fMax = 1.0f;
}

SePtr<SeInstanceNode> SeFogDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeFogInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeFogInstanceNode>(this, ownName, m_uid);
	}
	SeFogDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

// The node's parameters (m_params) go to the render thread each frame: the task is
// queued with SlRenderer::AddRenderTask, which takes the address of the member function.
void SeFogInstanceNode::OnRender()
{
	SlRenderer::AddRenderTask(this, &SeFogInstanceNode::OnUpdateForSceneManagerTask, &m_params, sizeof(m_params));
}

// the fog stops and the render thread is told, with the parameters
void SeFogInstanceNode::OnRemovedFromGraph()
{
	m_params.m_enabled = 0;
	SlRenderer::AddRenderTask(this, &SeFogInstanceNode::OnUpdateForSceneManagerTask, &m_params, sizeof(m_params));
}
