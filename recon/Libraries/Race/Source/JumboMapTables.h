// The jumbo map HUD's two static tables: the placing display's entries and the weapon markers.
#pragma once
#include "CurrentKeyFrameState.h"

// One place of the placing display: SumoTool object hashes, then what it shows.
class JumboMapPlacingEntry
{
public:
	void UpdateIcons();                                 // 0x006A34F0

	unsigned int m_object;                              // +0x00
	unsigned int m_bigIconObject;                       // +0x04
	unsigned int m_highlightObject;                     // +0x08
	unsigned int m_weaponIconObject;                    // +0x0C
	unsigned int m_touchObject;                         // +0x10
	unsigned int m_unknown14;                             // +0x14
	int m_racer;                                        // +0x18 the racer's index
	int m_bigIcon;                                      // +0x1C texture hash
	int m_weaponIcon;                                   // +0x20 texture hash, 0 for none
	int m_placesToMove;                                 // +0x24 its racer's place less this place
	unsigned int m_swapping;                            // +0x28 swapping with a neighbour
};

// The two seconds a racer's marker shows a status effect: the state of its object before the effect.
struct JumboMapWeaponMarker
{
	unsigned int m_active;                              // +0x00
	float m_unknown4;                                     // +0x04 (only cleared)
	float m_time;                                       // +0x08
	unsigned int m_status;                              // +0x0C the racer's status bits that started it
	CurrentKeyFrameState m_saved;                     // +0x10
};
