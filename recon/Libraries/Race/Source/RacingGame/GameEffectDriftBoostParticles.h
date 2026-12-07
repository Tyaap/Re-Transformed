#pragma once
// Hand-written. The drift boost particles of a racer's drive mode: three drift levels, three
// boost levels, six spark levels and the smoke of a failed drift, each an Effect: the particle
// system instances made for it under the vehicle (or its locators) and the emitter and affector
// nodes found in them, each with the locator it follows and its rest transform.
// Known from the build: the constructors, the destructors, Destroy, ResetEffect, Update and the creation (called
// by the initialisation for every Effect). No RTTI for these classes in this build.
// Guessed: the member names other than the matched functions'.
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class SeDefinitionNode;
class SeInstanceNode;
class SeInstanceTransformNode;
class SeInstanceParticleSystemNode;
class SeInstanceParticleEmitterNode;
class SeInstanceParticleAffectorNode;

class GameEffectDriftBoostParticles
{
public:
	// an emitter or affector node of an Effect's particle system instance
	struct __declspec(align(16)) NodeRecord
	{
		void Update();                                          // 0x007F5CB0 (the locator followed in the system's space)

		SlSimdMath::SlMatrix4 m_rest;                         // +0x00 the node's local matrix when found
		SeInstanceTransformNode* m_pNode;                     // +0x40
		SeInstanceTransformNode* m_pLocator;                  // +0x44 the locator it follows
		SeInstanceParticleSystemNode* m_pSystem;              // +0x48 the instance it was found in
		float m_delay;                                          // +0x4C (also the distance the node is moved back along z)
		union
		{
			SeInstanceParticleEmitterNode* m_pEmitterNode;    // +0x50 (the emitter records)
			SeInstanceParticleAffectorNode* m_pAffectorNode;  // +0x50 (the affector records)
		};
	};

	class Effect
	{
	public:
		Effect();                                               // 0x007F5BC0
		~Effect();                                              // 0x007F57F0
		void Reset();                                           // 0x007F57B0
		void SetScale(float scale);                             // 0x007F5C60
		void ResetEffect();                                     // 0x007F6180
		void SetMatrix(bool force);                             // in line on the PC (no copy)

		unsigned int m_followLocators;                          // +0x00 the instances are not under the locators: the records follow them
		Se_TPointerArray<SeInstanceParticleSystemNode > m_instances;      // +0x04
		SlTPodArray<NodeRecord> m_emitters;                   // +0x1C
		SlTPodArray<NodeRecord> m_affectors;                  // +0x38
	};

	GameEffectDriftBoostParticles();                            // 0x007F6B60
	~GameEffectDriftBoostParticles();                           // 0x007F5960

	void StartEffect(Effect* effects, int index);              // 0x007F5B10 (a member: ret 8, this unused)
	void StopEffect(Effect* effects, int index);               // 0x007F5B70 (a member: ret 8, this unused)
	void UpdateEffects(Effect* effects, int level, int shown); // 0x007F6A60
	// the particle system instances of a definition made for an Effect, one per locator (under
	// the locator, or under `parent` with the locator's scale taken out); records for their
	// emitter and affector nodes
	void CreateEffect(SeInstanceNode* parent, const Se_TPointerArray<SeInstanceTransformNode >& locators,
		SeDefinitionNode* definition, Effect& effect, unsigned int underLocators, float delay);  // 0x007F63A0

	void Destroy();                                             // 0x007F5A00
	void ResetEffect();                                         // 0x007F6250
	void TriggerSmokeFail(float scale);                         // 0x007F6AF0
	void Init(SeInstanceNode* parent, const Se_TPointerArray<SeInstanceTransformNode >& locators);   // 0x007F6C20
	void Update(unsigned int drift, unsigned int boosting, unsigned int sparks, float dt);  // 0x007F7440

	Effect m_drift[3];                                          // +0x000
	Effect m_boost[3];                                          // +0x0FC
	Effect m_sparks[6];                                         // +0x1F8
	Effect m_smoke;                                             // +0x3F0
	int m_driftShown;                                           // +0x444
	unsigned int m_boostShown;                                  // +0x448
	unsigned int m_sparksShown;                                 // +0x44C
};
