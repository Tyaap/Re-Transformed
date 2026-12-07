#pragma once
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "WaterSimulationBatch.h"
#include "WaterWaveTypes.h"
#include "Water13SimulationQuad.h"
#include "Water13Quad.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace Water13CircularSplash { class Definition; }
namespace Water13SurfaceWaves { class Splash; }
namespace Water13TidalWave { class Definition; }
namespace Water13TidalWave { class Splash; }

class Water13SimulationProperties;
class Water13Splash;
class WaterFloaterData;
namespace SlSimdMath { class SlVector4; }
namespace Water13CircularSplash { class Splash; }
namespace Water13Visitors { class SimulationCoordinateQuadVisitor; }

class Water13Simulation : public SlResourceHeader
{
public:
    void UpdateFloater(WaterFloaterData&, SlSimdMath::SlVector4&);
    void BlendToWaves(const Water13SurfaceWaves::Definition &waves, float time);
    void SetWorldMatrix(const SlSimdMath::SlMatrix4&);  // 0x0045B2E0
    int CheckVersion() const;  // 0x004641C0
    static unsigned int Register(void*, unsigned int, void*, unsigned int, void*);  // 0x00464200
    static unsigned int UnRegister(void*, unsigned int, void*, unsigned int, void*);  // 0x00464220
    void SetProperties(Water13SimulationProperties*);  // 0x00464240
    Water13Renderable * GetRenderable() const;  // 0x00464260
    // UpdateFloater(WaterFloaterData&, SlSimdMath::SlVector4&);  // 0x00464270
    void Splash(const SlSimdMath::SlVector4&, Water13Visitors::SimulationCoordinateQuadVisitor&, const Water13CircularSplash::Definition&);  // 0x00464340
    void Splash(Water13Visitors::SimulationCoordinateQuadVisitor&, const Water13TidalWave::Definition&);  // 0x00464400
    // BlendToWaves(Water13SurfaceWaves::Definition const &,float);  // 0x004644B0
    void PreIntergrate(const SlSimdMath::SlVector4&, float);  // 0x004645F0
    void DestroySplashes();  // 0x00464700
    static void DeleteRenderableSplashes(Water13Renderable*);  // 0x00464720

    int m_version; // +0xC
    SlSimdMath::SlMatrix4 m_matrix; // +0x10
    SlSimdMath::SlMatrix4A m_inverseMatrix; // +0x50
    char m_unknown90[0x8];
    Water13GridCell * m_pCells; // +0x98
    const Water13SimulationQuad * m_pQuads; // +0x9C
    const Water13SimulationQuadNode * m_pQuadTree; // +0xA0
    Water13SimulationProperties * m_pProperties; // +0xA4
    Water13Splash * m_pSplashes; // +0xA8
    float m_maxFillValue; // +0xAC
};
