#pragma once

class SeAttribute;
class SeMenu;

class SeDecalData
{
public:
    SeDecalData() { m_normalAlphaFade = 0.0f; m_normalCull = 0.0f; }  // inline: inlined into the three decal ctors (b1127zz18)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00538280

    float m_normalAlphaFade; // +0x0
    float m_normalCull; // +0x4
};
