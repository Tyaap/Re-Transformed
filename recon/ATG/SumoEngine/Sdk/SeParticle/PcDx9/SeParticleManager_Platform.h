#pragma once

class SeParticleManager;

class SeParticleManager_Platform
{
public:
	SeParticleManager_Platform(SeParticleManager* owner);
	~SeParticleManager_Platform();  // 0x0075B850
	void OnOpen();

	SeParticleManager* m_pOwner; // +0x0
};
