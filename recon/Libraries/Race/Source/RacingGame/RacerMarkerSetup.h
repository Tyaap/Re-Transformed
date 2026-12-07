#pragma once
// Hand-written. RacerMarkers::RacerMarkerSetup, 0x64 bytes: the tweakables of the racer markers, held in HUDSetup. The
// generator cannot express the nested GameMode without a hand header.
// Known: the offsets (Serialise and the constructor name them). Not verified against the running game.
class SlXMLAttribute;

namespace RacerMarkers
{
	class RacerMarkerSetup
	{
	public:
		// One block per kind of event: arenas and races.
		class GameMode
		{
		public:
			GameMode()
				: m_startDisableTime(3.0f)
				, m_maxMarkersToShowInFront(2)
				, m_maxNamesToShowBehind(2)
				, m_displayRange(200.0f)
				, m_checkOcclusion(1)
				, m_showWeapons(1)
				, m_weaponFlashTime(1.0f)
				, m_hideNamesOnLockon(1)
			{
			}

			void Serialise(SlXMLAttribute* parent, unsigned int flags, const char* name);   // 0x008878D0

			float m_startDisableTime;               // +0x0
			unsigned int m_maxMarkersToShowInFront; // +0x4
			unsigned int m_maxNamesToShowBehind;    // +0x8
			float m_displayRange;                   // +0xC
			unsigned int m_checkOcclusion;          // +0x10
			unsigned int m_showWeapons;             // +0x14
			float m_weaponFlashTime;                // +0x18
			unsigned int m_hideNamesOnLockon;       // +0x1C
		};

		RacerMarkerSetup();   // 0x008890B0
		void Serialise(SlXMLAttribute* parent, unsigned int flags);   // 0x00889150

		float m_fIconScale4_Player;     // +0x0
		float m_targetOffset;           // +0x4
		float m_fMarkerScaleMin;        // +0x8
		float m_fMarkerScaleMax;        // +0xC
		float m_fMarkerScaleDistMax;    // +0x10
		float m_fNameDisplayScale;      // +0x14
		float m_fIconScale;             // +0x18
		unsigned int m_uNumScaleSteps;  // +0x1C
		float m_fMarkerScalePower;      // +0x20
		GameMode m_modes[2];            // +0x24 0: arenas, 1: races
	};
}
