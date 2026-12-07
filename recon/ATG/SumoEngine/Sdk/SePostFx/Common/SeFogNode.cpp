#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SePostFx/Common/SeFogNode.h"

#include "SlRender/Common/SlRenderer.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include <new>
#include "SlModel/Common/SlModelLibrary.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"

class SeMenu;

// The run-time class information accessors of the node classes above: GetManager returns the manager the
// class' SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or
// write words of the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is
// declared extern below. The g_<Class>_RTTI names are descriptive.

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

// 0x0052AE90 folded on PC with SeFSAAInstanceNode::OnAddedToGraph
void SeFogInstanceNode::OnActivateRender()
{
	m_params.m_enabled = 1;
}

// 0x0052AE90 folded on PC with SeFSAAInstanceNode::OnAddedToGraph
void SeFogInstanceNode::OnAddedToGraph()
{
	m_params.m_enabled = 1;
}

// 0x0052B770 folded on PC with SeFogInstanceNode::OnRemovedFromGraph
void SeFogInstanceNode::OnDeactivateRender()
{
	m_params.m_enabled = 0;
	SlRenderer::AddRenderTask(this, &SeFogInstanceNode::OnUpdateForSceneManagerTask, &m_params, sizeof(m_params));
}

// 0x00687920 folded on PC with ScreenSplashSgNode::OnCreate
int SeFogInstanceNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

// 0x00568C50 (folded on PC with the other empty SeInstanceNode-derived destructors: the class has nothing
// of its own to free)
SeFogInstanceNode::~SeFogInstanceNode()
{
}

void SeFogInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
	attributes->AddChild("Fog_Colour", SeDataType(17, 0, 0x7FFFFFFF), &m_params, 1, -1, -1, 0);
	attributes->AddChild("Fog_Colour_Intensity", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_intensity, 1, -1, -1, 0);
	attributes->AddChild("Fog_Start", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_near, 1, -1, -1, 0);
	attributes->AddChild("Fog_End", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_far, 1, -1, -1, 0);
	SeAttribute* const child5 = attributes->AddChild("Fog_Max", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_density, 1, -1, -1, 0);
	child5->m_type.m_fMin = 0.0f;
	child5->m_type.m_fMax = 1.0f;
	attributes->AddChild("GroundFog_Top", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_groundFog[0], 1, -1, -1, 0);
	attributes->AddChild("GroundFog_Bottom", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_groundFog[1], 1, -1, -1, 0);
	SeAttribute* const child8 = attributes->AddChild("GroundFog_Max", SeDataType(7, 0, 0x7FFFFFFF), &m_params.m_groundFog[2], 1, -1, -1, 0);
	child8->m_type.m_fMin = 0.0f;
	child8->m_type.m_fMax = 1.0f;
}

SePtr<SeInstanceNode > SeFogDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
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
	return SePtr<SeInstanceNode >(instance.Get());
}

// The node's parameters (m_params) go to the render thread each frame: the task is
// queued with SlRenderer::QueueTask, which takes the address of the member function.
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
