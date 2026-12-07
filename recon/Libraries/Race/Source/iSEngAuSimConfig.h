#pragma once
// Hand-written. The engine audio simulation's configuration (the original's iSEngAuSim::Config, the type
// taken by the iSEngAuSim constructor; the header generator cannot declare that
// nested struct, so iSEngAuSim declares Config as this type). It is AudioEngCfgInfo (the
// record GameDatabase fills from an engine column) and the default one.
// Known: the layout (0xE8 bytes) and the member names, which are the database's column names
// (GameDatabase AudioEngCfgInfo::Populate: "Gear%i_SpeedMin" ..., "RPMMin", ..., "BlatMaxPercent").
// What iSEngAuSim does with each is in Libraries/Race/Source/iSCarClasses/iSEngAuSim.cpp; some of the
// names do not describe that use (the "supercharger max rpm" is the pitch range, the "turbo
// charger" members drive the load). Not verified against the running game.

struct iSEngAuSimConfig
{
	// a curve segment ("gear"): the speed range it covers and its rpm offset and slope
	struct Gear
	{
		float m_speedMin;                   // +0x0
		float m_speedMax;                   // +0x4
		float m_offset;                     // +0x8
		float m_slope;                      // +0xC
	};

	Gear m_gears[8];                        // +0x00
	unsigned int m_numGears;                // +0x80
	float m_rPMMin;                         // +0x84
	float m_rPMMax;                         // +0x88
	float m_gameAccelRate;                  // +0x8C
	float m_gameSpeedScale;                 // +0x90
	float m_rPMLerpUp;                      // +0x94
	float m_rPMLerpDown;                    // +0x98
	float m_throttleLerpUp;                 // +0x9C
	float m_throttleLerpDown;               // +0xA0
	unsigned int m_blatDelayTime;           // +0xA4 ms
	unsigned int m_gearUpChangeTime;        // +0xA8 ms
	unsigned int m_gearUpPauseTime;         // +0xAC ms
	unsigned int m_gearDownChangeTime;      // +0xB0 ms
	unsigned int m_gearDownPauseTime;       // +0xB4 ms
	unsigned int m_gearSyncTime;            // +0xB8 ms
	float m_gearUpRPMOverthrow;             // +0xBC
	float m_gearDownInitialRPMDrop;         // +0xC0
	float m_gearDownRPMOverthrow;           // +0xC4
	float m_superChargerMaxRPM;             // +0xC8
	float m_turboChargerMaxRPM;             // +0xCC
	float m_turboChargerLerpUpPerMs;        // +0xD0
	float m_turboChargerLerpDownPerMs;      // +0xD4
	float m_blatDecayPerMs;                 // +0xD8
	float m_blatLerpDown;                   // +0xDC
	float m_blatLerpUp;                     // +0xE0
	float m_blatMaxPercent;                 // +0xE4
};
