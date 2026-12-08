// The editor attribute tables of the classes above: each AddChild names a member, gives its data type (SeDataType: a
// type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the bit to edit (fifth
// argument, -1 for whole values).
//
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data, AddEnumValue
// / AddPickerType.
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCamera.h"

class SeMenu;

void SeCameraManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0053C250
{
	m_SE_RTTI.m_pszCategory = "Gfx";
}

void SeDefinitionCameraNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszNamePrefix = "SE_CAMERA_";
	attributes->AddChild("m_SeDefinitionCameraNodeFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_flags, 1, -1, 1, 0);
	attributes->AddChild("Camera_Type", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Perspective", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 0, -1, 0);
	attributes->AddChild("Perspective", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("VerticalFov", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fov, 1, -1, -1, 0);
	attributes->AddChild("AspectRatio", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_aspect, 1, -1, -1, 0);
	attributes->AddChild("NearPlane", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_nearPlane, 1, -1, -1, 0);
	attributes->AddChild("FarPlane", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_farPlane, 1, -1, -1, 0);
	attributes->AddChild("Orthographic", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("OrthoScaleX", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_width, 1, -1, -1, 0);
	attributes->AddChild("OrthoScaleY", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_height, 1, -1, -1, 0);
}

void SeInstanceCameraNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("m_View", SeDataType(0x2000D, 0, 0x7FFFFFFF), &m_View, 1, -1, -1, 0);
	attributes->AddChild("m_Projection", SeDataType(0x2000D, 0, 0x7FFFFFFF), &m_Projection, 1, -1, -1, 0);
	attributes->AddChild("m_View_Projection", SeDataType(0x2000D, 0, 0x7FFFFFFF), &m_View_Projection, 1, -1, -1, 0);
	attributes->AddChild("m_bSeInstanceCameraNodeFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_cameraFlags.m_bSeInstanceCameraNodeFlags, 1, -1, 1, 0);
	attributes->AddChild("Camera_Type", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Perspective", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_cameraFlags.m_bSeInstanceCameraNodeFlags, 1, 0, -1, 0);
	attributes->AddChild("Perspective", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("VerticalFov", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_fov, 1, -1, -1, 0);
	attributes->AddChild("AspectRatio", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_aspect, 1, -1, -1, 0);
	attributes->AddChild("NearPlane", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_nearPlane, 1, -1, -1, 0);
	attributes->AddChild("FarPlane", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_farPlane, 1, -1, -1, 0);
	attributes->AddChild("Orthographic", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("OrthoScaleX", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_width, 1, -1, -1, 0);
	attributes->AddChild("OrthoScaleY", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_height, 1, -1, -1, 0);
}
