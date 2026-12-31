#pragma once
namespace SlSimdMath { class SlVector4; }

int SlRayCastTriangle_SegmentTriangleIntersection(float& fraction, const SlSimdMath::SlVector4& origin, const SlSimdMath::SlVector4& edge1,
	const SlSimdMath::SlVector4& vertex0, const SlSimdMath::SlVector4& edge2, const SlSimdMath::SlVector4& direction);  // 0x00438E80
