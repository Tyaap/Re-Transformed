#pragma once
#include "SlParticleContainerTypes.h"
#include "SePointerArray.h"
class SlParticleSpawnEventArray
{
public:
	SlParticleSpawnEventArray() : m_pData(0), m_unknown4(0), m_used(0), m_capacity(0), m_step(16) {}
	int Add_grow();  // 0x0061E440
	void SetData(SlParticleSpawnEvent* data);
	void Free();
	void Reserve(unsigned int count);

	SlParticleSpawnEvent* m_pData; // +0x0
	unsigned int m_unknown4; // +0x4
	unsigned int m_used; // +0x8
	unsigned int m_capacity; // +0xC
	unsigned int m_step; // +0x10
};

#include "SlCore/Common/SeWeakPtr.h"

class SlInstanceParticleSystem;
class SlParticleStyle;
namespace SlSimdMath { class SlVector4; }

class SlParticleContainer
{
public:
	virtual ~SlParticleContainer();
	virtual void Init(SlInstanceParticleSystem* system, SlParticleStyle* style, unsigned int count);  // 0x0061E8A0
	void InitBuffers(unsigned int streams, unsigned int);  // 0x0061E240
	void ResetParticles();  // 0x0061E250
	void Update(float dt);  // 0x0061E270
	void AllocateBuffers();  // 0x0061E2A0
	void DeleteBuffers();  // 0x0061E350
	int Tick();  // 0x0061E3B0
	void Shutdown();  // 0x0061E510
	void ClearCaches();  // 0x0061E530
	SlParticleContainer();  // 0x0061E560
	void AddSpawnEvent(unsigned int count, SlInstanceParticleEmitter* emitter, const SlSimdMath::SlMatrix4& world, const SlSimdMath::SlMatrix4& previousWorld,
		float dt);  // 0x0061E680
	void AddAffectorTask(SlInstanceParticleAffector* affector);  // 0x0061E750
	int FindAndFixupSpawnEventEmitter();  // 0x0061E780

	SlSimdMath::SlVector4 m_dtSplat; // +0x10
	SeWeakPtr<SlInstanceParticleSystem> m_pSystem; // +0x20
	SeWeakPtr<SlParticleStyle> m_pStyle; // +0x28
	SeWeakPtr<SlInstanceParticleEmitter> m_pEmitter; // +0x30
	SePointerArray m_affectors; // +0x38
	SlParticleSpawnEventArray m_events; // +0x58
	char m_unknown6C[0x14];
	SlParticleContainerBuffer m_buffers[2]; // +0x80
	unsigned int m_ticks; // +0x140
	unsigned int m_streams; // +0x144
	float m_dt; // +0x148
	unsigned int m_updateFuncIndex; // +0x14C
	unsigned int m_spawned; // +0x150
	unsigned int m_pad154; // +0x154
	unsigned int m_pad158; // +0x158
	char m_unknown15C[0x4];
	unsigned int m_pad160[4]; // +0x160
};

class SlParticleContainer_Sprite : public SlParticleContainer
{
public:
	void Init(SlInstanceParticleSystem* system, SlParticleStyle* style, unsigned int count);  // 0x006245B0
	SlParticleContainer_Sprite();  // 0x006245E0
};
