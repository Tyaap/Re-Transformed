#pragma once

class SumoAvatarInstance;

class SumoAvatarInstance_Platform
{
public:
    virtual ~SumoAvatarInstance_Platform(); // 0x0044C330

    explicit SumoAvatarInstance_Platform(SumoAvatarInstance *instance) : m_pInstance(instance) {}

    SumoAvatarInstance * m_pInstance; // +0x4
};
