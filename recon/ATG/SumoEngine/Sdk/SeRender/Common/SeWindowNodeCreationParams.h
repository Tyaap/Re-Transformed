#pragma once
// SeWindowNodeCreationParams (the original's SeWindowNode::Create(const SeWindowNodeCreationParams&),
// SeWindowNodeCreationParams::OverideDefaults_Platform()): what a new window node is made with.
// Field names follow what SeWindowNode::Create does with them: the first nine words are copied whole to the
// node's block, the flags set the node's m_flags bits named after them.
#include "SeWindowRect.h"
#include "SeWindowRenderSettings.h"
#include "SlCore/Common/SlColourf.h"

class SeInstanceCameraNode;

struct SeWindowNodeCreationParams : public SeWindowRenderSettings  // +0x00 .. +0x20, the node's m_settings
{
	SlColourfRGBA m_backgroundColour;     // +0x24
	const char* m_pName;                    // +0x34
	SeInstanceCameraNode* m_pCamera;      // +0x38 0: the camera manager's debug camera
	unsigned int m_renderMask;              // +0x3C bit 0: keep the 16:9 rect on other displays
	unsigned int m_extraRenderMask;         // +0x40 or-ed into the node's render mask
	unsigned int m_platform0C;              // +0x44 the node's m_platform +0x0C
	SeWindowRect m_rect;                  // +0x48 in 1000ths of the screen
	int m_deferred;                         // +0x58 window flag 0x2000
	int m_unknown5C;                          // +0x5C window flag 0x800
	int m_enableRenderDebug;                            // +0x60 window flag 8 (and node flag 8)  Guessed: the name.
	int m_unknown64;                       // +0x64 window flag 0x100000
	int m_clearAll;                            // +0x68 window flag 1  Guessed: the name.
	int m_unknown6C;                            // +0x6C window flag 2
	int m_unknown70;                            // +0x70 window flag 4
	int m_useRectAspect;                         // +0x74 window flag 0x1000  Guessed: the name.
	int m_addRootScene;                     // +0x78 the scene manager's root scene added
	int m_useToneMapping;                        // +0x7C window flag 0x20000
	int m_userTasks;                          // +0x80 window flag 0x200
	int m_notWidescreen;                          // +0x84  Guessed: the name.
	int m_hasDof;                           // +0x88 window flag 0x800000 (kWindowFlag_HasDOF)

	SeWindowNodeCreationParams();
	// the platform's defaults: deferred rendering unless the command line asks for "forwardrender"
	void OverideDefaults_Platform();
};

#ifdef __cplusplus
typedef char SeWindowNodeCreationParams_SizeCheck[sizeof(SeWindowNodeCreationParams) == 0x8C ? 1 : -1];
#endif
