#pragma once
// The minimap's instance node accessor.
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "MiniMapManager.h"
#include "SeCore/Common/SePtr.h"

inline SePtr<SeInstanceNode> MiniMap::MiniMapManager::GetInstanceNode() const
{
	return SePtr<SeInstanceNode>(m_instanceNode.Get());
}
