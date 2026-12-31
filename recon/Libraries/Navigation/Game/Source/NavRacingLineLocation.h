#pragma once
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"

class CheckForBestParams;
class NavObjectCluster;
class NavObjectInstance;
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace Siff { namespace NavData { class NavRacingLineRef; }}
namespace Siff { namespace NavData { class NavWaypointLink; }}
namespace SlSimdMath { class SlVector4; }

class NavRacingLineLocation
{
public:
	Siff::NavData::NavRacingLineRef* FindRacingLineRef(const Siff::NavData::NavRacingLine* line) const;  // 0x004E4640
	float EstimateTimeToLanding(const SlSimdMath::SlVector4& velocity, const SlSimdMath::SlVector4& gravity, float clearance) const;  // 0x004E5970
	NavRacingLineLocation();  // 0x004E3990
	void Clear();  // 0x004E39D0
	void WorldToLocal(const SlSimdMath::SlVector4& world);  // 0x004E3A10
	NavRacingLineLocation* LocalToWorld();  // 0x004E3C00
	NavRacingLineLocation* LocalToWorldSurface();  // 0x004E3D50
	SlSimdMath::SlVector4 GetWorldPosInTrackSpace() const;  // 0x004E3E00
	SlSimdMath::SlVector4 GetUpInTrackSpace() const;  // 0x004E3EE0
	float GetTrackDist() const;  // 0x004E3FA0
	float GetTrackDistInMetres() const;  // 0x004E4020
	NavRacingLineLocation* AdjustAcrossSeg(float* distance);  // 0x004E4050
	float GetTrackWidth() const;  // 0x004E41D0
	int GetDistanceFromTrackEdges(float& fromFirst, float& fromSecond, unsigned int) const;  // 0x004E4240
	float GetDistanceToClosestTrackEdge(unsigned int) const;  // 0x004E4290
	void GetTrackDir(SlSimdMath::SlVector4* direction) const;  // 0x004E4310
	void GetTrackUp(SlSimdMath::SlVector4* up) const;  // 0x004E4400
	void GetTrackSide(SlSimdMath::SlVector4* side) const;  // 0x004E44F0
	void AddInstancesToCluster(NavObjectCluster* cluster, float distance, unsigned int flags) const;  // 0x004E4680
	void GetMatrixOnSurface(SlSimdMath::SlMatrix4* matrix, float across, float along) const;  // 0x004E47D0
	void GetMatrixOnSurface(SlSimdMath::SlMatrix4* matrix) const;  // 0x004E4890
	SlSimdMath::SlVector4 GetPositionOnRacinglineSurface(float across, SlSimdMath::SlVector4* normal) const;  // 0x004E48B0
	SlSimdMath::SlVector4 GetPointOnCrossSection(float across, SlSimdMath::SlVector4* normal) const;  // 0x004E4930
	int UpdatePositionInternal(float heightLimit, int tries, int, unsigned int checkHeight);  // 0x004E49B0
	static int CheckForBest(const SlSimdMath::SlVector4& position, Siff::NavData::NavRacingLine* racingLine, int segment, float& bestDistance, int& best,
		unsigned int include, unsigned int exclude);  // 0x004E4CE0
	static int CheckForBest(CheckForBestParams& params);  // 0x004E4E60
	float GetTrackSpeedMps(const SlSimdMath::SlVector4& velocity) const;  // 0x004E5050
	float GetRacingLineOffset(unsigned int which) const;  // 0x004E50A0
	void GetForwardRespotPosition(NavRacingLineLocation* respot) const;  // 0x004E5150
	void GetBackwardRespotPosition(NavRacingLineLocation* respot) const;  // 0x004E5250
	SlSimdMath::SlVector4 GetPointDownRacingLine(float distance, NavRacingLineLocation* location, float* across) const;  // 0x004E5350
	SlSimdMath::SlVector4 GetSmoothPointOnRacingLine(unsigned int segment, float t) const;  // 0x004E55C0
	int GetWaypointIndex() const;  // 0x004E5690
	void CalculateSides(NavObjectInstance* instance) const;  // 0x004E56D0
	float GetDistanceFromSurface() const;  // 0x004E5B90
	int IsOnTrack(float margin, float below, float above) const;  // 0x004E5C70
	int DoesRacingLineHaveRefToTargetRacingLine(const Siff::NavData::NavRacingLine* line) const;  // 0x004E5D70
	float GetDistanceOnTargetRacingLine(const Siff::NavData::NavRacingLine* line) const;  // 0x004E5DD0
	float FindDistanceOnTargetRacingLine(const Siff::NavData::NavRacingLine* line, const Siff::NavData::NavRacingLine* target,
		const Siff::NavData::NavWaypointLink* link, float distance) const;  // 0x004E5EF0

	SlSimdMath::SlVector4 m_position; // +0x0
	SlSimdMath::SlVector4 m_edgeStart; // +0x10
	SlSimdMath::SlVector4 m_acrossDirection; // +0x20
	Siff::NavData::NavRacingLine* m_pLine; // +0x30
	int m_segment; // +0x34
	float m_across; // +0x38
	float m_along; // +0x3C
	Siff::NavData::NavWaypointLink* m_pLink; // +0x40
	unsigned int m_cachedHeight; // +0x44
	int m_useWaypointHeights; // +0x48

	static void ClearBigSearchRequestCount();
	static int ms_iBigSearchRequests;  // 0x00E9AA1C
	static int ms_iBigSearchRequestMax;  // 0x00E9AA20
	static int ms_iBigSearchRequestRecentPeak;  // 0x00E9AA24
};
