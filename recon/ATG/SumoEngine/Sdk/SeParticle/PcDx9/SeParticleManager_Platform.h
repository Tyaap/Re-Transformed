#pragma once

class SeParticleManager;

class SeParticleManager_Platform
{
public:
    SeParticleManager_Platform(SeParticleManager *owner);
    ~SeParticleManager_Platform();  // 0x0075B850 (folded empty body; called by ~SeParticleManager)
    void OnOpen();  // empty on PC (calls reach the shared empty function 0x0075B850)

    SeParticleManager * m_pOwner; // +0x0
};
