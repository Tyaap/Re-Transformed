#pragma once

class SeParticleManager;
class SlParticleInitParams;

class SeParticleManager_Platform
{
public:
	SeParticleManager_Platform(SeParticleManager* owner);
	~SeParticleManager_Platform();  // 0x0075B850
	void OnOpen();
	void PlatformInit(SlParticleInitParams& params);  // 0x00529C00

	SeParticleManager* m_pOwner; // +0x0
};
