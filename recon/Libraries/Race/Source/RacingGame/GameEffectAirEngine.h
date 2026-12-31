#pragma once
#include "SeCore/Common/SePtr.h"
#include "GameEffectParticleSystem.h"

class SeInstanceNode;
class SeInstanceParticleSystemNode;
class SeInstanceTransformNode;
namespace SlSimdMath { class SlVector4; }

class GameEffectAirEngine : public GameEffectParticleSystem
{
public:
	virtual ~GameEffectAirEngine(); // 0x008871F0
	virtual int Update(float) override; // 0x008864C0
	virtual void Destroy() override; // 0x00887080
	virtual void Start(float) override; // 0x00886C70
	virtual void Stop() override; // 0x00886CC0
	virtual void Attach(SeInstanceTransformNode*, SeInstanceTransformNode*, SlSimdMath::SlVector4*) override; // 0x00886C50
	virtual void OnInstance2(SeInstanceNode* parent, char* primaryName, char* boostName, char* secondBoostName, unsigned int); // 0x00886D70

	void PrimaryEngineSetIntensity(float intensity, float boost);  // 0x008862E0
	void BoostEngineSetIntensity(float intensity);  // 0x008863C0
	GameEffectAirEngine();  // 0x00886CF0

	SePtr<SeInstanceParticleSystemNode> m_boostSystems[2]; // +0xE0
	float m_boostBlend; // +0xF0
	char m_unknownF4[0xC]; // up to the class size 0x100
};
