#pragma once
#include "Libraries/Race/Source/MiniMapSetup.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

class Racer;
class SlCameraSubject;
namespace SlSimdMath { class SlVector4; }

namespace MiniMap {
class MiniMapCamera : public ::SlCameraBase
{
public:
    virtual ~MiniMapCamera(); // 0x00861720
    virtual void OnUpdate(float); // 0x00861E50
    virtual void Update(float); // 0x00861CC0

    void GetLongestMapAxis(SlSimdMath::SlVector4 &) const;

    MiniMapCamera();  // 0x008613B0
    // ~MiniMapCamera();  // 0x00861470
    void Destroy();  // 0x00861760 [file-fp]
    void BuildProjMatrix();  // 0x008617A0
    void SetRacer(Racer*);  // 0x00861B30
    // GetLongestMapAxis(SlSimdMath::SlVector4&) const;  // 0x00861D60

    Racer * m_pRacer; // +0x80
    SlCameraSubject * m_subjects[3]; // +0x84
    SlSimdMath::SlMatrix4 m_view; // +0x90
    SlSimdMath::SlMatrix4 m_projection; // +0xD0
    const MiniMap::MiniMapSetup::Camera * m_pSetup; // +0x110
    SlSimdMath::SlVector4 m_up; // +0x120
};
}
