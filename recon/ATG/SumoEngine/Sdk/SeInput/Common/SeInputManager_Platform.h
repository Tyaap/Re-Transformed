#pragma once

class SeInputManager;

class SeInputManager_Platform
{
public:
    SeInputManager_Platform(SeInputManager *owner);
    ~SeInputManager_Platform();
    void CacheWindow();
    // CacheWindow();  // 0x00515D00

    SeInputManager * m_pOwner; // +0x0
};
