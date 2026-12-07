#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "MiniMapRacingLineMesh.h"

class Racer;
namespace MiniMap { struct RacingLineMesh; }
namespace SlSimdMath { class SlVector4; }

namespace MiniMap {
class MiniMapTrackGen_Base
{
public:
    virtual ~MiniMapTrackGen_Base() {} // 0x007306B0
    virtual void CreateMeshes() = 0;
    virtual void Update() = 0;
    virtual void ReleaseMeshes() = 0;

    MiniMapTrackGen_Base();  // 0x00730660

    unsigned int m_allocatedBytes; // +0x10
    Racer * m_pPlayer; // +0x14
    SlSimdMath::SlVector4 m_boundsMin; // +0x20
    SlSimdMath::SlVector4 m_boundsMax; // +0x30
    unsigned int m_vertexCount; // +0x40
    unsigned int m_unknown44; // +0x44
    SlSimdMath::SlVector4 * m_pVertices; // +0x48
    unsigned int m_unknown4C; // +0x4C
    unsigned int m_lineCount; // +0x50
    int m_playerLine; // +0x54
    MiniMap::RacingLineMesh * m_pMeshes; // +0x58
};
}
