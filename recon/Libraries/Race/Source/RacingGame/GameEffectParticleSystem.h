#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/GameEffect.h"

class SeInstanceNode;
class SeInstanceParticleEmitterNode;
class SeInstanceParticleSystemNode;
class SeInstanceTransformNode;
class SlInstanceParticleEmitter;
namespace SlSimdMath { class SlVector4; }

class GameEffectParticleSystem : public GameEffect
{
public:
	virtual ~GameEffectParticleSystem(); // 0x006EFC00
	virtual int Update(float) override; // 0x006EFB20
	virtual void Destroy() override; // 0x008853B0
	virtual void Start(float) override; // 0x006EF4D0
	virtual void Stop() override; // 0x006EF500
	virtual void Reparent(SeInstanceNode*) override; // 0x006EEF80
	virtual void Restart() override; // 0x006EF040
	virtual void SetDuration(float) override; // 0x006EEF50
	virtual void OnInstance(SeInstanceNode* parent, const char* systemName, const char* emitterName, unsigned int count); // 0x006EE150

	void SetAttach(SeInstanceTransformNode* node, SeInstanceTransformNode* parent, SeInstanceTransformNode* relativeTo);  // 0x006EE7A0
	void SetColourModifier(SeInstanceParticleSystemNode* node, float r, float g, float b, float a, int emitter);  // 0x006EE470
	void SetScaleModifier(SeInstanceParticleSystemNode* node, float scale, int emitter);  // 0x006EE500
	void SetVelModifier(SeInstanceParticleSystemNode* node, float velocity, int emitter);  // 0x006EE650
	SlInstanceParticleEmitter* GetEmitter(SeInstanceParticleSystemNode* node, unsigned int index);

	SePtr<SeInstanceParticleSystemNode>* GetSystem();  // 0x006EE010
	void SetStopSpawnTime(float time);  // 0x006EE020
	void SetModifierMinMax(int type, float minA, float maxA, float minB, float maxB);  // 0x006EE030
	int GetEmitterCount(SeInstanceParticleSystemNode* node);  // 0x006EE060
	int IsValid();  // 0x006EE080
	GameEffectParticleSystem();  // 0x006EE0A0
	void SetLifeModifier(SeInstanceParticleSystemNode* node, float life, int emitter);  // 0x006EE570
	void SetSpawnModifier(SeInstanceParticleSystemNode* node, float spawn, int emitter);  // 0x006EE6C0
	void ModifyVelocitySpeed();  // 0x006EE820
	void ModifySpawnSpeed();  // 0x006EE920
	void ModifyLifeSpeed();  // 0x006EEAA0
	void ModifyScaleSpeed();  // 0x006EEC20
	void ModifySpawnTime();  // 0x006EED20
	void EmitterEnable(SeInstanceParticleSystemNode* node, unsigned int emitter);  // 0x006EEDF0
	void EmitterDisable(SeInstanceParticleSystemNode* node, unsigned int emitter);  // 0x006EEE20
	void SetSystemActive(SeInstanceParticleSystemNode* node, bool active);  // 0x006EEE50
	float GetSystemDuration();  // 0x006EEEC0
	void SetParticleSystemWorldTransform(const SlSimdMath::SlVector4& position, unsigned int update);  // 0x006EF0C0
	void SetParticleSystemWorldTransform(const SlSimdMath::SlMatrix4& matrix, unsigned int update);  // 0x006EF150
	int GetSystemHasParticles(SeInstanceParticleSystemNode* node) const;  // 0x006EF1F0
	SeInstanceParticleEmitterNode* GetEngineEmitter(SeInstanceParticleSystemNode* node, unsigned int index);  // 0x006EF260
	void SetLocalMatrix(SeInstanceParticleSystemNode* node, unsigned int emitter, SlSimdMath::SlMatrix4& matrix);  // 0x006EF310
	void CalcLocalMatrix(SeInstanceParticleSystemNode* system, unsigned int emitter, SeInstanceTransformNode* follow);  // 0x006EF5D0

	char m_unknown54[0xC];
	int m_velocityMode; // +0x60
	int m_lifeMode; // +0x64
	int m_scaleMode; // +0x68
	int m_spawnMode; // +0x6C
	int m_parentMode; // +0x70
	float m_speedRange[5][2]; // +0x74
	float m_valueRange[5][2]; // +0x9C
	float m_stop; // +0xC4
	float m_spawnTimeEnd; // +0xC8
	SeInstanceTransformNode* m_pCarEntity; // +0xCC
	float m_timeLeft; // +0xD0
	SePtr<SeInstanceParticleSystemNode> m_pParticleInstance; // +0xD4
	SeInstanceTransformNode* m_pRelativeTo; // +0xDC
};
