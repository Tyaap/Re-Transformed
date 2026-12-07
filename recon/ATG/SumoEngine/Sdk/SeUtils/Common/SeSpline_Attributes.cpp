#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeUtils/Common/SeSpline.h"

#include "SeSceneGraph/Common/SeInstanceNode.h"

#include "SeCore/Common/SeMessageManager.h"
#include "SeUtils/Common/SeSpline_Attributes.h"

// The run-time class information accessors of the node classes above: GetManager returns the manager the class'
// SE_RTTI block points at (when set), GetManagerListVisible and Get/SetMetaFileSerialise read or write words of
// the block, and GetSE_RTTI returns the block itself. The blocks are statics; each is declared
// extern below. The g_<Class>_RTTI names are descriptive.

class SeMenu;

SeSplineManager* SeSplineManager::ms_pSE_RTTI_SINGLETON;         // 0x00E9A3C4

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
	attributes->AddChild("Roll", SeDataType(7, 0, 0x7FFFFFFF), &m_roll, 1, -1, -1, 0);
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
	attributes->AddChild("Looped", SeDataType(773, 0, 0x7FFFFFFF), &m_splineFlags, 1, -1, -1, 0);
}

void SeInstanceSplineNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("Looped", SeDataType(773, 0, 0x7FFFFFFF), &m_splineFlags, 1, 0, 1, 0);
	SeAttribute* const child2 = attributes->AddChild("Editor", SeDataType(1792, 0, 0x7FFFFFFF), this, -1, -1, -1, 0);
	child2->AddChild("ShowDirection", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_splineFlags, 1, 8, 256, 0);
	SeAttribute* const child4 = child2->AddChild("Subdivision", SeDataType(0x10005, 0, 0x7FFFFFFF), &m_splineFlags, 7, 1, 254, 0);
	child4->m_type.m_iMin = 1;                                    // an integer attribute's range
	child4->m_type.m_iMax = 32;
	child2->AddChild("DebugColour", SeDataType(18, 0, 0x7FFFFFFF), &m_debugColour, 1, -1, -1, 0);
	{
		SeMessageBase message6;
		message6.m_value = 0;
		message6.m_kind = SeMessageKind_Node;
		message6.m_id = 0;
		message6.m_group = 1;
		message6.m_name = "ReverseSpline";
		attributes->AddChild("Reverse Spline Direction", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message6);
	}
}

// The spline manager has nothing of its own to destroy. (~SeSplineManager is the header's inline empty one.)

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
