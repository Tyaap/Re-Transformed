// SumoToolFiles.cpp: the classes the SumoTool files (.stz bundles, .rel relocations) hold as they are: each chunk is used where
// it was loaded and its pointers relocated (SiffLoader).
// Changing one of these sizes or member offsets breaks reading that data. Most classes with pointers are checked in DataConvert's SumoToolLayouts.cpp.

#include <stddef.h>

#include "Libraries/SeSumoTool/SumoTool/Siff/SiffKeyFrame.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffQuickLookup.h"

// Libraries/SeSumoTool/SumoTool/Siff/SiffKeyFrame.h
static_assert(sizeof(Siff::KeyFrame::GouraudKeyFrameData) == 0x38, "layout of Siff::KeyFrame::GouraudKeyFrameData");
static_assert(offsetof(Siff::KeyFrame::GouraudKeyFrameData, m_cornerColours) == 0x28, "layout of Siff::KeyFrame::GouraudKeyFrameData");
static_assert(sizeof(Siff::KeyFrame::KeyFrameData) == 0x28, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_id) == 0x0, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_frame) == 0x4, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_red) == 0x8, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_green) == 0x9, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_blue) == 0xA, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_alpha) == 0xB, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_colour) == 0x8, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_x) == 0xC, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_y) == 0x10, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_scaleX) == 0x14, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_scaleY) == 0x18, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_unknown1C) == 0x1C, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_visible) == 0x1E, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_rotation) == 0x20, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(offsetof(Siff::KeyFrame::KeyFrameData, m_z) == 0x24, "layout of Siff::KeyFrame::KeyFrameData");
static_assert(sizeof(Siff::Object::CallbackObject::TexCoord) == 0x8, "layout of Siff::Object::CallbackObject::TexCoord");
static_assert(offsetof(Siff::Object::CallbackObject::TexCoord, m_u) == 0x0, "layout of Siff::Object::CallbackObject::TexCoord");
static_assert(offsetof(Siff::Object::CallbackObject::TexCoord, m_v) == 0x4, "layout of Siff::Object::CallbackObject::TexCoord");
static_assert(sizeof(void*) != 4 || sizeof(Siff::Object::SceneObject) == 0x8, "layout of Siff::Object::SceneObject");
static_assert(sizeof(void*) != 4 || offsetof(Siff::Object::SceneObject, m_pEntry) == 0x0, "layout of Siff::Object::SceneObject");
static_assert(sizeof(void*) != 4 || offsetof(Siff::Object::SceneObject, m_pObject) == 0x4, "layout of Siff::Object::SceneObject");
static_assert(sizeof(Siff::Object::SceneObjectRef) == 0x4, "layout of Siff::Object::SceneObjectRef");
static_assert(offsetof(Siff::Object::SceneObjectRef, m_id) == 0x0, "layout of Siff::Object::SceneObjectRef");
static_assert(sizeof(SiffColour) == 0x4, "layout of SiffColour");
static_assert(offsetof(SiffColour, m_red) == 0x0, "layout of SiffColour");
static_assert(offsetof(SiffColour, m_green) == 0x1, "layout of SiffColour");
static_assert(offsetof(SiffColour, m_blue) == 0x2, "layout of SiffColour");
static_assert(offsetof(SiffColour, m_alpha) == 0x3, "layout of SiffColour");
static_assert(offsetof(SiffColour, m_value) == 0x0, "layout of SiffColour");

// Libraries/SeSumoTool/SumoTool/Siff/SiffQuickLookup.h
static_assert(sizeof(void*) != 4 || sizeof(Siff::QuickLookup::Header) == 0xC, "layout of Siff::QuickLookup::Header");
static_assert(sizeof(void*) != 4 || offsetof(Siff::QuickLookup::Header, m_pNext) == 0x0, "layout of Siff::QuickLookup::Header");
static_assert(sizeof(void*) != 4 || offsetof(Siff::QuickLookup::Header, m_pPrevious) == 0x4, "layout of Siff::QuickLookup::Header");
static_assert(sizeof(void*) != 4 || offsetof(Siff::QuickLookup::Header, m_pTable) == 0x8, "layout of Siff::QuickLookup::Header");
