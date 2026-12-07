#pragma once
// WeaponAutoAimSetup (hand-written; the generator includes it for the class): the auto aim block the
// rocket, mine and RC missile setups share (XML "AutoAim_*"). Not verified against the running game.
#include "SlPhysics/Common/SlCoreDataCurve.h"

class WeaponAutoAimSetup
{
public:
	WeaponAutoAimSetup();                           // 0x008146C0

	unsigned int m_systemDebugRender;               // +0x00
	float m_fov;                                    // +0x04
	float m_fovTop;                                 // +0x08
	float m_fovBottom;                              // +0x0C
	float m_maxDistance;                            // +0x10
	float m_minDistance;                            // +0x14
	float m_fovStartOffsetX;                        // +0x18
	float m_fovStartOffsetY;                        // +0x1C
	float m_targetMoveRate;                         // +0x20
	float m_minTimeOnTarget;                        // +0x24
	unsigned int m_enabled;                         // +0x28
	unsigned int m_maxNumTargets;                   // +0x2C
	SlCoreDataCurve m_worldDistToSelectionDist;   // +0x30
};
