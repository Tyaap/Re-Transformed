#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeDOFNode.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SlRender/Common/SlRenderer.h"
#include "SeCore/Common/SeCreateNode.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeApp.h"
#include "SlSceneManager/Common/SlSceneDOFTask.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SePostFxManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include <new>

class SeMenu;

SeManagerBase* SeDOFDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDOFDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDOFDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDOFDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDOFInstanceNode::GetSE_RTTI() const
{
	return &SeDOFInstanceNode::m_SE_RTTI;
}

SE_RTTI* SeDOFInstanceNode::GetSE_RTTIPtr() const
{
	return &SeDOFInstanceNode::m_SE_RTTI;
}

SeManagerBase* SeDOFInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDOFInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDOFInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDOFInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDOFTargetDefinitionNode::GetSE_RTTI() const
{
	return &SeDOFTargetDefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeDOFTargetDefinitionNode::GetSE_RTTIPtr() const
{
	return &SeDOFTargetDefinitionNode::m_SE_RTTI;
}

SeManagerBase* SeDOFTargetDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDOFTargetDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDOFTargetDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDOFTargetDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDOFTargetInstanceNode::GetSE_RTTI() const
{
	return &SeDOFTargetInstanceNode::m_SE_RTTI;
}

SE_RTTI* SeDOFTargetInstanceNode::GetSE_RTTIPtr() const
{
	return &SeDOFTargetInstanceNode::m_SE_RTTI;
}

SeManagerBase* SeDOFTargetInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeDOFTargetInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDOFTargetInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDOFTargetInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the target's focus: 5 to 10 near, 50 to 100 far, at full strength
SeDOFTargetParameters::SeDOFTargetParameters()
{
	m_nearUnblurredDist = 5.0f;
	m_nearBlurredDist = 10.0f;
	m_farUnblurredDist = 50.0f;
	m_farBlurredDist = 100.0f;
	m_nearBlurStrength = 1.0f;
	m_farBlurStrength = 1.0f;
}

void SeDOFDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
}

void SeDOFInstanceNode::OnUpdateForSceneManagerTask(SlRenderContext&, void* taskData)
{
	const SeDOFParameters& data = *static_cast<const SeDOFParameters*>(taskData);
	SlSimdMath::SlVector4 position;
	position = g_SlVector4_Zero;
	SeNodeBase* const target = m_parameters.m_target.Get();
	if (target == 0)
	{
		SlSceneDOFTask::SetDOFParams(data.m_disable == 0,
			data.m_nearUnblurredDist, data.m_nearBlurredDist, data.m_farUnblurredDist, data.m_farBlurredDist,
			data.m_nearBlurStrength, data.m_farBlurStrength, data.m_blend0, data.m_blend1, data.m_blend2,
			data.m_fullResolutionBlur != 0, false, position);
	}
	else if (target->GetSE_RTTI()->IsA(SeDOFTargetInstanceNode::m_SE_RTTI))
	{
		const SeDOFTargetInstanceNode* const focus = static_cast<const SeDOFTargetInstanceNode*>(target);
		position = focus->m_world.row[3];
		SlSceneDOFTask::SetDOFParams(data.m_disable == 0,
			focus->m_parameters.m_nearUnblurredDist, focus->m_parameters.m_nearBlurredDist,
			focus->m_parameters.m_farUnblurredDist, focus->m_parameters.m_farBlurredDist,
			focus->m_parameters.m_nearBlurStrength, focus->m_parameters.m_farBlurStrength, data.m_blend0, data.m_blend1, data.m_blend2,
			data.m_fullResolutionBlur != 0, true, position);
	}
	else if (SeApp::ms_pSingleton->RTTIDerivesFrom(*target->GetSE_RTTI(), SeInstanceTransformNode::m_SE_RTTI))
	{
		position = static_cast<const SeInstanceTransformNode*>(target)->m_world.row[3];
		SlSceneDOFTask::SetDOFParams(data.m_disable == 0,
			data.m_nearUnblurredDist, data.m_nearBlurredDist, data.m_farUnblurredDist, data.m_farBlurredDist,
			data.m_nearBlurStrength, data.m_farBlurStrength, data.m_blend0, data.m_blend1, data.m_blend2,
			data.m_fullResolutionBlur != 0, true, position);
	}
}

SE_RTTI* SeDOFDefinitionNode::GetSE_RTTI() const
{
	return &SeDOFDefinitionNode::m_SE_RTTI;
}

SE_RTTI* SeDOFDefinitionNode::GetSE_RTTIPtr() const
{
	return &SeDOFDefinitionNode::m_SE_RTTI;
}

int SeDOFInstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

int SeDOFTargetInstanceNode::OnCreatedObjectFromFile()
{
	return 1;
}

void SeDOFTargetInstanceNode::OnRender()
{
}

void SeDOFTargetDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
}

void SeDOFInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
	attributes->AddChild("Direct_Settings", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Near_unblurred_dist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_parameters.m_nearUnblurredDist, 1, -1, -1, 0);
	attributes->AddChild("Near_blurred_dist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_parameters.m_nearBlurredDist, 1, -1, -1, 0);
	attributes->AddChild("Far_unblurred_dist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_parameters.m_farUnblurredDist, 1, -1, -1, 0);
	attributes->AddChild("Far_blurred_dist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_parameters.m_farBlurredDist, 1, -1, -1, 0);
	SeAttribute* const nearBlurStrength = attributes->AddChild("Near_blur_strength", SeDataType(0x807, 0, 0x7FFFFFFF), &m_parameters.m_nearBlurStrength, 1, -1, -1, 0);
	nearBlurStrength->m_type.m_fMin = 0.0f;
	nearBlurStrength->m_type.m_fMax = 1.0f;
	SeAttribute* const farBlurStrength = attributes->AddChild("Far_blur_strength", SeDataType(0x807, 0, 0x7FFFFFFF), &m_parameters.m_farBlurStrength, 1, -1, -1, 0);
	farBlurStrength->m_type.m_fMin = 0.0f;
	farBlurStrength->m_type.m_fMax = 1.0f;
	attributes->AddChild("DOF_Target_Settings", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("DOF_Target_Node", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_parameters.m_target, 1, -1, -1, 0);
	attributes->AddChild("DOF_Target_Node_Uid", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_parameters.m_targetUid, 1, -1, -1, 0);
	attributes->AddChild("Debug_Attributes", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Disable_DOF", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_parameters.m_disable, 1, -1, -1, 0);
	attributes->AddChild("blend0", SeDataType(0x10007, 0, 0x7FFFFFFF), &m_parameters.m_blend0, 1, -1, -1, 0);
	attributes->AddChild("blend1", SeDataType(0x10007, 0, 0x7FFFFFFF), &m_parameters.m_blend1, 1, -1, -1, 0);
	attributes->AddChild("blend2", SeDataType(0x10007, 0, 0x7FFFFFFF), &m_parameters.m_blend2, 1, -1, -1, 0);
	attributes->AddChild("Full_Resolution_Blur", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_parameters.m_fullResolutionBlur, 1, -1, -1, 0);
}

void SeDOFTargetInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "PostFx";
	SeAttribute* const nearUnblurredDist = attributes->AddChild("Near_unblurred_dist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_parameters.m_nearUnblurredDist, 1, -1, -1, 0);
	nearUnblurredDist->m_type.m_fMin = 0.0f;
	SeAttribute* const nearBlurredDist = attributes->AddChild("Near_blurred_dist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_parameters.m_nearBlurredDist, 1, -1, -1, 0);
	nearBlurredDist->m_type.m_fMin = 0.0f;
	SeAttribute* const farUnblurredDist = attributes->AddChild("Far_unblurred_dist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_parameters.m_farUnblurredDist, 1, -1, -1, 0);
	farUnblurredDist->m_type.m_fMin = 0.0f;
	SeAttribute* const farBlurredDist = attributes->AddChild("Far_blurred_dist", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_parameters.m_farBlurredDist, 1, -1, -1, 0);
	farBlurredDist->m_type.m_fMin = 0.0f;
	SeAttribute* const nearBlurStrength = attributes->AddChild("Near_blur_strength", SeDataType(0x807, 0, 0x7FFFFFFF), &m_parameters.m_nearBlurStrength, 1, -1, -1, 0);
	nearBlurStrength->m_type.m_fMin = 0.0f;
	nearBlurStrength->m_type.m_fMax = 1.0f;
	SeAttribute* const farBlurStrength = attributes->AddChild("Far_blur_strength", SeDataType(0x807, 0, 0x7FFFFFFF), &m_parameters.m_farBlurStrength, 1, -1, -1, 0);
	farBlurStrength->m_type.m_fMin = 0.0f;
	farBlurStrength->m_type.m_fMax = 1.0f;
}

// depth of field defaults: sharp from 10 to 50, blurred out to 1 near and 200 far, the three blends split evenly
SeDOFParameters::SeDOFParameters()
{
	m_nearUnblurredDist = 10.0f;
	m_disable = 0;
	m_nearBlurredDist = 1.0f;
	m_fullResolutionBlur = 0;
	m_farUnblurredDist = 50.0f;
	m_farBlurredDist = 200.0f;
	m_nearBlurStrength = 1.0f;
	m_farBlurStrength = 1.0f;
	m_blend0 = 0.3334f;
	m_blend1 = 0.3333f;
	m_blend2 = 0.3333f;
	m_targetUid = 0;
}

// After loading, the focus target is found from its uid through the application (FindNodeByUid, definitions
// and instances); resolved when it was found and the instance base resolved.
int SeDOFInstanceNode::OnPostLoadResolve()
{
	int resolved = 1;
	if (m_parameters.m_targetUid != 0)
	{
		m_parameters.m_target = SeApp::ms_pSingleton->FindNodeByUid(m_parameters.m_targetUid, 1, 1);
		resolved &= m_parameters.m_target.Get() != 0;
	}
	return SeInstanceNode::OnPostLoadResolve() & resolved;
}

SePtr<SeInstanceNode> SeDOFTargetDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceSceneNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeInstanceSceneNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}

// The node's parameters go to the render thread each frame: the task is
// queued with SlRenderer::AddRenderTask, which takes the address of the member function.
void SeDOFInstanceNode::OnRender()
{
	SlRenderer::AddRenderTask(this, &SeDOFInstanceNode::OnUpdateForSceneManagerTask, &m_parameters, sizeof(m_parameters));
}

SePtr<SeInstanceNode> SeDOFDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeDOFInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<SeDOFInstanceNode>(this, ownName, m_uid);
	}
	InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode>(instance.Get());
}
