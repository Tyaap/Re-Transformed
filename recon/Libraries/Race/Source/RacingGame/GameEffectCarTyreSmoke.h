#pragma once
#include "SeCore/Common/SePtr.h"
#include "TyreSmokeSurface.h"
#include "GameEffectParticleSystem.h"

class CarWheel;
class SeInstanceNode;
namespace SlSimdMath { class SlVector4; }

class GameEffectCarTyreSmoke : public GameEffectParticleSystem
{
public:
	virtual ~GameEffectCarTyreSmoke(); // 0x00884DB0
	virtual void OnPostUpdate() override; // 0x00884750
	virtual int Update(float) override; // 0x00586D10
	virtual void Destroy() override; // 0x00884800
	virtual void Start(float) override; // 0x00883E30
	virtual void Stop() override; // 0x00883EA0

	GameEffectCarTyreSmoke();  // 0x00884910

	void SetSurfaceParams(unsigned int wheel, unsigned int surface, unsigned int, const CarWheel& carWheel, const SlSimdMath::SlVector4& position);  // 0x00883F10
	void InstanceSystem(SeInstanceNode* parent, const char* systemName, const char* emitterName, unsigned int count);  // 0x00884AF0

	unsigned int m_surfaceCount; // +0xE0
	unsigned int m_wheelCount; // +0xE4
	TyreSmokeSurface m_surfaces[16]; // +0xE8
	SePtr<SeInstanceParticleSystemNode> m_system; // +0x1A8
	SePtr<SeInstanceParticleEmitterNode> m_wheelNodes[8]; // +0x1B0
	int m_wheelSlots[8]; // +0x1F0
};
