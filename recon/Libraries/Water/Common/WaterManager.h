#pragma once
#include "SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlSemaphoreSlow.h"
#include "WaterTaskBuffer.h"
#include "SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SeManagerBase.h"

class SE_RTTI;
class SeAttribute;
class SeMenu;
class SlRenderContext;
class Water13Simulation;
class WaterFloaterData;
class WaterTrail;
struct WaterSurfacePropertiesBase;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }
namespace Water13CircularSplash { class Definition; }
namespace Water13CircularSplash { class Splash; }
namespace Water13TidalWave { class Definition; }
namespace Water13TidalWave { class Splash; }

// Not in the original: held while a water task is written (AllocTask, then its header and data) and while the written
// tasks are handed over. The render thread writes some too (a water resource registered while a track loads, a trail
// destroyed): both threads' tasks went into the same buffer, and the hand-over's copy could be longer than its block.
class WaterTaskLock
{
public:
	WaterTaskLock();
	~WaterTaskLock();

private:
	WaterTaskLock(const WaterTaskLock&);
	WaterTaskLock& operator=(const WaterTaskLock&);
};

class WaterManager : public SeManagerBase
{
public:
	SE_RTTI* GetSE_RTTI() const;  // 0x004548E0
	SeManagerBase* GetManager() const;  // 0x004548F0
	int GetManagerListVisible();  // 0x00454910
	unsigned int GetMetaFileSerialise() const;  // 0x00454920
	void SetMetaFileSerialise(unsigned int serialise);  // 0x00454930
	virtual void Close() {}  // slot 79, 0x00446D10 (folded: empty)
	void AddTrail(WaterTrail* trail);  // 0x00455A70
	SE_RTTI* GetSE_RTTIPtr() const;
	static WaterManager* ms_pSE_RTTI_SINGLETON;  // 0x00E9A3F8
	static SE_RTTI m_SE_RTTI;  // 0x00EB48F0
	void* AllocTask(unsigned int size);  // 0x00454940
	void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00454A80
	WaterManager();  // 0x00454AA0
	~WaterManager();  // 0x00454BB0
	int OnOpen();  // 0x00454CD0
	void OnDeleteObjects();  // 0x00454D70
	void OnDelete();  // 0x0050CA90
	void OnPostManagersInitialised();  // 0x00454D90
	void OnCreateStaticData(SlRenderContext& context, void* data);  // 0x00454DC0
	void OnDestroyStaticData(SlRenderContext& context, void* data);  // 0x00454E20
	int OnReset();  // 0x00454E60
	void OnUpdate();  // 0x00454EB0
	void AddSimulation(Water13Simulation* simulation);  // 0x004550A0
	void RemoveSimulation(Water13Simulation* simulation);  // 0x00455100
	void OnPreIntergrate(float dt);  // 0x00455180
	void OnPostUpdate();  // 0x00455240
	void ExecuteWaterTasks();  // 0x00455330
	void Splash(const SlSimdMath::SlVector4&, const Water13CircularSplash::Definition&, unsigned int);  // 0x00455420
	void Splash(const SlSimdMath::SlVector4&, const Water13TidalWave::Definition&, unsigned int);  // 0x00455550
	void GetWaterProperties(const SlSimdMath::SlVector4* points, const SlSimdMath::SlSimdFloat* ranges, WaterSurfacePropertiesBase** properties,
		unsigned int count, unsigned int mask) const;  // 0x00455660
	bool GetWaterProperties(const SlSimdMath::SlVector4& point, const SlSimdMath::SlSimdFloat& range, WaterSurfacePropertiesBase* properties,
		unsigned int mask) const;  // 0x00455750
	WaterFloaterData* AllocFloater();  // 0x00455840
	void FreeFloater(WaterFloaterData* floater);  // 0x004558A0
	void InitialiseFloater(const SlSimdMath::SlVector4& point, WaterFloaterData& floater, SlSimdMath::SlVector4& normal, unsigned int mask);  // 0x00455910
	void RemoveTrail(WaterTrail* trail);  // 0x00455A80
	void FillAllWater(bool immediately);  // 0x00455AC0
	void EmptyAllWater(bool immediately);  // 0x00455B80
	void ToggleAllWater();  // 0x00455C40
	void ResetNodeBaseFlagOnAllWater(unsigned int flags);  // 0x00455C60
	void SetNodeBaseFlagOnAllWater(unsigned int flags);  // 0x00455D30

	SlSimdMath::SlVector4 m_time; // +0xD0
	std::vector< Water13Simulation*> m_simulations; // +0xE0
	SlMutex m_simulationLock; // +0xF0
	unsigned char m_filled; // +0x10C
	WaterTaskBuffer m_taskBuffers[2]; // +0x110
	unsigned char m_taskWrite; // +0x128
	unsigned char m_taskRead; // +0x129
	unsigned char m_bufferFreeDelay; // +0x12A  Guessed: the name.
	SlSemaphoreSlow m_tasksQueued; // +0x12C
	SlSemaphoreSlow m_tasksFree; // +0x138
	WaterTrail* m_pTrails; // +0x144
	WaterFloaterData* m_pFloaters; // +0x148
};
