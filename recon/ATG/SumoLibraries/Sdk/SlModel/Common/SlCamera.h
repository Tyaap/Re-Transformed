#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

class SlRenderContext;
namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SlCamera : public SlResourceHeader
{
public:
    static void BuildProjectionMatrix(SlSimdMath::SlMatrix4&, float, float, float, float, int, int);
    static SlResPtr<SlCamera > Create();  // 0x0055AC50 inline (SlModel/Common/SlCamera.inl)
    // BuildProjectionMatrix(SlSimdMath::SlMatrix4&, float, float, float, float, SlCamera::ProjectionType, SlCamera::Handedness) static;  // 0x00425E10
    void Set(SlRenderContext&);  // 0x00425F40
    void UpdateBounds();  // 0x00425FA0
    SlCamera();  // 0x005592F0
    // Create() static;  // 0x0055AC50
    float GetFovY() const;  // 0x00638A50

    SlSimdMath::SlVector4 m_boundsCentre; // +0x10
    SlSimdMath::SlVector4 m_boundsExtent; // +0x20
    int m_projectionType; // +0x30
    int m_handedness; // +0x34
    float m_fovY; // +0x38
    float m_aspect; // +0x3C
    float m_near; // +0x40
    float m_far; // +0x44
};
