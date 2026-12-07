// The editor attribute tables of the classes above: each AddChild names a member, gives its data
// type (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and,
// for flag words, the bit to edit (fifth argument, -1 for whole values). Generated from the
// disassembly by a script and compiled.
//
// Guessed: the meaning of the SeDataType ids and of the
// AddChild arguments other than name, type and data, AddEnumValue / AddPickerType (unnamed helpers
// named in the request files). Members are reached by offset (AttrAt).
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeRender/Common/SeWindow.h"

class SeMenu;

void SeWindowManager::OnRegisterAttributes(SeAttribute*, SeMenu*)  // 0x0054C250
{
	m_SE_RTTI.m_pszCategory = "Gfx";
	m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\SeWindowNode.bmp";
	m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\SeWindowNode.bmp";
}

void SeWindowNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeWindowManager::m_SE_RTTI.m_pszIcon = "Icons\\TreeIcons\\SeWindowNode.bmp";
	SeWindowManager::m_SE_RTTI.m_pszOpenIcon = "Icons\\TreeIcons\\SeWindowNode.bmp";
	m_SE_RTTI.m_pszCategory = "Gfx";
	attributes->AddChild("Viewport_Left", SeDataType(7, 0, 0x7FFFFFFF), &m_rect.m_left, 1, -1, -1, 0);
	attributes->AddChild("Viewport_Right", SeDataType(7, 0, 0x7FFFFFFF), &m_rect.m_top, 1, -1, -1, 0);
	attributes->AddChild("Viewport_Width", SeDataType(7, 0, 0x7FFFFFFF), &m_rect.m_width, 1, -1, -1, 0);
	attributes->AddChild("Viewport_Height", SeDataType(7, 0, 0x7FFFFFFF), &m_rect.m_height, 1, -1, -1, 0);
	attributes->AddChild("AutoAspectCamera", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 12, -1, 0);
	attributes->AddChild("Target_Preparation", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("BackGround_Colour", SeDataType(273, 0, 0x7FFFFFFF), &m_backgroundColour, 1, -1, -1, 0);
	attributes->AddChild("ClearColourRGBA", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 0, -1, 0);
	attributes->AddChild("ClearDepth", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 1, -1, 0);
	attributes->AddChild("ClearStencil", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 2, -1, 0);
	attributes->AddChild("Rendering_Pipeline", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("Render_Deferred", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 13, -1, 0);
	attributes->AddChild("m_uiSeWindowNodeFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_flags, 1, -1, -1, 0);
	attributes->AddChild("Rendering_Pipeline_Tasks", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("RenderTask_Deferred", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 14, -1, 0);
	attributes->AddChild("RenderTask_Forward", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 15, -1, 0);
	attributes->AddChild("RenderTask_ShadowMaps", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 16, -1, 0);
	attributes->AddChild("RenderTask_PostProcessing", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 17, -1, 0);
	attributes->AddChild("Rendering_Debug", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	attributes->AddChild("ForceRenderWireFrame", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 18, -1, 0);
	attributes->AddChild("Flip3DWindingEnabled", SeDataType(0x10305, 0, 0x7FFFFFFF), &m_flags, 1, 22, -1, 0);
}
