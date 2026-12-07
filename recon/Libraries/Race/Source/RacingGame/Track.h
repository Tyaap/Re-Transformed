#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/VehicleStartGrid.h"

namespace Siff { namespace NavData { class NavTrackMarker; }}

namespace SlSimdMath { class SlVector4; }

class VehicleStartInfo
{
public:
    VehicleStartInfo();  // 0x00732BA0
    // ~VehicleStartInfo();  // 0x00732BB0

    unsigned char m_valid; // +0x0
    int m_numCheckpoints; // +0x4
    int m_numGridPositions; // +0x8
    float m_checkpoints[4]; // +0xC
    int m_numSlots; // +0x1C
    SlSimdMath::SlMatrix4 * m_pSlots; // +0x20
    unsigned int m_noCheckpoints; // +0x24
    SlSimdMath::SlVector4 m_frame[3]; // +0x30
    NavRacingLineTracker m_tracker; // +0x60
    Siff::NavData::NavTrackMarker * m_pMarker; // +0x230
    unsigned int m_type; // +0x234
    unsigned int m_group; // +0x238
    unsigned int m_hasGrid; // +0x23C
    union { unsigned int m_gridB[5]; VehicleGridSpacing m_spacing; }; // +0x240
    unsigned int m_grid28; // +0x254
    union { unsigned int m_grid2C; float m_rowShift; }; // +0x258
    union { unsigned int m_grid34; float m_startDistance; }; // +0x25C
    union { unsigned int m_gridA[4]; VehicleGridRows m_rows; }; // +0x260
};

#include "TrackPortal.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "TrackCameraRail.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "vector"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "TrackParts.h"
#include "eDriveMode.h"

class Racer;
class SlFileHandle;
class TrackInfo;
struct LightSetInfo;

class Track
{
public:
    void AddToEntityVisibility(const char *tag, ::eDriveMode mode);
    void InitScenicCameras(const char *name, float value);
    SePtr<SeNodeBase > GetRoot() const;
    SePtr<SeNodeBase > GetRootNode() const;
    VehicleStartInfo * GetVehicleStartPos(unsigned int, unsigned int, unsigned int, unsigned int);  // 0x00732BC0 [callgraph3]
    int GetNumCheckpoints(unsigned int, unsigned int);  // 0x00732C50 [file-fp]
    int GetNumGridPositions(unsigned int, unsigned int);  // 0x00732C80
    float GetStartlineTrackDist(unsigned int, unsigned int);  // 0x00732CB0
    NavRacingLineTracker * GetStartlineLocation(unsigned int, unsigned int);  // 0x00732CF0
    const SlSimdMath::SlVector4 * GetNetworkExtents() const;  // 0x00732D20
    void ResetLightBlendVisible();  // 0x00732D30
    void UpdateLightSetAnims(Racer*);  // 0x00732D40
    float GetRollingStartSpeedMps();  // 0x00732D60
    int GetVehicleTypeForStartPos(int);  // 0x00732D70
    void InitCameraRails();  // 0x00732ED0
    void UpdateTrackPortals(unsigned int, float, int);  // 0x007332A0 [callgraph2]
    void * SetCurrentCameraGroup(const char*);  // 0x007333D0
    void AddVehicleStartLine(unsigned int, Siff::NavData::NavTrackMarker*);  // 0x00733470 [scored]
    void InitStartLines(unsigned int);  // 0x00733700
    void InitStartFinish();  // 0x00733820 [scored]
    SlSimdMath::SlMatrix4 GenerateGridWorldMatrix(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x00733A10
    bool GenerateGridPosition(int, SlSimdMath::SlMatrix4&, unsigned int, unsigned int, Racer*, unsigned int);  // 0x00733DE0 [callgraph2]
    bool GetGridPosition(unsigned int, SlSimdMath::SlMatrix4&);  // 0x00734060
    VehicleStartInfo * CalcCurrentCheckpoint(float, int&, unsigned int, unsigned int, int&);  // 0x007340F0
    void PostCarUpdate_Task(SlRenderContext&, void*);  // 0x00734320
    void CalculateNetworkExtents();  // 0x00734530
    int IsRollingStart();  // 0x007346A0
    void InitGridPositions(unsigned int);  // 0x00734790
    void Disable();  // 0x007352B0
    void Enable();  // 0x00735320
    void InitPVS(SlFileHandle*);  // 0x00735390
    void InitStarterLocators();  // 0x00735460
    void InitTrackPortals();  // 0x00735E10
    void RemoveFromWorld();  // 0x00735FC0
    void PostCarUpdate();  // 0x00736030
    void InitMaterials_Task(SlRenderContext&, void*);  // 0x00736050
    void InitLensFlare();  // 0x007364C0
    // InitScenicCameras(char const*, float);  // 0x00736790
    void AddToWorld();  // 0x00737200
    void Update();  // 0x00737320
    // AddToEntityVisibility(char const*, eDriveMode);  // 0x00737470
    ~Track();  // 0x00737600
    Track(TrackInfo*, TrackCreation&);  // 0x00737AB0
    // GetRoot() const;  // 0x008329A0

    unsigned int m_unknown0; // +0x0
    TrackInfo * m_pInfo; // +0x4
    unsigned char m_hasRoot; // +0x8
    SePtr<SeNodeBase> m_pRoot; // +0xC
    SePtr<SeNodeBase> m_pNode; // +0x14
    SePtr<SeNodeBase> m_node1C; // +0x1C
    SePtr<SeInstanceNode> m_pEffectsNode; // +0x24
    TrackHandle2C * m_pHandle2C; // +0x2C
    TrackObject30 * m_pObject30; // +0x30
    unsigned char * m_pPvs; // +0x34
    Se_TPointerArray<SeInstanceTransformNode> m_startLocators; // +0x38
    SlSimdMath::SlVector4 m_gateFirst; // +0x50
    SlSimdMath::SlVector4 m_gateFacing; // +0x60
    SlSimdMath::SlVector4 m_gateSecond; // +0x70
    SlSimdMath::SlVector4 m_gatePosition; // +0x80
    unsigned char m_hasStartFinish; // +0x90
    char m_pad91[0x3];
    char m_unknown94[0xC];
    VehicleStartInfo * m_pStarts; // +0xA0
    unsigned int m_numStarts; // +0xA4
    int m_numCameraRails; // +0xA8
    TrackCameraRail * m_pCameraRails; // +0xAC
    LightSetInfo * m_pLights; // +0xB0
    int m_count; // +0xB4
    TrackPortal * m_pPortals; // +0xB8
    Track_AnimatedCameraGroup * m_pCameraGroup; // +0xBC
    ::std::vector<Track_AnimatedCameraGroup *> m_cameraGroups; // +0xC0
    SlMaterial2 * m_pMaterial; // +0xD0
    unsigned int m_constantBufferSlot; // +0xD4
    int m_racerPositionOffsets[10]; // +0xD8
    SlSimdMath::SlVector4 m_extentsCentre; // +0x100
    SlSimdMath::SlVector4 m_extentsHalfSize; // +0x110
    int m_firstUpdateDone; // +0x120
    SePtr<SeInstanceNode> m_lensFlare; // +0x124
};
