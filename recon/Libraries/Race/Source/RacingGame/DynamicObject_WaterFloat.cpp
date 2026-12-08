#include "Libraries/Race/Source/DynamicObject.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Water/Common/WaterFloaterHandle.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kFloatFlags = 0x100000;
}

int DynamicObjectInstanceNode::InitWaterFloat()
{
	using namespace SlSimdMath;
	if (static_cast<int>(m_floater) == 0)
	{
		m_floaterHandle.Create();
		if (m_bInheritTransforms != 0)
		{
			OnUpdateWorldTransform();
			m_bInheritTransforms = 0;
			SlMatrix4R transform;
			CopyMatrix(transform.AsMatrix4(), m_world);
			if (m_floaterHandle.Update(transform.AsMatrix4(), kFloatFlags))
			{
				CopyMatrix(m_local, transform.AsMatrix4());
				LocalMatrixChanged();
			}
			else
			{
				CopyMatrix(m_local, m_world);
				LocalMatrixChanged();
			}
		}
	}
	return 1;
}

void DynamicObjectInstanceNode::UpdateWaterFloat()
{
	SlSimdMath::SlMatrix4 transform;
	SlSimdMath::CopyMatrix(transform, m_local);
	if (m_floaterHandle.Update(transform, kFloatFlags) != 0)
	{
		SlSimdMath::CopyMatrix(m_local, transform);
		LocalMatrixChanged();
	}
}
