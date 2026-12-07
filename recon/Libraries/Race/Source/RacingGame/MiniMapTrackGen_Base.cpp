#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "MiniMapTrackGen_Base.h"
#include "MiniMapRacingLineMesh.h"
#include "MiniMap_functions.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the smaller (larger) of each component of two vectors into the third (MiniMap::Min / Max)
namespace MiniMap
{
	void Min(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, SlSimdMath::SlVector4& result)
	{
		SlSimdMath::Min(SlSimdMath::SlVec(a), SlSimdMath::SlVec(b)).Store(result);
	}

	void Max(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, SlSimdMath::SlVector4& result)
	{
		SlSimdMath::Max(SlSimdMath::SlVec(a), SlSimdMath::SlVec(b)).Store(result);
	}

// the constructor: no track yet (allocation count, player, vertices, meshes cleared) and an empty
// bounding box (minimum at the largest float, maximum at the smallest)
	MiniMapTrackGen_Base::MiniMapTrackGen_Base()
	{
		static const SlSimdConst::Vec4 kEmptyMin = { { FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX } };
		static const SlSimdConst::Vec4 kEmptyMax = { { -FLT_MAX, -FLT_MAX, -FLT_MAX, -FLT_MAX } };
		SlSimdMath::SlVec(kEmptyMin.f).Store(m_boundsMin);
		m_allocatedBytes = 0;
		m_pPlayer = 0;
		m_vertexCount = 0;
		m_unknown44 = 0;
		m_pVertices = 0;
		m_unknown4C = 0;
		m_lineCount = 0;
		m_playerLine = 0;
		m_pMeshes = 0;
		SlSimdMath::SlVec(kEmptyMax.f).Store(m_boundsMax);
	}

	RacingLineMesh::~RacingLineMesh()
	{
	}
}
