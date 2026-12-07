#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlColourf.h"
#include "SeSceneGraph/Common/SeTransform.h"

class SE_RTTI;
class SeAttribute;
class SeDefinitionTextureNode;
class SeManagerBase;
class SeMenu;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SeGiInstanceCameraVolume : public SeInstanceTransformNode
{
public:
    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    ~SeGiInstanceCameraVolume();
    SePtr<SeDefinitionTextureNode > GetTexture(int index) const;
    void CreateTexturesTask(SlRenderContext &, void *);
    void ResizeTexturesTask(SlRenderContext &, void *);
    void UpdateGiShadingTask(SlRenderContext &, void *);
    void UpdateTexturesTask(SlRenderContext &, void *);
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00E9CE08
    int OnCreatedObjectFromFile();  // 0x0052CCC0 folded into SeNodeBase::IsANode on PC (vtable slot 44)
    int OnCreate();  // 0x0056DC50 folded with SeInstanceDynamicCubeMapRendererNode::OnCreate on PC (vtable slot 8)
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00511A80
    SeGiInstanceCameraVolume();  // 0x00512C50
    // GetSE_RTTI() const;  // 0x00512E00
    // GetManager() const;  // 0x00512E10
    // GetManagerListVisible();  // 0x00512E30
    // GetMetaFileSerialise() const;  // 0x00512E40
    // SetMetaFileSerialise(unsigned int);  // 0x00512E50
    // CreateTexturesTask(SlRenderContext&, void*);  // 0x005135E0
    // ResizeTexturesTask(SlRenderContext&, void*);  // 0x00513F60
    // UpdateGiShadingTask(SlRenderContext&, void*);  // 0x00514320
    void OnScheduledForDeletionTask(SlRenderContext&, void*);  // 0x00514590
    // UpdateTexturesTask(SlRenderContext&, void*);  // 0x00514720
    int OnCreateObjects();  // 0x00514FA0
    void OnRender();  // 0x00515010
    void OnUpdate();  // 0x00515430
    int OnScheduledForDeletion();  // 0x00515790

    float m_width; // +0x160
    float m_height; // +0x164
    float m_depth; // +0x168
    float m_snappedWidth; // +0x16C
    float m_snappedHeight; // +0x170
    float m_snappedDepth; // +0x174
    unsigned int m_metersPerVoxel; // +0x178
    unsigned int m_voxelsX; // +0x17C
    unsigned int m_voxelsY; // +0x180
    unsigned int m_voxelsZ; // +0x184
    unsigned int m_lastVolumeCount; // +0x188
    unsigned int m_unknown18C; // +0x18C
    SlSimdMath::SlVector4 m_boundsMin; // +0x190
    SlSimdMath::SlVector4 m_boundsMax; // +0x1A0
    SlSimdMath::SlVector4 m_worldMin; // +0x1B0
    SlSimdMath::SlVector4 m_worldMax; // +0x1C0
    SlSimdMath::SlVector4 m_snappedPosition; // +0x1D0
    SlColourf<0, 1, 2, 3> m_giDuffuseColourMul; // +0x1E0
    SlColourf<0, 1, 2, 3> m_giSpecularColourMul; // +0x1F0
    float m_diffuseWeight; // +0x200
    float m_giDiffuseIntensityMul; // +0x204
    float m_giSpecularIntensityMul; // +0x208
    float m_giSpecularPowerMul; // +0x20C
    SePtr<SeDefinitionTextureNode > m_textures[3]; // +0x210
    unsigned int m_enableGILighing; // +0x228
    unsigned int m_showGiOnly; // +0x22C
};

#include "ATG/SumoEngine/Sdk/SeGI/Common/SeGiTypes.h"
#include "SeCore/Common/Se_TDataArray.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"

// Base class given by hand (docs/Overrides.csv).
class SeGiInstanceVolume : public SeInstanceTransformNode
{
public:
    // Nested type written by hand (SeGI/Common/SeGiInstanceVolume_InterpolationIndexResult.inl):
    // Hand-written. The result of looking a position up in the volume's grid (the original's name):
    // despite the name, it stores cell pointers (cells + index * 0x30, 0 outside the grid), not indices.
    class InterpolationIndexResult
    {
    public:
    	SlSimdMath::SlVector4 m_fraction;     // position inside the cell along each axis
    	const SeGiLightingCell* m_corners[8]; // x varies fastest, then y, then z
    };

    SE_RTTI *GetSE_RTTI() const;
    SeManagerBase *GetManager() const;
    int GetManagerListVisible();
    unsigned int GetMetaFileSerialise() const;
    void SetMetaFileSerialise(unsigned int);
    int WorldPositionToGridIndex(const SlSimdMath::SlVector4 &position) const;
    bool InterpolationSamplesFromWorldPosition(const SlSimdMath::SlVector4 &position, InterpolationIndexResult &corners) const;
    SeGiLightingCell *GetSamplePtrForWorldPoint(const SlSimdMath::SlVector4 &position) { const int index = WorldPositionToGridIndex(position); if (index != -1 && static_cast<unsigned int>(index) < m_cells.m_count) { return &m_cells.m_pData[index]; } return 0; }
    ~SeGiInstanceVolume();
    SE_RTTI *GetSE_RTTIPtr() const;
    static SE_RTTI m_SE_RTTI;  // 0x00EBDC48
    int OnCreatedObjectFromFile();  // 0x005114F0
    void OnRegisterAttributes(SeAttribute*, SeMenu*);  // 0x00511790
    void OnRegisterNode();  // 0x00512370
    int OnScheduledForDeletion();  // 0x00512380
    SeGiInstanceVolume();  // 0x00512AC0
    // GetSE_RTTI() const;  // 0x00512B40
    // GetManager() const;  // 0x00512B50
    // GetManagerListVisible();  // 0x00512B70
    // GetMetaFileSerialise() const;  // 0x00512B80
    // SetMetaFileSerialise(unsigned int);  // 0x00512B90
    // ~SeGiInstanceVolume();  // 0x00513350

    SlSimdMath::SlVector4 m_gridOrigin; // +0x160
    SlSimdMath::SlVector4 m_boundsMin; // +0x170
    SlSimdMath::SlVector4 m_boundsMax; // +0x180
    float m_width; // +0x190
    float m_height; // +0x194
    float m_depth; // +0x198
    float m_gridSpacing; // +0x19C
    float m_gridWidth; // +0x1A0
    float m_gridHeight; // +0x1A4
    float m_gridDepth; // +0x1A8
    float m_cellSize; // +0x1AC
    Se_TDataArray<SeGiLightingCell > m_cells; // +0x1B0 (Wii U ~SeGiInstanceVolume: its destructor in line)
};
