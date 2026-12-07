#pragma once
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSemaphoreSlow.h"
#include "WaterTaskBuffer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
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

// Base class given by hand (docs/Overrides.csv).
class WaterManager : public SeManagerBase
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    virtual void Close() {}  // slot 79, 0x00446D10 (folded: empty)
    void AddTrail(::WaterTrail *trail);
    SE_RTTI *GetSE_RTTIPtr() const;
    static WaterManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A3F8
    static SE_RTTI m_SE_RTTI;  // 0x00EB48F0
    // GetSE_RTTI() const;  // 0x004548E0
    // GetManager() const;  // 0x004548F0
    // GetManagerListVisible();  // 0x00454910
    // GetMetaFileSerialise() const;  // 0x00454920
    // SetMetaFileSerialise(unsigned int);  // 0x00454930
    void * AllocTask(unsigned int);  // 0x00454940
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00454A80
    WaterManager();  // 0x00454AA0
    ~WaterManager();  // 0x00454BB0
    // ~WaterManager();  // 0x00454BF0
    int OnOpen();  // 0x00454CD0
    void OnDeleteObjects();  // 0x00454D70
    void OnPostManagersInitialised();  // 0x00454D90
    void OnCreateStaticData(SlRenderContext&, void*);  // 0x00454DC0 [fp-callees]
    void OnDestroyStaticData(SlRenderContext&, void*);  // 0x00454E20
    int OnReset();  // 0x00454E60 [file-fp]
    void OnUpdate();  // 0x00454EB0
    void AddSimulation(::Water13Simulation*);  // 0x004550A0
    void RemoveSimulation(::Water13Simulation*);  // 0x00455100
    void OnPreIntergrate(float);  // 0x00455180
    void OnPostUpdate();  // 0x00455240
    void ExecuteWaterTasks();  // 0x00455330
    void Splash(const SlSimdMath::SlVector4&, const Water13CircularSplash::Definition&, unsigned int);  // 0x00455420 [scored]
    void Splash(const SlSimdMath::SlVector4&, const Water13TidalWave::Definition&, unsigned int);  // 0x00455550 [scored]
    void GetWaterProperties(const SlSimdMath::SlVector4*, const SlSimdMath::SlSimdFloat*, WaterSurfacePropertiesBase**, unsigned int, unsigned int) const;  // 0x00455660
    bool GetWaterProperties(const SlSimdMath::SlVector4&, const SlSimdMath::SlSimdFloat&, WaterSurfacePropertiesBase*, unsigned int) const;  // 0x00455750
    WaterFloaterData * AllocFloater();  // 0x00455840
    void FreeFloater(WaterFloaterData*);  // 0x004558A0
    void InitialiseFloater(const SlSimdMath::SlVector4&, WaterFloaterData&, SlSimdMath::SlVector4&, unsigned int);  // 0x00455910
    // AddTrail(WaterTrail*);  // 0x00455A70
    void RemoveTrail(::WaterTrail*);  // 0x00455A80
    void FillAllWater(bool);  // 0x00455AC0
    void EmptyAllWater(bool);  // 0x00455B80
    void ToggleAllWater();  // 0x00455C40
    void ClearWaterNodeFlags(unsigned int);  // 0x00455C60
    void SetWaterNodeFlags(unsigned int);  // 0x00455D30

    SlSimdMath::SlVector4 m_time; // +0xD0
    std::vector< ::Water13Simulation *> m_simulations; // +0xE0
    SlMutex m_simulationLock; // +0xF0
    unsigned char m_filled; // +0x10C
    WaterTaskBuffer m_taskBuffers[2]; // +0x110
    unsigned char m_taskWrite; // +0x128
    unsigned char m_taskRead; // +0x129
    unsigned char m_bufferFreeDelay; // +0x12A  Guessed: the name.
    SlSemaphoreSlow m_tasksQueued; // +0x12C
    SlSemaphoreSlow m_tasksFree; // +0x138
    ::WaterTrail * m_pTrails; // +0x144
    WaterFloaterData * m_pFloaters; // +0x148
};
