#pragma once
// Hand-written. HUD::WarningIndicatorParams (the original's name): one incoming weapon's marker as
// WarningIndicatorService::UpdateScreenPos works it out, 0x5C bytes (the HUD
// instance steps through a block of them at that stride and hands each to an incoming marker,
// HUDObject_IncomingMarker::SetParams). It starts as a screen marker.
// Known: the offsets the incoming marker reads and what the service stores there. Guessed: the
// member names. Not verified against the running game.
#include "Libraries/Race/Source/RacingGame/ScreenMarkerBase.h"

class Racer;
class WeaponObject;
namespace HUD
{
	class WarningIndicatorParams : public ScreenMarkerBase
	{
	public:
		WeaponObject* m_pWeapon;      // +0x40
		unsigned int m_icon;            // +0x44 the weapon's icon texture
		float m_flashPeriod;            // +0x48 0 unless the weapon is close enough to block
		float m_iconScale;              // +0x4C the setup's icon scale
		int m_droplet;                  // +0x50 1: small enough to be drawn as a droplet
		int m_onScreen;                 // +0x54 1: inside the view (the arrow then hides)
		Racer* m_pRacer;              // +0x58 the racer warned about, when no weapon
	};
}
