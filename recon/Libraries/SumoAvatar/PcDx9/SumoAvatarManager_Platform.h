#pragma once

class SumoAvatarManager;

class SumoAvatarManager_Platform
{
public:
	virtual ~SumoAvatarManager_Platform(); // 0x0044CE50

	explicit SumoAvatarManager_Platform(SumoAvatarManager* owner) : m_pOwner(owner) {}

	SumoAvatarManager* m_pOwner; // +0x4
};
