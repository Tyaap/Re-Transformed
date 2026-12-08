#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeSpline.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeSpline_Attributes.h"

class SeMenu;

SeSplineManager* SeSplineManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3C4

SeManagerBase* SeSplineManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SeSplineManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeSplineManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeSplineManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// a loaded spline's frames are the file's (not freed by the array)
int SeInstanceSplineNode::OnCreatedObjectFromFile()
{
	m_frames.m_flagsWord |= Se_TDataArray<SlSimdMath::SlMatrix4>::kFlag_BorrowedStorage;
	return 1;
}

// The spline manager's editor category is "Splines"; a spline point definition or instance registers
// the attributes of its spline point.
void SeSplineManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
	m_SE_RTTI.m_pszCategory = "Splines";
}

void SeSplinePoint::OnRegisterAttributes(SeAttribute* attributes)
{
	attributes->AddChild("Position", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_position, 1, -1, -1, 0);
	attributes->AddChild("Normal", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_normal, 1, -1, -1, 0);
	attributes->AddChild("Tangent", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_tangent, 1, -1, -1, 0);
	attributes->AddChild("Bitangent", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_bitangent, 1, -1, -1, 0);
	attributes->AddChild("TangentH", SeDataType(0x20010, 0, 0x7FFFFFFF), &m_tangentH, 1, -1, -1, 0);
	attributes->AddChild("Roll", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_roll, 1, -1, -1, 0);
}

void SeDefinitionSplinePoint::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeSplinePoint::OnRegisterAttributes(attributes);
}

void SeInstanceSplinePoint::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeSplinePoint::OnRegisterAttributes(attributes);
}

void SeDefinitionSplineNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Looped", SeDataType(0x305, 0, 0x7FFFFFFF), &m_splineFlags, 1, -1, -1, 0);
}

void SeInstanceSplineNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Looped", SeDataType(0x305, 0, 0x7FFFFFFF), &m_splineFlags, 1, 0, 1, 0);
	SeAttribute* const editor = attributes->AddChild("Editor", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), this, -1, -1, -1, 0);
	editor->AddChild("ShowDirection", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_splineFlags, 1, 8, 256, 0);
	SeAttribute* const subdivision = editor->AddChild("Subdivision", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_splineFlags, 7, 1, 254, 0);
	subdivision->m_type.m_iMin = 1;                                    // an integer attribute's range
	subdivision->m_type.m_iMax = 32;
	editor->AddChild("DebugColour", SeDataType(kDataType_Colour32, 0, 0x7FFFFFFF), &m_debugColour, 1, -1, -1, 0);
	{
		SeMessageBase reverseMessage;
		reverseMessage.m_value = 0;
		reverseMessage.m_kind = SeMessageKind_Node;
		reverseMessage.m_id = 0;
		reverseMessage.m_group = 1;
		reverseMessage.m_name = "ReverseSpline";
		attributes->AddChild("Reverse Spline Direction", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &reverseMessage);
	}
}

SE_RTTI* SeSplineManager::GetSE_RTTI() const
{
	return &SeSplineManager::m_SE_RTTI;
}

SE_RTTI* SeSplineManager::GetSE_RTTIPtr() const
{
	return &SeSplineManager::m_SE_RTTI;
}

SE_RTTI* SeDefinitionSplinePoint::GetSE_RTTI() const
{
	return &SeDefinitionSplinePoint::m_SE_RTTI;
}

SE_RTTI* SeDefinitionSplinePoint::GetSE_RTTIPtr() const
{
	return &SeDefinitionSplinePoint::m_SE_RTTI;
}
