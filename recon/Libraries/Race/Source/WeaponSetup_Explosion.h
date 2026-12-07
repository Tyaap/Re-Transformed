#pragma once

class SlXMLAttribute;

class WeaponSetup_Explosion
{
public:
    // m_explosionReactionAnim ("Explosion_Reaction_Anim"), after what WeaponEffect_Explosion::UpdateEffect does
    // with it. Guessed: the names.
    enum
    {
        kReaction_Detonate = 0,
        kReaction_Block = 1,
        kReaction_Reflect = 2
    };

    WeaponSetup_Explosion();
    // WeaponSetup_Explosion();  // 0x008B0F80
    void Serialise(SlXMLAttribute*, const char*, unsigned int);  // 0x008B0FD0

    unsigned int m_hasCollision; // +0x0
    float m_time; // +0x4
    float m_blastRadius; // +0x8
    int m_explosionReactionAnim; // +0xC
    unsigned int m_blastRepelEnabled; // +0x10
    float m_strengthMax; // +0x14
    float m_strengthMin; // +0x18
    unsigned int m_effectParentPositionOnly; // +0x1C
    float m_racerOffsetY; // +0x20
};
