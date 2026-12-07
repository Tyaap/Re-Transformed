#pragma once
#include "map"
#include "MiniMapTrackGen_Base.h"

namespace MiniMap {
class MiniMapTrackGen_Full : public MiniMap::MiniMapTrackGen_Base
{
public:
    virtual ~MiniMapTrackGen_Full(); // 0x00730DF0
    virtual void CreateMeshes() override; // 0x00731560
    virtual void Update() override; // 0x007307B0
    virtual void ReleaseMeshes() override; // 0x00730710

    void CreateRacingLines(std::map<void *, unsigned short> &);

    MiniMapTrackGen_Full();  // 0x007306F0
    void CreateVertices();  // 0x00730A50
    // ~MiniMapTrackGen_Full();
    // CreateRacingLines;  [log-string]
    void CreateIndices();  // 0x00731470

    unsigned int m_created; // +0x60
};
}
