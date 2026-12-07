#pragma once
#include "Libraries/Race/Source/WTEventInfo.h"

class WTBaseNodeInfo
{
public:
    // the direction of a link (the index of m_links and m_gridCodes; m_links[4 + direction] is its connector
    // kind); None: no link (m_gridCodes, a target node, Trigger2dMove). Known: the order (the ARROW_ groups,
    // the buttons). Guessed: the names.
    enum
    {
        kLink_Up = 0,
        kLink_Down = 1,
        kLink_Left = 2,
        kLink_Right = 3,
        kLink_None = 999
    };

    unsigned int m_nameHash; // +0x0
    unsigned int m_islandType; // +0x4
    unsigned int m_content; // +0x8
    WTEventInfo * m_pEvent; // +0xC
    bool m_unlocked; // +0x10
    bool m_initialUnlocked; // +0x11
    bool m_played; // +0x12
    bool m_initialPlayed; // +0x13
    bool m_new; // +0x14
    bool m_initialNew; // +0x15
    unsigned int m_gridCodes[5]; // +0x18
    unsigned int m_links[8]; // +0x2C
    unsigned int m_gridX; // +0x4C
    unsigned int m_gridY; // +0x50
    bool m_startNode; // +0x54
    bool m_startWarp; // +0x55
    bool m_endNode; // +0x56
    unsigned int m_stars; // +0x58
    unsigned int m_initialStars; // +0x5C
    unsigned int m_previousStars; // +0x60
    int m_island; // +0x64
    unsigned int m_gateCriteria; // +0x68
    int m_unlockOnSuccess[5]; // +0x6C
    int m_unlockExtra[5]; // +0x80
    int m_intCriteria[5]; // +0x94
    int m_index; // +0xA8
    unsigned int m_connectors[4]; // +0xAC
};
