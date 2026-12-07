#pragma once
#include "TabletSetupLayout.h"

class SlXMLAttribute;

namespace HUD {
class TabletSetup
{
public:
    TabletSetup();  // 0x00711F70
    void Serialise(SlXMLAttribute*, unsigned int);  // 0x007120B0
    int GetPosition(int, unsigned int, float*, float*);  // 0x00712430
    int GetScale(int, float*, float*);  // 0x00712480
    int GetMapOffset(float, float*, float*);  // 0x007124D0
    void GetMapScale(float*, float*);  // 0x00712520
    void GetVersusOffset(float*, float*);  // 0x00712540

    TabletSetupLayout m_layouts[8]; // +0x0
    float m_maxYBeforeMapSwitchesToTop; // +0x140
    float m_leftXOfMapWhenSwitches; // +0x144
    float m_topYOfMapWhenSwitches; // +0x148
    unsigned int m_unknown14C; // +0x14C
    float m_mapXScale; // +0x150
    float m_mapYScale; // +0x154
    float m_topOfScoringMove; // +0x158
    unsigned int m_scoringMoveVisibility; // +0x15C
    float m_xOffsetVersusBar; // +0x160
    float m_yOffsetVersusBar; // +0x164
    unsigned int m_mapVisibility; // +0x168
};
}
