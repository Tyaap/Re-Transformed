#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneViewState.h"

class SlCullSphere;
class SlRenderContext;
class SlSceneEntity;
namespace SlSimdMath { class SlVector4; }

// No vtable of its own; the number of its virtual functions is unknown.
class SlSceneSphereTreeCallback
{
public:
    virtual ~SlSceneSphereTreeCallback() {}
    virtual void VisibilityCallback(SlRenderContext&, const SlSimdMath::SlMatrix4&, SlCullSphere*, SlSceneEntity*, SlSceneViewState) {}
    virtual void RangeTestCallback(const SlSimdMath::SlVector4&, float, SlCullSphere*, SlSceneEntity*, SlSceneViewState) {}  // void: neither build sets a value (PC ret 0x14)
};
