#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "SlSceneViewState.h"

class SlCullSphere;
class SlRenderContext;
class SlSceneEntity;
namespace SlSimdMath { class SlVector4; }

class SlSceneSphereTreeCallback
{
public:
	virtual ~SlSceneSphereTreeCallback() {}
	virtual void VisibilityCallback(SlRenderContext&, const SlSimdMath::SlMatrix4&, SlCullSphere*, SlSceneEntity*, SlSceneViewState) {}
	virtual void RangeTestCallback(const SlSimdMath::SlVector4&, float, SlCullSphere*, SlSceneEntity*, SlSceneViewState) {}
};
