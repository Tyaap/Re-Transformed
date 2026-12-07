#pragma once

class SumoAvatarManager;

class SumoAvatarManager_Platform
{
public:
    virtual ~SumoAvatarManager_Platform(); // 0x0044CE50

    explicit SumoAvatarManager_Platform(SumoAvatarManager *owner) : m_pOwner(owner) {}  // inline: inlined in the manager constructor (SeCreateObject / SePlacementNew), no out-of-line copy

    SumoAvatarManager * m_pOwner; // +0x4
};
