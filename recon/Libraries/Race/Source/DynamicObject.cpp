#include "Libraries/Race/Source/DynamicObject.h"

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SePtrBase.h"

#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeApp.h"

#include "SeUtils/Common/SeSpline.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "DynamicObjectManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The run-time class information accessors of the node classes above: GetManager returns the manager
// the class' SE_RTTI block points at, when set, GetManagerListVisible and
// Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns
// the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.
// After loading, an object without its spline finds it from its hash through the application
// (FindNodeByUid); resolved once it has the spline and the transform node resolved.

class SeMenu;
// the control types' names by value (the "Type" attribute's enum values). Guessed: the name.
static const char* const s_DynamicObjectControlTypeNames[4] = { "WaterFloat", "ChevronController", "FormationController", "SonicRing" };   // 0x00B645C8

DynamicObjectDefinitionNode::DynamicObjectDefinitionNode()
{
}

SE_RTTI* DynamicObjectDefinitionNode::GetSE_RTTI() const
{
	return &DynamicObjectDefinitionNode::m_SE_RTTI;
}

SE_RTTI* DynamicObjectDefinitionNode::GetSE_RTTIPtr() const
{
	return &DynamicObjectDefinitionNode::m_SE_RTTI;
}

int DynamicObjectDefinitionNode::OnReset()
{
	return 1;
}

void DynamicObjectInstanceNode::DebugRenderChevronControl()
{
}

void DynamicObjectDefinitionNode::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0065AC90 folded on PC with SurfaceWaveSwapInstanceNode::OnCreatedObjectFromFile
int DynamicObjectInstanceNode::OnCreatedObjectFromFile()
{
	OnCreate();
	return 1;
}

int DynamicObjectDefinitionNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int DynamicObjectDefinitionNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void DynamicObjectDefinitionNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

DynamicObjectDefinitionNode::~DynamicObjectDefinitionNode()
{
}

// Created: no water floater yet and its timer cleared; the PC then jumps to the
// shared "return 1" body.
int DynamicObjectInstanceNode::OnCreate()
{
	m_controlState = kControlState_Init;
	m_controlTimer = 0.0f;
	return SeInstanceTransformNode::OnCreate();
}

void DynamicObjectInstanceNode::OnPostUpdate()
{
	if (m_controlState == kControlState_Init)
	{
		int ready;
		switch (m_controlType)
		{
		case ControlType_WaterFloat:
			ready = InitWaterFloat();
			break;
		case ControlType_ChevronController:
			ready = InitChevronControl();
			break;
		case ControlType_FormationController:
			ready = InitFormationControl();
			break;
		default:
			return;
		}
		if (ready != 0)
		{
			m_controlState = kControlState_Ready;
		}
		return;
	}
	switch (m_controlType)
	{
	case ControlType_WaterFloat:
		UpdateWaterFloat();
		return;
	case ControlType_ChevronController:
		UpdateChevronControl();
		return;
	case ControlType_FormationController:
		UpdateFormationControl();
		return;
	default:
		return;
	}
}

SeManagerBase* DynamicObjectDefinitionNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// Scheduled for deletion: the linked node lets go and the water floater
// is destroyed, then the transform node's own handling.
int DynamicObjectInstanceNode::OnScheduledForDeletion()
{
	m_pSpline = 0;
	m_floaterHandle.Destroy();
	return SeInstanceTransformNode::OnScheduledForDeletion();
}

int DynamicObjectInstanceNode::OnReset()
{
	m_floaterHandle.ResetInitialised();
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	SeInstanceNode* const broken = m_pBrokenModel.Get();
	if (broken != 0)
	{
		broken->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
	}
	return SeInstanceTransformNode::OnReset();
}

DynamicObjectInstanceNode::DynamicObjectInstanceNode()
{
	m_floater = 0;
	m_unknown168 = 0;
	m_unknown16C = 0;
	m_unknown170 = 0;
	m_unknown174 = 0;
	m_unknown178 = 0;
	m_unknown17C = 0;
	m_controlType = 0;
	m_controlTimer = 0.0f;
	m_controlState = kControlState_Init;
	m_triggerRadius = 2e+02f;
	m_releaseRadius = 1e+02f;
	m_time1 = 0.0f;
	m_time2 = 0.0f;
	m_debugRadius = 0.0f;
	m_value2 = 0.0f;
	m_waitTimer = 0.0f;
	m_waitTime = 0.0f;
	m_speed = 0.0f;
	m_hash = 0;
	m_along = 0.0f;
}

SE_RTTI* DynamicObjectInstanceNode::GetSE_RTTI() const
{
	return &DynamicObjectInstanceNode::m_SE_RTTI;
}

SE_RTTI* DynamicObjectInstanceNode::GetSE_RTTIPtr() const
{
	return &DynamicObjectInstanceNode::m_SE_RTTI;
}

int DynamicObjectInstanceNode::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int DynamicObjectInstanceNode::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void DynamicObjectInstanceNode::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* DynamicObjectInstanceNode::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

DynamicObjectInstanceNode::~DynamicObjectInstanceNode()
{
	m_pBrokenModel = 0;
	m_pExtraNode = 0;
}

int DynamicObjectInstanceNode::OnPostLoadResolve()
{
	SePtr<SeInstanceSplineNode >& spline = m_pSpline;
	const unsigned int hash = m_hash;
	if (spline.Get() == 0 && hash != 0)
	{
		spline = SeApp::ms_pSingleton->FindNodeByUid(hash, 1, 1);
		if (spline.Get() == 0)
		{
			return 0;
		}
	}
	return SeInstanceTransformNode::OnPostLoadResolve() != 0;
}

SePtr<SeInstanceNode > DynamicObjectDefinitionNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode > instance;
	if (name != 0)
	{
		instance = SeCreateNode<DynamicObjectInstanceNode>(this, name);
	}
	else
	{
		const char* ownName = GetName();
		instance = SeCreateNode<DynamicObjectInstanceNode>(this, ownName, m_uid);
	}
	DynamicObjectDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
	return SePtr<SeInstanceNode >(instance.Get());
}

void DynamicObjectInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeAttribute* const child1 = attributes->AddChild("Type", SeDataType(1285, 0, 0x7FFFFFFF), &m_controlType, 1, -1, -1, 0);
	for (unsigned int i = 0; i < 4; ++i)
	{
		child1->AddEnumValue(s_DynamicObjectControlTypeNames[i], static_cast<int>(i));
	}
	attributes->AddChild("Radius1", SeDataType(7, 0, 0x7FFFFFFF), &m_triggerRadius, 1, -1, -1, 0);
	attributes->AddChild("Radius2", SeDataType(7, 0, 0x7FFFFFFF), &m_releaseRadius, 1, -1, -1, 0);
	attributes->AddChild("Time1", SeDataType(7, 0, 0x7FFFFFFF), &m_time1, 1, -1, -1, 0);
	attributes->AddChild("Time2", SeDataType(7, 0, 0x7FFFFFFF), &m_time2, 1, -1, -1, 0);
	attributes->AddChild("Value1", SeDataType(7, 0, 0x7FFFFFFF), &m_debugRadius, 1, -1, -1, 0);
	attributes->AddChild("Value2", SeDataType(7, 0, 0x7FFFFFFF), &m_value2, 1, -1, -1, 0);
	attributes->AddChild("Value3", SeDataType(7, 0, 0x7FFFFFFF), &m_waitTimer, 1, -1, -1, 0);
	attributes->AddChild("Value4", SeDataType(7, 0, 0x7FFFFFFF), &m_waitTime, 1, -1, -1, 0);
	attributes->AddChild("Spline", SeDataType(0x10016, 0, 0x7FFFFFFF), &m_pSpline, 1, -1, -1, 0);
	attributes->AddChild("SplineHash", SeDataType(0x8040006, 0, 0x7FFFFFFF), &m_hash, 1, -1, -1, 0);
	attributes->AddChild("Speed", SeDataType(7, 0, 0x7FFFFFFF), &m_speed, 1, -1, -1, 0);
}
