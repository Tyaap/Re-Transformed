#pragma once

namespace SlSimdMath { class SlVector4; }

class Line3
{
public:
	static SlSimdMath::SlVector4 GetPointOnLineLimited(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& end, float t);  // 0x004EFD60
	static float GetClosestPointOnLine(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& end, const SlSimdMath::SlVector4& position);  // 0x004EFDC0
};
