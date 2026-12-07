#pragma once
// Hand-written: the settings shared by the launcher and object effects of an All-Star move
// (the XML keys LauncherFX_* and ObjectFX_*). Not verified against the running game.
class AllStarGenericFxSetupParams
{
public:
	unsigned int m_orientToTrack;                   // +0x0
	float m_maxRoll;                                // +0x4
	float m_rollRate;                               // +0x8
	float m_rollRatePow;                            // +0xC
};
