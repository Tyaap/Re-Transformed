#pragma once
// The mini-map tuning block (the original's MiniMap::MiniMapSetup, Serialise): HUDSetup's m_miniMap, saved to the XML's "MiniMap"
// group. The original is a struct whose Camera is nested in it; the headers only know MiniMap::MiniMapSetup as a namespace (its
// Camera class), so this stand-in has its own name with the same layout. Member names follow the XML; the icons' screen offsets
// are not serialised; the viewport is the first words.
#include "Libraries/Race/Source/MiniMapSetup.h"

class SlXMLAttribute;

struct MiniMapSetupRecord
{
	MiniMapSetupRecord();   // 0x00855E90
	void Serialise(SlXMLAttribute* parent, unsigned int flags);

	unsigned int m_viewportSize;     // +0x00
	float m_viewportOffsetX;         // +0x04
	float m_viewportOffsetY;         // +0x08
	float m_unknownC;               // +0x0C
	float m_mapScale;                // +0x10
	float m_iconClipRadius;          // +0x14
	float m_iconFadeInSpeed;         // +0x18
	float m_iconFadeOutSpeed;        // +0x1C
	float m_trackRadiusMin;          // +0x20
	float m_trackRadiusMax;          // +0x24
	float m_backgroundOpacity;       // +0x28
	float m_backgroundRadiusMin;     // +0x2C
	float m_backgroundRadiusMax;     // +0x30
	unsigned int m_useFixedTrackWidth; // +0x34
	unsigned int m_alignTrackUpToYAxis; // +0x38
	float m_trackWidth;              // +0x3C
	float m_trackEdgeOutlineL;       // +0x40
	float m_trackEdgeOutlineR;       // +0x44
	float m_trackEdgeOpacityL;       // +0x48
	float m_trackEdgeOpacityR;       // +0x4C
	float m_iconScale;               // +0x50
	float m_iconOffsetX;             // +0x54
	float m_iconOffsetY;             // +0x58
	float m_enemyIconOpacity;        // +0x5C
	unsigned int m_showAllRacingLines; // +0x60
	float m_inactiveRacingLineAlpha; // +0x64
	float m_racingLineFadeSpeed;     // +0x68
	unsigned int m_showBorder;       // +0x6C
	float m_borderRadius;            // +0x70
	float m_borderWidth;             // +0x74
	unsigned int m_borderNumSegments; // +0x78
	unsigned int m_showStartFinishLine; // +0x7C
	unsigned int m_showTransformGates; // +0x80
	MiniMap::MiniMapSetup::Camera m_camera;   // +0x84
};

#ifdef __cplusplus
typedef char MiniMapSetupRecord_SizeCheck[sizeof(MiniMapSetupRecord) == 0xBC ? 1 : -1];
#endif
